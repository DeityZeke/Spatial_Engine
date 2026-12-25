#include "drift_air.hpp"
#include "condensed_air.hpp"
#include <iostream>
#include <source_location>

using namespace spatial;
namespace {
using Deposit=DriftAir::Deposit;
constexpr Box world{{0,0,0},{16,4,4}};
constexpr double dt=.05;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Drift air failure at line "+std::to_string(loc.line()));
}
void near(double a,double b,double eps=1e-11,std::source_location loc=std::source_location::current()) {
    check(std::abs(a-b)<eps,loc);
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
auto wall(bool open=false) {
    Scene scene;
    auto panel=[&](double lo,double hi,double z,double end) {
        gridBox(scene,{{8-1./32,lo,z},{8+1./32,hi,end}},unsigned(scene.items.size()+1),0);
    };
    if(open) {
        panel(0,4,0,1);
        panel(0,4,2,4);
        panel(1,4,1,2);
    } else panel(0,4,0,4);
    return IndependentAir::panels(16,4,scene);
}
void journey() {
    DriftAir a(512,4,{{0,0,0},{512,4,4}});
    constexpr Box start{{64,.5,2},{64.5,1,2.5}};
    a.release(start,1);
    for(int i=1;i<=20480;++i) {
        auto w=a.advance(dt,i<=10240?.75:-.75);
        double x=64.25+std::min(i,20480-i)*3./80;
        auto m=a.moments();
        near(m.centreX,x);
        near(m.sigmaX,.5/std::sqrt(12.));
        near(a.density({x,.75,2.25}),8);
        near(a.inventory({{x,.5,2},{x+.5,1,2.5}}).smoke,.5);
        check(a.moving()==1 && !a.numerical().records() && !w.slices);
        check(!w.numerical.cells && !w.numerical.transfers && !w.exported().smoke);
    }
    near(a.inventory(start).smoke,1);
}
void observation() {
    DriftAir a(16,4,world);
    a.release({{2,0,0},{3,1,1}},2);
    a.release({{2.5,0,0},{3.5,1,1}},1);
    a.advance(.25,.5);
    near(a.density({2.625,0,0}),3);
    near(a.density({3.125,0,0}),1);
    near(a.inventory({{2.5,0,0},{3.25,1,1}}).smoke,1.875);
    auto untouched=a;
    a.advance(.125,-1);
    near(a.moments().centreX,8./3);
    near(untouched.moments().centreX,8./3+.125);
    near(a.inventory().smoke,3);
    reject([&]{a.release({{2,0,0},{2,1,1}},1);});
    reject([&]{a.release(world,-1);});
    reject([&]{a.release({{-1,0,0},{1,1,1}},1);});
    reject([&]{a.advance(1,2);});
    near(a.inventory().smoke,3);
}
void exports() {
    for(int sign:{-1,1}) {
        DriftAir a(16,4,world);
        double x=sign>0?15:0;
        a.release({{x,0,0},{x+1,1,1}},2);
        auto w=a.advance(.25,sign);
        near(w.driftExportG,.5);
        near(a.inventory().smoke,1.5);
        a.advance(.25,-sign);
        near(a.inventory().smoke,1.5);
        near(a.density({x+(sign>0?.9:.1),.25,.25}),0);
        near(a.advance(32,-sign).exported().smoke,1.5);
        check(!a.moving());
    }
}
void crossing() {
    auto panels=wall();
    for(int sign:{-1,1}) {
        DriftAir a(16,4,world);
        double x=sign>0?4:10;
        a.release({{x,.25,1.25},{x+2,.75,1.75}},1);
        // The planning halo is [6,10). Exactly 0.1 m of the 2 m
        // support enters, shared equally across four transverse tiles.
        auto w=a.advance(.1,sign,panels);
        near(w.beforeG,0);
        near(w.crossedG,.05);
        near(a.numerical().inventory().smoke,.05);
        check(w.slices==4 && a.moving()==1 && !w.numerical.transfers);
        for(double y:{.25,.75}) for(double z:{1.25,1.75})
            near(a.numerical().at({sign>0?6.25:9.75,y,z}).smoke,.0125);
        near(a.inventory().smoke,1);
        auto saved=a;
        auto op=a.numerical().operatorAt({8,1,1});
        Deposit invalid[]={{{4.25,.25,.25},{1,1e9}}};
        reject([&]{a.advance(.1,sign,panels,invalid);});
        reject([&]{a.advance(2,sign,panels);});
        check(a.numerical().operatorAt({8,1,1})==op);
        near(a.moments().centreX,saved.moments().centreX);
        near(a.numerical().inventory().smoke,.05);
        near(a.advance(.1,-sign,panels).crossedG,0);
        near(a.inventory().smoke,1);
    }
}
void lastSlice() {
    auto panels=wall();
    for(int sign:{-1,1}) {
        DriftAir a(16,4,world);
        double x=sign>0?5:10;
        a.release({{x,.25,1.25},{x+1,.75,1.75}},1);
        double out=0;
        for(int i=1;i<=20;++i) {
            auto w=a.advance(dt,sign,panels);
            near(w.crossedG,.05);
            near(w.beforeG,0);
            out+=w.exported().smoke;
            near(a.numerical().inventory().smoke+out,.05*i);
            check(a.moving()==size_t(i<20));
        }
        near(a.inventory().smoke+out,1);
    }
}
void suddenCoverage() {
    DriftAir a(16,4,world);
    auto panels=wall(true);
    a.release({{6,0,1},{6.5,.5,1.5}},1);
    a.release({{6,0,1},{6.5,.5,1.5}},.5);
    Deposit old[]={{{6.25,.25,1.25},{.5,0}}};
    a.advance(dt,0,{},old);
    auto reference=a.numerical();
    Deposit extra[]={{{6.25,.25,1.25},{1.5,0}}};
    reference.advance(dt,0,{},extra);
    Deposit bad[]={{{10,0,0},{-1,0}}};
    reject([&]{a.advance(dt,.5,panels,bad);});
    check(a.moving()==2 && a.inventory().smoke==2);
    auto w=a.advance(dt,.5,panels);
    reference.advance(dt,.5,panels);
    near(w.beforeG,1.5);
    check(!a.moving() && w.numerical.transfers>0);
    for(double x=.25;x<16;x+=.5) for(double y=.25;y<4;y+=.5) for(double z=.25;z<4;z+=.5)
        check(a.numerical().at({x,y,z})==reference.at({x,y,z}));
}
void thermal() {
    DriftAir a(16,6,{{0,0,0},{16,6,6}});
    Deposit heat[]={{{8.25,2.25,2.25},{0,30}}};
    a.advance(dt,0,{},heat);
    a.release({{6,0,0},{11,5,5}},125);
    auto w=a.advance(dt,0);
    near(w.beforeG,27);
    check(a.moving()==6 && w.slices==216 && w.numerical.regions==1);
    near(a.numerical().inventory().smoke,27);
    near(a.inventory().smoke,125);
    near(a.inventory().joules,30);
    near(a.inventory({{6,0,0},{7,5,5}}).smoke,25);
}
void passage() {
    for(bool open:{false,true}) {
        DriftAir a(16,4,world);
        auto panels=wall(open);
        a.release({{4,0,1},{4.5,.5,1.5}},1);
        double out=0,peak=0,released=0;
        for(int i=0;i<240;++i) {
            auto w=a.advance(dt,.75,panels);
            out+=w.exported().smoke;
            released+=w.crossedG;
            peak=std::max(peak,a.inventory({{8,0,0},{16,4,4}}).smoke);
            near(a.inventory().smoke+out,1);
        }
        near(released,1);
        check(!a.moving() && (open?peak>.1:peak==0));
    }
}
}
int main() try {
    journey();observation();exports();crossing();lastSlice();suddenCoverage();thermal();passage();
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
