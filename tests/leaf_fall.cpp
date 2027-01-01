#include "terrain.hpp"
#include "harvest_view.hpp"
#include <chrono>
#include <cmath>
#include <iostream>
#include <source_location>
#include <set>
using namespace clearing;
namespace {
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Leaf ownership check line "+std::to_string(where.line()));
}
constexpr unsigned seed=3701;
void reject(save::Bytes data) {
    data.resize(data.size()-4);
    records::Writer bytes{std::move(data)};
    records::seal(bytes);
    Walker w{{1,2,3},.8,.02};
    try {(void)Terrain::restore(bytes.data,w);}
    catch(const std::invalid_argument &) {check(w.eye==Vec{1,2,3});return;}
    check(false);
}
// Count actual attached parent cells from the sparse model, without the
// solver's grouping table. Include the low cut band and exclude root rows.
std::array<unsigned,4> census(unsigned kind) {
    std::array<unsigned,4> result{};
    auto &map=forest::library().words;
    for(unsigned i=0;i<20*20*28;++i) {
        auto brick=map[map[kind]+i];
        if(!brick)continue;
        for(unsigned s=0;s<512;++s) {
            auto value=map[brick+s];
            if(!(value&4095) || !((value>>18)&255))continue;
            unsigned y=i/400*8+s/64;
            if(y<22)continue;
            unsigned x=i%20*8+s%8,z=i/20%20*8+s/8%8;
            unsigned h=x/4*73856093u ^ y/4*19349663u ^ z/4*83492791u;
            ++result[((h^(h>>11))>>3)&3];
        }
    }
    return result;
}
void settle(Terrain &t,Harvest::Id id) {
    for(int i=0;i<1200 && !t.timber.logs().at(id).settled;++i)t.timber.tick(t);
    check(t.timber.logs().at(id).settled);
}
// Check the batch against the public exhaustive wind sample with the same
// frozen poses. Include both the direct small case and many tilted logs.
void checkShelter(Terrain &t,unsigned count) {
    auto stand=t.stand();
    auto &f=t.timber.foliage;
    unsigned cut=0;
    for(unsigned i=0;i<stand->trees.size() && cut<count;++i) {
        if(stand->trees[i].species>=forest::reed)continue;
        check(t.timber.shed(t,i));
        for(unsigned j=0;j<Harvest::stump;++j)check(t.chop(i,cut%4));
        ++cut;
    }
    check(cut==count && (count==1 || f.flying()>=32));
    for(unsigned i=0;i<48;++i)t.timber.tick(t);
    for(unsigned mode=0;mode<2;++mode) {
        auto initial=f;
        for(unsigned i=0;i<3;++i)f.tick(t);
        unsigned tested=0;
        for(unsigned i=0;i<f.clouds().size();++i) {
            auto &after=f.clouds()[i];
            if(after.resting)continue;
            auto &c=initial.clouds()[i];
            auto drift=initial.breeze(t,*stand,c.p);
            double phase=f.seconds()*(3.+(c.seed&7)*.23)+double(c.seed%777);
            bool needle=LeafFall::limit(c.species)==2;
            double flutter=needle?.18:.47,blend=needle?.135:.21;
            check(after.velocity.x==c.velocity.x+(drift.x+flutter*std::cos(phase)-c.velocity.x)*blend);
            check(after.velocity.z==c.velocity.z+(drift.z+flutter*std::sin(phase*.75)-c.velocity.z)*blend);
            ++tested;
        }
        check(tested>=count);
        f.turn();
    }
}
}
int main() {
    Terrain t;
    t.populate(true,true,seed,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    Walker w;
    t.visitWest(w,6);
    auto stand=t.stand();
    auto &h=t.timber;
    auto &f=h.foliage;
    auto before=t.checkpoint(w);
    check(!h.shed(t,unsigned(stand->trees.size())) && !f.persistent());
    t.paused=true;
    std::uint64_t released=0;
    for(unsigned k=0;k<forest::reed;++k) {
        auto n=unsigned(stand->focus[k]);
        auto &tree=stand->trees.at(n);
        auto id=Harvest::id(seed,tree);
        check(tree.species==k);
        auto waves=census(k);
        unsigned original=waves[0]+waves[1]+waves[2]+waves[3];
        auto base=h.litter();
        for(unsigned j=0;j<f.limit(k);++j) {
            check(h.shed(t,n) && f.stage(id)==j+1 && waves[j]);
            released+=waves[j];
            check(f.released()==released && h.litter()==released);
            check(!h.revision() && !h.stock());
        }
        check(!h.shed(t,n));
        std::cout<<forest::names[k]<<" shed "<<released-base<<" / "<<original<<std::endl;
    }
    check(!f.grounded() && f.flying()==f.clouds().size());
    auto air=t.checkpoint(w);
    t.advance();
    check(t.checkpoint(w)==air);
    Walker loaded;
    auto replay=Terrain::restore(air,loaded);
    check(replay.checkpoint(loaded)==air);
    auto &copy=replay.timber.foliage;
    // Duplicate group, unsupported waves, nonfinite position, missing group.
    auto bad=air;
    constexpr size_t payload=16,group=payload+16+8*8;
    std::copy_n(bad.begin()+group,8,bad.begin()+group+56);
    reject(bad);
    bad=air;bad[payload+20]=7;reject(bad);
    bad=air;std::fill_n(bad.begin()+group+8,8,255);reject(bad);
    bad=air;bad[12]-=56;reject(bad);

    std::vector<unsigned> near;
    h.nearbyStems(*stand,{{0,0,0},{1,1,1}},near);
    auto first=f.clouds().front().p;
    double start=0;
    unsigned ticks=0;
    for(int i=0;i<120;++i) {
        auto begin=Clock::now();
        f.tick(t);
        start+=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
        ++ticks;
        copy.tick(replay);
    }
    check(t.checkpoint(w)==replay.checkpoint(loaded));
    check(f.clouds().front().p.x>first.x && f.clouds().front().p.y<first.y);
    HarvestTool tool;
    Walker viewer;
    tool.trace(t,viewer);
    HarvestTool restored;
    restored.resume(t,*stand,viewer);
    check(restored.selected==tool.selected && restored.nearby(viewer.eye,stand->trees.at(*tool.selected)));
    auto travelling=t.checkpoint(w);
    replay=Terrain::restore(travelling,loaded);
    check(replay.checkpoint(loaded)==travelling);
    // Same state at reversal, divergent downwind position.
    f.turn();
    for(int i=0;i<60;++i){f.tick(t);copy.tick(replay);}
    bool moved=false;
    for(size_t i=0;i<f.clouds().size();++i)
        if(f.clouds()[i].p.x+1.<copy.clouds()[i].p.x)moved=true;
    check(moved);
    f.turn();
    check(f.breeze(t,*stand,first)==Vec{});
    f.turn();
    for(int i=0;i<3600 && f.flying();++i)f.tick(t);
    check(!f.flying() && f.grounded()==released && h.litter()==released);
    std::set<std::pair<Harvest::Id,unsigned>> unique;
    for(auto &c:f.clouds()) {
        check(unique.emplace(c.tree,c.group).second);
        check(c.resting && c.velocity==Vec{} && c.normal.y>0);
        check(c.p.y==t.supportHeight(c.p.x,c.p.z));
    }
    auto ground=t.checkpoint(w);
    replay=Terrain::restore(ground,loaded);
    check(replay.checkpoint(loaded)==ground && ground.size()+24*unique.size()==air.size());
    auto revision=f.revision();
    auto a=Clock::now();
    for(int i=0;i<6000;++i)f.tick(t);
    double idle=std::chrono::duration<double,std::micro>(Clock::now()-a).count()/6000;
    check(revision==f.revision() && ground==t.checkpoint(w));
    std::cout<<"cells "<<released<<" clouds "<<unique.size()<<" flight_us_per_tick "<<start/ticks
             <<" idle_us_per_tick "<<idle<<" airborne_B "<<air.size()-before.size()
             <<" grounded_B "<<ground.size()-before.size()<<std::endl;
    bool changed=false;
    for(auto &c:f.clouds()) {
        if(!t.eastern(c.p))continue;
        auto y=c.p.y;
        t.uplands->grade(c.p,false);
        if(t.supportHeight(c.p.x,c.p.z)>=y-.001)continue;
        f.tick(t);
        check(f.flying() && f.grounded()<released);
        changed=true;
        break;
    }
    check(changed);

    // Shed a single wave. The remainder travels with the exact log
    // through restore and all three gathers. No second credit.
    t=Terrain::restore(before,w);
    unsigned n=unsigned(stand->focus[forest::oak]);
    auto &tree=stand->trees[n];
    auto id=Harvest::id(seed,tree);
    auto waves=census(forest::oak);
    unsigned original=waves[0]+waves[1]+waves[2]+waves[3];
    auto point=tree.p+Vec{.6,tree.scale*forest::library().report[0].top*.72,.2};
    double shaded=length(f.breeze(t,*stand,point));
    check(h.shed(t,n));
    check(length(f.breeze(t,*stand,point))>shaded);
    for(unsigned step=0;step<4;++step)check(t.chop(n,0));
    check(!h.shed(t,n));
    for(int i=0;i<3;++i) {
        auto bytes=t.checkpoint(w);
        t=Terrain::restore(bytes,w);
        check(bytes==t.checkpoint(w));
        auto &log=h.logs().at(id);
        check(h.litter()==f.released() && h.litter()+log.leaves==original);
        settle(t,id);
        check(h.gather(id));
    }
    check(!h.gather(id) && h.litter()==original && f.released()==original);
    check(t.checkpoint(w)==Terrain::restore(t.checkpoint(w),loaded).checkpoint(loaded));
    std::cout<<"oak shelter_m_per_s "<<shaded<<" after harvest "<<length(f.breeze(t,*stand,point))
             <<" final_cells "<<original<<std::endl;

    // Old records did not locate recovered leaves. The old receipt
    // must survive subsequent changes elsewhere without creating debris.
    h.foliage={};
    auto legacy=t.checkpoint(w);
    t=Terrain::restore(legacy,w);
    check(h.litter()==original && !f.released());
    for(unsigned i=0;i<stand->trees.size() && f.flying()<19000;++i)
        if(stand->trees[i].species<forest::reed && i!=n)check(h.shed(t,i));
    auto large=t.checkpoint(w);
    check(large.size()>save::maxBytes && h.litter()==original+f.released());
    replay=Terrain::restore(large,loaded);
    check(replay.checkpoint(loaded)==large && replay.timber.litter()==h.litter());
    std::cout<<"large field "<<f.sources().size()<<" trees "<<large.size()<<" B"<<std::endl;
    for(unsigned n:{1u,64u}) {
        t=Terrain::restore(before,w);
        checkShelter(t,n);
    }
}
