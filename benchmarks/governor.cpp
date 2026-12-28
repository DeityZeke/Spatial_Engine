#include "wheel_lab.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <string_view>

namespace {
using namespace clearing;
using Clock=std::chrono::steady_clock;
constexpr double rpm=30/std::numbers::pi;
struct Case {const char *name; unsigned kit;};
constexpr Case trials[]={{"open",2},{"fixed",0},{"rack",7},{"governed",10},{"free",11},
                        {"heavy",12},{"steep",13},{"rough",14},{"high",15},{"soft",16},
                        {"pinned",17},{"reverse",18},{"raise",10},{"unload",10},
                        {"brake",10},{"shut",10},{"jam",10}};
void audit(bool ok) {if(!ok) throw std::runtime_error("governor audit");}
Waterwheel fixture(unsigned kit,Race c) {
    if(kit) return WheelLab(kit,c).body();
    auto s=WheelLab(10).body().gate().setup();
    Waterwheel w(Sluice(s,{20},.08),{},false,Winch{20,20,.32/std::numbers::pi},c);
    w.resist(9,0);
    return w;
}
void intervene(Waterwheel &w,std::string_view name,bool on) {
    if(name=="raise") w.resist(on?18:9,0);
    if(name=="unload") w.resist(on?0:9,0);
    if(name=="brake") w.resist(9,on?70:0);
    if(name=="shut") w.configure({22,on?-250.:0.});
    if(name=="jam") w.obstruct(on);
}
void trace(Case trial,unsigned hz,unsigned slots,JetSolve method) {
    auto w=fixture(trial.kit,{slots,slots?hz:240});
    auto &g=w.gate();
    auto &a=g.ledger();
    double start=g.energy(),maxError=0,minGap=.14,maxRPM=0,travel=0,maxMass=0,maxHeat=0;
    double arrived=0,receivedJ=0,openingWork=0;
    unsigned closed=0,reg=0,jets=0;
    for(unsigned i=0;i<36*hz;++i) {
        if(i==3*hz || i==5*hz) intervene(w,trial.name,i==3*hz);
        double gap=g.lift();
        auto q=w.advance(1./hz,method);
        arrived+=std::abs(q.arrivedKg);
        receivedJ+=q.headJ;
        jets+=q.evaluations;
        reg+=q.governorTrials;
        openingWork+=(g.lift()-gap)*g.drive().force;
        auto l=w.tank(0),r=w.tank(1),p=w.transit().water;
        auto left=std::abs(l.kg+r.kg+p.kg-1500);
        maxMass=std::max({maxMass,left,std::abs(arrived+p.kg-a.grossKg)});
        maxHeat=std::max(maxHeat,std::abs((l.joules+r.joules+p.joules)-1500*15*4180));
        double stored=9.81*((l.kg*l.kg+r.kg*r.kg)/3000+20*g.lift()+g.drive().counterKg*(.14-g.lift()))+
            .5*(20+g.drive().counterKg)*g.speed()*g.speed()+w.storedInRace()+w.train().kinetic()+
            (w.linked()?0:w.kinetic())+w.springEnergy();
        double sink=a.frictionJ+a.stopJ+w.mechanicalLoss()+w.flowLoss()+(w.linked()?0:w.delivery());
        maxError=std::max({maxError,w.residual(),std::abs(start+openingWork-stored-sink),
                           std::abs(receivedJ+w.transit().headJ-a.headLossJ)});
        audit(maxMass<1e-7 && maxHeat<.001 && maxError<1e-6 && q.shaftJ<=.34*q.headJ+1e-8);
        maxRPM=std::max(maxRPM,std::abs(w.speed())*rpm);
        minGap=std::min(minGap,g.lift());
        travel+=std::abs(gap-g.lift());
        if(gap && !g.lift()) ++closed;
        if((i+1)%(hz/2) || (i>=8*hz && (i+1)%(4*hz))) continue;
        std::printf("%s,%u,%u,%s,%u,%u,%u",trial.name,hz,slots,
                    method==JetSolve::iterate?"iterate":"linear",closed,reg,jets);
        for(double x:{g.seconds(),g.lift(),minGap,travel,w.angle()/(2*std::numbers::pi),w.speed()*rpm,maxRPM,
                      w.governed()?w.radiusAt(g.lift()):0.,w.inertia(),g.rate(),q.arrivedKg*hz,arrived,p.kg,
                      q.torque,openingWork,a.headLossJ,receivedJ,w.transit().headJ,w.storedInRace(),
                      w.kinetic(),w.springEnergy(),w.governorWork(),w.delivery(),w.shaftWork(),
                      w.flowLoss(),w.mechanicalLoss()+a.stopJ+a.frictionJ,maxError,maxMass,maxHeat})
            std::printf(",%.12g",x);
        std::puts("");
    }
}
void population(unsigned kit,unsigned n,unsigned run,JetSolve method) {
    std::vector<Waterwheel> owners(n,fixture(kit,{180}));
    std::array<double,480> times{};
    double sum=0,delivery=0,maxError=0;
    size_t bytes=0;
    unsigned reg=0,jets=0;
    for(unsigned i=0;i<times.size();++i) {
        auto start=Clock::now();
        for(auto &w:owners) {
            if(i==180 || i==300) intervene(w,"unload",i==180);
            auto q=w.advance(1./60,method);
            reg+=q.governorTrials;
            jets+=q.evaluations;
        }
        times[i]=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        sum+=times[i];
    }
    for(auto &w:owners) {
        bytes+=sizeof(w)+w.channelBytes();
        maxError=std::max(maxError,w.residual());
        delivery+=w.delivery();
    }
    audit(maxError<1e-6);
    std::sort(times.begin(),times.end());
    if(run) std::printf("%u,%u,%u,%s,%zu,%u,%u,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g\n",
        kit,n,run,method==JetSolve::iterate?"iterate":"linear",bytes,reg,jets,
        sum/480,times[239],times[455],times[475],times.back(),delivery,maxError);
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--population") {
        std::puts("kit,count,repeat,jet,payload_B,reg_trials,jet_trials,mean_us,median_us,p95_us,p99_us,max_us,delivery_J,max_error_J");
        for(unsigned r=0;r<=3;++r) for(unsigned n:{100,1000}) for(unsigned kit:{2,10})
            for(auto method:{JetSolve::iterate,JetSolve::linear}) population(kit,n,r,method);
        return 0;
    }
    if(argc!=1) return 2;
    std::puts("trial,hz,slots,jet,closures,reg_trials,jet_trials,time_s,gap_m,min_gap_m,travel_m,turns,rpm,peak_rpm,"
              "radius_m,inertia,gate_kg_s,wheel_kg_s,received_kg,transit_kg,torque_Nm,hand_J,drop_J,received_J,"
              "pending_jet_J,channel_J,spin_J,spring_J,governor_J,delivery_J,shaft_J,flow_loss_J,mechanical_loss_J,"
              "max_error_J,max_mass_error_kg,max_heat_error_J");
    for(auto trial:trials) for(unsigned hz:{240,960}) {
        trace(trial,hz,3*hz/4,JetSolve::iterate);
        if(hz==240) trace(trial,hz,3*hz/4,JetSolve::linear);
        if(trial.kit==10 && std::string_view(trial.name)=="governed")
            for(auto delay:{0u,hz/4,3*hz/2}) trace(trial,hz,delay,JetSolve::iterate);
    }
}
