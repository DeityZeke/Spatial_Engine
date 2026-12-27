#include "peg_lab.hpp"
#include <chrono>
#include <cstdio>
#include <string_view>
#include <numbers>
using namespace clearing;
int main(int argc,char **argv) {
    bool cross=argc==2 && std::string_view(argv[1])=="--cross";
    if(argc!=1 && !cross) return 1;
    std::puts("shape,max_turn_rad,us_tick,input_turns,output_turns,input_rpm,output_rpm,push_ticks,longest_free_ticks,steps,max_depth_um,in_j,return_j,out_j,heat_j,normal_j,step_j,error_j,reverse_rpm,end_pushes");
    constexpr double tau=2*std::numbers::pi;
    for(double arc:{.003,.0015}) for(unsigned k=1;k<=(cross?9u:7u);++k) {
        PegLab lab(k,cross);
        auto &rig=lab.body();
        int active=0,freeTicks=0,longest=0,steps=0,ends=0;
        double depth=0,error=0;
        auto start=std::chrono::steady_clock::now();
        for(int tick=0;tick<360;++tick) {
            lab.advance(arc);
            auto q=rig.last();
            steps+=q.steps;
            ends+=q.endPushes;
            if(q.pushes) {++active;freeTicks=0;}
            else longest=std::max(longest,++freeTicks);
            depth=std::max(depth,q.depth);
            error=std::max(error,std::abs(rig.accepted().residual(rig.inertias())));
        }
        auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        auto s=rig.accepted();
        lab.key('R');
        for(int i=0;i<60;++i) lab.advance(arc);
        std::printf("%s,%.4f,%.3f,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%.6f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.3g,%.5f,%d\n",
            lab.apart()?"Wide":lab.name(),arc,us/360,s.angle.x/tau,s.angle.z/tau,s.speed.x*60/tau,s.speed.z*60/tau,
            active,longest,steps,depth*1e6,s.supplied,s.returned,s.useful,s.heat,s.contactLoss,s.stepLoss,error,
            rig.accepted().speed.z*60/tau,ends);
        std::fflush(stdout);
    }
}
