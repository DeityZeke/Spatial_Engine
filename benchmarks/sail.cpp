#include "peg_lab.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <string_view>
using namespace clearing;

int main() {
    std::puts("trial,hz,initial_Nm,input_I,output_I,peak_rpm,input_rpm,output_rpm,input_turns,output_turns,supply_J,return_J,load_J,heat_J,contact_J,step_J,max_error_J,us_per_60Hz");
    struct Case {const char *name;int kit;const char *keys;};
    constexpr Case trials[]={
        {"calm",2," "},{"flat",1,""},{"regular",2,""},{"opposite",3,""},{"reverse",2,"R"},
        {"balanced",6,""},{"three",4,""},{"light",5,""},{"larger",7,""},{"short",8,""},{"tips",9,""},
        {"half_wind",2,"AAAAAAA"},{"strong",2,"DDDD"},{"half_screen",2,"F"},{"screen",2,"FF"},
        {"downwind_screen",2,"FFR"},{"oblique",2,"EE"},{"brake",2,"B"},{"apart",2,"G"},{"coast",2,""}};
    for(int rate:{60,120}) for(auto c:trials) {
        PegLab lab(c.kit,true,true);
        for(auto p=c.keys;*p;++p) lab.key(*p);
        auto &rig=lab.body();
        auto inertia=rig.inertias();
        double torque=lab.field()->sample(rig).moment.z,error=0,peak=0;
        auto start=std::chrono::steady_clock::now();
        for(int i=0;i<rate*10;++i) {
            if(i==rate*5 && std::string_view(c.name)=="coast") lab.key(' ');
            lab.advance(.003,1./rate);
            auto s=rig.accepted();
            error=std::max(error,std::abs(s.residual(inertia)));
            peak=std::max(peak,std::abs(s.speed.x));
        }
        auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        auto s=rig.accepted();
        constexpr double tau=2*std::numbers::pi;
        std::printf("%s,%d,%.6f,%.6f,%.6f,%.4f,%.4f,%.4f,%.5f,%.5f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.3g,%.3f\n",
            c.name,rate,torque,inertia.x,inertia.z,peak*60/tau,s.speed.x*60/tau,s.speed.z*60/tau,s.angle.x/tau,
            s.angle.z/tau,s.supplied,s.returned,s.useful,s.heat,s.contactLoss,s.stepLoss,error,us/600);
        std::fflush(stdout);
    }
}
