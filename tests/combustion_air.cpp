#include "combustion_air.hpp"
#include "combustion_fixture.hpp"
#include <iostream>
#include <source_location>

using namespace hearth_fixture;
namespace {
using R=SharedAir::Resolution;
constexpr double density=FuelCharge::oxygenKgPerM3;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Combustion air failure at line "+std::to_string(loc.line()));
}
void near(double a,double b,double eps=1e-11,std::source_location loc=std::source_location::current()) {
    check(std::abs(a-b)<eps,loc);
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
void background() {
    CombustionAir a(512,4,{{0,0,0},{512,4,512}});
    Vec end{511.75,3.75,511.75};
    check(!a.advance(-.75).air.cells && !a.oxygenRecords());
    near(a.oxygen(end),.209);
    reject([&]{a.oxygen({512,2,4});});
    reject([&]{a.light({512,2,4},1,1);});
    reject([&]{a.light(source,1,-1);});
    reject([&]{a.advance(2);});
    auto i=a.light(end,rate*dt*.5,rate);
    auto first=a.advance(0);
    near(first.used.airJ,315);
    near(first.used.fuelKg,rate*dt*.5);
    near(a.sources()[i].intensity,.5);
    near(a.sources()[i].burner.fuel,0);
    near(a.oxygen(end),.209-rate*dt*.5*1.244/(density*.125));
    check(a.oxygenRecords()==1 && first.air.cells==0);
    auto next=a.advance(1);
    check(!next.used.airJ && !next.used.sootKg && !next.used.oxygenKg);
    near(a.deficit()+next.exportedDeficit,rate*dt*.5*1.244/density);
    check(next.exportedDeficit>0);
}
void independent() {
    // This fuel leaves a pressure-inactive temperature departure and no soot.
    FuelProperties p;
    p.radiantShare=.999999;
    p.materialShare=p.sootKg=0;
    CombustionAir a(6,4,world);
    a.light(source,dt*rate,rate,FuelCharge(p));
    auto panel=room(0,true);
    a.advance(0,panel);
    check(a.air().operatorAt(source) && a.oxygenRecords()==1);
    auto w=a.advance(.75);
    check(!w.air.cells && !a.air().operatorAt(source) && a.oxygenRecords()==2);
    double initial=rate*dt*1.244/density;
    near(a.oxygen(source),.209-initial*(1-.075)/.125);
    near(a.oxygen(source+Vec{.5,0,0}),.209-initial*.075/.125);
    near(a.deficit(),initial);
    check(a.air().inventory().smoke==0);
    double exported=0;
    for(int i=0;i<500;++i) exported+=a.advance(-.75).exportedDeficit;
    near(exported,initial);
    near(a.deficit(),0);
}
void competition() {
    for(bool reverse:{false,true}) {
        CombustionAir a(6,4,world);
        // One demand is stock-limited to 10 g, the other requests 30 g.
        auto one=[&]{a.light(source,.01,1);};
        auto three=[&]{a.light(source,1,.6);};
        if(reverse) {three();one();} else {one();three();}
        auto w=a.advance(0);
        check(w.sharedLimits==1);
        double kg=.95*.209*.125*density/1.244;
        near(w.used.fuelKg,kg);
        near(a.sources()[reverse?1:0].last.fuelKg,.25*kg);
        near(a.sources()[reverse?0:1].last.fuelKg,.75*kg);
        near(a.oxygen(source),.209*.05);
        near(w.used.sootKg,.0021*kg);
        near(w.used.airJ,kg*16.8e6*.6,1e-8);
        near(a.advance(0).used.fuelKg,0); // starting concentration controls demand
    }
}
void rollback() {
    CombustionAir a(6,4,world);
    FuelProperties wet;
    wet.addedWaterKg=.25;
    a.light(source,.1,rate,FuelCharge(wet));
    auto v=a.advance(0,room(0,true)).used;
    near(v.waterKg,v.fuelKg*.25);
    near(v.releasedJ,v.airJ+v.materialJ+v.radiantJ+v.dryingJ,1e-9);
    // Force failure after staging both burns and oxygen transport.
    FuelProperties hot;
    hot.joules=1e10;
    auto id=a.light(source,1,.1,FuelCharge(hot));
    auto held=a;
    auto panel=room(1,false);
    reject([&]{a.advance(.5,panel);});
    check(a.air().operatorAt(source)==held.air().operatorAt(source));
    check(a.air().inventory()==held.air().inventory());
    check(a.deficit()==held.deficit());
    for(size_t i=0;i<2;++i) {
        check(a.sources()[i].burner.fuel==held.sources()[i].burner.fuel);
        check(a.sources()[i].last.airJ==held.sources()[i].last.airJ);
    }
    a.enable(id,false);
    held.enable(id,false);
    a.advance(.5,panel);
    held.advance(.5,panel);
    check(a.air().inventory()==held.air().inventory() && a.deficit()==held.deficit());
    CombustionAir huge(6,4,world);
    huge.light(source,1e30,rate);
    reject([&]{huge.advance(0);});
    check(!huge.oxygenRecords() && !huge.air().records());
}
void feedback(R mode) {
    auto sealed=room(0,true),vent=room(1,false),mesh=room(1,false,true);
    CombustionAir a(6,4,world,mode);
    a.light(source,.5,rate);
    double kg=0;
    for(int i=0;i<1800;++i) {
        auto w=a.advance(.5,sealed);
        kg+=w.used.fuelKg;
        check(!w.air.exported.smoke && !w.air.exported.joules && !w.exportedDeficit);
    }
    near(a.deficit(),kg*1.244/density);
    near(a.air().inventory().joules,kg*16.8e6*.6,1e-6);
    near(a.air().inventory().smoke,kg*2.1);
    near(a.oxygen({1.75,.25,3.25}),.209);
    check(a.sources()[0].intensity<.5);
    auto half=a,full=a,other=a;
    half.advance(0,room(.5,false));
    full.advance(0,vent);
    other.advance(0,mesh);
    double q=full.air().flux(flue,1);
    check(q>half.air().flux(flue,1) && half.air().flux(flue,1)>0);
    near(q,full.air().flux(inlet,0));
    near(q,other.air().flux(flue,1));
    near(full.oxygen(source),other.oxygen(source));
    // Passive scalars with the same source ratio must follow the same
    // projected faces, including when the operator changes under them.
    for(int i=0;i<180;++i) {
        full.advance(.5,vent);
        for(auto p:{source,Vec{3.25,2.25,3.25},Vec{3.25,2.75,3.25}}) {
            auto s=full.air().at(p);
            near(s.smoke*1.244/(2.1*density),(.209-full.oxygen(p))*.125);
        }
    }
    near(full.sources()[0].intensity,1);
    full.advance(.5,room(1,true));
    near(full.air().flux(flue,1),0);
    near(full.air().flux(inlet,0),0,1e-9);
}
}
int main() {
    background();
    independent();
    competition();
    rollback();
    for(auto r:{R::fine,R::mixed,R::core}) feedback(r);
}
