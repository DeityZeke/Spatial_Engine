// W5b. Use the exact gear profiles, controls and reservoirs of the playable lab.
#include "sluice_lab.hpp"
#include <chrono>
#include <cstdio>
#include <string_view>

namespace {
using namespace clearing;
void check(bool ok) {if(!ok) throw std::runtime_error("winch audit");}
void trial(const char *name,unsigned kit,int hz) {
    SluiceLab m(kit);
    auto &w=*m.shaft();
    auto &g=w.body();
    auto &a=g.ledger();
    auto &b=w.ledger();
    std::string_view id=name;
    if(id=="sealed") for(int i=0;i<3;++i) m.key('Q');
    if(id=="assist") for(int i=0;i<12;++i) m.key('D');
    if(id=="mirrored") m.key('R');
    if(id=="boost") for(int i=0;i<10;++i) m.key('E');
    auto start=w.liftThreshold();
    double moving=-1,top=-1,pin=-1,closed=-1,peak=0,error=0;
    for(int tick=0;tick<hz*6;++tick) {
        if(id=="brake" && (2*tick==hz || 2*tick==3*hz)) m.key('F');
        if(tick==2*hz) {
            if(id=="catch") {m.key('B');m.key('X');}
            if(id=="return") for(int i=0;i<50;++i) m.key('Q');
            if(id=="reverse") m.key('Z');
        }
        if(tick==4*hz && id=="catch") m.key('B');
        m.advance(1./hz);
        auto time=double(tick+1)/hz;
        if(moving<0 && g.speed()) moving=time;
        if(top<0 && g.lift()==.3) top=time;
        if(pin<0 && g.lift()==.1 && g.drive().stop) pin=time;
        if(closed<0 && moving>0 && !g.lift()) closed=time;
        peak=std::max(peak,std::abs(w.speed()));
        error=std::max(error,std::abs(g.residual())+std::abs(w.residual()));
        check(std::abs(g.water(0).kg+g.water(1).kg-1000)<1e-8 && error<1e-7);
    }
    std::printf("%s,%d,%u,%u",name,hz,w.winch().pinion,w.winch().gear);
    for(auto x:{w.winch().inputInertia,w.winch().outputInertia,w.winch().reflectedKg(),start,
                moving,top,pin,closed,peak,g.lift(),a.signedKg,b.suppliedJ,b.returnedJ,b.rackJ,
                b.brakeJ,b.impactJ,a.stopJ,a.frictionJ,a.headLossJ,w.kinetic(),error})
        std::printf(",%.12g",x);
    std::puts("");
}
void population(int repeat,int wake) {
    using Clock=std::chrono::steady_clock;
    auto seed=*SluiceLab(8).shaft();
    seed.setDrive(5.7);
    std::vector<WinchGate> gates(1000,seed);
    std::array<double,120> times{};
    double sum=0;
    unsigned intervals=0,slept=0;
    for(int i=0;i<120;++i) {
        auto t=Clock::now();
        if(i==30) for(int j=0;j<wake;++j) gates[j].setDrive(6);
        for(auto &gate:gates) {
            auto q=gate.advance();
            intervals+=q.intervals;
            slept+=q.retained;
        }
        times[i]=std::chrono::duration<double,std::micro>(Clock::now()-t).count();
        sum+=times[i];
    }
    auto start=times[30];
    std::sort(times.begin(),times.end());
    double error=0,work=0;
    for(auto &g:gates) {
        error=std::max(error,std::abs(g.residual())+std::abs(g.body().residual()));
        work+=g.ledger().suppliedJ;
    }
    check(error<1e-7 && (work>0)==bool(wake));
    if(repeat) std::printf("%d,1000,%d,%zu,%zu,%u,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        repeat,wake,gates.capacity()*sizeof(WinchGate),1000*seed.checkpoint().size(),intervals,slept,
        sum/120,start,times[59],times[113],times[118],times.back(),work,error);
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--population") {
        std::puts("repeat,count,wake,payload_B,save_B,intervals,held,mean_us,activation_us,median_us,p95_us,p99_us,max_us,work_J,max_error_J");
        for(int r=0;r<=5;++r) for(int n:{0,1,1000}) population(r,n);
        return 0;
    }
    if(argc!=1) return 2;
    std::puts("case,hz,input_teeth,output_teeth,input_J_kgm2,output_J_kgm2,reflected_kg,threshold_Nm,"
              "first_motion_s,top_s,pin_s,closed_s,peak_rad_s,end_lift_m,transfer_kg,input_J,return_J,rack_J,"
              "brake_J,shaft_stop_J,blade_stop_J,guide_J,head_J,spin_J,max_error_J");
    for(int hz:{60,240,960}) {
        trial("equal",7,hz);
        trial("assist",7,hz);
        for(auto name:{"lift","sealed","mirrored","boost","brake","catch","return","reverse"}) trial(name,8,hz);
        trial("seep",9,hz);
    }
}
