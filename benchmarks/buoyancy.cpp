#include "float_tank.hpp"
#include <chrono>
#include <cstdio>
#include <numeric>

namespace {
using namespace spatial;
using examples::FloatTank;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool ok) {if(!ok) throw std::runtime_error("buoyancy comparison");}
struct Trial {
    const char *name,*prepare,*action;
    bool repeatDip=false;
};

// Baseline for observations. Re-clip every material against the water
// box at each of 48 bisections. No precomputed cross-section curve.
double levelReference(const Buoyancy &rig) {
    auto tank=rig.tank();
    double lo=tank.lo.y,hi=tank.hi.y;
    auto &part=rig.stock().solid();
    for(unsigned i=0;i<48;++i) {
        double y=std::midpoint(lo,hi);
        tank.hi.y=y;
        double free=volume(tank);
        for(auto &f:part.fragments) {
            auto p=part.body.pose().origin;
            free-=volume(intersection(tank,{f.support.lo+p,f.support.hi+p}));
        }
        if(free<rig.m3()) lo=y;
        else hi=y;
    }
    return std::midpoint(lo,hi);
}
// Potential of the *retained* water and material, plus guided body
// kinetic energy. Exclude externally imposed work and discharged water.
double mechanical(const Buoyancy &b) {
    auto wet=b.tank();
    wet.hi.y=b.level();
    auto moment=[](Box box) {return volume(box)*(box.hi.y+box.lo.y)*.5;};
    double total=moment(wet)*b.rho;
    auto &part=b.stock().solid();
    for(auto [box,source]:part.fragments) {
        auto solid=part.body.pose().bounds(box);
        total+=moment(solid)*b.stock().definitions()[source].density;
        total-=moment(intersection(solid,wet))*b.rho;
    }
    return b.gravity*total+.5*b.kg()*b.speed()*b.speed();
}
void run(Trial t,unsigned repeat) {
    auto start=Clock::now();
    FloatTank lab;
    auto &b=lab.rig;
    double setup=us(start);
    for(auto p=t.prepare;*p;++p) lab.key(*p);
    for(int i=0;i<2400 && !b.resting();++i) lab.advance();
    check(b.resting());
    start=Clock::now();
    for(auto p=t.action;*p;++p) lab.key(*p);
    double edit=us(start);
    double initial=b.level(),kg=b.inventory().kg+b.spill().kg,j=b.inventory().joules+b.spill().joules;
    double errorKg=0,errorJ=0,errorH=0,speed=0,crest=initial,gain=0;
    double priorSpill=b.spillM3();
    int active=0,settled=b.resting()?0:-1;
    constexpr int n=1800;
    std::vector<double> times;
    times.reserve(n);
    for(int k=0;k<n;++k) {
        if(t.repeatDip && k && !(k%120)) lab.key('D');
        if(!b.resting()) ++active;
        double energy=mechanical(b);
        start=Clock::now();
        lab.advance();
        times.push_back(us(start));
        if(b.resting() && settled==-1) settled=k+1;
        speed=std::max(speed,std::abs(b.speed()));
        crest=std::max(crest,b.level());
        errorKg=std::max(errorKg,std::abs(b.inventory().kg+b.spill().kg-kg));
        errorJ=std::max(errorJ,std::abs(b.inventory().joules+b.spill().joules-j));
        errorH=std::max(errorH,std::abs(levelReference(b)-b.level()));
        gain=std::max(gain,mechanical(b)-energy);
    }
    check(errorKg<1e-8 && errorJ<1e-5 && errorH<1e-10 && gain<1e-6 && (t.repeatDip || b.resting()));
    auto bytes=lab.checkpoint();
    check(FloatTank::restore(bytes).checkpoint()==bytes);
    double measured=std::accumulate(times.begin(),times.end(),0.);
    std::sort(times.begin(),times.end());
    if(repeat) std::printf("%s,%u,%u,%d,%d,%d,%.6f,%.6f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,"
                           "%.6f,%.6f,%.3g,%.3g,%.3g,%.3g,%.9f,%zu,%.2f,%.2f,%.5f,%.2f,%.2f,%.2f\n",
        t.name,repeat,lab.ballast(),n,active,settled,b.kg(),b.m3(),b.spillM3(),initial,crest,b.level(),
        b.bottom(),b.draft(),b.displacedM3(),speed,b.liftN(),b.kg()*b.gravity,errorKg,errorJ,errorH,
        gain,b.spillM3()-priorSpill,bytes.size(),
        setup,edit,measured/n,times[n*95/100-1],times[n*99/100-1],times.back());
}
} // namespace
int main() {
    std::puts("case,repeat,plates,ticks,active_ticks,first_rest_tick,kg,pool_m3,spill_m3,initial_m,crest_m,"
              "level_m,bottom_m,draft_m,displaced_m3,peak_m_s,lift_n,weight_n,max_water_error_kg,"
              "max_sensible_error_j,max_level_error_m,max_step_gain_j,dynamic_spill_m3,save_bytes,setup_us,"
              "edit_us,mean_us,p95_us,p99_us,worst_us");
    constexpr Trial cases[]{
        {"rest","",""},{"release","","D"},{"one","","B"},{"two","B","B"},{"sink","BB","B"},
        {"refloat","BBB","X"},{"dry","","RRRRRRRRR"},{"refill","RRRRRRRRR","AAA"},
        {"overflow","AAAAAAAAA","AB"},{"repeat","","D",true}
    };
    for(unsigned r=0;r<=3;++r)
        for(auto t:cases) run(t,r);
}
