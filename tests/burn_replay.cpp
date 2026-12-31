#include "terrain.hpp"
#include "condensed_air.hpp"
#include "fuel.hpp"
#include <iostream>
#include <iomanip>
#include <source_location>

namespace {
using namespace clearing;
using R=AirField::Resolution;
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok)throw std::runtime_error("burn replay "+std::to_string(line.line()));
}
void near(double a,double b,double epsilon=1.e-8,std::source_location line=std::source_location::current()) {
    if(std::abs(a-b)<epsilon)return;
    std::cerr<<" values "<<a<<" "<<b<<"\n";
    check(false,line);
}
constexpr int width=8,height=4;
constexpr double dt=.05,kg=.003;
const FuelCharge wood;
struct Site {
    Rigid frame;
    Vec start,end;
};
Site locate(const Terrain &t) {
    auto &land=*t.uplands;
    auto &c=*land.crown;
    auto p=c.point(c.pass);
    auto y=land.top(p.x,p.z);
    check(Geology::solid(t.materialAt({p.x,y-.01,p.z})) && t.materialAt({p.x,y+.01,p.z})==Rock::air);
    double level=y;
    for(int i=-4;i<=4;i++)for(int j=-4;j<=4;j++)
        level=std::max(level,land.top(p.x+i,p.z+j));
    // A level temporary deck spans the high point. Orient its local X
    // along the descending side, using the accepted pass as the centre.
    double sign=land.top(p.x+4,p.z)<land.top(p.x-4,p.z)?1.:-1.;
    Rigid frame{{p.x-4*sign,level,p.z-4*sign},{sign,0,0},{0,1,0},{0,0,sign}};
    for(int i=0;i<16;i++)for(int j=0;j<16;j++) {
        auto foot=frame.point({i*.5+.25,.01,j*.5+.25});
        check(t.materialAt(foot)==Rock::air);
        auto drop=land.first(foot,{0,-1,0},32);
        check(drop && Geology::solid(t.materialAt(foot-Vec{0,*drop+.01,0})));
        near(foot.y-*drop,land.top(foot.x,foot.z));
    }
    std::cout<<" pass "<<p.x<<","<<y<<","<<p.z<<" deck "<<level<<" x "<<sign;
    return {frame,frame.point({1.25,.25,3.25}),frame.point({4.25,.25,3.25})};
}
void balance(Gas r) {
    near(r.air,0);near(r.oxygen,0);near(r.joules,0,1.e-5);near(r.smoke,0);
}
// An eight cubic metre box. Give the four west panels parkable slots.
struct Opening {double intake,exhaust,heat;};
Opening enclosure(Site site,R mode) {
    AirField a(width,height,mode);
    std::vector<std::optional<Box>> walls;
    auto sheet=[&](Vec p,Vec n) {
        walls.push_back(Box{p-n*(1./32),p+Vec{1,1,1}-n*(31./32)});
    };
    for(double x:{3.,5.})for(double y:{0.,1.})for(double z:{3.,4.})sheet({x,y,z},{1,0,0});
    for(double z:{3.,5.})for(double y:{0.,1.})for(double x:{3.,4.})sheet({x,y,z},{0,0,1});
    for(double z:{3.,4.})for(double x:{3.,4.})sheet({x,2,z},{0,1,0});
    a.layout(walls);
    a.fires.push_back(wood.burner(site.frame.localPoint(site.end),.0075,.00125));
    BoundaryHeat heat;
    for(int i=0;i<2;i++)heat.cuts[i]={0,{{3.,double(i),3.},{3.01,i+1.,5.}}};
    double in=0,out=0,hot=0,upper=0,lower=0;
    for(int k=0;k<160;k++) {
        if(k==40) {
            auto archive=a.save();
            auto bad=walls;
            bad.at(1)=bad.at(0);
            try {a.layout(bad);check(false);}catch(const std::invalid_argument &) {}
            check(archive==a.save());
            a=AirField::load(archive);
            for(int i=0;i<4;i++)walls[i].reset();
            auto old=a.inventory();
            a.layout(walls);
            near(old.joules,a.inventory().joules);
            near(old.smoke,a.inventory().smoke);
        }
        a.step(false,nullptr,&heat);
        balance(a.residual());
        for(int i=0;i<2;i++) {
            auto &q=heat.cuts[i];
            near(q.forward-q.backward,a.flow(0,q.bounds)*dt);
            if(k<40)near(q.forward+q.backward,0);
            else {
                in+=q.forward;out+=q.backward;
                hot-=q.carried+q.mixed;
                (i?upper:lower)+=q.forward-q.backward;
            }
        }
        if(k<40)near(a.exported.smoke,0);
    }
    std::cout<<" intake "<<in<<" exhaust "<<out<<" hot J "<<hot<<" soot g "<<a.exported.smoke;
    check(in>0 && out>0 && hot>0 && a.exported.smoke>0);
    check(upper<0 && lower>0);
    return {in,out,hot};
}
struct Trial {
    int front{},cool{},exhaust[2]{},recovered{};
    double tau{},integral{},retained{},soot{},late{},lateSmoke{};
    bool split{},coarseSmoke{},fineSmoke{},unequal{},prepared{},resistance{};
};
// Pick a mixed-resolution interface after adaptation. On the following
// ordinary tick the two cell temperatures feed that same face. The 0.5 m
// reference mixing capacity is split across all intervening half steps.
bool contact(const IndependentAir &a,IndependentAir::Policy p,const IndependentAir::Flow &flow) {
    for(auto f:flow.faces()) {
        if(f.axis!=0)continue;
        auto l=f.centre-Vec{.01,0,0},r=f.centre+Vec{.01,0,0};
        double left=a.support(l).air,right=a.support(r).air;
        if(std::min(left,right)!=.5 || std::max(left,right)!=1.)continue;
        double delta=a.at(l).degrees-a.at(r).degrees;
        if(std::abs(delta)<.01)continue;
        BoundaryHeat b;
        Vec eps{.01,.01,.01};
        b.cuts[0]={0,{f.centre-eps,f.centre+eps}};
        auto probe=a;
        probe.step(p,nullptr,nullptr,&b);
        double halfMetreSteps=(left+right)*.5/.5;
        double q=1.5*1200*delta*.018*.125*f.area/halfMetreSteps;
        near(b.cuts[0].mixed,q,1.e-10);
        return true;
    }
    return false;
}
template<class Field> Trial pulse(Field a,Site site,bool move) {
    constexpr bool multi=std::is_same_v<Field,IndependentAir>;
    auto &fires=[&]() -> std::vector<Burner>& {
        if constexpr(multi)return a.burners();
        else return a.fires;
    }();
    auto policy=IndependentAir::series();
    policy.wind=.6;
    if constexpr(!multi)a.wind=policy.wind;
    Trial r;
    double energyOut=0;
    auto start=site.frame.localPoint(site.start),end=site.frame.localPoint(site.end);
    auto carrier=[&](Vec p) {
        if constexpr(multi)return a.support(p).air;
        else {
            for(auto &c:a.cells)if(std::abs(c.centre.x-p.x)<.5*c.size &&
                  std::abs(c.centre.y-p.y)<.5*c.size && std::abs(c.centre.z-p.z)<.5*c.size)return c.size;
            throw std::logic_error("missing carrier");
        }
    };
    IndependentAir clean(width,height);
    Vec ahead=end+Vec{1,0,0};
    for(int k=0;k<520;k++) {
        int stage=k>=120;
        int t=k-120*stage;
        double rate=stage?.002:.001;
        if(!t)fires={wood.burner(start,kg,rate)};
        if(t==7 && move) {
            if(!stage)r.split=carrier(end)>=1 && carrier(start)==.5 && carrier(ahead)>=1 &&
                a.at(ahead).smoke<1.e-7;
            fires[0].position=end;
        }
        BoundaryHeat heat;
        Gas made,lost;
        if constexpr(multi) {
            clean.burners()=fires;
            clean.burners().front().model.smokeRate=0;
            IndependentAir::Flow flow;
            bool probe=k%10==2 && !r.resistance;
            a.step(policy,nullptr,probe?&flow:nullptr,&heat);
            if(probe)r.resistance=contact(a,policy,flow);
            clean.step(policy);
            auto noSoot=a.inventory();
            noSoot.smoke=0;
            check(noSoot==clean.inventory() && !clean.stats().smoke.cells);
            made=a.production();lost=a.exports();
            auto stats=a.stats();
            r.unequal|=stats.airFiner || stats.smokeFiner;
            if(k>150 && !r.recovered && !stats.air.levels[0] && !stats.smoke.levels[0])
                r.recovered=k+1-150;
        } else {
            a.step(false,nullptr,&heat);
            made=a.generated;lost=a.exported;
            if(k==7)r.prepared=a.work.prepared && carrier(end)==.5 && carrier(ahead)==.5 &&
                a.at(ahead).smoke<1.e-7;
            if(k>150 && !r.recovered && a.cells.size()==width*width*height)r.recovered=k+1-150;
        }
        energyOut+=heat.total();
        near(energyOut,lost.joules,1.e-5);
        balance(a.residual());
        auto inventory=a.inventory();
        double used=stage*kg+std::min(kg,(t+1)*rate*dt);
        near(fires[0].fuel,((stage+1)*kg-used)*10080000,1.e-5);
        near(made.joules,used*10080000,1.e-5);
        near(made.smoke,used*2.1);
        near(-made.oxygen*FuelCharge::oxygenKgPerM3,used*1.244);
        near(inventory.smoke+lost.smoke,used*2.1);
        auto mass=wood.use(made.joules);
        near(mass.releasedJ,used*16800000,1.e-5);
        near(mass.radiantJ,used*5040000,1.e-5);
        near(mass.materialJ,used*1680000,1.e-5);
        if(!fires[0].fuel && !r.exhaust[stage])r.exhaust[stage]=t+1;
        // An 8 m optical path perpendicular to the wind. Half-metre
        // samples integrate constant cells exactly even on coarse support.
        double tau=0,visible=1;
        for(int i=0;i<16;i++) {
            Vec p{6.25,.75,i*.5+.25};
            double s=a.at(p).smoke;
            tau+=8.7*.5*s;
            visible*=FuelCharge::transmission(s,.5);
            if constexpr(multi)if(i==6 && s>1.e-10) {
                auto v=a.support(p);
                r.fineSmoke|=v.smoke==.5;
                r.coarseSmoke|=v.smoke>=1.;
            }
        }
        near(-std::log(visible),tau);
        r.tau=std::max(r.tau,tau);
        r.integral+=tau*dt;
        if(!r.front && tau>1.e-5)r.front=k+1;
        if(k==149){r.retained=inventory.joules;r.soot=inventory.smoke;}
        if(k>=150 && !r.cool && inventory.joules<.05*60480 && inventory.smoke<.05*.0126)
            r.cool=k+1-150;
        r.late=inventory.joules;r.lateSmoke=inventory.smoke;
    }
    check(r.exhaust[0]==60 && r.exhaust[1]==30);
    check(r.front && r.cool && r.retained>0 && r.soot>0 && r.tau>0 && r.integral>0);
    if constexpr(multi)check(r.resistance && r.coarseSmoke && r.fineSmoke && r.unequal && r.recovered);
    else if(a.resolution==R::adaptive) {
        check(r.recovered && a.merges && a.refinements);
        if(move)check(r.split && r.prepared);
    }
    std::cout<<"\n "<<(multi?"series":"field")<<" exhausted "<<r.exhaust[0]<<"/"<<r.exhaust[1]
        <<" front "<<r.front<<" peak "<<r.tau<<" integral "<<r.integral<<" retained "<<r.retained
        <<" g "<<r.soot<<" cool "<<r.cool<<" coarse "<<r.recovered<<" late "<<r.late<<" g "<<r.lateSmoke
        <<" resistance "<<r.resistance;
    return r;
}
void run(const char *label,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes && t.uplands && t.uplands->crown && t.world().regionSeed()==3701);
    std::cout<<label;
    auto site=locate(t);
    auto control=enclosure(site,R::fine),opened=enclosure(site,R::adaptive);
    near(control.intake,opened.intake,.1*control.intake);
    near(control.exhaust,opened.exhaust,.1*control.exhaust);
    near(control.heat,opened.heat,.05*control.heat);
    int prior=0;
    for(bool move:{false,true}) {
        std::cout<<(move?"\n moving":"\n stationary");
        auto fixed=pulse(AirField(width,height,R::fine),site,move);
        if(move)check(fixed.front<prior);
        prior=fixed.front;
        for(auto sample:{pulse(AirField(width,height,R::adaptive),site,move),
                         pulse(IndependentAir(width,height),site,move)}) {
            check(std::abs(sample.front-fixed.front)<=10 && std::abs(sample.cool-fixed.cool)<=30);
            near(sample.tau,fixed.tau,.05*fixed.tau);
            near(sample.integral,fixed.integral,.05*fixed.integral);
            near(sample.retained,fixed.retained,.03*fixed.retained);
            near(sample.soot,fixed.soot,.03*fixed.soot);
            near(sample.late,fixed.late,.02*60480);
            near(sample.lateSmoke,fixed.lateSmoke,.02*.0126);
        }
    }
    check(t.checkpoint(w)==bytes);
    std::cout<<" passed\n";
}
}
int main(int argc,char **argv) {
    std::cout<<std::unitbuf<<std::setprecision(7);
    check(argc==1 || argc==3);
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    run("generated",t.checkpoint(w));
    if(argc==3) {
        run("grid",save::read(argv[1]));
        run("mesh",save::read(argv[2]));
    }
}
