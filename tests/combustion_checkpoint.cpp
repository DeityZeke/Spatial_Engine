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
void pending() {
    CombustionAir a(6,4,world);
    a.light(source,5e-6,rate);
    double heat=0,soot=0,missing=0;
    auto add=[&](const CombustionAir::Work &w) {
        heat+=w.used.airJ-w.air.exported.joules;
        soot+=1000*w.used.sootKg-w.air.exported.smoke;
        missing+=w.used.oxygenKg/FuelCharge::oxygenKgPerM3-w.exportedDeficit;
    };
    for(int i=0;i<100;++i) {
        auto w=a.advance(0);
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
        reject([&]{b.advance(2);});
        check(saved==b.checkpoint());
        double maxC=0,maxJ=0,maxSmoke=0,maxO=0;
        for(int j=0;j<120;++j) {
            double speed=j<40?0:.5;
            if(j==80) for(auto *p:{&a,&b,&withBasis}) p->light(source,.01,rate);
            add(b.advance(speed));
            withBasis.advance(speed);
            a.advance(speed);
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
        std::cout<<"Deferred restart tick "<<a.ticks()-120<<", age "<<w.air.oldest<<", bytes "<<saved.size()
                 <<"/"<<full.size()<<", peak differences "<<maxC<<" C, "<<maxJ<<" J, "<<maxSmoke<<" g, "<<maxO<<" O2\n";
        check(maxC<.01 && maxJ<1 && maxSmoke<1e-6 && maxO<.0001);
        return;
    }
    check(false);
}
}
int main() {
    try {
        for(auto mode:{Mode::reference,Mode::experimental}) replay(mode);
        pending();
        CombustionAir idle(6,4,world);
        idle.advance(0);
        check(idle.advance(0).idle && idle.ticks()==2);
        verify(idle,CombustionAir::restore(idle.checkpoint()));
        reject([]{CombustionAir(6,4,world,SharedAir::Resolution::fine).checkpoint();});
    } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
