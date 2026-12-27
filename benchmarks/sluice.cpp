// W5a. Identical inventory and event histories at three clock rates.
#include "sluice.hpp"
#include <chrono>
#include <cstdio>
#include <string_view>

using namespace spatial;
namespace {
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool ok) {
    if(!ok) throw std::runtime_error("sluice benchmark audit failed");
}
struct Sample {double y,left;};
constexpr int seconds=6;
using Track=std::array<Sample,seconds*60>;
Track history(std::string_view name,Sluice gate,int hz,const Track *fine) {
    Track path{};
    double mass=gate.water(0).kg+gate.water(1).kg;
    double heat=gate.water(0).joules+gate.water(1).joules;
    double startN=gate.normal(),move=-1,hit=-1,rest=-1,maxRate=0;
    double residual=0,kgError=0,heatError=0,deltaLift=0,deltaKg=0;
    unsigned steps=0,impacts=0,held=0;
    for(int i=0;i<seconds*hz;++i) {
        if(name=="release" && i==hz) gate.configure({10});
        if(name=="swap_close" && i==hz) gate.swap();
        if(name=="swap_close" && i==hz*3/2) gate.configure({10});
        auto q=gate.advance(1./hz);
        steps+=q.intervals;
        impacts+=q.impacts;
        held+=q.retained;
        if(gate.speed() && move<0) move=gate.seconds();
        if(q.impacts && hit<0) hit=gate.seconds();
        if(gate.resting() && rest<0) rest=gate.seconds();
        maxRate=std::max(maxRate,std::abs(gate.rate()));
        residual=std::max(residual,std::abs(gate.residual()));
        kgError=std::max(kgError,std::abs(gate.water(0).kg+gate.water(1).kg-mass));
        heatError=std::max(heatError,std::abs(gate.water(0).joules+gate.water(1).joules-heat));
        if((i+1)%(hz/60)) continue;
        auto j=i/(hz/60);
        path[j]={gate.lift(),gate.water(0).kg};
        if(fine) {
            deltaLift=std::max(deltaLift,std::abs((*fine)[j].y-gate.lift()));
            deltaKg=std::max(deltaKg,std::abs((*fine)[j].left-gate.water(0).kg));
        }
    }
    check(residual<1e-7 && kgError<1e-8 && heatError<1e-4);
    auto &q=gate.ledger();
    std::printf("%s,%d,%u,%u,%u",name.data(),hz,steps,impacts,held);
    for(double x:{startN,move,hit,rest,gate.lift(),gate.water(0).kg,maxRate,q.signedKg,
                  q.grossKg,q.externalJ,q.frictionJ,q.stopJ,q.headLossJ,residual,kgError,
                  heatError,deltaLift,deltaKg})
        std::printf(",%.12g",x);
    std::puts("");
    return path;
}
void trials() {
    std::puts("trial,hz,intervals,impacts,skipped,initial_N,first_motion_s,first_impact_s,"
              "first_rest_s,end_lift_m,end_left_kg,peak_kg_s,signed_kg,gross_kg,external_J,"
              "friction_J,stop_J,head_loss_J,max_residual_J,max_mass_error_kg,max_heat_error_J,"
              "max_lift_delta_from_960_m,max_left_delta_from_960_kg");
    auto run=[](const char *name,Sluice a) {
        auto fine=history(name,a,960,nullptr);
        for(int hz:{60,240}) history(name,a,hz,&fine);
    };
    SluiceSetup smooth;
    smooth.right={400,400*WaterPool::specificHeat*15};
    smooth.grip=smooth.slide=0;
    run("smooth",Sluice(smooth));
    run("lift",Sluice{});
    run("held",Sluice({},{27}));
    run("seep",Sluice({},{27},.02));
    run("pin",Sluice({},{10,0,.1},.3));
    run("release",Sluice({},{10,0,.1},.3));
    run("reverse",Sluice({{200,200*WaterPool::specificHeat*15},{800,800*WaterPool::specificHeat*15}}));
    run("swap_close",Sluice{});
    run("dry",Sluice({{},{}}));
}

void population(const char *name,int count,Sluice initial,int scheduled,int repeat) {
    auto start=Clock::now();
    std::vector<Sluice> gates(count,initial);
    double setup=us(start);
    constexpr double dt=1./60;
    std::array<double,120> time{};
    double elapsed=0,residual=0;
    unsigned held=0,steps=0;
    for(int tick=0;tick<120;++tick) {
        start=Clock::now();
        if(tick==30) for(int i=0;i<scheduled;++i) gates[i].configure({28});
        for(auto &gate:gates) {
            auto q=gate.advance(dt);
            held+=q.retained;
            steps+=q.intervals;
        }
        time[tick]=us(start);
        elapsed+=time[tick];
    }
    double wake=time[30];
    std::sort(time.begin(),time.end());
    start=Clock::now();
    size_t bytes=0;
    for(auto &gate:gates) bytes+=gate.checkpoint().size();
    double save=us(start);
    double moved=0;
    for(auto &gate:gates) {
        residual=std::max(residual,std::abs(gate.residual()));
        moved+=gate.ledger().grossKg;
    }
    check(residual<1e-7 && ((moved>0)==(scheduled!=0)));
    if(!repeat) return;
    std::printf("%s,%d,%d,%d,%zu,%zu,%u,%u",name,count,scheduled,repeat,
                gates.capacity()*sizeof(Sluice),bytes,steps,held);
    for(double x:{setup,elapsed/120,wake,time[59],time[113],time[118],time.back(),save,moved,residual})
        std::printf(",%.10g",x);
    std::puts("");
}
}

int main(int argc,char **argv) {
    if(argc==1) {trials();return 0;}
    if(argc!=2 || std::string_view(argv[1])!="--population") return 2;
    std::puts("case,count,changed,repeat,owner_B,save_B,intervals,skipped,setup_us,mean_us,"
              "activation_tick_us,median_us,p95_us,p99_us,max_us,save_us,gross_kg,max_residual_J");
    for(int repeat=0;repeat<=5;++repeat) for(int n:{1,100,1000}) {
        Sluice held({},{27});
        population("held",n,held,0,repeat);
        if(n>1) population("one_wake",n,held,1,repeat);
        population("all_wake",n,held,n,repeat);
    }
}
