#include "wheel_lab.hpp"
#include <chrono>
#include <cstdio>
#include <string_view>

namespace {
using namespace clearing;
void audit(bool ok) {if(!ok) throw std::runtime_error("wheel benchmark audit");}
void history(const char *name,unsigned kit,int hz) {
    WheelLab lab(kit);
    auto &w=lab.body();
    auto &g=w.gate();
    double error=0,peak=0,mass=0,limit=0,heat=0;
    unsigned evaluations=0,intervals=0;
    std::string_view test=name;
    for(int i=0;i<48*hz;++i) {
        if(i==2*hz) {
            if(test=="swap") lab.key('R');
            if(test=="cut") lab.key(' ');
            if(test=="release") lab.key('F');
            if(test=="unweight") for(int k=0;k<12;++k) lab.key('A');
        }
        lab.advance(1./hz);
        auto &q=lab.step();
        auto &a=g.ledger();
        error=std::max(error,w.residual());
        limit=std::max(limit,q.shaftJ-.5*w.paddles().intercept*q.headJ);
        peak=std::max(peak,std::abs(w.speed()));
        mass=std::max(mass,std::abs(g.water(0).kg+g.water(1).kg-1500));
        heat=std::max(heat,std::abs(g.water(0).joules+g.water(1).joules-1500*15*WaterPool::specificHeat));
        evaluations+=q.evaluations;
        intervals+=q.intervals;
        audit(error<1e-6 && mass<1e-7 && heat<.01 && limit<1e-8);
        int n=i+1;
        if(n!=hz/4 && n!=hz && n!=3*hz && n!=6*hz && n!=12*hz && n!=24*hz && n!=48*hz) continue;
        std::printf("%s,%d,%d,%u,%u",name,kit,hz,intervals,evaluations);
        for(auto x:{g.seconds(),g.lift(),g.level(0)-g.level(1),g.rate(),a.signedKg,a.grossKg,w.angle(),
                    w.speed(),peak,q.torque,q.shaftJ/q.seconds,q.loadJ/q.seconds,a.headLossJ,w.supplied(),
                    w.returned(),w.flowLoss(),w.kinetic(),w.delivery(),w.mechanicalLoss(),a.frictionJ,a.stopJ,
                    a.externalJ,error,limit,mass,heat}) std::printf(",%.12g",x);
        std::puts("");
    }
}
void population(int kit,int count,int repeat) {
    using Clock=std::chrono::steady_clock;
    auto seed=WheelLab(kit).body();
    std::vector<Waterwheel> owners(count,seed);
    std::array<double,180> times{};
    double sum=0,work=0,err=0;
    unsigned evaluations=0;
    for(auto &x:times) {
        auto t=Clock::now();
        for(auto &w:owners) evaluations+=w.advance().evaluations;
        x=std::chrono::duration<double,std::micro>(Clock::now()-t).count();
        sum+=x;
    }
    for(auto &w:owners) {
        work+=w.delivery();
        err=std::max(err,w.residual());
    }
    audit(err<1e-7);
    std::sort(times.begin(),times.end());
    if(repeat) std::printf("%d,%d,%d,%zu,%zu,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        kit,count,repeat,owners.capacity()*sizeof(Waterwheel),count*seed.checkpoint().size(),
        evaluations,sum/180,times[89],times[170],times[178],times.back(),work,err);
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--population") {
        std::puts("kit,count,repeat,payload_B,save_B,evaluations,mean_us,median_us,p95_us,p99_us,max_us,delivery_J,max_error_J");
        for(int r=0;r<=3;++r) for(int n:{100,1000}) for(int k:{5,3,2,6,7}) population(k,n,r);
        return 0;
    }
    if(argc!=1) return 2;
    std::puts("case,kit,hz,intervals,evaluations,time_s,gap_m,head_m,rate_kg_s,net_kg,gross_kg,angle_rad,"
              "spin_rad_s,peak_rad_s,torque_Nm,shaft_W,delivery_W,drop_J,supplied_J,returned_J,flow_loss_J,spin_J,"
              "delivery_J,shaft_loss_J,guide_J,gate_stop_J,gate_input_J,max_error_J,max_overdraw_J,max_mass_error_kg,max_heat_error_J");
    for(int hz:{60,240,960}) {
        int k=1;
        for(auto name:{"free","load","stall","reverse","shut","start","open","balanced","light"}) history(name,k++,hz);
        history("swap",2,hz);
        history("cut",2,hz);
        history("release",3,hz);
        history("unweight",6,hz);
    }
}
