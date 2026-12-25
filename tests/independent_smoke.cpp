#include "condensed_air.hpp"
#include "fuel.hpp"
#include <cmath>
#include <source_location>
#include <stdexcept>
using namespace spatial;

namespace {
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Smoke check failed at "+std::to_string(line.line()));
}
void close(double a,double b,std::source_location line=std::source_location::current()) {
    check(std::abs(a-b)<1e-12,line);
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Burner flame(Vec p) {
    return {p,{.145,.18,21000,.065,.001},18e6,true};
}
save::Bytes frame(unsigned magic,const records::Writer &w) {
    records::Writer file;
    file.put(magic);file.put(records::checksum(w.data));
    file.data.insert(file.data.end(),w.data.begin(),w.data.end());
    return file.data;
}
// Independent fixtures for an open 2 m cube with a sealed floor. Tick 1
// holds the supplied grids fixed during the next transfer.
save::Bytes fixture(int gasCells,int smokeCells,unsigned index=0,unsigned width=2,double excess=.8) {
    records::Writer air;
    air.put(width);air.put(width);air.put(0);air.wide(1);
    air.real(gasCells?excess:0);
    for(int i=1;i<8;++i) air.real(0);
    air.put(0);air.put(gasCells==8);
    if(gasCells==8) air.put(1);
    air.put(gasCells);
    for(int i=0;i<gasCells;++i) {
        air.put(i);air.real(excess/gasCells);
        air.real(0);air.real(0);air.real(0);
    }
    auto data=frame(0x31414843,air);
    records::Writer sm;
    sm.put(unsigned(data.size()));
    sm.data.insert(sm.data.end(),data.begin(),data.end());
    sm.real(1);sm.real(0);
    sm.put(smokeCells==8);
    if(smokeCells==8) sm.put(1);
    sm.put(1);sm.put(index);sm.real(1);
    return frame(0x314d5349,sm);
}
void faces() {
    auto fine=IndependentAir::load(fixture(1,8));
    auto held=fine;
    fine.step();
    auto stats=fine.stats();
    check(stats.smokeFiner==8 && stats.divided==20 && stats.internal==12);
    // Five identical open sides, each four square metres. Interpolation
    // gives zero horizontal flow at centre and half the roof flux upwards.
    double q=fine.exports().air/20;
    check(q>0);
    close(fine.exports().smoke,(2*q+.008)/1.1);
    close(fine.at({.5,.5,.5}).smoke,1-(2.5*q+.014)/1.1);
    close(fine.at({.5,1.5,.5}).smoke,(.5*q+.002)/1.1);
    close(fine.at({1.5,.5,.5}).smoke,.002/1.1);
    close(fine.at({.5,.5,1.5}).smoke,.002/1.1);
    close(fine.residual().smoke,0);
    check(held.save()==fixture(1,8));

    // Clipping a 4 m nominal cube at 3 m produces 4/9, 2/9, 2/9
    // and 1/9 shares. Two thirds of the way across the gas cell,
    // opposing horizontal flows interpolate to one third outward.
    auto clipped=IndependentAir::load(fixture(1,8,0,3));
    clipped.step();
    double mass=8*(1+.8/27),flow=clipped.exports().air/45;
    close(clipped.exports().smoke,(8*flow+.016)/mass);
    close(clipped.at({.5,.5,.5}).smoke*8,1-(40*flow/3+.032)/mass);
    close(clipped.at({2.5,.5,.5}).smoke*4,(4*flow/3+.008/1.5)/mass);
    close(clipped.at({.5,2.5,.5}).smoke*4,(8*flow/3+.008/1.5)/mass);
    close(clipped.residual().smoke,0);

    auto coarse=IndependentAir::load(fixture(8,1));
    coarse.step();
    check(coarse.stats().airFiner==8 && !coarse.stats().internal);
    // All carrier faces within the one tracer cell cancel. Its 2 m edge
    // gives a 1 m boundary distance and 0.002 mixing per square metre.
    close(coarse.exports().smoke,(coarse.exports().air+.04)/8.8);
    close(coarse.residual().smoke,0);

    // Almost evacuated carrier. Inflow through the roof makes the
    // reconstructed downward transfer exceed the upper donor's inventory.
    auto thin=IndependentAir::load(fixture(1,8,2,2,-7.99999));
    IndependentAir::Profile profile;
    thin.step(&profile);
    check(profile.limited>0);
    close(thin.at({.5,1.5,.5}).smoke,0);
    close(thin.at({.5,.5,.5}).smoke,1);
    close(thin.residual().smoke,0);

    auto idle=IndependentAir::load(fixture(0,8));
    idle.step();
    check(!idle.stats().air.cells);
    close(idle.exports().smoke,.008);
    close(idle.at({.5,.5,.5}).smoke,.986);
    close(idle.at({.5,1.5,.5}).smoke,.002);
    close(idle.residual().smoke,0);
}
void lifecycle() {
    IndependentAir a(29,7,true);
    a.step();
    check(!a.stats().air.cells && !a.stats().smoke.cells);
    auto f=flame({.25,.25,.25});
    f.model.smokeRate=0;
    a.burners()={f};
    a.step();
    check(a.stats().air.cells && !a.stats().smoke.cells && !a.stats().mapBytes);
    a.burners().push_back(flame({28.75,6.75,28.75}));
    auto clean=a;
    clean.burners().back().model.smokeRate=0;
    bool mixed=false;
    for(int i=0;i<260;++i) {
        if(i==75) a.burners().back().position=clean.burners().back().position={14.75,2.25,13.75};
        if(i==130) {a.burners().clear();clean.burners().clear();}
        a.step();clean.step();
        check(a.stats().air.levels==clean.stats().air.levels);
        auto inventory=a.inventory();inventory.smoke=0;
        check(inventory==clean.inventory() && a.exports()==Gas{} && !clean.stats().smoke.cells);
        for(Vec p:{Vec{.25,.25,.25},Vec{28.75,6.75,28.75},Vec{14.75,2.25,13.75}}) {
            auto x=a.at(p),y=clean.at(p);
            check(x.degrees==y.degrees && x.oxygen==y.oxygen && x.density==y.density && x.smoke>=0);
        }
        close(a.residual().smoke,0);
        mixed|=a.stats().airFiner && a.stats().smokeFiner;
        if(i==19 || i==73 || i==160) {
            auto checkpoint=a.save();
            auto b=IndependentAir::load(checkpoint),c=a;
            check(b.save()==checkpoint);
            for(int j=0;j<15;++j) {
                b.step();c.step();
                check(b.save()==c.save());
            }
            check(a.save()==checkpoint);
        }
    }
    check(mixed);
    auto snapshot=a.save();
    a.burners().push_back(flame({0,7,0}));
    reject([&]{a.step();});
    a.burners().clear();
    check(a.save()==snapshot);
    snapshot.back()^=1;
    reject([&]{IndependentAir::load(snapshot);});
    reject([&]{IndependentAir::load(fixture(1,8,8));});
    reject([&]{IndependentAir::load(CondensedAir(2,2).save());});
    reject([&]{CondensedAir::load(a.save());});
}
void coldSmoke() {
    IndependentAir a(32,6,true);
    auto f=flame({8.25,.25,8.25});
    f.model.watts=1e-20;
    f.model.oxygenRate=0;
    a.burners()={f};
    a.step();
    a.burners().clear();
    auto old=a;
    for(int i=0;i<100;++i) a.step();
    check(a.stats().air.cells==1 && a.stats().smoke.cells>1);
    check(a.support(f.position).air==32 && a.support(f.position).smoke==.5);
    check(a.at(f.position).smoke<old.at(f.position).smoke);
    check(a.at({8.75,.25,8.25}).smoke>0 && old.at({8.75,.25,8.25}).smoke==0);
    close(a.inventory().smoke,.065*.05);
    check(a.inventory().joules>0);
    reject([&]{a.support({-1,0,0});});
}
void policies() {
    using I=IndependentAir;
    auto plume=I::plume();
    auto direct=plume;
    direct.mapping=I::Mapping::direct;
    auto cached=plume;
    cached.mapping=I::Mapping::cached;cached.shareTopology=false;
    for(auto input:{fixture(1,8),fixture(8,1),fixture(1,8,0,3),fixture(1,8,2,2,-7.99999)}) {
        auto a=I::load(input),b=a,c=a;
        a.step(plume);b.step(direct);c.step(cached);
        check(a.save()==b.save() && b.save()==c.save() && !b.stats().mapBytes);
    }

    I a(53,7),b=a,c=a,clear=a;
    bool shared=false,reused=false,different=false;
    for(int tick=0;tick<185;++tick) {
        if(tick==0 || tick==41 || tick==83 || tick==121) {
            auto fires=std::vector<Burner>{flame({48.25,.25,48.25})};
            if(tick==41) fires.push_back(flame({.25,.25,.25}));
            if(tick==83) fires.push_back(flame({9.25,6.75,1.25}));
            if(tick==121) fires.clear();
            a.burners()=b.burners()=c.burners()=clear.burners()=fires;
            for(auto &f:clear.burners()) f.model.smokeRate=0;
        }
        I::Profile phase;
        I::Flow active,clean;
        a.step(plume,&phase,&active);
        clear.step(plume,nullptr,&clean);
        b.step(direct);c.step(cached);
        check(active==clean && !clear.stats().smoke.cells);
        reused|=phase.reusedRanges>0 && phase.builtRanges>0;
        if(tick%10==0 || tick==41 || tick==83 || tick==184) {
            auto stats=a.stats();
            shared|=stats.sharedPatches>0 && stats.sharedBytes>0;
            different|=stats.air.cells!=stats.smoke.cells;
            auto bytes=a.save();
            check(bytes==b.save() && bytes==c.save());
            if(tick==50) b=I::load(bytes);
        }
    }
    check(shared && reused && different);
    auto snapshot=a.save();
    auto bad=plume;bad.oxygenGuard=-1;
    reject([&]{a.step(bad);});
    CondensedAir stale(53,7);
    bad=plume;bad.layout=&stale;
    reject([&]{a.step(bad);});
    check(snapshot==a.save());
}
void replay() {
    using I=IndependentAir;
    CondensedAir coupled(21,5);
    coupled.fires={flame({4.25,.25,3.25})};
    I aligned(21,5);
    aligned.burners()=coupled.fires;
    auto free=aligned;
    I::Policy p;
    p.layout=&coupled;
    for(int tick=0;tick<120;++tick) {
        coupled.step();
        I::Flow a,b;
        p.smoke=I::Smoke::aligned;aligned.step(p,nullptr,&a);
        p.smoke=I::Smoke::independent;free.step(p,nullptr,&b);
        check(a==b && aligned.stats().air.cells==coupled.stats().cells);
        close(coupled.inventory().smoke,aligned.inventory().smoke);
        close(coupled.exports().smoke,aligned.exports().smoke);
        check(coupled.inventory().joules==free.inventory().joules);
    }
}
void charges() {
    FuelCharge wood;
    auto fire=wood.burner({3.25,.25,4.25},.075,.00125);
    close(fire.model.watts,12600);
    close(fire.model.smokeRate,.002625);
    close(fire.model.oxygenRate*FuelCharge::oxygenKgPerM3,.001555);
    auto use=wood.use(fire.fuel);
    check(std::abs(use.releasedJ-1260000)<1e-8 && std::abs(use.airJ-756000)<1e-8);
    check(std::abs(use.radiantJ-378000)<1e-8 && std::abs(use.materialJ-126000)<1e-8);
    close(use.fuelKg,.075);close(use.sootKg,.0001575);close(use.oxygenKg,.0933);
    close(FuelCharge::transmission(.1,2),std::exp(-1.74));
    close(FuelCharge::transmission(.1,0),1);

    FuelCharge damp({.addedWaterKg=.25});
    auto wet=damp.burner(fire.position,.075,.00125);
    check(wet.model.watts<fire.model.watts && wet.model.smokeRate==fire.model.smokeRate);
    auto u=damp.use(wet.fuel);
    close(u.waterKg,.01875);
    check(std::abs(u.dryingJ-48588.75)<1e-7);
    check(std::abs(u.releasedJ-u.airJ-u.radiantJ-u.materialJ-u.dryingJ)<1e-7);
    for(double oxygen:{.14,.1625,.21}) {
        auto burn=planBurn(wet.model,oxygen,true,wet.fuel,1,.75*wet.model.oxygenRate);
        auto used=damp.use(burn.rate.watts);
        close(used.fuelKg,.00125*(oxygen==.14?0:oxygen==.1625?.5:.75));
        close(used.sootKg*1000,burn.rate.smokeRate);
        close(used.oxygenKg,burn.rate.oxygenRate*FuelCharge::oxygenKgPerM3);
    }
    reject([]{FuelCharge invalid({.addedWaterKg=8});});
    reject([]{FuelCharge invalid({.materialShare=.8});});
    reject([]{FuelCharge invalid({.oxygenKg=0});});
    reject([]{FuelCharge invalid({.sootKg=-.1});});
    reject([]{FuelCharge invalid({.waterC=NAN});});
    reject([]{FuelCharge::transmission(-.1,2);});
    reject([&]{wood.use(-1);});
    reject([&]{wood.burner({},1,0);});
    reject([&]{wood.burner({},-1,.1);});

    // Burn through the end of a finite charge, including a fractional
    // final tick. Verify the carrier sees identical flux without soot.
    IndependentAir a(12,6),b=a;
    a.burners()={wood.burner(fire.position,.001251,.00125)};
    b.burners()={FuelCharge({.sootKg=0}).burner(fire.position,.001251,.00125)};
    auto policy=IndependentAir::thermal();
    for(int t=0;t<50;++t) {
        IndependentAir::Flow x,y;
        a.step(policy,nullptr,&x);b.step(policy,nullptr,&y);
        check(x==y && !b.stats().smoke.cells);
        if(t==18) a=IndependentAir::load(a.save());
    }
    check(a.burners()[0].fuel==0);
    auto spent=wood.use(a.production().joules);
    close(spent.fuelKg,.001251);
    close(spent.sootKg*1000,a.inventory().smoke+a.exports().smoke);
    close(spent.oxygenKg,-a.production().oxygen*FuelCharge::oxygenKgPerM3);
    auto bytes=a.save();
    for(double invalid:{-1.,std::numeric_limits<double>::infinity()}) {
        policy=IndependentAir::thermal();
        policy.energyWeight=invalid;
        reject([&]{a.step(policy);});
        policy=IndependentAir::thermal();
        policy.thermalGuard=invalid;
        reject([&]{a.step(policy);});
        check(a.save()==bytes);
    }
}
void conversion() {
    CondensedAir original(17,5);
    original.fires={flame({4.25,.25,8.25})};
    for(int i=0;i<54;++i) original.step();
    auto snapshot=original.save();
    auto a=IndependentAir::separate(original);
    check(a.production()==original.production() && a.inventory()==original.inventory() &&
          a.exports()==original.exports());
    for(int i=0;i<17;++i) for(int j=0;j<5;++j) {
        Vec p{i+.25,j+.25,8.25};
        close(a.at(p).smoke,original.at(p).smoke);
    }
    // Before the first regrid both meshes match the coupled reference.
    auto ref=original;
    for(int i=0;i<6;++i) {
        a.step();ref.step();
        close(a.inventory().smoke,ref.inventory().smoke);
        close(a.exports().smoke,ref.exports().smoke);
        close(a.at({4.25,.25,8.25}).smoke,ref.at({4.25,.25,8.25}).smoke);
    }
    check(original.save()==snapshot);
}
}
int main() {
    charges();faces();lifecycle();coldSmoke();conversion();policies();replay();
}
