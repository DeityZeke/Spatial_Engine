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
void raceHistory(unsigned kit,unsigned slots,unsigned hz) {
    WheelLab lab(kit,{slots,slots?hz:240});
    auto &w=lab.body();
    auto &g=w.gate();
    double initial=g.energy(),arrived=0,energy=0,err=0,heat=0,mass=0,limit=0,peak=0;
    double closed=0,first=0,tail=0,tailWork=0,last=0,travel=0,low=.14,high=0;
    unsigned stops=0;
    // Resolve both gate and transport at the selected rate.
    for(unsigned i=0;i<24*hz;++i) {
        if(i==2*hz && kit==2) lab.key(' ');
        auto gap=g.lift();
        lab.advance(1./hz);
        auto &q=lab.step();
        auto &a=g.ledger();
        auto p=w.transit().water,l=w.tank(0),r=w.tank(1);
        double t=double(i+1)/hz;
        arrived+=std::abs(q.arrivedKg);
        energy+=q.headJ;
        peak=std::max(peak,p.kg);
        if(q.arrivedKg) {
            if(!first) first=t;
            last=t;
            if(!gap && !g.lift()) {
                tail+=std::abs(q.arrivedKg);
                tailWork+=q.shaftJ;
            }
        }
        if(gap && !g.lift()) {++stops;if(!closed) closed=t;}
        if(i>=2*hz && i<6*hz) {
            travel+=std::abs(gap-g.lift());
            high=std::max(high,g.lift());
            low=std::min(low,g.lift());
        }
        double stored=9.81*((l.kg*l.kg+r.kg*r.kg)/(2000*g.setup().area)+
            g.setup().bladeKg*g.lift()+g.drive().counterKg*(g.setup().travel-g.lift()))+
            .5*(g.setup().bladeKg+g.drive().counterKg)*g.speed()*g.speed()+w.storedInRace()+
            w.train().kinetic()+(w.linked()?0:w.kinetic());
        double external=a.externalJ-w.train().ledger().rackJ;
        double sink=a.frictionJ+a.stopJ+w.flowLoss()+w.mechanicalLoss()+(w.linked()?0:w.delivery());
        err=std::max({err,w.residual(),std::abs(initial+external-stored-sink),
                       std::abs(energy+w.transit().headJ-a.headLossJ)});
        heat=std::max(heat,std::abs(l.joules+r.joules+p.joules-1500*15*4180));
        mass=std::max({mass,std::abs(l.kg+r.kg+p.kg-1500),std::abs(arrived+p.kg-a.grossKg)});
        limit=std::max(limit,q.shaftJ-.5*w.paddles().intercept*q.headJ);
        if(!(err<1e-6 && mass<1e-7 && heat<.01 && limit<1e-8)) {
            std::fprintf(stderr,"kit %u slots %u hz %u t %g error %g mass %g heat %g limit %g\n",
                         kit,slots,hz,t,err,mass,heat,limit);
            audit(false);
        }
        if((i+1)%(hz/4) || (t>6 && t!=12 && t!=24)) continue;
        std::printf("%u,%u,%u,%u",kit,slots,hz,stops);
        for(auto x:{t,g.lift(),g.rate(),q.arrivedKg*hz,l.kg,r.kg,p.kg,peak,arrived,
                    first,closed,last,tail,tailWork,low,high,travel,w.speed(),q.torque,w.kinetic(),
                    a.headLossJ,w.transit().headJ,w.storedInRace(),energy,w.shaftWork(),w.delivery(),
                    w.flowLoss(),err,limit,mass,heat}) std::printf(",%.12g",x);
        std::puts("");
    }
}
void population(int kit,int count,int repeat,unsigned slots=0,bool compare=false) {
    using Clock=std::chrono::steady_clock;
    auto seed=WheelLab(kit,{slots}).body();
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
    if(repeat && compare) std::printf("%u,",slots);
    if(repeat) std::printf("%d,%d,%d,%zu,%zu,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        kit,count,repeat,owners.capacity()*sizeof(Waterwheel)+count*owners.front().channelBytes(),count*owners.front().checkpoint().size(),
        evaluations,sum/180,times[89],times[170],times[178],times.back(),work,err);
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--race") {
        std::puts("kit,slots,hz,closures,time_s,gap_m,gate_kg_s,wheel_kg_s,left_kg,right_kg,inflight_kg,peak_kg,received_kg,"
                  "first_s,closed_s,last_s,tail_kg,tail_work_J,min_gap_2_6_m,max_gap_2_6_m,travel_2_6_m,spin_rad_s,torque_Nm,spin_J,"
                  "drop_J,pending_jet_J,channel_J,arrived_J,shaft_J,delivery_J,loss_J,max_error_J,max_overdraw_J,max_mass_error_kg,max_heat_error_J");
        for(unsigned hz:{240,960}) for(unsigned k:{2,3,4,6,7,8})
            for(auto slots:{0u,hz/4,3*hz/4,3*hz/2}) raceHistory(k,slots,hz);
        return 0;
    }
    if(argc==2 && std::string_view(argv[1])=="--race-population") {
        std::puts("slots,kit,count,repeat,payload_B,save_B,evaluations,mean_us,median_us,p95_us,p99_us,max_us,delivery_J,max_error_J");
        for(int r=0;r<=3;++r) for(int n:{100,1000}) for(int k:{5,2,6})
            for(unsigned slots:{0,60,180,360}) population(k,n,r,slots,true);
        return 0;
    }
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
