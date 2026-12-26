#include "allocation_meter.hpp"
#include "combustion_air.hpp"
#include "../tests/combustion_fixture.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>

using namespace hearth_fixture;
namespace {
using R=SharedAir::Resolution;
using Clock=std::chrono::steady_clock;
using Panels=std::shared_ptr<const AirPanels>;
void check(bool ok) {if(!ok) throw std::runtime_error("Combustion benchmark invariant");}
struct Phase {
    const char *name;
    int seconds;
    double wind;
    Panels panels{};
    bool off=false;
};
void trial(std::string_view kind,const char *label,R mode,bool series=false) {
    bool pair=kind=="pair" || kind=="sustained",open=kind=="open",two=kind=="two";
    auto sealed=room(0,true),capped=room(1,true),vent=room(1,false),partial=room(.125,false);
    auto shaft=room(0,false);
    std::vector<Phase> phases;
    if(kind=="sustained") phases={{"first",30,0},{"late",30,0},{"cool",120,0,{},true}};
    else if(pair) phases={{"burn",5,0},{"recover",25,0,{},true},{"relight",5,0},{"cool",145,0,{},true}};
    else if(open) phases={{"burn",30,.75},{"exhaust",15,.75},{"cool",120,.75}};
    else phases={{"sealed",150,.5,sealed},{"shaft",10,.5,shaft},{"partial",20,.5,partial},{"open",30,.5,vent},
                 {"cap",120,.5,capped},{"reopen",30,.5,vent},{"cool",120,.5,vent,true}};
    auto base=allocation::live;
    Box bounds=pair?Box{{0,0,0},{512,4,4}}:world;
    CombustionAir a(pair?512:6,4,bounds,mode,true);
    IndependentAir old(6,4);
    auto policy=IndependentAir::series();
    FuelCharge fuel;
    Vec pos=pair?Vec{64.25,.75,2.25}:source;
    double stock=open?.04375:.6,initial=0;
    auto light=[&](Vec p) {
        if(series) old.burners().push_back(fuel.burner(p,stock,rate));
        else a.light(p,stock,rate);
        initial+=stock;
    };
    light(pos);
    if(two) light({2.75,.25,2.75});
    if(pair) light({448.25,.75,2.25});
    double exportedJ=0,exportedG=0,exportedO=0,totalJ=0,totalG=0,totalO=0,usedKg=0;
    for(auto &phase:phases) {
        int n=phase.seconds*20;
        std::vector<double> times(n);
        if(series) for(auto &f:old.burners()) f.on=!phase.off;
        else for(size_t i=0;i<a.sources().size();++i) a.enable(i,!phase.off);
        policy.wind=phase.wind;
        policy.panels=phase.panels;
        size_t peak=0,records=0,ox=0,solves=0,hits=0,builds=0;
        double projection=0,unknowns=0,opening=0,draft=0,up=0,maximum=0,minO=1,oxygen=0;
        double heat=0,deficit=0,soot=0,temp=0,errorJ=0,errorG=0,errorO=0,previous=usedKg;
        double low=-1,full=-1,empty=-1,intensity=0,localSoot=0;
        for(int i=0;i<n;++i) {
            allocation::peak=allocation::live;
            auto begin=Clock::now();
            double remaining=0;
            if(series) {
                auto before=old.burners()[0].fuel;
                IndependentAir::Flow flow;
                old.step(policy,nullptr,&flow);
                intensity=(before-old.burners()[0].fuel)/(12600*dt);
                for(auto &f:old.burners()) remaining+=fuel.use(f.fuel).fuelKg;
                auto g=old.inventory(),e=old.exports(),made=old.production();
                heat=g.joules;soot=g.smoke;deficit=-g.oxygen;
                totalJ=made.joules;totalG=made.smoke;totalO=-made.oxygen;
                exportedJ=e.joules;exportedG=e.smoke;exportedO=-e.oxygen;
                usedKg=fuel.use(totalJ).fuelKg;
                auto s=old.at(pos);
                temp=s.degrees;oxygen=s.oxygen;localSoot=s.smoke;
                auto flux=[&](int d,Vec p) {
                    constexpr Vec h{.01,.01,.01};
                    return flow.through(d,{p-h,p+h});
                };
                opening+=flux(0,inlet);draft+=flux(1,flue);up+=flux(1,pos+Vec{0,.25,0});
            } else {
                auto w=a.advance(phase.wind,phase.panels);
                for(auto &f:a.sources()) remaining+=fuel.use(f.burner.fuel).fuelKg;
                intensity=a.sources()[0].intensity;
                auto &grid=a.air();
                auto s=grid.at(pos);
                temp=12+s.joules/150;oxygen=a.oxygen(pos);localSoot=8*s.smoke;
                auto stored=grid.inventory();
                heat=stored.joules;soot=stored.smoke;deficit=a.deficit();
                totalJ+=w.used.airJ;totalG+=w.used.sootKg*1000;
                totalO+=w.used.oxygenKg/FuelCharge::oxygenKgPerM3;
                exportedJ+=w.air.exported.joules;exportedG+=w.air.exported.smoke;
                exportedO+=w.exportedDeficit;
                usedKg+=w.used.fuelKg;
                if(phase.panels) {opening+=grid.flux(inlet,0);draft+=grid.flux(flue,1);}
                up+=grid.flux(pos+Vec{0,.25,0},1);
                records=std::max(records,grid.records());ox=std::max(ox,a.oxygenRecords());
                projection+=w.air.us[SharedAir::Work::projection];unknowns+=w.air.unknowns;
                solves+=w.air.solves;builds+=w.air.operators;hits+=w.air.hits;
            }
            errorJ=std::max(errorJ,std::abs(heat+exportedJ-totalJ));
            errorG=std::max(errorG,std::abs(soot+exportedG-totalG));
            errorO=std::max(errorO,std::abs(deficit+exportedO-totalO));
            check(errorJ<1e-5 && errorG<1e-10 && errorO<1e-10 && std::abs(initial-remaining-usedKg)<1e-10);
            times[i]=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
            peak=std::max(peak,allocation::peak-base-times.capacity()*sizeof(double));
            maximum=std::max(maximum,temp);minO=std::min(minO,oxygen);
            if(!remaining && empty<0) empty=i==0 && intensity==0?0:dt*(i+1);
            if(!phase.off && remaining && low<0 && intensity<.5) low=dt*(i+1);
            if(full<0 && intensity>=.99999) full=dt*(i+1);
        }
        std::sort(times.begin(),times.end());
        std::cout<<kind<<','<<label<<','<<phase.name<<','<<n<<','
            <<std::accumulate(times.begin(),times.end(),0.)/n<<','<<times[(99*n-1)/100]<<','<<times.back()
            <<','<<projection/n<<','<<peak<<','<<records<<','<<ox<<','<<unknowns/n<<','<<builds<<','<<solves
            <<','<<hits<<','<<(usedKg-previous)*1000<<','<<usedKg*1000<<','<<intensity<<','<<low<<','<<full
            <<','<<empty<<','<<oxygen<<','<<minO<<','<<temp<<','<<maximum<<','<<localSoot<<','<<opening/n
            <<','<<draft/n<<','<<up/n<<','<<heat<<','<<soot<<','<<deficit<<','<<totalJ<<','<<totalG<<','
            <<totalO<<','<<errorJ<<','<<errorG<<','<<errorO<<std::endl;
    }
}
}
int main() {
    std::cout<<std::setprecision(12)
        <<"fixture,mode,phase,ticks,mean_us,p99_us,max_us,projection_us,peak_bytes,max_records,max_O2_records,"
          "mean_unknowns,builds,solves,hits,burned_g,total_g,end_intensity,below_half_s,full_s,empty_s,end_O2,"
          "min_O2,end_C,peak_C,end_soot_gm3,inlet_m3s,flue_m3s,lift_m3s,end_J,end_soot_g,end_deficit_m3,"
          "generated_J,generated_soot_g,consumed_O2_m3,error_J,error_g,error_O2_m3\n";
    for(auto name:{"open","pair","sustained","room","two"}) {
        trial(name,"fine",R::fine);
        trial(name,"mixed",R::mixed);
        trial(name,"core",R::core);
    }
    trial("room","series",R::fine,true);
}
