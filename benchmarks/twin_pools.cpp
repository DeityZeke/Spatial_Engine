#include "../examples/twin_pools.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

using namespace twins;
namespace {
using records::valid;
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void run(int mode,int pass) {
    constexpr const char *cases[]={"dry_tail","half_tail","full_tail","reverse","dam","bypass","landing","reload","two_cuts"};
    const bool pit=mode==6 || mode==7;
    Geology g;
    auto start=Clock::now();
    TerrainWater w(g,site);
    double setup=elapsed(start),edits=0,unload=0,reload=0;
    size_t bytes=0,peak=0;
    auto cut=[&](auto c,bool restore=false) {
        auto t=Clock::now();
        valid(w.edit(g,g.revision(),c,restore));
        edits+=elapsed(t);
    };
    if(pit)cut(landing);
    if(mode!=3)valid(w.transfer(w.command(),6000));
    if(mode>=1 && mode<=3)valid(w.transfer(w.command(),mode==1?4000:8000,Port::receiver));
    cut(mainCut);
    if(mode==8)cut(bypass);
    double maxJ=0,maxKg=0,total=0;
    std::vector<double> steps;
    for(int tick=1;tick<=3600;tick++) {
        if(tick==361 && (mode==4 || mode==5))cut(mainCut,true);
        if(tick==721 && mode==5)cut(bypass);
        start=Clock::now();
        w.advance();
        steps.push_back(elapsed(start));
        total+=steps.back();
        auto b=w.balance();
        maxJ=std::max(maxJ,std::abs(b.jouleError));maxKg=std::max(maxKg,std::abs(b.kgError));
        valid(!b.collected && maxKg<1e-6 && maxJ<.001);
        peak=std::max(peak,w.storageBytes());
        if(tick==30 && mode==7) {
            valid(b.flight>200);
            auto old=w.checkpoint(g);
            start=Clock::now();
            auto north=w.unload(0),south=w.unload(1);
            unload=elapsed(start);
            bytes=north.size()+south.size();
            start=Clock::now();
            valid(w.reload(south) && w.reload(north));
            reload=elapsed(start);
            valid(w.checkpoint(g)==old);
        }
        if(tick!=30 && tick!=90 && tick!=360 && tick!=720 && tick!=1800 && tick!=3600)continue;
        auto sorted=steps;
        std::sort(sorted.begin(),sorted.end());
        auto p=[&](unsigned n){return sorted[(n*sorted.size()-1)/100];};
        start=Clock::now();
        auto saved=w.checkpoint(g);
        double encode=elapsed(start);
        start=Clock::now();
        auto restored=TerrainWater::restore(saved,g);
        double decode=elapsed(start);
        valid(restored.checkpoint(g)==saved);
        std::cout<<cases[mode]<<','<<pass<<','<<w.seconds()<<','<<b.source<<','<<b.receiver<<','
            <<b.outlet+b.reach+b.lower<<','<<b.flight<<','<<b.supply<<','<<b.intoReceiverM3s<<','
            <<w.level(index(292,266))<<','<<w.level(index(291,267))<<','<<maxKg<<','<<maxJ<<','
            <<setup<<','<<edits<<','<<total/tick<<','<<p(50)<<','<<p(95)<<','<<p(99)<<','<<p(100)<<','
            <<total/w.seconds()<<','<<w.storageBytes()<<','<<peak<<','<<saved.size()<<','<<encode<<','<<decode
            <<','<<bytes<<','<<unload<<','<<reload<<','<<records::checksum(saved)<<'\n';
    }
}
}
int main(){
    std::cout<<std::setprecision(11)<<"scenario,pass,seconds,north_kg,south_kg,cuts_kg,flying_kg,reserve_kg,"
        "crossing_m3s,north_m,south_m,max_kg_error,max_J_error,discover_us,edits_us,mean_us,p50_us,p95_us,"
        "p99_us,max_us,us_per_s,tracked_B,peak_B,save_B,save_us,restore_us,region_B,unload_us,reload_us,water_check\n";
    for(int pass=0;pass<3;++pass)
        for(int i=0;i<9;++i)run((i+4*pass)%9,pass);
}
