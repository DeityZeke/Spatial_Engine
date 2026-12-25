#include "allocation_meter.hpp"
#include "drift_air.hpp"
#include "condensed_air.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>

using namespace spatial;
namespace {
using Air=SharedAir;
using R=Air::Resolution;
using Clock=std::chrono::steady_clock;
constexpr double dt=.05;
constexpr Box world{{0,0,0},{20,4,4}},large{{0,0,0},{512,4,4}};
constexpr Vec start{4.25,.75,2.25};
void check(bool ok) {if(!ok) throw std::runtime_error("Movement benchmark failed");}
auto apertures() {
    Scene scene;
    auto panel=[&](double x,double y,double high,double z,double end) {
        gridBox(scene,{{x-1./32,y,z},{x+1./32,high,end}},unsigned(scene.items.size()+1),0);
    };
    for(double x:{8.,11.}) {
        panel(x,0,4,0,2);
        panel(x,0,4,2.5,4);
        panel(x,0,.5,2,2.5);
        panel(x,1,4,2,2.5);
    }
    return IndependentAir::panels(32,4,scene);
}
struct Sample {double source,above,downstream,up,heat,smoke;};
void trial(std::string_view fixture,R mode,const char *label,std::vector<Sample> &control) {
    bool pair=fixture=="pair",pulse=fixture=="pulses",gap=fixture=="apertures";
    auto panels=gap?apertures():nullptr;
    Air::Policy p;
    p.pitch=.5;
    p.timings=p.persistent=true;
    p.movement=mode;
    auto base=allocation::live;
    Air air(pair?512:32,4,pair?large:world,{},p);
    DriftAir drift(32,4,world,mode,true);
    auto &grid=pulse?drift.numerical():air;
    auto pos=pair?Vec{64.25,.75,2.25}:gap?Vec{7.25,.75,2.25}:start;
    Box target=pair?Box{{446,0,0},{450,4,4}}:gap?Box{{11,0,0},{20,4,4}}:Box{{8,0,0},{20,4,4}};
    Air::Deposit heater[]={{pos,{pulse?0:.00013125,630}},{{448.25,.75,2.25},{.00013125,630}}};
    double inputG=0,inputJ=0,outG=0,outJ=0;
    size_t tick=0;
    for(int phase=0;phase<(pair?3:2);++phase) {
        int count=phase==2?2400:600;
        std::vector<double> times(count);
        double projection=0,imbalance=0,errorJ=0,errorG=0,peakG=0,peakUp=0,peakK=0;
        double localError=0,upError=0,heatError=0,smokeError=0,handoff=0,first=0,gapVolume=0;
        size_t cells=0,unknowns=0,builds=0,solves=0,hits=0,rows=0,peak=0,moving=0,slices=0,burst=0;
        for(int i=0;i<count;++i,++tick) {
            auto input=std::span(heater).first(i<100 && phase<2?(pair?2:1):0);
            double wind=pair?0:((gap || pulse || i<320)?.75:-.75);
            allocation::peak=allocation::live;
            auto begin=Clock::now();
            Air::Work w;
            if(pulse) {
                if(i%40==0) {
                    drift.release({{.5,.5,2},{1,1,2.5}},.01);
                    inputG+=.01;
                }
                auto result=drift.advance(dt,wind,{},input);
                w=result.numerical;
                outG+=result.driftExportG;
                handoff+=result.beforeG+result.crossedG;
                slices+=result.slices;
                burst=std::max(burst,result.slices);
                moving=std::max(moving,drift.moving());
            } else w=air.advance(dt,wind,panels,input);
            for(auto &s:input) {inputG+=s.amount.smoke;inputJ+=s.amount.joules;}
            outJ+=w.exported.joules;
            outG+=w.exported.smoke;
            auto total=pulse?drift.inventory():air.inventory();
            double received=(pulse?drift.inventory(target):air.inventory(target)).smoke;
            auto kelvin=[&](Vec point) {return grid.at(point).joules/150.;};
            Sample s{kelvin(pos),kelvin(pos+Vec{0,1,0}),kelvin(pos+Vec{1,0,0}),
                     grid.flux(pos+Vec{0,.25,0},1),total.joules,received};
            if(gap) gapVolume+=dt*grid.flux({8,.75,2.25},0);
            errorJ=std::max(errorJ,std::abs(inputJ-total.joules-outJ));
            errorG=std::max(errorG,std::abs(inputG-total.smoke-outG));
            check(errorJ<1e-6 && errorG<1e-10 && w.imbalance<1e-9);
            times[i]=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
            if(mode==R::fine) control[tick]=s;
            auto ref=control[tick];
            localError=std::max({localError,std::abs(s.source-ref.source),std::abs(s.above-ref.above),
                                 std::abs(s.downstream-ref.downstream)});
            upError=std::max(upError,std::abs(s.up-ref.up));
            heatError=std::max(heatError,std::abs(s.heat-ref.heat));
            smokeError=std::max(smokeError,std::abs(s.smoke-ref.smoke));
            if(!first && received>=.0001) first=dt*(i+1);
            peakG=std::max(peakG,received);
            peakUp=std::max(peakUp,s.up);
            peakK=std::max(peakK,s.source);
            projection+=w.us[Air::Work::projection];
            imbalance=std::max(imbalance,w.imbalance);
            cells+=w.cells;unknowns+=w.unknowns;builds+=w.operators;
            solves+=w.solves;hits+=w.hits;rows+=w.rows;
            peak=std::max(peak,allocation::peak-base-times.capacity()*sizeof(double));
        }
        std::sort(times.begin(),times.end());
        auto total=pulse?drift.inventory():air.inventory();
        std::cout<<fixture<<','<<phase+1<<','<<label<<','<<count<<','
            <<std::accumulate(times.begin(),times.end(),0.)/count<<','<<times[(count*99-1)/100]
            <<','<<times.back()<<','<<projection/count<<','<<peak<<','<<double(cells)/count
            <<','<<double(unknowns)/count<<','<<builds<<','<<solves<<','<<hits<<','<<rows
            <<','<<imbalance<<','<<errorJ<<','<<errorG<<','<<total.joules<<','<<total.smoke
            <<','<<peakK<<','<<peakUp<<','<<peakG<<','<<first<<','<<gapVolume
            <<','<<localError<<','<<upError<<','<<heatError<<','<<smokeError
            <<','<<handoff<<','<<moving<<','<<slices<<','<<burst<<'\n';
    }
}
}
int main() {
    std::cout<<std::setprecision(12)
        <<"fixture,phase,mode,ticks,mean_us,p99_us,max_us,projection_us,peak_bytes,mean_tiles,"
          "mean_unknowns,builds,solves,hits,rows,imbalance_m3s,error_J,error_g,end_J,end_g,"
          "source_K,up_m3s,peak_target_g,first_0p1mg_s,gap_m3,diff_K,diff_up_m3s,diff_J,"
          "diff_target_g,handoff_g,max_moving,slices,max_slices\n";
    std::vector<Sample> control(3600);
    for(auto fixture:{"plume","pair","apertures","pulses"}) {
        trial(fixture,R::fine,"fine",control);
        trial(fixture,R::metre,"1m",control);
        trial(fixture,R::twoMetres,"2m",control);
        trial(fixture,R::mixed,"mixed",control);
        trial(fixture,R::core,"core",control);
    }
}
