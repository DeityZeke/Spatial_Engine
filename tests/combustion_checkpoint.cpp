#include "combustion_air.hpp"
#include "combustion_fixture.hpp"
#include <iostream>
#include <source_location>

using namespace hearth_fixture;
namespace {
using Mode=CombustionAir::Profile;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Checkpoint failure at line "+std::to_string(loc.line()));
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
void verify(const CombustionAir &a,const CombustionAir &b) {
    check(a.ticks()==b.ticks() && a.air().inventory()==b.air().inventory() && a.deficit()==b.deficit());
    check(a.sources().size()==b.sources().size() && a.oxygenRecords()==b.oxygenRecords());
    for(double x=.25;x<6;x+=.5) for(double y=.25;y<4;y+=.5) for(double z=.25;z<6;z+=.5) {
        Vec p{x,y,z};
        check(a.air().at(p)==b.air().at(p) && a.oxygen(p)==b.oxygen(p));
    }
    check(a.checkpoint()==b.checkpoint());
}
void replay(Mode mode) {
    CombustionAir a(6,4,world,mode);
    a.light(source,.5,rate,FuelCharge({.addedWaterKg=.25}));
    a.light({2.25,.25,2.25},.1,rate/2);
    auto passive=a;
    auto panels=room(1,false);
    for(int i=0;i<120;++i) {
        if(i==50) for(auto *s:{&a,&passive}) s->enable(1,false);
        double wind=i<90?.6:-.6;
        for(auto *s:{&a,&passive}) s->advance(wind,panels);
        if(i%15==0) verify(a,CombustionAir::restore(a.checkpoint()));
    }
    verify(a,passive);
    auto full=a.checkpoint(CombustionAir::History::pressure);
    reject([&]{CombustionAir::restore(full);});
    reject([&]{CombustionAir::restore(full,room(.5,true));});
    auto replacement=room(1,false,true);
    auto restored=CombustionAir::restore(full,replacement);
    verify(a,restored);
    check(full==restored.checkpoint(CombustionAir::History::pressure));
    for(int i=0;i<100;++i) {
        a.advance(i<33?-.6:0,panels);
        restored.advance(i<33?-.6:0,replacement);
        check(a.air().flux(flue,1)==restored.air().flux(flue,1));
        check(a.air().inventory()==restored.air().inventory() && a.deficit()==restored.deficit());
    }
    verify(a,restored);
    auto data=a.checkpoint();
    auto cold=CombustionAir::restore(data);
    check(!cold.air().operatorAt(source));
    auto x=cold.advance(0,panels),y=a.advance(0,panels);
    check(x.used.airJ==y.used.airJ && x.used.waterKg==y.used.waterKg && x.used.waterKg>0);
    check(cold.ticks()==221 && cold.sources()[1].burner.fuel==a.sources()[1].burner.fuel);
    for(size_t cut:{size_t(0),size_t(1),data.size()-1})
        reject([&]{CombustionAir::restore(records::View(data).first(cut));});
    data[5]^=1;
    reject([&]{CombustionAir::restore(data);});
    data[4]=3;
    data.resize(data.size()-4);
    records::Writer corrupt;
    corrupt.data=data;
    corrupt.put(records::checksum(data));
    reject([&]{CombustionAir::restore(corrupt.data);});
}
void scheduledPressure() {
    using Gas=CombustionAir;
    constexpr auto pressure=Gas::History::pressure;
    constexpr AirMixing law{.03375,.0225,.001,1e-6};
    auto panels=room(1,false);
    // About 0.15 K of thermal input per step. The cumulative forcing
    // exceeds 0.35 K even though every individual change is smaller.
    Gas slow(6,4,world);
    slow.configureMovement(500,.35);
    slow.light(source,1,22.5/(.05*16.8e6*.6));
    int held=0;
    bool crossed=false;
    for(int i=0;i<30;++i) {
        double before=slow.air().at(source).joules;
        auto w=slow.advance(0,panels,nullptr,law).air;
        check(std::abs(slow.air().at(source).joules-before)<.35*150);
        if(w.movementDrift) {
            check(held>=2 && w.movementMaxK>.35 && w.movementRefreshes && !w.movementExpired);
            crossed=true;
            break;
        }
        held=w.movementHolds?held+1:0;
    }
    check(crossed);

    for(unsigned hz:{10,12,20}) for(double guard:{0.,1.}) {
        Gas a(6,4,world);
        a.configureMovement(400,guard);
        a.configureRate(hz);
        a.groupOxygen(0);
        a.light(source,1,rate);
        bool resumed=false;
        for(int i=0;i<150;++i) {
            auto w=a.advanceTo(a.nextAppointment(),.25,panels,nullptr,law);
            if(!w.first.air.movementHolds || w.first.air.movementOldestMs>=300) continue;
            auto cold=Gas::restore(a.checkpoint());
            check(cold.movementMs()==400 && cold.movementTolerance()==guard && !cold.air().operatorAt(source));
            verify(a,cold);
            auto saved=a.checkpoint(pressure);
            auto b=Gas::restore(saved,panels);
            check(b.checkpoint(pressure)==saved && a.air().flux(flue,1)==b.air().flux(flue,1));
            auto cap=room(1,true);
            for(int j=0;j<20;++j) {
                if(j==12) for(auto *g:{&a,&b}) g->enable(0,false);
                auto walls=j<6?panels:cap;
                double wind=j<9?.25:-.25;
                auto x=a.advanceTo(a.nextAppointment(),wind,walls,nullptr,law);
                auto y=b.advanceTo(b.nextAppointment(),wind,walls,nullptr,law);
                check(x.first.air.movementHolds==y.first.air.movementHolds);
                check(a.air().flux(flue,1)==b.air().flux(flue,1));
                if(j==6) b=Gas::restore(b.checkpoint(pressure),walls);
                check(a.checkpoint(pressure)==b.checkpoint(pressure));
            }
            verify(a,b);
            resumed=true;
            break;
        }
        check(resumed);
    }
}

void timed(int hz) {
    using Gas=CombustionAir;
    constexpr auto second=Gas::unitsPerSecond;
    const auto period=second/hz;
    for(bool exact:{false,true}) {
        Gas a(6,4,world);
        reject([&]{a.configureRate(11);});
        a.configureRate(hz);
        if(exact) a.groupOxygen(0);
        a.light(source,.1,rate);
        a.enable(0,false);
        reject([&]{a.advanceTo(period+1,0);});
        check(!a.ticks());
        a.advanceTo(2220,0); // ignite at 37 ms, between appointments
        check(a.timeUnits()==2220 && a.nextAppointment()==period);
        reject([&]{a.configureRate(20);});
        reject([&]{a.advanceTo(2220,0);});
        auto reader=a;
        a.enable(0,true);
        auto b=Gas::restore(a.checkpoint());
        check(b.nextAppointment()==period && b.rateHz()==unsigned(hz));
        auto panels=room(1,false);
        double fuel=0;
        for(int i=1;i<=hz;++i) {
            auto end=i*period;
            auto w=a.advanceTo(end,0,panels);
            fuel+=w.first.used.fuelKg;
            check(!w.second && a.timeUnits()==end);
            b.advanceTo(end,0,panels);
        }
        check(std::abs(fuel-.963*rate)<1e-12);
        check(reader.timeUnits()==2220 && !reader.sources().front().burner.on);
        verify(a,b);
        auto saved=a.checkpoint(Gas::History::pressure);
        b=Gas::restore(saved,panels);
        reject([&]{a.advanceTo(second+period,2,panels);});
        check(a.checkpoint(Gas::History::pressure)==saved);
        for(int i=0;i<10;++i) {
            for(auto *g:{&a,&b}) g->advanceTo(g->nextAppointment(),-.25,panels);
            verify(a,b);
        }
        Gas idle(6,4,world);
        idle.configureRate(hz);
        for(int i=0;i<100*hz;++i) idle.advanceTo(idle.nextAppointment(),0);
        check(idle.timeUnits()==100*second);
    }
    if(hz==20) {
        Gas old(6,4,world),current=old;
        for(auto *g:{&old,&current}) g->light(source,.1,rate);
        for(int i=0;i<60;++i) {
            old.advance(0);
            current.advanceTo(current.nextAppointment(),0);
        }
        verify(old,current);
        check(Gas::restore(old.checkpoint()).timeUnits()==180000);
        return;
    }
    // The large diffusion coefficient requires two transactions on a
    // branch. The resulting receipts must cover the entire interval.
    Gas a(6,4,world);
    a.configureRate(hz);
    a.groupOxygen(0);
    a.light(source,1,rate);
    auto trial=a;
    auto w=a.advanceTo(period,0,{},nullptr,{0,.6});
    check(w.cause==Gas::Split::diffusion && w.second && a.ticks()==2);
    check(std::abs(w.first.used.fuelKg+w.second->used.fuelKg-rate/hz)<1e-12);
    for(auto end:{period/2,period}) trial.advanceTo(end,0,{},nullptr,{0,.6});
    verify(a,trial);
    auto saved=a.checkpoint();
    reject([&]{a.advanceTo(2*period,0,{},nullptr,{0,2});});
    check(a.checkpoint()==saved);
    Gas hot(6,4,world);
    hot.configureRate(hz);
    hot.light(source,1,.01,FuelCharge({.joules=1900*150*2*hz/.006}));
    auto one=hot;
    one.advanceTo(period/2,0,{},nullptr,{0,.6});
    auto cold=hot.checkpoint();
    reject([&]{hot.advanceTo(period,0,{},nullptr,{0,.6});});
    check(hot.checkpoint()==cold && !hot.timeUnits());
}

void pending(int hz) {
    CombustionAir a(6,4,world);
    a.configureRate(hz);
    auto tick=[&](CombustionAir &gas,double speed) {
        auto w=gas.advanceTo(gas.nextAppointment(),speed);
        check(!w.second && w.first.air.oldest*5<=unsigned(2*hz));
        return w.first;
    };
    a.light(source,5e-6,rate);
    double heat=0,soot=0,missing=0;
    auto add=[&](const CombustionAir::Work &w) {
        heat+=w.used.airJ-w.air.exported.joules;
        soot+=1000*w.used.sootKg-w.air.exported.smoke;
        missing+=w.used.oxygenKg/FuelCharge::oxygenKgPerM3-w.exportedDeficit;
    };
    for(int i=0;i<100;++i) {
        auto w=tick(a,0);
        add(w);
        if(!w.air.guardSkips || w.air.oldest<3) continue;
        auto saved=a.checkpoint();
        auto b=CombustionAir::restore(saved);
        verify(a,b);
        auto full=a.checkpoint(CombustionAir::History::pressure);
        auto withBasis=CombustionAir::restore(full);
        verify(a,withBasis);
        check(withBasis.checkpoint(CombustionAir::History::pressure)==full);
        auto t=b.ticks();
        reject([&]{tick(b,2);});
        check(saved==b.checkpoint());
        double maxC=0,maxJ=0,maxSmoke=0,maxO=0;
        for(int j=0;j<120;++j) {
            double speed=j<40?0:.5;
            if(j==80) for(auto *p:{&a,&b,&withBasis}) p->light(source,.01,rate);
            add(tick(b,speed));
            tick(withBasis,speed);
            tick(a,speed);
            for(auto *branch:{&b,&withBasis}) {
                auto inv=branch->air().inventory(),base=a.air().inventory();
                maxJ=std::max(maxJ,std::abs(inv.joules-base.joules));
                maxSmoke=std::max(maxSmoke,std::abs(inv.smoke-base.smoke));
                maxC=std::max(maxC,std::abs(branch->air().at(source).joules-a.air().at(source).joules)/150);
                maxO=std::max(maxO,std::abs(branch->oxygen(source)-a.oxygen(source)));
            }
            auto v=b.air().inventory();
            check(std::abs(heat-v.joules)<1e-9 && std::abs(soot-v.smoke)<1e-14 &&
                  std::abs(missing-b.deficit())<1e-14 && b.ticks()==++t);
        }
        check(withBasis.ticks()==b.ticks());
        std::cout<<hz<<" Hz deferred restart tick "<<a.ticks()-120<<", age "<<w.air.oldest<<", bytes "<<saved.size()
                 <<"/"<<full.size()<<", peak differences "<<maxC<<" C, "<<maxJ<<" J, "<<maxSmoke<<" g, "<<maxO<<" O2\n";
        check(maxC<.01 && maxJ<1 && maxSmoke<1e-6 && maxO<.0001);
        return;
    }
    check(false);
}
}
int main() {
    try {
        scheduledPressure();
        for(auto mode:{Mode::reference,Mode::experimental}) replay(mode);
        for(int hz:{20,12,10}) {pending(hz);timed(hz);}
        CombustionAir idle(6,4,world);
        idle.advance(0);
        check(idle.advance(0).idle && idle.ticks()==2);
        verify(idle,CombustionAir::restore(idle.checkpoint()));
        reject([]{CombustionAir(6,4,world,SharedAir::Resolution::fine).checkpoint();});
    } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
