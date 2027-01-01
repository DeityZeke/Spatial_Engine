#include "shared_world.hpp"
#include "record_delta.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace clearing::shared;
using shared::Action;
using Clock=std::chrono::steady_clock;
constexpr Walker bookmark{{-205.5,62,-17},0,-1.2};
constexpr unsigned rounds=30,stride=3;

void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("timber comparison failed at "+std::to_string(where.line()));
}
double measure(auto &&work) {
    auto start=Clock::now();
    work();
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
struct Scratch {
    std::filesystem::path path=std::filesystem::temp_directory_path()/
        ("timber-session-"+std::to_string(Clock::now().time_since_epoch().count())+".srv");
    ~Scratch(){std::error_code ignored;std::filesystem::remove(path,ignored);}
};

// Prepare a legal state with a synchronized start, bypassing only player
// travel, targeting and command pacing. Use the real SRV1 resume validation.
save::Bytes fixture(const Options &options,unsigned count,bool shake,bool fell) {
    Terrain t;
    populate(t,options.seed);
    auto stand=t.stand();
    auto focus=stand->trees.at(stand->focus[forest::oak]).p;
    std::vector<std::pair<double,unsigned>> order;
    for(unsigned i=0;i<stand->trees.size();++i) {
        const auto &tree=stand->trees[i];
        if(tree.species<forest::reed)
            order.emplace_back(std::hypot(tree.p.x-focus.x,tree.p.z-focus.z),i);
    }
    std::ranges::sort(order);
    for(unsigned i=0;i<count;++i) {
        auto index=order.at(i).second;
        if(shake)for(unsigned j=0;j<LeafFall::limit(stand->trees[index].species);++j)
            check(t.timber.shed(t,index));
        if(fell)for(unsigned j=0;j<Harvest::stump;++j)check(t.chop(index,i%4));
    }
    check(!t.paused && t.timber.logs().size()==(fell?count:0));
    if(shake && count==128)check(t.timber.foliage.flying()>=8000);
    auto state=t.checkpoint(bookmark);
    records::Writer w;
    w.put(0x31565253);w.put(saveVersion);w.put(recipe);w.put(options.seed);w.wide(0);
    w.data.insert(w.data.end(),state.begin(),state.end());
    records::seal(w,save::Budget::largeField);
    save::publish(options.file,w.data,nullptr,save::Budget::largeField);
    return state;
}

// Both copies must retain global cuts, poses and crown stages. For local
// groups use world-space half-open bounds, independent of tile selection.
void validate(const Harvest &actual,const Harvest &expected,Vec eye,bool regional) {
    check(actual.stock()==expected.stock() && actual.entries().size()==expected.entries().size());
    check(actual.logs().size()==expected.logs().size() && actual.logRevision()==expected.logRevision());
    for(auto &[id,c]:expected.entries()) {
        auto d=actual.cut(id);
        check(c.index==d.index && c.stage==d.stage && c.side==d.side && c.cells==d.cells && c.volume==d.volume);
    }
    for(auto &[id,a]:expected.logs()) {
        auto &b=actual.logs().at(id);
        check(a.cells==b.cells && a.leaves==b.leaves && a.pieces==b.pieces && a.settled==b.settled &&
              a.angle==b.angle && a.omega==b.omega && a.pose.origin==b.pose.origin &&
              a.pose.x==b.pose.x && a.pose.y==b.pose.y && a.pose.z==b.pose.z);
    }
    auto &a=expected.foliage;
    auto &b=actual.foliage;
    check(a.sources().size()==b.sources().size() && a.wind()==b.wind() && a.seconds()==b.seconds());
    for(auto &[id,source]:a.sources()) {
        auto &other=b.sources().at(id);
        check(source.index==other.index && source.first==other.first && source.waves==other.waves);
    }
    if(!regional) {
        check(std::ranges::equal(a.clouds(),b.clouds()));
        return;
    }
    double x=64*std::floor(eye.x/64),z=64*std::floor(eye.z/64);
    std::vector<LeafCloud> local;
    for(auto &c:a.clouds())
        if(c.p.x>=x-64 && c.p.x<x+128 && c.p.z>=z-64 && c.p.z<z+128)local.push_back(c);
    auto visible=b.clouds();
    std::vector<LeafCloud> installed(visible.begin(),visible.end());
    auto key=[](const LeafCloud &c){return std::pair{c.tree,c.group};};
    std::ranges::sort(local,{},key);
    std::ranges::sort(installed,{},key);
    check(local==installed);
}

// A separate record probe, outside direct delivery. Measure one root
// replacement against its immediately preceding confirmed bytes. Full
// images here are a codec control, never a protocol-2 network message.
struct Record {
    Image prior;
    save::Bytes bytes;
    void probe(const Image &image,const WorldBasis &basis,bool regional) {
        double encode=0,patch=0,decode=0;
        save::Bytes current,deltaBytes,restored;
        Image decoded;
        if(prior!=image) {
            encode=measure([&]{current=image->encode();});
            patch=measure([&]{deltaBytes=delta::encode(bytes,current);});
            decode=measure([&]{
                restored=delta::decode(bytes,deltaBytes);
                decoded=WorldImage::decode(restored,basis,regional);
            });
            check(restored==current && decoded->encode()==current);
            prior=image;
            bytes=std::move(current);
        }
        std::cout<<','<<bytes.size()<<','<<deltaBytes.size()<<','<<encode<<','<<patch<<','<<decode;
    }
};
struct Reader {
    Terrain copy;
    Walker pose;
    Client client{std::make_shared<shared::Channel>()};
    explicit Reader(unsigned seed){populate(copy,seed);}
    double take(){return measure([&]{check(client.apply(copy,pose));});}
};

void run(Options options,const save::Bytes &state,const char *name,bool regional,Reader &rover,Reader &far,
         std::ofstream &history) {
    Walker ignored;
    auto control=Terrain::restore(state,ignored);
    options.regional=regional;
    Authority owner(options);
    WorldBasis basis(rover.copy);
    for(auto reader:{&rover,&far}) {
        reader->client=Client(std::make_shared<shared::Channel>());
        check(owner.join(reader->client.channel()));
    }
    owner.publish();
    rover.take();far.take();
    Record record;
    record.prior=far.client.frame->image;
    record.bytes=record.prior->encode();
    check(control.checkpoint(bookmark)==owner.world().checkpoint(bookmark));
    for(unsigned r=0;r<rounds;++r) {
        const bool away=r>=rounds/3 && r<2*rounds/3;
        if(r%(rounds/3)==0)check(rover.client.act(away?Action::plot:Action::oak,rover.copy,rover.pose));
        double step[stride];
        for(auto &dt:step)dt=measure([&]{owner.tick();});
        auto before=owner.metrics();
        double publish=measure([&]{owner.publish();});
        auto after=owner.metrics();
        double roverUs=rover.take(),farUs=far.take();
        // No observer takes part in the separate control's advances.
        for(unsigned j=0;j<stride;++j)control.advance(true);
        auto checkpoint=control.checkpoint(bookmark);
        check(checkpoint==owner.world().checkpoint(bookmark));
        if(history.is_open()) {
            records::Writer size;
            size.wide(checkpoint.size());
            history.write(reinterpret_cast<const char *>(size.data.data()),size.data.size());
            history.write(reinterpret_cast<const char *>(checkpoint.data()),checkpoint.size());
        }
        check(!after.rejected && after.physical==(r+1)*stride && after.confirmed==2*(r+1));
        for(auto reader:{&rover,&far}) {
            auto &frame=*reader->client.frame;
            check(frame.physical==after.physical && frame.stamp.serial==r+2);
            check(frame.image==far.client.frame->image && frame.regional==regional);
            validate(reader->copy.timber,control.timber,frame.self.pose.eye,regional);
        }
        auto groups=rover.copy.timber.foliage.clouds().size();
        if(regional) {
            check(far.copy.timber.foliage.clouds().empty());
            if(away || control.timber.foliage.clouds().empty())check(!groups);
            else check(groups>0);
        }
        auto moving=std::ranges::count_if(control.timber.logs(),[](auto &log){return !log.second.settled;});
        auto &leaves=control.timber.foliage;
        std::cout<<name<<','<<(regional?"regional":"full")<<','<<after.physical<<','<<(away?"away":"oak")
                 <<','<<moving<<','<<leaves.clouds().size()<<','<<leaves.flying()<<','<<groups
                 <<','<<far.copy.timber.foliage.clouds().size()<<','<<records::checksum(checkpoint);
        for(auto dt:step)std::cout<<','<<dt;
        std::cout<<','<<after.captureUs-before.captureUs<<','<<publish<<','<<roverUs<<','<<farUs;
        record.probe(far.client.frame->image,basis,regional);
        std::cout<<'\n';
    }
}
}

int main(int argc,char **argv) try {
    std::ofstream history;
    if(argc>2)throw std::invalid_argument("usage: timber_session_bench [new checkpoint stream file]");
    if(argc==2) {
        if(std::filesystem::exists(argv[1]))throw std::invalid_argument("checkpoint stream already exists");
        history.exceptions(std::ios::badbit|std::ios::failbit);
        history.open(argv[1],std::ios::binary);
    }
    Scratch scratch;
    Options options;
    options.resume=true;
    options.file=scratch.path;
    Reader rover(options.seed),far(options.seed);
    std::cout<<"scene,policy,step,rover,moving,groups,flying,rover_groups,far_groups,checkpoint,"
               "tick1_us,tick2_us,tick3_us,capture_us,publish_us,rover_us,far_us,"
               "root_bytes,patch_bytes,encode_us,delta_us,decode_us\n"<<std::fixed<<std::setprecision(3);
    struct Scene {const char *name;unsigned count;bool shake,fell;};
    for(auto scene:{Scene{"one",1,true,true},Scene{"logs",128,false,true},
                    Scene{"leaves",128,true,false},Scene{"both",128,true,true}}) {
        auto state=fixture(options,scene.count,scene.shake,scene.fell);
        for(bool regional:{false,true})run(options,state,scene.name,regional,rover,far,history);
    }
    if(history.is_open())history.close();
} catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
