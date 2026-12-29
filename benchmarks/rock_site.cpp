#include "allocation_meter.hpp"
#include "../examples/rock_site.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
using spatial::examples::RockSite;
using spatial::Liquid;
using spatial::records::valid;
using sculpt::CapWater;
using Clock=std::chrono::steady_clock;
constexpr unsigned ticks=1200,cycles=8;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
Liquid water(double kg) {return {kg,kg*spatial::WaterPool::specificHeat*12};}

template<class Site> Site makeSite(bool reverse) {
    if constexpr(std::is_same_v<Site,RockSite>)return RockSite(reverse);
    else return CapWater(4,water(reverse?180.:940.),water(reverse?3600.:400.));
}
Liquid dish(const RockSite &r) {return r.water();}
Liquid dish(const CapWater &r) {return r.stock();}

struct Record {
    double setup{},ns{},save{},load{},peakKg{},peakJ{},endKg{},sum{};
    size_t local{},peak{},bytes{},allocations{};
};
template<class Site> Record run(bool reverse,bool visible) {
    Record r;
    auto base=allocation::live;
    auto start=Clock::now();
    Site seed=makeSite<Site>(reverse);
    r.setup=us(start);
    r.local=sizeof(Site)+allocation::live-base;
    auto initial=dish(seed);
    initial.add(seed.tail());
    for(unsigned i=0;i<cycles;++i) {
        Site site=seed;
        auto before=allocation::live;
        auto count=allocation::calls;
        allocation::peak=before;
        start=Clock::now();
        for(unsigned n=0;n<ticks;++n) {
            if(!n)valid(site.edit(0,true));
            if(n==30)valid(site.edit(1,false));
            if(n==99)valid(site.edit(2,true));
            site.advance();
            auto total=dish(site);
            total.add(site.tail());
            r.peakKg=std::max(r.peakKg,std::abs(total.kg-initial.kg));
            r.peakJ=std::max(r.peakJ,std::abs(total.joules-initial.joules));
            r.sum+=dish(site).kg;
            if(visible) {
                r.sum+=site.level()+site.tailLevel();
                if constexpr(std::is_same_v<Site,RockSite>) {
                    auto wet=site.waterSurface();
                    r.sum+=site.surface().size()+wet.size()+wet.front().triangle.a.y;
                }
            }
        }
        r.ns+=us(start)*1000/(ticks*cycles);
        r.peak=std::max(r.peak,allocation::peak-before);
        r.allocations+=allocation::calls-count;
        r.endKg=dish(site).kg;
        start=Clock::now();
        auto data=site.checkpoint();
        r.save+=us(start)/cycles;
        r.bytes=data.size();
        start=Clock::now();
        Site restored=Site::restore(data);
        r.load+=us(start)/cycles;
        valid(restored.checkpoint()==data);
    }
    valid(r.peakKg<1.e-7 && r.peakJ<.001);
    return r;
}
}
int main() {
    auto before=allocation::live;
    auto start=Clock::now();
    {RockSite init;}
    auto cold=us(start);
    auto shared=allocation::live-before;
    std::cout<<std::setprecision(12)
      <<"pass,trial,path,ticks,first_site_us,shared_heap_B,site_B,extra_tick_heap_B,tick_allocs,"
      <<"setup_us,tick_ns,save_us,load_us,save_B,peak_kg_error,peak_J_error,end_source_kg,checksum\n";
    for(unsigned pass=0;pass<7;++pass)for(bool reverse:{false,true}) {
        auto a=run<CapWater>(reverse,false),b=run<RockSite>(reverse,false),c=run<RockSite>(reverse,true);
        valid(a.sum==b.sum && a.endKg==c.endKg);
        auto report=[&](const Record &r,const char *name,bool fixture) {
            std::cout<<pass<<','<<(reverse?"reverse":"forward")<<','<<name<<','<<ticks*cycles
               <<','<<(fixture?cold:0)<<','<<(fixture?shared:0)<<','<<r.local<<','<<r.peak<<','<<r.allocations
               <<','<<r.setup<<','<<r.ns<<','<<r.save<<','<<r.load<<','<<r.bytes<<','<<r.peakKg
               <<','<<r.peakJ<<','<<r.endKg<<','<<r.sum<<'\n';
        };
        report(a,"G2",false);
        report(b,"rock",true);
        report(c,"rock_water_surface",true);
    }
}
