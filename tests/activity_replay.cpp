#include "../benchmarks/allocation_meter.hpp"
#include "terrain.hpp"
#include "draft_site.hpp"
#include <numeric>
#include "activation.hpp"
#include "local_support.hpp"
#include <chrono>
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
using namespace spatial::mechanics;
using Policy=MaterialActivity::Policy;
using Units=MaterialActivity::Units;
using Fixed=std::shared_ptr<const Domains>;
constexpr double dt=1./60;
void check(bool ok,std::source_location p=std::source_location::current()){
    if(!ok)throw std::runtime_error("activity_replay.cpp "+std::to_string(p.line()));
}
void near(double x,double y,double tol=1.e-8,std::source_location p=std::source_location::current()){
    if(!(std::abs(x-y)<tol))std::cerr<<"got "<<x<<" expected "<<y<<"\n";
    check(std::abs(x-y)<tol,p);
}
struct Site {int x,z;};
constexpr Site gauge{-881,18},dig{-310,1230},remote{-308,1232};
constexpr Box block{{-.25,0,-.25},{.25,.125,.25}};
Vec position(const Geology &land,Site p){
    return {p.x+.5,double(land.surface(p.x,p.z)),p.z+.5};
}
MovingMaterial platform(Style style,DomainId id,Vec p){
    auto kind=style==Style::grid?SolidGeometry::grid:SolidGeometry::mesh;
    MaterialAssembly m(kind,id,{p},{{block,600,1700,.13,12}},0);
    return MovingMaterial(std::move(m),{},0);
}
Fixed supports(const Geology &land,std::span<const Site> sites,Style style){
    Scene s;
    for(auto p:sites){
        int y=land.surface(p.x,p.z);
        for(auto f:land.fragments(p.x,y-2,p.z,1,2,1))
            s.items.push_back({unsigned(s.items.size()+1),
                 style==Style::grid?Shape{alignedBox(f.support)}:Shape{f.support},0});
    }
    Domain all{Geology::terrain,0,{},std::make_shared<const Obstacles>(s)};
    return Domains::paged(land.revision(),{&all,1});
}
struct Sample {
    Units clock{};
    double reaction{},loss{},receiver{},flow{};
    std::array<Vec,5> centre{},velocity{};
    std::array<Revision,5> revision{};
    unsigned impacts{};
};
struct Record {
    std::vector<Sample> frames;
    int lift{},gate{},contact{};
    size_t visits{},solved{},evaluated{};
    save::Bytes terrain;
};
Record run(const save::Bytes &bytes,Style style,Policy policy,unsigned readers,bool restart,bool arm=true){
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes);
    t.visit(w,14);
    t.pump(19000);
    t.earthworks(w,reach::Plan::channel);
    check(t.liquid() && t.liquid()->site()==reach::site);
    std::array stations{gauge,dig,remote,Site{-309,1231},Site{-307,1232}};
    std::vector<MovingMaterial> actors;
    auto &land=t.world();
    for(auto p:stations)actors.push_back(platform(style,10+actors.size(),position(land,p)));
    MaterialActivity group(std::move(actors),policy);
    auto fixed=supports(land,stations,style);
    auto rock=position(land,dig),floor=position(land,gauge);
    auto receive=position(land,remote);
    check(length(floor-receive)>1000);
    constexpr auto meter=reach::index(gauge.x,gauge.z);
    near(floor.y,t.liquid()->floor(meter));
    auto old=group.body(11).stock().solid().body.snapshot();
    struct Pin {Fixed owner;DomainId id;Vec pose;};
    std::vector<Pin> pins(readers);
    Record r;
    std::optional<LocalSupport> ball;
    Fixed target;
    Journal stationary;
    auto current=[&]{return supports(t.world(),stations,style);};
    for(int tick=1;tick<=240;++tick){
        if(restart && (tick==3 || tick==38)){
            auto terrain=t.checkpoint(w),packet=group.checkpoint();
            t=Terrain::restore(terrain,w);
            group=MaterialActivity::restore(packet,policy);
            fixed=current();
            check(t.checkpoint(w)==terrain && group.checkpoint()==packet);
        }
        if(tick==7){
            // Compile the actual receiver bounds as a filled contact box.
            auto &solid=group.body(12).stock().solid();
            check(solid.fragments.size()==1 && solid.fragments[0].support==block);
            Scene s{{{1,solid.fragments[0].support,0}},{}};
            Domain d{12,0,solid.body.pose(),std::make_shared<const Obstacles>(s)};
            target=Domains::paged(1,{&d,1});
            Body3 falling{100,1,Solid::ball,{.125,0,0},.75/(std::numbers::pi*.125*.125*.125),
                          {receive+Vec{0,.45,0}}};
            ball.emplace(std::vector{falling});
        }
        Sample sample;
        auto step=[&](Units duration,std::span<const AppliedLoad> loads={},std::span<const Box> arrivals={}){
            auto q=group.advance(duration,fixed,t.world().journal(),loads,arrivals);
            sample.reaction+=q.normalImpulse;sample.loss+=q.lossJ;sample.impacts+=unsigned(q.impacts);
            r.evaluated+=q.evaluated;r.solved+=q.solved;r.visits+=q.visits;
            return q;
        };
        if(tick==31){
            step(317);
            Walker tool{rock+Vec{0,1.5,0},0,-1.48};
            auto hit=t.target(tool);
            check(hit && hit->cell==Terrain::Cell{dig.x,int(rock.y)-1,dig.z});
            auto history=t.world().journal();
            t.excavate(tool);
            near(position(t.world(),dig).y,rock.y-1);
            fixed=current();
            auto before=group.checkpoint();
            try{group.advance(683,fixed,history);check(false);}catch(const std::invalid_argument &){}
            check(group.checkpoint()==before);
            auto q=step(683);
            check(q.solved==1 && (policy!=Policy::selective || q.evaluated==1));
            near(group.body(11).velocity(11).y,-9.81*683/60000);
        }else if(ball && !r.contact){
            auto p=ball->bodies().front().pose.origin;
            ball->step(dt,{0,-9.81,0},target,stationary);
            auto end=ball->bodies().front().pose.origin;
            Vec pad{.125,.125,.125};
            Box sweep{end-pad,p+pad};
            AppliedLoad hit{12,{},ball->reactionImpulse(100)*(-1)};
            bool arrived=ball->supportId(100)==12;
            auto q=step(1000,{&hit,size_t(arrived)},{&sweep,1});
            if(arrived){
                check(hit.impulse.y<0 && q.solved==1);
                if(policy==Policy::selective)check(q.visits==1 && q.evaluated==1);
                near(q.normalImpulse,stations.size()*18.75*9.81*dt-hit.impulse.y);
                r.contact=tick;
            }
        }else{
            // One-way hydrostatic forcing from the previous accepted
            // metre cell. The level sensor has no hydraulic displacement.
            double bottom=group.body(10).stock().solid().body.pose().origin.y;
            double depth=std::clamp(t.liquid()->level(meter)-bottom,0.,.125);
            AppliedLoad buoyant{10,{{0,9810*.25*depth,0},{}}};
            auto q=step(1000,{&buoyant,size_t(depth>0)});
            if(tick==5 && policy==Policy::selective)check(!q.evaluated);
        }
        if(!r.lift && group.body(10).velocity(10).y>0)r.lift=tick;
        if(arm && !r.gate && group.body(10).stock().solid().body.pose().origin.y>floor.y+.25){
            t.earthworks(w,reach::Plan::barrier);
            check(t.world().surface(-881,21)==47);
            fixed=current();r.gate=tick;
        }
        t.advance(true);
        auto flow=t.liquid()->balance();
        near(flow.kgError,0.,1.e-6);
        sample.flow=flow.reach;sample.receiver=flow.receiver;
        sample.clock=group.clock().physical();
        check(sample.clock==Units(tick)*1000);
        for(unsigned j=0;j<stations.size();++j){
            auto &owner=group.body(10+j);
            sample.centre[j]=owner.centre(10+j);
            sample.velocity[j]=owner.velocity(10+j);
            sample.revision[j]=owner.revision();
            check(!owner.yawRate(10+j) && owner.stock().budget().balanced());
        }
        r.frames.push_back(sample);
        // Subscribers hold old immutable material placements. They
        // neither query the water nor participate in wake decisions.
        for(unsigned j=0;j<readers;++j){
            auto id=10+(tick+j)%stations.size();
            auto &pin=pins[j];
            if(pin.owner)check(pin.owner->world(pin.id).origin==pin.pose);
            auto &body=group.body(id).stock().solid().body;
            if(!pin.owner || (j+tick)%7==0)pin={body.snapshot(),id,body.pose().origin};
        }
    }
    check(old->world(11).origin==rock);
    near(group.body(11).centre(11).y,rock.y-1+.0625);
    check(r.contact && r.lift>r.contact && bool(r.gate)==arm);
    if(arm)check(r.gate>r.lift);
    near(t.liquid()->seconds(),240*dt);
    r.terrain=t.checkpoint(w);
    std::cout<<"arrival lift gate "<<r.contact<<" "<<r.lift<<" "<<r.gate<<" receiver "<<r.frames.back().receiver
             <<" evaluated "<<r.evaluated<<" solved "<<r.solved<<"\n";
    return r;
}
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start){
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
constexpr int samples=128;
using Times=std::array<double,samples>;
double mean(const Times &values){
    return std::accumulate(values.begin(),values.end(),0.)/samples;
}
double p99(Times values){
    std::sort(values.begin(),values.end());
    return values[126];
}
void mechanical(const Geology &survey,Style style,int width,int active,bool edits,bool pin){
    auto land=survey;
    std::vector<Site> columns;
    auto cold=Clock::now();
    for(int z=0;z<width;++z)for(int x=0;x<width;++x)columns.push_back({dig.x+x,dig.z+z});
    auto fixed=supports(land,columns,style);
    std::vector<MovingMaterial> machines;
    std::vector<AppliedLoad> loads;
    for(unsigned i=0;i<32;++i){
        auto id=10+i;
        auto part=platform(style,id,position(land,columns[i]));
        if(int(i)<active)loads.push_back({id,{},{},part.mass(id).diagonal.y*.4});
        machines.push_back(std::move(part));
    }
    MaterialActivity group(std::move(machines));
    group.advance(1000,fixed,land.journal(),loads);
    auto setup=us(cold);
    std::array<Fixed,8> oldFloor{},oldStock{};
    Times total{},publication{};
    auto calls=allocation::calls;
    allocation::peak=allocation::live;
    auto start=allocation::live;
    auto edit=position(land,{dig.x+7,dig.z+7});
    for(int i=0;i<samples;++i){
        auto stamp=Clock::now();
        if(edits && i%16==0){
            int y=int(edit.y)-1;
            auto x=dig.x+7,z=dig.z+7;
            check(i%32?land.replace(x,y,z):land.dig(x,y,z));
            fixed=supports(land,columns,style);
        }
        MaterialActivity::Timing timing;
        auto q=group.advance(1000,fixed,land.journal(),{},{},&timing);
        check(int(q.evaluated)==active && int(q.solved)==active);
        near(q.normalImpulse,32*18.75*9.81*dt);
        if(pin){
            oldFloor[(i/16)%8]=fixed;
            oldStock[i%8]=group.body(10).stock().solid().body.snapshot();
        }
        publication[i]=timing.publicationUs;
        total[i]=us(stamp);
    }
    auto peak=allocation::peak-start,allocs=allocation::calls-calls,pinned=allocation::live;
    oldFloor={};oldStock={};
    auto retained=pinned-allocation::live;
    std::cout<<"rig width active edits pin "<<width<<" "<<active<<" "<<edits<<" "<<pin
             <<" cold mean p99 pub_us "<<setup<<" "<<mean(total)<<" "<<p99(total)<<" "<<mean(publication)
             <<" alloc peak retained "<<allocs<<" "<<peak<<" "<<retained<<"\n";
    check(pin?retained>0:retained==0);
}
struct Burn { double kg,gas,outJ; };
Burn fires(const Terrain &t,Style style,Vec base,int pattern,bool built){
    auto start=Clock::now();
    std::shared_ptr<const AirPanels> panels;
    if(built){
        DraftSite hut(true,style);
        hut.arrange(4);
        Scene town;
        for(auto move:{Vec{},Vec{3,0,3}})for(auto &s:hut.air.sheets)
            if(auto b=s.exposed())
                (style==Style::grid?gridBox:meshBox)(town,{b->lo+move,b->hi+move},unsigned(town.items.size()+1),0);
        panels=IndependentAir::panels(8,6,town);
    }
    CombustionAir air(8,6,{{},{8,6,8}});
    Vec source{3.25,.25,3.25};
    int count=pattern?2:1;
    for(int i=0;i<count;++i){
        Vec p=i==0?source:source+(pattern==1?Vec{-.5,0,0}:Vec{3,0,3});
        check(t.materialAt(base+p)==Rock::air && Geology::solid(t.materialAt(base+p-Vec{0,.5,0})));
        air.light(p,.05,.00125);
    }
    auto cold=us(start);
    try {air.light({8,.25,5},.05,.00125);check(false);}catch(const std::invalid_argument &){}
    check(int(air.sources().size())==count);
    double kg=0,out=0,soot=0,deficit=0;
    Times times{};
    for(int i=0;i<samples;++i){
        auto now=Clock::now();
        for(int j=0;j<count;++j)air.enable(j,i<40 || (i>=64 && i<104));
        auto q=air.advance(.35,panels);
        times[i]=us(now);
        kg+=q.used.fuelKg;out+=q.air.exported.joules;
        soot+=q.air.exported.smoke;deficit+=q.exportedDeficit;
    }
    auto gas=air.air().inventory();
    near(kg*16.8e6*.6,gas.joules+out,1.e-4);
    near(kg*2.10,gas.smoke+soot);
    near(kg*1.244,(air.deficit()+deficit)*FuelCharge::oxygenKgPerM3);
    near(kg,count*.005);
    double late=std::accumulate(times.end()-24,times.end(),0.)/24;
    std::cout<<"burn "<<pattern<<" "<<built<<" kg gas out "<<kg<<" "<<gas.joules<<" "<<out
             <<" cold mean p99 late "<<cold<<" "<<mean(times)<<" "<<p99(times)<<" "<<late<<"\n";
    return {kg,gas.joules,out};
}
void scale(const save::Bytes &bytes,Style style){
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    auto &land=t.world();
    for(int width:{8,32})for(int active:{1,8})for(bool edits:{false,true})
        mechanical(land,style,width,active,edits,true);
    mechanical(land,style,32,8,true,false);
    Vec base{-364,double(land.surface(-364,1358)),1358};
    for(int x=-364;x<-356;++x)for(int z=1358;z<1366;++z)
        check(land.surface(x,z)==base.y);
    for(int pattern=0;pattern<3;++pattern){
        auto open=fires(t,style,base,pattern,false);
        auto built=fires(t,style,base,pattern,true);
        near(open.kg,built.kg);
        check(std::abs(open.outJ-built.outJ)>1);
    }
}
void trial(Style style,const save::Bytes &bytes){
    scale(bytes,style);
    auto poll=run(bytes,style,Policy::poll,0,false);
    auto compare=[&](const Record &alt){
        check(alt.terrain==poll.terrain && alt.lift==poll.lift && alt.gate==poll.gate && alt.contact==poll.contact);
        check(alt.evaluated<poll.evaluated && alt.frames.size()==poll.frames.size());
        for(size_t i=0;i<poll.frames.size();++i){
            const auto &a=poll.frames[i],&b=alt.frames[i];
            check(a.clock==b.clock && a.centre==b.centre && a.velocity==b.velocity &&
                  a.revision==b.revision && a.impacts==b.impacts);
            near(a.reaction,b.reaction);near(a.loss,b.loss);
            check(a.flow==b.flow && a.receiver==b.receiver);
        }
    };
    compare(run(bytes,style,Policy::selective,0,false));
    compare(run(bytes,style,Policy::selective,64,false));
    compare(run(bytes,style,Policy::selective,64,true));
    auto open=run(bytes,style,Policy::selective,0,false,false);
    check(open.lift==poll.lift && open.frames.back().receiver>poll.frames.back().receiver+100);
}
}
int main(int argc,char **argv){
    std::cout<<std::unitbuf;
    check(argc==1 || argc==3);
    if(argc==3){
        trial(Style::grid,save::read(argv[1]));
        trial(Style::mesh,save::read(argv[2]));
    }else{
        Walker w{};Terrain t;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visitEast(w,6);
        for(auto style:{Style::grid,Style::mesh})trial(style,t.checkpoint(w));
    }
}
