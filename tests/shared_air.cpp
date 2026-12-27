#include "shared_air.hpp"
#include "condensed_air.hpp"
#include <iostream>
#include <source_location>

using namespace spatial;
namespace {
using Air=SharedAir;
using Mode=ThermalFlow::Mode;
constexpr double dt=.05,t=1./32;
constexpr Box hall{{0,0,0},{16,4,4}};
constexpr Vec start{3.75,.25,1.25};
void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Shared air failure at line "+std::to_string(here.line()));
}
void near(double a,double b,double eps=1e-11,std::source_location here=std::source_location::current()) {
    check(std::abs(a-b)<eps,here);
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
std::shared_ptr<const AirPanels> panel(double x);
void localMixing() {
    constexpr Vec p{3.75,1.25,1.25},east{4.25,1.25,1.25};
    constexpr AirMixing both{.02,.04};
    for(bool persistent:{false,true}) {
        Air::Policy policy{.pitch=.5,.threshold=1,.persistent=persistent};
        Air a(16,4,hall,{},policy);
        Air::Deposit source[]={{p,{1,-60}}};
        // Only one non-ambient support, no pressure region or world scan.
        a.advance(dt,0,{},source,both);
        check(a.records()==1);
        auto held=a;
        auto w=a.advance(dt,0,{}, {},both);
        check(!w.cells && w.mixCells==1 && w.mixTiles==6 && w.mixArrivals==6 && a.records()==7);
        near(a.at(east).joules,-.24);
        near(a.at(east).smoke,.008);
        near(a.at(p).joules,-60+6*.24);
        near(a.at(p).smoke,1-6*.008);
        near(w.mixed.joules,6*.24);
        near(w.mixed.smoke,6*.008);
        near(a.inventory().joules,-60);
        near(a.inventory().smoke,1);
        check(held.records()==1 && held.at(p)==source[0].amount);
        // Fail after the mixing pass has already staged six new keys.
        Air::Deposit bad[]={{p,{0,1e8}}};
        reject([&]{held.advance(dt,0,{},bad,both);});
        check(held.records()==1 && held.at(p)==source[0].amount);
        auto retry=held;
        retry.advance(dt,0,{}, {},both);
        check(retry.inventory()==a.inventory() && retry.at(p)==a.at(p));
        reject([&]{held.advance(dt,0,{}, {},{1,0});});
        reject([&]{held.advance(dt,0,{}, {},{0,-.1});});
        reject([&]{held.advance(dt,0,{}, {},{.01,0,-1});});
        check(held.records()==1 && held.at(p)==source[0].amount);
        held.advance(dt,0,{}, {},{.02,.04,.5,9});
        check(held.records()==1 && held.at(p)==source[0].amount);
        auto soot=held;
        soot.advance(dt,0,{}, {},{0,.04});
        check(soot.at(east).joules==0 && soot.at(p).joules==-60);
        near(soot.at(east).smoke,.008);
        held.advance(dt,0,{}, {},{.02,0});
        check(held.at(east).smoke==0 && held.at(p).smoke==1);
        near(held.at(east).joules,-.24);

        // Both cells populated with opposite gradients. Count the common
        // tile once. All exterior faces of this tiny pair are also open.
        Air pair(16,4,hall,{},policy);
        Air::Deposit two[]={{p,{1,0}},{east,{0,60}}};
        pair.advance(dt,0,{},two);
        auto step=pair.advance(dt,0,{}, {},both);
        check(step.mixTiles==11);
        near(pair.at(p).joules,.24);
        near(pair.at(east).smoke,.008);
        near(pair.inventory().joules,60);
        near(pair.inventory().smoke,1);

        // The higher-coordinate cell is active, the other is below
        // the band. The difference must use the passive cell's value.
        Air band(16,4,hall,{},policy);
        Air::Deposit unequal[]={{p,{.125,0}},{east,{.5,0}}};
        band.advance(dt,0,{},unequal);
        auto diff=band.advance(dt,0,{}, {},{0,.04,0,2});
        check(diff.mixActive==1 && diff.mixCells==2);
        near(band.at(p).smoke,.125+.001);
        near(band.inventory().smoke,.625);

        // Soot alone has no buoyancy. A 1/64 m slit across .5 m gives
        // 1/32 of the flux. The closed version allows no transfer.
        for(bool slit:{false,true}) for(bool reverse:{false,true}) {
            Scene scene;
            gridBox(scene,{{4-t,slit?1./64:0.,0},{4+t,4,4}},1,0);
            auto wall=IndependentAir::panels(16,4,scene);
            Air b(16,4,hall,{},policy);
            Vec l{3.75,.25,1.25},r{4.25,.25,1.25};
            if(reverse) std::swap(l,r);
            Air::Deposit smoke[]={{l,{1,0}}};
            b.advance(dt,0,wall,smoke);
            b.advance(dt,0,wall,{},both);
            near(b.at(r).smoke,slit?.008/32:0);
            for(int i=0;i<30;++i) b.advance(dt,0,wall,{},both);
            if(!slit) check(b.inventory(reverse?Box{{},{4,4,4}}:Box{{4,0,0},{16,4,4}}).smoke==0);
            near(b.inventory().smoke,1);
        }
    }
    // Compare compact slots, packed offsets and the rebuilding adaptive
    // field as weak soot moves across the fine patch at a panel.
    for(bool persistent:{false,true}) for(bool compact:{false,true}) {
        if(compact && !persistent) continue;
        Air::Policy policy{.adaptive=true,.persistent=persistent,.compact=compact};
        Air a(16,4,hall,{},policy);
        auto wall=panel(4);
        Air::Deposit smoke[]={{p,{1,0}}};
        a.advance(dt,0,wall,smoke);
        for(int i=0;i<15;++i) {
            a.advance(dt,0,wall,{},both);
            near(a.inventory().smoke,1);
            check(a.inventory({{4,0,0},{16,4,4}}).smoke==0);
        }
        a.advance(dt,0,{}, {},both);
        check(a.at(east).smoke>0);
        near(a.inventory().smoke,1);
    }
    // A coarse face has four or sixteen separate fine neighbours. Use
    // actual centre spacing and compare against an integrated 1 m² flux.
    for(double h:{1.,2.}) for(bool reverse:{false,true}) {
        Air a(16,4,hall,{{{0,0,0},{4,4,4}}},{h,h,1});
        std::vector<Air::Deposit> source;
        if(reverse) source.push_back({east,{h*h*h,0}});
        else for(double y=.25;y<1;y+=.5) for(double z=.25;z<1;z+=.5)
            source.push_back({{3.75,y,z},{.125,0}});
        a.advance(dt,0,{},source);
        a.advance(dt,0,{}, {},both);
        double q=dt*both.soot*2/(h+.5);
        if(reverse) near(a.inventory({{0,0,0},{4,4,4}}).smoke,q*h*h);
        else near(a.inventory({{4,0,0},{16,4,4}}).smoke,q);
        near(a.inventory().smoke,reverse?h*h*h:.5);
    }
}

void appointments() {
    using S=AirMixing::Schedule;
    AirMixing law{.02,.02,.001,1e-6,true,S::events};
    constexpr Box bounds{{},{16,16,16}};
    auto make=[&] {return Air(16,16,bounds,{},{.pitch=.5,.threshold=1,.persistent=true});};
    auto quiet=make();
    check(!quiet.advance(dt,0,{}, {},law).mixOwners);
    // Active heat in the east, active soot in the west. A simultaneous
    // sweep can exchange both without spending a new receipt twice.
    Vec a{7.75,8.25,8.25},b{8.25,8.25,8.25};
    Air::Deposit seed[]={{a,{1e-4,0}},{b,{0,-6}}};
    auto inserted=quiet.advance(dt,0,{},seed,law);
    check(inserted.nextOwners && !inserted.mixTiles);
    auto reader=quiet;
    auto w=quiet.advance(dt,0,{}, {},law);
    check(w.ownerCrossings && w.heatChecks && w.sootChecks);
    near(quiet.inventory().joules,-6);
    near(quiet.inventory().smoke,1e-4);
    check(quiet.at(b).smoke>0 && quiet.at(a).joules<0);
    check(!quiet.at({8.75,8.25,8.25}).smoke && !reader.at(b).smoke);
    for(unsigned edge:{1,2}) for(auto mode:{S::sweep,S::events}) {
        auto scheduled=make(),baseline=make();
        auto ref=law;
        ref.schedule=S::indexed;
        law.schedule=mode;
        law.ownerMetres=edge;
        for(int i=0;i<90;++i) {
            double wind=i<35?0:i<55?.25:i<65?-.25:0;
            auto source=std::span(seed).first(i==0 || i==18?2:0);
            auto x=scheduled.advance(dt,wind,{},source,law);
            auto y=baseline.advance(dt,wind,{},source,ref);
            check(x.mixed==y.mixed && x.mixTiles==y.mixTiles);
            check(scheduled.inventory()==baseline.inventory() && scheduled.at(a)==baseline.at(a));
            check(scheduled.profile().centreX==baseline.profile().centreX);
        }
    }
    // The passive endpoint is below the heat band by itself. A change
    // on the opposite side of the parent boundary must wake it.
    auto asleep=make();
    law.ownerMetres=1;
    Air::Deposit small[]={{a,{0,.06}}},cool[]={{b,{0,-.12}}};
    asleep.advance(dt,0,{},small,law);
    asleep.advance(dt,0,{}, {},law);
    check(!asleep.advance(dt,0,{}, {},law).ownerChecks);
    asleep.advance(dt,0,{},cool,law);
    auto wake=asleep.advance(dt,0,{}, {},law);
    check(wake.ownerCrossings==1 && !wake.sootChecks);
    near(asleep.at(a).joules,.06-.004*.03);
    near(asleep.inventory().joules,-.06);
    // A linear column has equal debits and credits in its interior.
    // Every face still carries heat on the next interval.
    Air column(16,2,{{},{16,1,1}},{},{.pitch=.5,.threshold=1,.persistent=true});
    std::vector<Air::Deposit> ramp;
    for(int x=0;x<32;++x) for(double y:{.25,.75}) for(double z:{.25,.75})
        ramp.push_back({{x*.5+.25,y,z},{0,double(x+1)}});
    column.advance(dt,0,{},ramp,law);
    for(int i=0;i<4;++i) {
        auto flow=column.advance(dt,0,{}, {},law);
        check(flow.mixTiles==31*4 && flow.ownerCrossings==15*4);
        near(column.at({8.25,.25,.25}).joules,17);
    }
    // Two heat half-steps on the left versus one full step on the
    // right. Smoke stays at the outer cadence throughout.
    law={.02,.02,0,0,true,S::subcycle,1,8};
    auto local=make();
    Air::Deposit hot[]={{a,{1,1}}};
    local.advance(.1,0,{},hot,law);
    auto first=local.advance(.1,0,{}, {},law);
    check(first.secondChecks && first.ownerCrossings);
    near(local.at(b).joules,.004+.004*(1-6*.004));
    near(local.at(b).smoke,.008);
    check(local.at({6.75,8.25,8.25}).joules>0 && !local.at({6.75,8.25,8.25}).smoke);
    check(!local.at({8.75,8.25,8.25}).joules);
    near(local.inventory().joules,1);
    near(local.inventory().smoke,1);
    // Reverse heat across the same cut, with a counterflow of soot.
    // The slow donor's five other faces spend one outer interval.
    auto back=make();
    Air::Deposit counter[]={{a,{1,0}},{b,{0,1}}};
    back.advance(.1,0,{},counter,law);
    back.advance(.1,0,{}, {},law);
    near(back.at(b).joules,1-5*.008-.004-.004*(1-.004));
    near(back.at(b).smoke,.008);
    near(back.at(a).joules,.004+.004*(1-6*.004));
    near(back.inventory().joules,1);
    near(back.inventory().smoke,1);
    // Changing the ownership partition invalidates pending slot work.
    auto ref=back;
    auto indexed=law;
    indexed.schedule=S::indexed;
    law.schedule=S::events;
    for(unsigned width:{1,2,1}) {
        law.ownerMetres=width;
        auto x=back.advance(dt,0,{}, {},law),y=ref.advance(dt,0,{}, {},indexed);
        check(x.mixed==y.mixed && back.at(a)==ref.at(a) && back.at(b)==ref.at(b));
    }
    law.ownerMetres=3;
    reject([&]{local.advance(.1,0,{}, {},law);});
    near(local.inventory().joules,1);
}

void passiveNeighbours() {
    // The calm pulse sits against three coarse/fine interfaces. Refining
    // sharp neighbours in all axes should preserve the symmetric centre.
    Box world{{},{128,128,128}};
    Vec p{64.25,64.25,64.25};
    Air::Deposit pulse[]={{p,{.000025,6}}};
    AirMixing law{.03375,.0225,.001,1e-6};
    Air a(128,128,world,{},{.pitch=.5,.persistent=true});
    Air b(128,128,world,{},{.adaptive=true,.refineNeighbours=true});
    Air c(128,128,world,{},{.adaptive=true,.persistent=true,.refineNeighbours=true});
    for(int i=0;i<120;++i) {
        double wind=i<60?0:.25;
        for(auto *air:{&a,&b,&c}) {
            auto w=air->advance(dt,wind,{},std::span(pulse).first(i==0),law);
            check(!w.regions);
            near(air->inventory().joules,6,1e-9);
            near(air->inventory().smoke,.000025);
        }
        check(b.at(p)==c.at(p) && b.profile().sigmaX==c.profile().sigmaX);
        if(i<60) {
            near(c.profile().centreX,p.x);
            near(c.profile().sigmaX,a.profile().sigmaX);
            near(c.at(p).joules,a.at(p).joules);
        }
    }
}

void supportEdges() {
    Box world{{},{8,8,8}};
    Vec p{4.25,7.75,4.25};
    Air::Deposit source[]={{p,{.01,600}}};
    for(bool extended:{false,true}) {
        Air a(8,8,world,{},{.5,1,0,0,extended});
        check(!a.pressureSupport(p));
        reject([&]{a.pressureSupport(world.hi);});
        a.advance(dt,0,{},source);
        auto work=a.advance(dt,0);
        auto support=a.pressureSupport(p);
        check(support && support->hi.y==8 && (*support==world)==extended);
        check(bool(a.pressureSupport({.25,.25,.25}))==extended);
        check(work.topJ>0);
        near(work.topJ,work.exported.joules);
        near(work.topJ,a.flux({4.25,8,4.25},1)*dt*600/.125);
        near(a.inventory().joules+work.topJ,600);
    }
}
void interfaces() {
    for(double pitch:{1.,2.}) {
        Air a(16,4,hall,{{{0,0,0},{4,4,4}},{{6,0,0},{8,4,4}}},{pitch,pitch});
        Air::Deposit s[]={{start,{1,-1}}};
        a.advance(dt,0,{},s);
        auto first=a.advance(.5,1);
        check(!first.regions && !first.solves && first.toCoarse.smoke==1);
        check(a.records()==1 && a.at({4,0,1}).joules==-1);
        auto second=a.advance(.5,-1);
        near(second.toFine.smoke,.5/pitch);
        near(a.at(start).smoke,.5/pitch*.25/(pitch*pitch));
        near(a.inventory().smoke,1);
        near(a.inventory().joules,-1);
        check(!second.cells && second.exported==Air::Contents{});
        auto held=a;
        reject([&]{a.advance(3,1);});
        check(a.inventory()==held.inventory() && a.at(start)==held.at(start));
        double exported=0;
        for(int i=0;i<150;++i) exported+=a.advance(.5,1).exported.smoke;
        near(exported,1,1e-8);
        near(a.inventory().smoke+exported,1);
    }
}
void limited() {
    Air::Policy policy;
    policy.limited=true;
    Air f(16,4,hall,{},policy);
    Air::Deposit ramp[]={{{3,0,0},{1,-1}},{{4,0,0},{2,-2}},{{5,0,0},{3,-3}}};
    f.advance(dt,0,{},ramp);
    f.advance(.5,1);
    // Central donor sends .5 * (2 + .25), receives .5 * (1 + .25) from the left.
    near(f.at({4,0,0}).smoke,1.5);
    near(f.at({4,0,0}).joules,-1.5);
    double loss=0;
    for(int i=0;i<120;++i) {
        loss+=f.advance(.25,i%20<10?1:-1).exported.smoke;
        near(f.inventory().smoke+loss,6);
        near(f.inventory().joules-loss,-6);
        for(int j=0;j<16;++j) check(f.at({double(j),0,0}).smoke>=0);
    }
}
void partition() {
    // Exact one-cell translations. Wind is implicit through both numerical
    // boundaries and while the tagged smoke traverses the space between.
    Air a(512,4,{{0,0,0},{512,4,4}},{{{62,0,0},{66,4,4}},{{446,0,0},{450,4,4}}},{.5,1});
    Vec p{64.25,.25,1.25};
    Air::Deposit s[]={{p,{1,0}}};
    a.advance(dt,0,{},s);
    for(int sign:{1,-1}) {
        for(int i=0;i<768;++i) {
            auto w=a.advance(.5,sign);
            p.x+=.5*sign;
            check(!w.cells && !w.rows && !w.exported.smoke && a.records()==1 && a.at(p).smoke==1);
        }
        check(p.x==(sign==1?448.25:64.25));
    }
}
std::shared_ptr<const AirPanels> panel(double x) {
    Scene s;
    gridBox(s,{{x-t,0,0},{x+t,4,4}},1,0);
    return IndependentAir::panels(16,4,s);
}
void sealed() {
    Air a(16,4,hall,{{{2,0,0},{6,4,4}},{{10,0,0},{14,4,4}}},{});
    auto wall=panel(4);
    Air::Deposit s[]={{start,{1,0}}};
    a.advance(dt,.75,wall,s);
    auto held=a;
    for(int i=0;i<40;++i) {
        auto w=a.advance(dt,.75,wall);
        check(!w.operators && !w.solves && a.operatorAt(start)==held.operatorAt(start));
        check(a.flux({4,.25,1.25},0)==0 && a.inventory({{4,0,0},{16,4,4}}).smoke==0);
    }
    auto before=a.inventory();
    auto id=a.operatorAt(start);
    Air::Deposit bad[]={{start,{1,0}},{start,{0,1e8}}};
    reject([&]{a.advance(dt,-.75,panel(12),bad);});
    reject([&]{a.advance(dt,1,panel(8));});
    check(a.inventory()==before && a.operatorAt(start)==id && a.flux({4,.25,1.25},0)==0);
    auto w=a.advance(dt,0);
    check(!w.cells && !a.operatorAt(start) && a.inventory()==before);
    a.advance(dt,.75);
    check(a.at({4.25,.25,1.25}).smoke>0);
}
void thermal() {
    // Anchor on the R10d single grid with no pitch change.
    Box b{{0,0,0},{4,4,4}};
    Air a(16,4,b,{},{.5,1,0,0,true,true});
    ThermalFlow f(16,4,b,Mode::fresh,ThermalFlow::Boundary::open);
    FlowParcelGrid g(b,.5);
    Air::Deposit s[]={{{1.75,.25,1.75},{.01,300}}};
    double sum=0,soot=0;
    for(int i=0;i<100;++i) {
        auto deposits=std::span(s).first(i<30?1:0);
        double wind=i<50?.25:-.25;
        auto w=a.advance(dt,wind,{},deposits);
        auto v=f.advance(g,dt,wind,{},deposits);
        sum+=w.exported.joules;
        soot+=w.exported.smoke;
        near(sum+a.inventory().joules,300*std::min(i+1,30),1e-8);
        near(soot+a.inventory().smoke,.01*std::min(i+1,30));
        near(v.transport.exported.joules,w.exported.joules,1e-8);
        near(a.inventory().joules,g.inventory().joules,1e-8);
        near(a.flux({1.75,1,1.75},1),f.flux({1.75,1,1.75},1));
    }
}
void connected() {
    // The two ends of a narrow duct must share the same projection.
    Box world{{0,0,0},{32,2,4}};
    Air a(32,4,world,{world},{});
    Scene s;
    for(double z:{1.5,2.5}) gridBox(s,{{4,0,z-t},{28,1,z+t}},1,0);
    gridBox(s,{{4,1-t,1.5},{28,1+t,2.5}},2,0);
    auto read=[&] {
        double net=0;
        for(double y:{.25,.75}) for(double z:{1.75,2.25}) net+=a.flux({6,y,z},0);
        return net;
    };
    check(a.advance(dt,.75,IndependentAir::panels(32,4,s)).regions==1);
    near(read(),.75);
    gridBox(s,{{26-t,0,1.5},{26+t,1,2.5}},3,0);
    auto w=a.advance(dt,.75,IndependentAir::panels(32,4,s));
    check(w.regions==1 && w.operators==1);
    near(read(),0,1e-9);
}
Air::Policy adaptive(bool persistent) {
    Air::Policy p;
    p.adaptive=true;
    p.persistent=persistent;
    return p;
}
void travellingDetail(bool persistent) {
    auto p=adaptive(persistent);
    p.limited=true;
    Air a(512,4,{{0,0,0},{512,4,4}},{},p);
    Vec pos{64.75,.25,1.25};
    Air::Deposit s[]={{pos,{1e-6,0}}};
    a.advance(dt,0,{},s);
    for(int sign:{1,-1}) for(int i=0;i<768;++i) {
        auto w=a.advance(.5,sign);
        pos.x+=sign*.5;
        check(a.pitch(pos)==.5 && a.at(pos).smoke==1e-6 && a.records()==1);
        check(!w.regions && !w.toCoarse.smoke);
        auto m=a.profile();
        near(m.peakSmoke,8e-6);
        near(m.sigmaX,.5/std::sqrt(12.));
        near(m.centreX,pos.x);
    }
    check(a.pitch({300,0,1})==1);
    auto bad=adaptive(persistent);
    bad.pitch=2;
    reject([&]{Air invalid(16,4,hall,{},bad);});
}
void condensation(bool persistent) {
    Air a(16,4,hall,{},adaptive(persistent));
    std::vector<Air::Deposit> uniform;
    for(int i=0;i<8;++i)
        uniform.push_back({{3.25+.5*(i&1),.25+.5*((i>>1)&1),1.25+.5*(i>>2)},{.125,.125}});
    for(int i=0;i<32;++i) {
        auto inject=a.advance(dt,0,{},uniform);
        check(inject.splits==size_t(i!=0) && a.records()==8);
        auto merge=a.advance(dt,0);
        check(merge.merges==1 && a.records()==1 && a.pitch(start)==1);
        near(a.inventory().smoke,i+1);
        near(a.inventory().joules,i+1);
        near(a.inventory({{3.5,0,1},{4,.5,1.5}}).smoke,(i+1)/8.);
    }
    auto old=a;
    Air::Deposit bad[]={{start,{1,1e9}}};
    reject([&]{a.advance(dt,1,panel(4),bad);});
    check(a.at(start)==old.at(start) && a.pitch(start)==1 && !a.operatorAt(start));
    // Before a uniform block moves into empty space, resolve its face.
    auto moving=a.advance(.5,1);
    check(moving.splits==1 && a.pitch({4,0,1})==.5);
    near(a.inventory({{4,0,1},{5,1,2}}).smoke,16);
    near(a.inventory().smoke,32);
    // Strong, uniform interior data can condense while pressure stays active.
    Air warm(16,4,hall,{},adaptive(persistent));
    uniform.clear();
    for(double x=2.25;x<5;x+=.5) for(double y=.25;y<3;y+=.5)
        for(double z=.25;z<3;z+=.5) uniform.push_back({{x,y,z},{0,150}});
    warm.advance(dt,0,{},uniform);
    auto w=warm.advance(dt,0);
    check(w.regions==1 && w.merges && warm.pitch({3,1,1})==1);
    near(warm.inventory().joules+w.exported.joules,32400,1e-8);
}
void opposite(bool persistent) {
    Air a(16,4,hall,{},adaptive(persistent));
    Air::Deposit s[]={{start,{0,.1}},{{4.25,.25,1.25},{0,-.1}}};
    a.advance(dt,0,{},s);
    // Both signals are below the normal absolute detail floor. They
    // become siblings under exact translation and must survive the pause.
    a.advance(.5,1);
    for(int i=0;i<10;++i) a.advance(dt,0);
    check(a.records()==2);
    near(a.inventory().joules,0);
    near(a.profile().positiveJ,.1);
    near(a.profile().negativeJ,-.1);
    near(a.at({4.25,.25,1.25}).joules,.1);
    near(a.at({4.75,.25,1.25}).joules,-.1);
}
void automaticPanel(bool persistent) {
    Air a(16,4,hall,{},adaptive(persistent));
    auto wall=panel(4);
    Air::Deposit s[]={{start,{1,0}}};
    a.advance(dt,.75,wall,s);
    auto id=a.operatorAt(start);
    for(int i=0;i<40;++i) {
        auto w=a.advance(dt,.75,wall);
        check(!w.operators && a.operatorAt(start)==id);
        check(a.inventory({{4,0,0},{16,4,4}}).smoke==0);
    }
    a.advance(dt,.75);
    check(a.at({4.25,.25,1.25}).smoke>0);
}
void aperture(bool persistent) {
    // A barrier bisecting a metre parent. The only route through it is a
    // single half-metre tile. A coarse deposit would straddle the wall.
    Air a(16,4,hall,{},adaptive(persistent));
    Scene scene;
    auto slab=[&](double y,double top,double z,double end) {
        gridBox(scene,{{3.5-t,y,z},{3.5+t,top,end}},unsigned(scene.items.size()+1),0);
    };
    slab(0,4,0,1);
    slab(0,4,1.5,4);
    slab(.5,4,1,1.5);
    auto gap=IndependentAir::panels(16,4,scene);
    slab(0,.5,1,1.5);
    auto shut=IndependentAir::panels(16,4,scene);
    Air::Deposit s[]={{{3.25,.25,1.25},{1,0}}};
    a.advance(dt,.1,shut,s);
    a.advance(dt,.1,shut);
    check(a.at(start).smoke==0);
    auto w=a.advance(dt,.1,gap);
    check(w.operators && a.flux({3.5,.25,1.25},0)>0 && a.at(start).smoke>0);
    near(a.inventory().smoke,1);
}
void weakTail(bool persistent) {
    Air a(16,4,hall,{},adaptive(persistent));
    Air::Deposit s[]={{start,{1e-10,-.001}}};
    a.advance(dt,0,{},s);
    auto w=a.advance(dt,0);
    check(w.merges==1 && a.pitch(start)==1 && a.at(start)==s[0].amount);
}
void contraction(bool persistent) {
    auto p=adaptive(persistent);
    p.hold=2;
    Air a(16,4,hall,{},p);
    Vec edge{5.25,.25,1.25};
    Air::Deposit s[]={{start,{0,12}},{edge,{0,12}}},off[]={{edge,{0,-12}}};
    constexpr double step=1e-8;
    a.advance(step,0,{},s);
    a.advance(step,0,{},off);
    auto id=a.operatorAt(edge);
    check(id!=nullptr);
    for(int i=0;i<2;++i) {
        auto w=a.advance(step,0);
        check(w.held==1 && !w.operators && a.operatorAt(edge)==id);
    }
    auto w=a.advance(step,0);
    check(!w.held && w.operators==1 && !a.operatorAt(edge));
}
void maintenance() {
    auto p=adaptive(true);
    Air a(16,4,hall,{},p);
    Air::Deposit seed[]={{{1.25,.25,.25},{1,0}},{{14.25,.25,.25},{1,0}}};
    a.advance(dt,0,{},seed);
    auto bind=a.advance(dt,0);
    check(bind.created==2 && bind.summaries==2);
    auto idle=a.advance(dt,0);
    check(!idle.summaries && !idle.decisions && idle.reused==2 && !idle.layouts && !idle.rebinds);
    auto one=std::span(seed).first(1);
    a.advance(dt,0,{},one);
    auto edit=a.advance(dt,0,{},one);
    check(edit.summaries==1 && !edit.rebinds && !edit.layouts && edit.ordered==1);
    Air::Deposit extra[]={{{4.25,.25,.25},{1,0}}};
    a.advance(dt,0,{},extra);
    auto joined=a.advance(dt,0);
    check(joined.created==1 && !joined.retired && joined.summaries==1 && joined.reused==2);
    auto snapshot=a;
    auto saved=snapshot.inventory();
    a.advance(.5,1);
    check(snapshot.inventory()==saved && snapshot.at(seed[1].point).smoke==1);
    check(a.at(seed[1].point).smoke==0);
    auto still=snapshot.advance(dt,0);
    check(!still.summaries && !still.layouts && snapshot.inventory()==saved);
    double out=0;
    size_t retired=0;
    for(int i=0;i<34;++i) {
        auto w=a.advance(.5,1);
        out+=w.exported.smoke;
        retired+=w.retired;
    }
    check(a.records()==0 && out==saved.smoke && retired>=3);
    p.adaptive=false;
    reject([&]{Air invalid(16,4,hall,{},p);});
}
void localSlots(bool adaptiveMode) {
    Air::Policy p;
    p.pitch=adaptiveMode?1:.5;
    p.adaptive=adaptiveMode;
    p.compact=p.persistent=true;
    Air a(16,4,hall,{},p);
    Vec far{14.75,.25,1.75};
    Air::Deposit first[]={{far,{1,0}}};
    a.advance(dt,0,{},first);
    int farSlot=a.localSlot(far);
    check(farSlot>=0);
    // Insert before the existing record in XYZ order. Vary the occupied
    // mask in a non-monotone lane order, then retire every added child.
    constexpr int order[]={5,0,3,1,7,2,6,4};
    auto point=[](int lane) {
        return Vec{2.25+.5*(lane>>2),.25+.5*((lane>>1)&1),1.25+.5*(lane&1)};
    };
    for(int repeat=0;repeat<3;++repeat) {
        for(int sign:{1,-1}) for(int i=0;i<8;++i) {
            auto pos=point(order[i]);
            Air::Deposit s[]={{pos,{0,double(sign)}}};
            auto w=a.advance(dt,0,{},s);
            check(!w.rebinds && w.localChanges==1);
            check(a.localSlot(far)==farSlot && a.at(far).smoke==1);
            int n=sign>0?i+1:7-i;
            check(w.single==size_t(1+(n==1)) && w.partial==size_t(n>1 && n<8) && w.dense==size_t(n==8));
            near(a.inventory().joules,n);
            int previous=-1;
            for(int j=0;j<8;++j) {
                int slot=a.localSlot(point(j));
                if(!a.at(point(j)).joules) {check(slot==-1);continue;}
                check(slot>=0 && slot!=farSlot && (previous<0 || slot==previous+1));
                previous=slot;
            }
        }
        check(a.records()==1);
    }
    auto snapshot=a;
    Air::Deposit early[]={{{.25,.25,.25},{.1,0}}};
    a.advance(dt,0,{},early);
    check(snapshot.records()==1 && snapshot.localSlot(far)==farSlot);
    check(a.records()==2 && a.at(far)==snapshot.at(far));
    auto before=a.inventory();
    Air::Deposit invalid[]={{{4.25,.25,1.25},{1,1e9}}};
    reject([&]{a.advance(dt,1,{},invalid);});
    check(a.inventory()==before && a.localSlot(far)<0);
    a.advance(dt,0);
    check(a.localSlot(far)>=0 && a.inventory()==before);
    p.persistent=false;
    reject([&]{Air invalidMode(16,4,hall,{},p);});
}
void equivalent(bool limited,bool fixed,bool compact) {
    auto p=adaptive(false);
    p.limited=limited;
    if(fixed) {p.pitch=.5;p.adaptive=false;}
    p.hold=5;
    std::vector<Box> pinned={{{7,1,0},{8,3,2}}};
    Air full(16,4,hall,pinned,p);
    p.persistent=true;
    p.compact=compact;
    Air cached(16,4,hall,pinned,p);
    auto wall=panel(8.5);
    auto compare=[&] {
        check(cached.inventory()==full.inventory() && cached.records()==full.records());
        for(double x=.25;x<16;x+=.5) for(double y=.25;y<4;y+=.5)
            for(double z=.25;z<4;z+=.5) {
                Vec pos{x,y,z};
                check(cached.pitch(pos)==full.pitch(pos) && cached.at(pos)==full.at(pos));
            }
    };
    for(int i=0;i<220;++i) {
        double speed=i<20?0:i<95?.75:i<180?-.5:1;
        auto panels=i>=46 && i<101?wall:nullptr;
        Air::Deposit s[]={
            {{2.25,.25,.75},{.00035,58}},
            {{12.25,1.25,2.25},{0,-8}},
            {{8.75,.25,.75},{1e-10,0}}
        };
        auto sources=std::span(s).first(i<12 || i==150?3:i%13==2?1:0);
        if(i==83 || i==159) {
            Air::Deposit bad[]={{{6.75,.25,.25},{1,1e9}}};
            reject([&]{cached.advance(dt,-speed,panels?nullptr:wall,bad);});
            compare();
        }
        auto a=full.advance(dt,speed,panels,sources);
        auto b=cached.advance(dt,speed,panels,sources);
        if(compact) check(!b.rebinds);
        check(a.splits==b.splits && a.merges==b.merges && a.held==b.held);
        check(a.cells==b.cells && a.solves==b.solves && a.operators==b.operators);
        check(a.transfers==b.transfers && a.exported==b.exported &&
              a.toFine==b.toFine && a.toCoarse==b.toCoarse);
        compare();
    }
}
void exterior() {
    Air a(16,4,hall,{{{2,0,0},{4,2,2}}},{});
    Air::Deposit s[]={{start,{1,9000}}};
    a.advance(dt,0,{},s);
    double exported=0;
    bool rising=false;
    for(int i=0;i<100;++i) {
        auto w=a.advance(dt,.75);
        exported+=w.exported.joules;
        near(a.inventory().joules+exported,9000,1e-8);
        if(a.at({5,.25,1.25}).joules>1 && a.flux({5.25,1,1.25},1)>1e-4) rising=true;
        check(w.imbalance<1e-9);
    }
    check(rising && a.inventory({{4,0,0},{16,4,4}}).smoke>.1);
}
}
int main() try {
    localMixing();appointments();passiveNeighbours();supportEdges();interfaces();limited();partition();sealed();thermal();exterior();connected();
    for(bool reuse:{false,true}) {
        travellingDetail(reuse);condensation(reuse);opposite(reuse);automaticPanel(reuse);
        aperture(reuse);weakTail(reuse);contraction(reuse);
    }
    maintenance();
    for(bool fixed:{false,true}) {
        localSlots(!fixed);
        for(bool limited:{false,true}) for(bool compact:{false,true}) equivalent(limited,fixed,compact);
    }
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
