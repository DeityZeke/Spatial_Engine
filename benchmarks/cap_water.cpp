#include "../examples/cap_water.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
using sculpt::CapWater;
using sculpt::valid;
using spatial::Liquid;
using Clock=std::chrono::steady_clock;
constexpr unsigned ticks=3600;
struct Case {
    const char *name;
    double area,tailKg;
    bool repair{};
};
constexpr std::array<Case,4> trials{{
    {"wide",8,0},{"backwater",1,0},{"repair",1,0,true},{"reverse",8,7600}
}};
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
Liquid water(double kg,double c) {return {kg,kg*c*spatial::WaterPool::specificHeat};}
void run(Case c,unsigned pass,bool cache,std::vector<double> &control) {
    auto start=Clock::now();
    CapWater w(c.area,water(1000,18),water(c.tailKg,4),cache);
    double setup=us(start);
    Liquid initial=w.stock();
    initial.add(w.tail());
    double editUs=0;
    auto edit=[&](bool cut) {
        auto begin=Clock::now();
        valid(w.edit(w.generation(),cut));
        editUs+=us(begin);
    };
    edit(true);
    std::vector<double> times;
    times.reserve(ticks);
    double highKg=0,highJ=0,deviation=0,forward=0,backward=0,totalUs=0;
    for(unsigned n=0;n<ticks;n++) {
        if(c.repair && n==120)edit(false);
        if(c.repair && n==480)edit(true);
        start=Clock::now();
        double net=w.advance();
        times.push_back(us(start));
        totalUs+=times.back();
        double kg=w.stock().kg;
        if(net>0)forward+=net*1000;
        else backward-=net*1000;
        if(!cache)control[n]=kg;
        deviation=std::max(deviation,std::abs(control[n]-kg));
        highKg=std::max(highKg,std::abs(kg+w.tail().kg-initial.kg));
        highJ=std::max(highJ,std::abs(w.stock().joules+w.tail().joules-initial.joules));
        valid(highKg<1e-7 && highJ<.001 && deviation<1e-8 &&
              std::abs(1000-forward+backward-kg)<1e-7);
        unsigned tick=n+1;
        if(tick!=1 && tick!=120 && tick!=480 && tick!=600 && tick!=1200 && tick!=ticks)continue;
        auto sorted=times;
        std::sort(sorted.begin(),sorted.end());
        auto p=[&](unsigned q){return sorted[(sorted.size()*q-1)/100];};
        start=Clock::now();
        auto bytes=w.checkpoint();
        double save=us(start);
        start=Clock::now();
        auto replay=CapWater::restore(bytes,cache);
        double load=us(start);
        valid(replay.checkpoint()==bytes);
        auto future=w;
        for(unsigned j=0;j<20;j++){future.advance();replay.advance();}
        valid(replay.checkpoint()==future.checkpoint());
        std::cout<<c.name<<','<<(cache?"cached":"direct")<<','<<pass<<','<<tick<<','
                 <<w.generation()<<','<<c.area<<','<<w.sill()<<','<<w.level()<<','<<w.tailLevel()<<','
                 <<kg<<','<<w.tail().kg<<','<<forward<<','<<backward<<','<<w.stock().joules<<','
                 <<w.tail().joules<<','<<highKg<<','<<highJ<<','<<deviation<<','<<setup<<','
                 <<editUs<<','<<totalUs/tick<<','<<p(50)<<','<<p(95)<<','<<p(99)<<','<<p(100)<<','
                 <<totalUs/(tick*w.dt)<<','<<w.storageBytes()<<','<<save<<','<<load<<','
                 <<bytes.size()<<','<<spatial::records::checksum(bytes)<<'\n';
    }
}
}
int main(){
    std::cout<<std::setprecision(12)
        <<"case,curve,pass,tick,revision,area_m2,sill_m,pool_m,tail_m,pool_kg,tail_kg,sent_kg,"
          "returned_kg,pool_J,tail_J,max_mass_error_kg,max_heat_error_J,max_direct_delta_kg,"
          "init_us,edits_us,mean_us,p50_us,p95_us,p99_us,max_us,us_per_second,tracked_B,"
          "save_us,load_us,saved_B,checksum\n";
    std::vector<double> control(ticks);
    for(unsigned pass=0;pass<5;++pass)for(unsigned i=0;i<trials.size();++i) {
        auto c=trials[(i+pass)%trials.size()];
        run(c,pass,false,control);
        run(c,pass,true,control);
    }
}
