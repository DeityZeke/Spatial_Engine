#include "channel.hpp"
#include "natural_water.hpp"
#include <chrono>
#include <cstdio>
#include <numeric>

namespace {
using namespace spatial;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool ok) {if(!ok) throw std::runtime_error("channel benchmark comparison");}
struct Trial {
    const char *name;
    unsigned n=36;
    double slope=0,opening=1;
    bool tail=false,uniform=false;
};
Domains terrain(Trial t) {
    Scene land;
    for(unsigned i=0;i<t.n;++i) {
        Box b{{double(i),-1,0},{i+1.,1-i*t.slope,2}};
        land.items.push_back({i+1,alignedBox(b),0});
    }
    Domain d{1,0,{},std::make_shared<const Obstacles>(land)};
    return Domains(1,{&d,1});
}
template<class Water>
void run(Trial t,unsigned repeat) {
    constexpr bool dynamic=std::is_same_v<Water,OpenChannel>;
    unsigned n=t.n,gauge=n/2,gate=3*n/4;
    auto terrainOwner=terrain(t);
    auto start=Clock::now();
    auto fresh=[&]() {
        if constexpr(dynamic) return OpenChannel(n,2,terrainOwner,Rigid{{0,0,1}});
        else return NaturalWater(n,2,terrainOwner);
    };
    Water w=fresh();
    Liquid source;
    auto fill=[&](unsigned i,double m3,double c) {
        Liquid b{m3*1000,m3*1000*4180*c};
        source.add(b);
        w.pour(i,b);
    };
    for(unsigned i=0;i<n;++i) {
        bool surge=i<4 && !t.uniform;
        fill(i,2*((surge?2.25:.75)+i*t.slope),surge?30.:12.);
    }
    double setup=us(start);
    std::vector<double> times;
    double crest=w.level(gate-1),detect=w.level(gauge)>1.76?0.:-1.,peak=0,minQ=0,thermal=-1;
    double reversed=-1,peakLoad=0,errorKg=0,errorJ=0,initialJ=0,finalJ=0,impulseError=0;
    if constexpr(dynamic) initialJ=w.energy();
    unsigned steps=60*(n==72?40:n>72?5:20);
    for(unsigned k=0;k<steps;++k) {
        if(k==120 && t.opening<1) {
            if constexpr(dynamic) w.gate(gate,t.opening);
        }
        if(k==240 && t.tail)
            for(unsigned i=n-4;i<n;++i) fill(i,2.,4.);
        double before=0,impulse=0;
        if constexpr(dynamic) before=w.momentum();
        start=Clock::now();
        if constexpr(dynamic) impulse=w.advance();
        else w.advance();
        times.push_back(us(start));
        double q=0,now=(k+1)/60.;
        if constexpr(dynamic) {
            q=w.discharge(gauge);
            peakLoad=std::max(peakLoad,std::abs(w.gateForce()));
            if(thermal<0 && w.temperature(gauge)>12.01) thermal=now;
            impulseError=std::max(impulseError,std::abs(w.momentum()-before-impulse));
        } else for(auto f:w.flows()) {
            if(f.from%n==gauge && f.to==f.from+1) q+=f.m3s;
            if(f.to%n==gauge && f.from==f.to+1) q-=f.m3s;
        }
        peak=std::max(peak,q);
        minQ=std::min(minQ,q);
        if(detect<0 && w.level(gauge)>1.76) detect=now;
        if(peak>.05 && reversed<0 && q<-.05) reversed=now;
        crest=std::max(crest,w.level(gate-1));
        auto inv=w.inventory();
        errorKg=std::max(errorKg,std::abs(inv.kg-source.kg));
        errorJ=std::max(errorJ,std::abs(inv.joules-source.joules));
    }
    if constexpr(dynamic) {
        finalJ=w.energy();
        if(!t.tail) check(finalJ<=initialJ+1e-6);
        if(!t.opening) check(reversed>0 && peakLoad>1000);
    }
    auto bytes=w.checkpoint();
    if constexpr(dynamic) check(OpenChannel::restore(bytes,fresh()).checkpoint()==bytes);
    else check(NaturalWater::restore(bytes,terrainOwner).checkpoint()==bytes);
    check(errorKg<1e-5 && errorJ<.1 && impulseError<1e-6);
    std::sort(times.begin(),times.end());
    auto mean=std::accumulate(times.begin(),times.end(),0.)/steps;
    if(repeat) std::printf("%s,%s,%u,%u,%g,%g,%u,%g,%g,%g,%g,%g,%g,%g,%g,%.10g,%.10g,%.8g,%.8g,%.8g,%zu,%zu,%.7g,%.8g,%.7g,%.7g,%.7g\n",
        t.name,dynamic?"channel":"terrace",repeat,n,t.slope,t.opening,steps,w.m3(),detect,thermal,
        reversed,peak,minQ,crest,peakLoad,initialJ,finalJ,errorKg,errorJ,impulseError,w.storageBytes(),
        bytes.size(),setup,mean,times[steps*95/100-1],times[steps*99/100-1],times.back());
}
}
int main() {
    std::puts("trial,method,repeat,length_m,slope,opening,ticks,m3,arrival_s,heat_s,reversal_s,peak_q_m3s,min_q_m3s,"
              "crest_m,gate_peak_N,initial_J,final_J,err_kg,err_heat_J,err_impulse_Ns,bytes,save_B,setup_us,mean_us,p95_us,p99_us,max_us");
    for(unsigned repeat=0;repeat<=3;++repeat)
        for(Trial t:std::array<Trial,8>{{{"flat"},{"long",72},{"grade",36,1./128},{"shut",36,0,0},
                                        {"narrow",36,0,.25},{"tail",36,0,1,true},
                                        {"quiet",36,0,1,false,true},{"scale",360}}}) {
            if(t.opening==1) run<NaturalWater>(t,repeat);
            run<OpenChannel>(t,repeat);
        }
}
