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
auto panel(double x) {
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
    interfaces();limited();partition();sealed();thermal();exterior();connected();
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
