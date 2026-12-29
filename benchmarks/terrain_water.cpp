#include "terrain_water.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
using namespace spatial;

namespace {
using Clock=std::chrono::steady_clock;
using records::valid;
double elapsed(Clock::time_point t){return std::chrono::duration<double,std::micro>(Clock::now()-t).count();}
void run(unsigned pass,int mode) {
    constexpr TerrainWater::Site site{-216,-23,22,16,-211,-16};
    constexpr TerrainWater::Cell lip{-206,52,-15};
    constexpr const char *names[]={"hold","open","pit","close","bypass","remote","resample"};
    Geology g;
    auto start=Clock::now();
    TerrainWater w(g,site);
    double discovery=elapsed(start);
    auto edit=[&](TerrainWater::Cell cell,bool back=false) {
        auto t=Clock::now();
        valid(w.edit(g,g.revision(),cell,back));
        return elapsed(t);
    };
    double editUs=mode==2?edit({-202,50,-15}):0;
    start=Clock::now();
    valid(w.transfer(w.command(),w.capacityKg()));
    double fillUs=elapsed(start);
    if(mode)editUs+=edit(lip);
    double worstKg=0,worstJ=0;
    size_t peak=0;
    std::vector<double> steps;
    for(int tick=1;tick<=3600;++tick) {
        if(tick==361 && (mode==3 || mode==4))editUs+=edit(lip,true);
        if(tick==721 && mode==4) {
            editUs+=edit({-207,52,-16});
            editUs+=edit({-206,52,-16});
        }
        if(tick%60==1 && mode==5)editUs+=edit({500+tick/60,0,-80});
        start=Clock::now();
        if(mode==6)for(unsigned i=0;i<w.size();++i) {
            int x=site.x+int(i%site.width),z=site.z+int(i/site.width);
            valid(g.surface(x,z)==w.floor(i));
        }
        w.advance();
        steps.push_back(elapsed(start));
        auto b=w.balance();
        worstKg=std::max(worstKg,std::abs(b.kgError));
        worstJ=std::max(worstJ,std::abs(b.jouleError));
        valid(worstKg<1e-6 && worstJ<.001);
        peak=std::max(peak,w.storageBytes());
        if(tick!=60 && tick!=360 && tick!=720 && tick!=1800 && tick!=3600)continue;
        start=Clock::now();
        auto checkpoint=w.checkpoint(g);
        double saving=elapsed(start);
        start=Clock::now();
        auto resumed=TerrainWater::restore(checkpoint,g);
        double loading=elapsed(start);
        valid(checkpoint==resumed.checkpoint(g));
        auto direct=w;
        for(int j=0;j<6;j++){resumed.advance();direct.advance();}
        valid(direct.checkpoint(g)==resumed.checkpoint(g));
        double total=0;
        for(double t:steps)total+=t;
        auto sorted=steps;
        std::sort(sorted.begin(),sorted.end());
        auto p=[&](size_t n) {return sorted[(sorted.size()*n-1)/100];};
        std::cout<<names[mode]<<','<<pass<<','<<w.seconds()<<','<<discovery<<','<<fillUs<<','<<editUs
                 <<','<<total/tick<<','<<p(50)<<','<<p(95)<<','<<p(99)<<','<<p(100)<<','<<total/w.seconds()
                 <<','<<saving<<','<<loading<<','<<checkpoint.size()<<','<<w.storageBytes()<<','<<peak
                 <<','<<g.count()<<','<<w.flows().size()<<','<<w.flights().size()<<','<<b.source<<','<<b.outlet
                 <<','<<b.reach<<','<<b.lower<<','<<b.flight<<','<<b.collected<<','<<b.netOutM3s
                 <<','<<w.level(14+8*22)-w.floor(14+8*22)<<','<<worstKg<<','<<worstJ
                 <<','<<records::checksum(checkpoint)<<'\n';
    }
}
}
int main(){
    std::cout<<std::setprecision(10)
        <<"case,pass,seconds,discover_us,fill_us,edit_total_us,mean_us,p50_us,p95_us,p99_us,max_us,us_per_second,"
          "save_us,load_us,saved_B,tracked_B,peak_tracked_B,cuts,flows,flights,pool_kg,outlet_kg,shelf_kg,"
          "lower_kg,flight_kg,collector_kg,net_m3s,landing_depth_m,max_kg_error,max_J_error,water_check\n";
    for(unsigned pass=0;pass<3;++pass)for(int m=0;m<7;++m)run(pass,(m+pass*3)%7);
}
