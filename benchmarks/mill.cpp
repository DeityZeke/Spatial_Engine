#include "mill_lab.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
using namespace clearing;

int main() {
    std::puts("kit,locked,wind_from,turn_wind,arc,head_I,output_axis_I,heading_8_deg,output_8_J,heading_16_deg,spin_rev,output_rev,spin_rpm,output_rpm,spin_air_J,yaw_air_J,spin_contact_J,yaw_contact_J,output_contact_J,positive_rev,negative_rev,load_J,brake_J,heat_J,contact_loss_J,step_loss_J,max_depth_m,max_residual_J,track_travel_m,roll_rev,roll_rpm,us_per_tick");
    constexpr double tau=2*std::numbers::pi;
    for(double arc:{.003,.0015}) for(int turn:{0,1}) for(int trial=1;trial<=10;++trial) {
        int kit=trial==10?2:trial;
        MillLab lab(kit);
        if(trial==10) lab.key('J'); // identical initial misalignment, steering locked
        int from=lab.heading();
        auto &rig=lab.body();
        Vec driven{},contact{};
        double yaw=0,work=0,positive=0,negative=0,brake=0,error=0,depth=0;
        auto start=std::chrono::steady_clock::now();
        for(int i=0;i<960;++i) {
            if(i==480) {
                yaw=rig.accepted().angle.y*360/tau;
                work=rig.accepted().useful;
                if(turn) for(int j=0;j<6;++j) lab.key('Q');
            }
            lab.advance(arc);
            auto q=rig.last();
            driven=driven+q.driveWork;
            contact=contact+q.contactWork;
            positive+=q.output.positiveRadians;
            negative+=q.output.negativeRadians;
            brake+=q.output.brakeHeat;
            depth=std::max(depth,q.depth);
            error=std::max(error,std::abs(rig.accepted().residual(rig.inertias())));
        }
        auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        auto s=rig.accepted();
        auto &wheel=*rig.geometry().back().wheel;
        std::printf("%d,%d,%d,%d,%.4f",kit,int(lab.settings().lockCarrier),from,turn,arc);
        for(double n:{rig.inertias().y,rig.inertias().z,yaw,work,s.angle.y*360/tau,s.angle.x/tau,s.angle.z/tau,
                      s.speed.x*60/tau,s.speed.z*60/tau,driven.x,driven.y,contact.x,contact.y,contact.z,
                      positive/tau,negative/tau,s.useful,brake,s.heat,s.contactLoss,s.stepLoss,depth,error,
                      (positive+negative)*wheel.orbit,wheel.roll(s.angle.z)/tau,wheel.roll(s.speed.z)*60/tau,us/960})
            std::printf(",%.9g",n);
        std::puts("");
        std::fflush(stdout);
    }
}
