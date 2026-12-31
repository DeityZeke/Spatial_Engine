// Revisit the smoke signal discovery at a restored survey site.
// The origin moves the entire shelter and the outdoor parcel field.
#include "terrain.hpp"
#include <iostream>
#include <source_location>
namespace {
using namespace clearing;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("smoke replay line "+std::to_string(at.line()));
}
void tick(World &w,const Openings &o,Vec p,double dt=World::step) {
    Shelter cabin{w,o,p};
    tickShelters(std::span(&cabin,1),dt);
}
void audit(const World &w) {
    const auto &a=w.airState;
    double escaped=0;
    for(auto &p:a.plumes.clouds) {
        check(p.amount>=0);
        escaped+=p.amount;
    }
    check(std::abs(a.exhausted-a.returned-escaped-a.plumes.dispersed)<1.e-8);
    check(std::abs(a.emitted+a.returned-a.room.smoke()-a.exhausted)<1.e-8);
    check(std::abs(World{}.airState.room.oxygen()+a.oxygenIn-a.oxygenOut-a.oxygenUsed-a.room.oxygen())<1e-8);
}

void pulses(Style style,Vec p) {
    World w;
    w.stove.emplace();
    w.apply(Action::flue);
    w.apply(Action::fire);
    auto sealed=build(style,w).air;
    auto nobody=w,fine=w;
    constexpr Vec eyes{0,1.5,2},low{0,.78,2};
    Breathing up,down;
    double maxTransmission=0,oxygen=0,heat=0;
    auto step=[&](const Openings &o) {
        tick(w,o,p);tick(nobody,o,p);
        tick(fine,o,p,.5*World::step);tick(fine,o,p,.5*World::step);
        auto sample=[&](Breathing &b,Vec q) {
            b.tick(w.concentration(q),w.oxygenAt(q),World::step);
            maxTransmission=std::max(maxTransmission,std::abs(w.transmission(q)-fine.transmission(q)));
            oxygen=std::max(oxygen,std::abs(w.oxygenAt(q)-fine.oxygenAt(q)));
            heat=std::max(heat,std::abs(w.sample(q).degrees-fine.sample(q).degrees));
        };
        sample(up,eyes);sample(down,low);
    };
    for(int i=0;i<1860;++i)step(sealed);
    check(up.smoke.dose>down.smoke.dose && w.saveCabin(p)==nobody.saveCabin(p));
    double fuel=(World::chargeJ-w.fuelJ())/World::yieldJPerKg;
    check(std::abs(w.airState.oxygenUsed*World::oxygenDensity/fuel-
                   World::yieldJPerKg/World::joulesPerKgO2)<1e-8);
    auto action=[&](Action a){w.apply(a);fine.apply(a);nobody.apply(a);};
    double signal[3]{};
    for(int n=0;n<3;++n) {
        action(Action::flue);
        auto o=build(style,w).air;
        double start=w.airState.exhausted;
        for(int i=0;i<90;++i)step(o);
        signal[n]=w.airState.exhausted-start;
        if(n==1) {
            for(auto &cloud:w.airState.plumes.clouds)
                if(cloud.source==Outlet::chimney)check(cloud.age>1.3);
        }
    }
    check(signal[0]>0 && signal[1]<1e-9 && signal[2]>0);
    bool recent=false,older=false;
    for(auto &cloud:w.airState.plumes.clouds)if(cloud.source==Outlet::chimney) {
        recent|=cloud.age<1;
        older|=cloud.age>3.1;
        check(cloud.age<1.75 || cloud.age>2.75);
    }
    check(recent && older);
    action(Action::flue);
    action(Action::window);
    action(Action::door);
    auto both=build(style,w).air;
    auto flow=[&] {
        auto d=w.draft(both);
        double in=0,out=0;
        for(double q:d.bands) {
            if(q>0)in+=q;else out-=q;
        }
        check(in>1 && out>1 && std::abs(in-out)<1e-8);
        std::cout<<" door/window "<<d.entrance<<'/'<<d.side;
        return d;
    };
    auto a=flow();
    for(int i=0;i<270;++i)step(both);
    action(Action::reverse);
    auto b=flow();
    check(a.side<0 && b.side>0 && a.entrance>0 && b.entrance<0);
    double prior=w.airState.returned;
    for(int i=0;i<180;++i)step(both);
    std::cout<<" signals "<<signal[0]<<' '<<signal[1]<<' '<<signal[2]
             <<" return "<<w.airState.returned-prior<<" dose "<<up.smoke.dose<<'/'<<down.smoke.dose
             <<" deltas "<<maxTransmission<<' '<<oxygen<<' '<<heat<<'\n';
    audit(w);audit(nobody);audit(fine);
    check(w.airState.returned>prior && w.saveCabin(p)==nobody.saveCabin(p));
    check(maxTransmission<.015 && oxygen<.001 && heat<.5);
    auto resumed=World::loadCabin(w.saveCabin(p),eyes,style,p);
    check(resumed.saveCabin(p)==w.saveCabin(p));
}
void deplete(Style style,Vec p) {
    // An unlimited reservoir drives the calibrated reference burn long
    // enough to reveal oxygen limitation. No legacy acceleration.
    World w;
    w.apply(Action::flue);w.apply(Action::fire);
    auto sealed=build(style,w).air;
    check(w.firePower()==1.);
    for(int i=0;i<36000;++i)tick(w,sealed,p,.1);
    audit(w);
    std::cout<<"sealed power "<<w.firePower()<<" O2 "<<w.oxygenAt({0,1.5,2});
    check(w.firePower()<.95 && !w.legacyOxygen);
    check(std::abs(w.airState.heated-World::joulesPerKgO2*World::oxygenDensity*w.airState.oxygenUsed)<.01);
    w.apply(Action::window);w.apply(Action::door);
    auto open=build(style,w).air;
    for(int i=0;i<1800;++i)tick(w,open,p);
    std::cout<<" restored "<<w.firePower()<<'\n';
    check(w.firePower()==1.);
    audit(w);
}
void run(Style style,const save::Bytes &bytes) {
    Walker w;
    auto t=Terrain::restore(bytes,w);
    auto y=t.basin()->regions[0].column(-87,640)->height();
    Vec origin{-87,y,640};
    check(t.materialAt(origin+Vec{0,.01,0})==Rock::air &&
          Geology::solid(t.materialAt(origin-Vec{0,.01,0})));
    pulses(style,origin);
    deplete(style,origin);
    check(bytes==t.checkpoint(w));
}
}
int main(int argc,char **argv) try {
    std::cout<<std::unitbuf;
    check(argc==1 || argc==3);
    Terrain t;
    Walker w;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visitEast(w,6);
    for(auto style:{Style::grid,Style::mesh})
        run(style,argc==1?t.checkpoint(w):save::read(argv[style==Style::grid?1:2]));
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
