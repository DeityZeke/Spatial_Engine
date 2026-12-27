#include "gear_lab.hpp"
#include "tooth_contact.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>

using namespace spatial::mechanics;
namespace {
void run(int kit,const char *name,ContactSetup setup,PairInputs u,bool masks,int frames=180) {
    auto pair=clearing::GearLab(kit).body();
    pair.set(0,u);
    ToothContact test(pair,setup);
    double peak=0,peakGap=0,gap=0,transfer=0,peakForce=0,phase=0;
    double initial=test.accepted().motion.angleB;
    int first=-1;
    unsigned tests=0,active=0,steps=0,both=0;
    auto start=std::chrono::steady_clock::now();
    for(int f=0;f<frames;++f) {
        test.advance(u,1./60,masks);
        auto d=test.last();
        auto motion=test.accepted().motion;
        phase=std::max(phase,std::abs(motion.angleB-initial-pair.speedRatio()*motion.a.radians));
        if(d.impulses && first<0) first=f+1;
        peak=std::max(peak,d.maxDepth);
        tests+=d.tested;
        active+=d.impulses;
        steps+=d.steps;
        both+=d.simultaneous;
        transfer+=d.workB;
        peakForce=std::max(peakForce,d.normalImpulse*60);
        if(active) gap=d.impulses?0:gap+1./60;
        peakGap=std::max(gap,peakGap);
    }
    auto elapsed=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
    auto s=test.accepted();
    auto &p=s.motion;
    auto ideal=pair.sample(frames/60.);
    double rpm=30/std::numbers::pi;
    double residual=s.residual(test.shapeA().rotor.inertia,test.shapeB().rotor.inertia);
    std::printf("%d,%s,%d,%.3f,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.5f,%.4g,%u,%u,%u,%u,%.4f,%.5f,%.4f,%d,%.6f,%.3f\n",
        kit,name,int(masks),frames/60.,ideal.a.omega*rpm,ideal.speedB*rpm,p.a.omega*rpm,p.speedB*rpm,
        p.a.supplied,p.a.useful,transfer,p.engagementHeat,s.stepLoss,residual,steps,tests,active,both,
        peakGap,peak*1e6,peakForce,first,phase,elapsed/frames);
}
}
int main() {
    std::puts("kit,case,mask,seconds,ideal_A_rpm,ideal_B_rpm,A_rpm,B_rpm,supply_J,output_J,mesh_B_J,normal_loss_J,step_loss_J,balance_J,steps,SAT_tests,active_steps,competing_steps,longest_free_after_first_push_s,peak_overlap_um,peak_tick_mean_N,first_push_tick,max_phase_rad,us_per_tick");
    for(int kit:{1,2,3}) {
        PairInputs load{{6},{0,0,2}};
        run(kit,"loaded",{},load,true);
        run(kit,"loaded",{},load,false);
        unsigned bit=1u<<(clearing::GearLab(kit).body().driver().teeth-1);
        run(kit,"missing",{0,bit},load,true);
        run(kit,"double_gap",{0,bit|(bit>>1)},load,true);
        run(kit,"offset",{.003,{}},load,true);
        run(kit,"clear",{.05,{}},load,true);
        run(kit,"stall",{},{{6},{0,0,12}},true);
        run(kit,"fast",{},{{48},{0,0,3}},true,120);
    }
}
