#include "allocation_meter.hpp"
#include "../examples/ridge.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
using namespace spatial;
using namespace formations;
using Clock=std::chrono::steady_clock;
constexpr unsigned repeats=5;

void check(bool ok) {
    if(!ok)throw std::runtime_error("invalid ridge comparison");
}
template<class F> double medianUs(F measure) {
    std::array<double,repeats> times;
    for(double &time:times) {
        auto begin=Clock::now();
        measure();
        time=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
    }
    std::sort(times.begin(),times.end());
    return times[repeats/2];
}
struct Probe { Vec world; double expected; };
void trial(int degrees,double shift,RidgeMode mode) {
    double angle=degrees*std::numbers::pi/180,c=std::cos(angle),s=std::sin(angle);
    auto world=[&](double u,double v){return Vec{c*(u+shift)+s*v,10.,c*v-s*(u+shift)};};
    auto local=[&](Vec q) {
        if(mode!=RidgeMode::aligned)return q;
        return Vec{c*q.x-s*q.z-shift,q.y,s*q.x+c*q.z};
    };
    // Identical world-space vertical rays through the feature and skirt.
    // Include the local frame transform in both query costs.
    std::vector<Probe> probes;
    for(int v=-128;v<=128;++v)for(int u=-32;u<=32;++u)
        probes.push_back({world(u*.125,v*.125),ridgeHeight(u*.125,v*.125,0)});
    size_t peak=0;
    std::array<double,repeats> build;
    for(double &time:build) {
        size_t before=allocation::peak=allocation::live;
        auto begin=Clock::now();
        Strata trial(ridge(mode,angle,shift,0));
        time=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
        peak=std::max(peak,allocation::peak-before);
    }
    std::sort(build.begin(),build.end());
    Strata chart(ridge(mode,angle,shift,0));
    double volume=0;
    double ledgerUs=medianUs([&]{volume=Strata::total(chart.retained()).volume-48*48*8;});
    std::vector<double> heights(probes.size()),rays(probes.size());
    double columnUs=medianUs([&] {
        for(size_t i=0;i<probes.size();++i) {
            auto p=local(probes[i].world);
            heights[i]=chart.column(p.x,p.z).value().ground;
        }
    });
    double firstUs=medianUs([&] {
        for(size_t i=0;i<probes.size();++i) {
            auto p=local(probes[i].world);
            rays[i]=p.y-chart.first(p,{0,-1,0},12.).value().metres;
        }
    });
    double squared=0,maximum=0;
    for(size_t i=0;i<probes.size();++i) {
        check(std::abs(rays[i]-heights[i])<1.e-8);
        double e=std::abs(rays[i]-probes[i].expected);
        squared+=e*e;
        maximum=std::max(maximum,e);
    }
    // Measure ripple separately from a constant underestimate of
    // height. A constant profile can be perfectly smooth and too low.
    double lo=6.,hi=0.,last=0.,variation=0.,loss=0.;
    for(int j=-256;j<=256;++j) {
        auto p=local(world(0,j/32.));
        double y=chart.column(p.x,p.z).value().ground;
        lo=std::min(lo,y);
        hi=std::max(hi,y);
        loss+=6.-y;
        if(j>-256)variation+=std::abs(y-last);
        last=y;
    }
    check(mode!=RidgeMode::aligned || maximum<1.e-8);
    const auto &l=chart.layout();
    const char *name=mode==RidgeMode::aligned?"aligned":mode==RidgeMode::refined?"refined":"coarse";
    std::cout<<degrees<<','<<shift<<','<<name<<','<<l.x.size()<<','<<l.z.size()<<','<<chart.storageBytes()
             <<','<<peak<<','<<volume<<','<<probes.size()<<','<<std::sqrt(squared/probes.size())<<','<<maximum
             <<','<<hi-lo<<','<<loss/513<<','<<variation<<','<<repeats<<','<<build[repeats/2]<<','<<ledgerUs
             <<','<<1000*columnUs/probes.size()<<','<<1000*firstUs/probes.size()<<'\n';
}
}
int main() {
    std::cout<<std::setprecision(12)
             <<"degrees,shift_m,mode,nx,nz,chart_B,build_peak_B,above_floor_m3,rays,rms_hit_m,max_hit_m,"
               "crest_range_m,crest_mean_loss_m,crest_variation_m,repeats,build_us,ledger_us,column_ns,first_ns\n";
    // The last orientation runs across the chart diagonal.
    for(int degrees:{0,15,30,45,90,-45})for(double shift:{0.,.25,.5,.75})
        for(auto mode:{RidgeMode::coarse,RidgeMode::refined,RidgeMode::aligned})trial(degrees,shift,mode);
}
