#include "allocation_meter.hpp"
#include "combustion_air.hpp"
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace spatial;
namespace {
using C=CombustionAir::Coverage;
using E=CombustionAir::Execution;
using Clock=std::chrono::steady_clock;
constexpr double rate=4.5/3600;
constexpr int steps=96;
struct Case {
    std::string_view name;
    int count,spacing;
    bool clean=false,restart=false,dense=false;
    Vec pos(int i) const {
        if(dense) return {3.25,.25,3.25};
        return {4.25+spacing*(i%5),.25,4.25+spacing*(i/5)};
    }
};
constexpr Case cases[]={{"clean",1,0,true},{"spread",20,8},{"joined",20,2},
                         {"restart",20,8,false,true},{"dense",1,0,false,false,true}};
struct Method {const char *name; E mode; C coverage; TransportOptions options{};};
constexpr Method methods[]={{"indexed",E::indexed,C::dense},{"combined",E::equivalent,C::dense},
                            {"packed-eager",E::equivalent,C::sparseEager},{"packed",E::equivalent,C::sparse}};

// Compare scheduling separately. Shifting renewal changes the sampled
// forcing, so the synchronous run needs local error measurements too.
constexpr Method scheduling[]={{"reference",E::indexed,C::dense},{"combined",E::equivalent,C::dense},
    {"distributed",E::equivalent,C::dense,{true,true,false}},
    {"synchronous",E::equivalent,C::dense,{true,true,true}}};

struct Trial {
    Case c;
    CombustionAir a;
    double heat{},soot{},missing{},errJ{},errG{},errO{};
    Trial(Case config,Method m,bool profile):c(config),
        a(c.dense?6:48,4,{{},c.dense?Vec{6,4,6}:Vec{48,4,48}},SharedAir::Resolution::fine,
          profile,m.mode,8,262144,ThermalFlow::Solver::separable,m.coverage,m.options) {
        for(int i=0;i<c.count;++i) {
            FuelProperties fuel;
            if(c.clean) fuel.sootKg=0;
            a.light(c.pos(i),c.dense?.5:5e-6,rate,FuelCharge(fuel));
        }
        for(int i=0;i<(c.dense?4000:1);++i) {
            if(i==400) a.enable(0,false);
            audit(a.advance(0));
        }
    }
    void interrupt(int i) {
        if(c.restart && i==12) for(int j=0;j<c.count;j+=4) a.light(c.pos(j),.0002,rate);
    }
    void audit(const CombustionAir::Work &w) {
        heat+=w.used.airJ-w.air.exported.joules;
        soot+=1000*w.used.sootKg-w.air.exported.smoke;
        missing+=w.used.oxygenKg/FuelCharge::oxygenKgPerM3-w.exportedDeficit;
        auto v=a.air().inventory();
        auto check=[](double &peak,double diff,double limit) {
            if(!(std::abs(diff)<limit)) throw std::runtime_error("Inventory mismatch");
            peak=std::max(peak,std::abs(diff));
        };
        check(errJ,heat-v.joules,.01);
        check(errG,soot-v.smoke,1e-7);
        check(errO,missing-a.deficit(),1e-7);
    }
};

void measure(Case c,Method m,int repeat,bool profile) {
    auto baseline=allocation::live;
    Trial t(c,m,profile);
    std::array<double,steps> times{};
    size_t pressure=0,rows=0,covered=0,defer=0,settle=0,gas=0,oxygen=0,seeds=0,plans=0,bytes=0;
    double sum=0,early=0,build=0,settlement=0;
    size_t firstGas=0,firstPlan=0;
    allocation::peak=allocation::live;
    auto calls=allocation::calls;
    for(int i=0;i<steps;++i) {
        t.interrupt(i);
        auto begin=Clock::now();
        auto w=t.a.advance(0);
        times[i]=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
        sum+=times[i];
        if(i<24) early+=times[i];
        if(i==7) {
            firstGas=t.a.air().records();
            firstPlan=w.air.planBytes;
        }
        t.audit(w);
        auto &s=w.air;
        pressure+=s.cells;
        rows+=s.sparseRows;
        covered+=s.sparseTiles;
        defer+=s.deferredTiles;
        settle+=s.settledTiles;
        seeds+=s.newGas;
        gas+=s.gasPublished;
        oxygen+=w.oxygenPublished;
        plans+=s.planned;
        bytes=std::max(bytes,s.planBytes);
        build+=s.planUs;
        settlement+=s.settleUs;
    }
    auto peak=allocation::peak-baseline,allocs=allocation::calls-calls;
    std::sort(times.begin(),times.end());
    if(m.coverage==C::sparse && !c.dense && !(rows && seeds && defer)) throw std::runtime_error("Missing sparse work");
    std::cout<<c.name<<','<<m.name<<','<<repeat<<','<<profile<<','<<sum/steps<<','<<times[steps/2]
             <<','<<times[91]<<','<<times.back()<<','<<peak<<','<<allocs<<','<<pressure<<','<<plans
             <<','<<rows<<','<<covered<<','<<defer<<','<<settle<<','<<gas<<','<<oxygen<<','<<seeds
             <<','<<bytes<<','<<build<<','<<settlement<<','<<t.a.air().records()<<','<<t.a.oxygenRecords()
             <<','<<t.heat<<','<<t.soot<<','<<t.missing<<','<<t.errJ<<','<<t.errG<<','<<t.errO<<','<<early/24<<','<<firstGas<<','<<firstPlan<<'\n';
}

// Untimed local comparisons. Check all projected and retained cells in
// the bounding box around the array, including the gaps between sources.
void verify(Case c,bool schedule) {
    auto modes=schedule?scheduling:methods;
    Trial ref(c,modes[0],false),old(c,modes[1],false),eager(c,modes[2],false),test(c,modes[3],false);
    auto &exact=schedule?old.a:test.a;
    for(int i=0;i<steps;++i) {
        for(auto t:{&ref,&old,&eager,&test}) {
            t->interrupt(i);
            t->audit(t->a.advance(0));
        }
        if(exact.air().inventory()!=eager.a.air().inventory() || exact.deficit()!=eager.a.deficit() ||
           exact.air().records()!=eager.a.air().records() || exact.oxygenRecords()!=eager.a.oxygenRecords())
            throw std::runtime_error("Publication mismatch");
        if((i+1)%8 && i!=0 && i!=12) continue;
        auto high=c.pos(c.count-1)+Vec{3.,0,3.};
        double temp[2]{},soot[2]{},oxygen[2]{},flux[2]{};
        for(double z=.25;z<high.z;z+=.5) for(double y=.25;y<4;y+=.5) for(double x=.25;x<high.x;x+=.5) {
            Vec p{x,y,z};
            auto g=test.a.air().at(p);
            double o=test.a.oxygen(p);
            if(exact.air().at(p)!=eager.a.air().at(p) || exact.oxygen(p)!=eager.a.oxygen(p)) throw std::runtime_error("Local mismatch");
            for(int j=0;j<2;++j) {
                auto &a=j?old.a:ref.a;
                auto h=a.air().at(p);
                temp[j]=std::max(temp[j],std::abs(h.joules-g.joules)/(.125*AirField::capacity));
                soot[j]=std::max(soot[j],std::abs(h.smoke-g.smoke)/.125);
                oxygen[j]=std::max(oxygen[j],std::abs(a.oxygen(p)-o));
                Vec face=p+Vec{0,.25,0};
                flux[j]=std::max(flux[j],std::abs(a.air().flux(face,1)-test.a.air().flux(face,1)));
            }
        }
        for(int j=0;j<2;++j)
            std::cout<<c.name<<','<<i+1<<','<<modes[j].name<<','<<temp[j]<<','<<soot[j]<<','<<oxygen[j]
                     <<','<<flux[j]<<','<<test.a.air().records()<<','<<old.a.air().records()<<'\n';
    }
}
}

int main(int argc,char **argv) try {
    std::cout<<std::setprecision(12);
    std::string_view arg=argc==2?argv[1]:"";
    bool schedule=arg=="schedule" || arg=="verify-schedule";
    if(arg=="verify" || arg=="verify-schedule") {
        std::cout<<"case,tick,control,max_K,max_g_m3,max_O2,max_up_m3s,"
                 <<(schedule?"sync_records":"packed_records")<<",combined_records\n";
        for(auto c:cases) if(!schedule || c.count>1) verify(c,schedule);
    } else if(argc==1 || arg=="schedule") {
        std::cout<<"case,method,repeat,profile,mean_us,p50_us,p95_us,max_us,peak_bytes,allocations,pressure_tiles,"
                   "plans,packed_rows,packed_tiles,deferred,settled,gas_writes,O2_writes,gas_seeds,max_plan_bytes,"
                   "plan_us,settle_us,gas_records,O2_records,heat_J,soot_g,missing_m3,error_J,error_g,error_m3,early_us,gas_at_8,plan_bytes_at_8\n";
        auto modes=schedule?scheduling:methods;
        for(int r=1;r<=4;++r) for(auto c:cases) if(!schedule || c.count>1)
            for(int j=0;j<4;++j) measure(c,modes[(j+r-1)%4],r,r==4);
    } else return 2;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
