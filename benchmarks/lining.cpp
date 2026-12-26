#include "allocation_meter.hpp"
#include "../tests/lining_fixture.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>

using namespace hearth_fixture;
namespace {
using Clock=std::chrono::steady_clock;
using R=SharedAir::Resolution;
void check(bool ok) {if(!ok) throw std::runtime_error("Lining benchmark invariant");}
struct Phase {const char *name;int seconds;bool lit;};

void trial(std::string_view kind,Lining material,R mode) {
    bool pair=kind=="pair" || kind=="bare_pair";
    auto base=allocation::live;
    Chamber box(material,pair);
    CombustionAir air(pair?512:6,4,pair?Box{{},{512,4,6}}:world,mode,true);
    Vec pos=source+Vec{pair?61.:0,0,0},outlet=flue+Vec{pair?61.:0,0,0};
    air.light(pos,.6,rate);
    if(pair) air.light(pos+Vec{384,0,0},.6,rate);
    double generated=0,direct=0,radiant=0,drying=0,exported=0,burned=0,smoke=0,oxygen=0;
    double net=0,initial=box.lining.stored();
    auto run=[&](Phase phase,bool films) {
        for(size_t i=0;i<air.sources().size();++i) air.enable(i,phase.lit);
        int n=20*phase.seconds;
        std::vector<double> times(n);
        double from=0,to=0,err=0,errWall=0,errO=0,errG=0,prior=burned;
        double temp=0,localO=0,flux=0,flow=0,peakT=0,stored=0,airJ=0;
        double filmPeak=0,corePeak=0,hot=0,core=0,projection=0,transfer=0;
        size_t peak=0,builds=0,solves=0,hits=0,tiles=0,unknowns=0;
        for(int i=0;i<n;++i) {
            allocation::peak=allocation::live;
            auto start=Clock::now();
            auto w=air.advance(0,box.panels,films?&box.lining:nullptr);
            auto use=w.used;
            generated+=use.releasedJ;
            direct+=use.materialJ;
            radiant+=use.radiantJ;
            drying+=use.dryingJ;
            exported+=w.air.exported.joules;
            burned+=use.fuelKg;
            smoke+=1000*use.sootKg-w.air.exported.smoke;
            oxygen+=use.oxygenKg/FuelCharge::oxygenKgPerM3-w.exportedDeficit;
            if(films) {
                auto q=box.lining.last();
                net+=q.net();
                from+=q.fromAir;
                to+=q.toAir;
            }
            auto gas=air.air().inventory();
            airJ=gas.joules;
            stored=box.lining.stored()-initial;
            err=std::max(err,std::abs(generated-direct-radiant-drying-exported-airJ-stored));
            errWall=std::max(errWall,std::abs(stored+net));
            errG=std::max(errG,std::abs(gas.smoke-smoke));
            errO=std::max(errO,std::abs(air.deficit()-oxygen));
            double remaining=0;
            for(auto &f:air.sources()) remaining+=f.charge.use(f.burner.fuel).fuelKg;
            check(err<1e-5 && errWall<1e-5 && errG<1e-10 && errO<1e-10 &&
                  std::abs(remaining+burned-.6*air.sources().size())<1e-10);
            temp=12+air.air().at(pos).joules/150;
            localO=air.oxygen(pos);
            flux=air.air().flux(outlet,1);
            flow+=flux;
            peakT=std::max(peakT,temp);
            hot=core=12;
            for(auto &s:box.lining.slots()) if(s.installed) {
                auto &b=s.owner->solid().body;
                auto layers=b.field().regions;
                check(layers.size()==3);
                hot=std::max({hot,b.degrees(layers[0].value),b.degrees(layers[2].value)});
                core=std::max(core,b.degrees(layers[1].value));
            }
            filmPeak=std::max(filmPeak,hot);
            corePeak=std::max(corePeak,core);
            times[i]=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            peak=std::max(peak,allocation::peak-base-times.capacity()*sizeof(double));
            builds+=w.air.operators;solves+=w.air.solves;hits+=w.air.hits;
            projection+=w.air.us[SharedAir::Work::projection];
            transfer+=w.air.us[SharedAir::Work::transfer];
            tiles+=w.air.cells;unknowns+=w.air.unknowns;
        }
        std::sort(times.begin(),times.end());
        std::cout<<kind<<','<<material.name<<','<<(mode==R::fine?"fine":"mixed")
          <<','<<phase.name<<','<<n<<','<<films<<','<<std::accumulate(times.begin(),times.end(),0.)/n
          <<','<<times[(99*n-1)/100]<<','<<times.back()<<','<<projection/n<<','<<transfer/n
          <<','<<peak<<','<<builds<<','<<solves<<','<<hits<<','<<double(tiles)/n<<','<<double(unknowns)/n
          <<','<<(burned-prior)*1000<<','<<burned*1000<<','<<air.sources()[0].intensity<<','<<localO
          <<','<<temp<<','<<peakT<<','<<flow/n<<','<<flux<<','<<hot<<','<<core<<','<<filmPeak<<','<<corePeak
          <<','<<from<<','<<to<<','<<stored<<','<<airJ<<','<<exported<<','<<generated<<','<<radiant
          <<','<<direct<<','<<drying<<','<<err<<','<<errWall<<','<<errG<<','<<errO<<std::endl;
    };
    if(pair) {
        bool enabled=kind=="pair";
        run({"first",30,true},enabled);
        run({"late",30,true},enabled);
        run({"cool",120,false},enabled);
    } else {
        run({"sealed",150,true},true);
        box.bind(false);
        run({"open",30,true},true);
        bool enabled=kind!="isolated";
        run({"off",120,false},enabled);
        run({"relight",30,true},enabled);
        run({"cool",120,false},enabled);
    }
}
}
int main() {
    std::cout<<std::setprecision(12)
        <<"fixture,material,mode,phase,ticks,films,mean_us,p99_us,max_us,projection_us,transfer_us,"
          "peak_bytes,builds,solves,hits,mean_tiles,mean_unknowns,burned_g,total_g,end_intensity,"
          "end_O2,end_C,peak_C,mean_flue_m3s,end_flue_m3s,skin_C,core_C,peak_skin_C,peak_core_C,"
          "to_wall_J,to_air_J,stored_J,air_J,exported_J,released_J,radiant_J,direct_J,drying_J,"
          "error_J,wall_error_J,soot_error_g,O2_error_m3\n";
    for(R mode:{R::fine,R::mixed}) {
        for(auto material:{timber,stone,copper}) trial("room",material,mode);
        trial("isolated",timber,mode);
        trial("pair",timber,mode);
        trial("bare_pair",timber,mode);
    }
}
