#include "train_lab.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>

using namespace spatial::mechanics;
namespace {
void run(unsigned kit,const char *name,unsigned cut,bool adaptive,bool brake=false,bool slide=false) {
    auto train=clearing::TrainLab(kit,cut).body();
    TrainInputs u{6,2,brake?20.:0.};
    double peak=0,balance=0,momentum=0,phase=0;
    unsigned coupled=0,held[2]{},steps=0,tests=0;
    double ratio=18./train.recipe().gears[1].teeth;
    auto initial=train.accepted().angle;
    auto inertia=train.inertias();
    auto start=std::chrono::steady_clock::now();
    train.setAdaptive(adaptive);
    for(int i=0;i<360;++i) {
        if(slide && i==120) train.insert(false);
        double prev=train.accepted().speed.y;
        train.advance(u,1./60);
        auto s=train.accepted();
        auto q=train.last();
        coupled+=q.coupled;
        steps+=q.steps;
        momentum=std::max(momentum,std::abs(inertia.y*(s.speed.y-prev)-q.middleA-q.middleC));
        balance=std::max(balance,std::abs(s.residual(inertia)));
        auto travel=s.angle-initial;
        phase=std::max({phase,std::abs(travel.y+ratio*travel.x),std::abs(travel.z+travel.y/ratio)});
        for(int j:{0,1}) {
            held[j]+=q.held[j];
            tests+=q.mesh[j].tested;
            peak=std::max(peak,q.mesh[j].maxDepth);
        }
    }
    auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/360;
    auto s=train.accepted();
    double rpm=30/std::numbers::pi;
    // Ideal reference only applies to a continuously engaged, intact train.
    double ideal=4*6/(inertia.x+inertia.y*ratio*ratio+inertia.z)*rpm;
    double reverse=0;
    if(cut==1) {
        for(int i=0;i<60;++i) train.advance({-6,2,0},1./60);
        reverse=train.accepted().speed.z*rpm;
    }
    std::printf("%u,%s,%u,%.5f,%.5f,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%.6f,%.6f,%.5g,%.5g,%.6f,%u,%u,%u,%u,%u,%.3f,%.4f\n",
                train.recipe().gears[1].teeth,name,unsigned(adaptive),!cut && !slide && !brake?ideal:0.,
                s.speed.x*rpm,s.speed.y*rpm,s.speed.z*rpm,reverse,s.supplied,s.useful,s.brakeHeat,
                s.normalLoss,s.stepLoss,balance,momentum,phase,steps,coupled,held[0],held[1],tests,peak*1e6,us);
}
}
int main() {
    std::puts("middle,case,adaptive,ideal_intact_C_rpm,A_rpm,B_rpm,C_rpm,reverse_C_rpm,supply_J,useful_J,brake_J,normal_J,step_J,max_balance_J,max_B_impulse_error_Nms,max_phase_rad,steps,both_active,held_AB,held_BC,polygon_tests,sampled_depth_um,us_per_tick");
    for(int k:{1,2,3}) for(bool retain:{false,true}) {
        run(k,"intact",0,retain);
        run(k,"cut_B",1,retain);
        run(k,"cut_C",2,retain);
        run(k,"braked",0,retain,true);
        run(k,"slide",0,retain,false,true);
    }
}
