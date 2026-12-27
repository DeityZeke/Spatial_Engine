#include "yaw_lab.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
using namespace clearing;

int main() {
    std::puts("kit,hz,drag,head_I,rotor_I,vane_Nm,rotor_yaw_Nm,spin_Nm,initial_accel,first_5deg_s,min_error_deg,error_8s_deg,rpm_8s,error_16s_deg,rpm_16s,yaw_in_J,yaw_back_J,rotor_in_J,rotor_back_J,loss_J,max_residual_J,us_per_60Hz");
    for(int hz:{60,120}) for(int run=1;run<=11;++run) {
        int kit=run>9?2:run;
        YawLab lab(kit);
        if(run>9) lab.key('L');
        if(run==11) lab.key('L');
        auto &b=lab.body();
        auto q=lab.loads();
        double first=-1,low=45,error=0,angle=0,rpm=0;
        constexpr double scale=30/std::numbers::pi;
        auto start=std::chrono::steady_clock::now();
        for(int i=0;i<hz*16;++i) {
            if(i==hz*8) {
                angle=lab.error();rpm=b.accepted().child.speed*scale;
                for(int j=0;j<6;++j) lab.key('Q');
            }
            lab.advance(1./hz);
            auto &s=b.accepted();
            error=std::max({error,std::abs(s.carrier.residual(b.carrierInertia())),
                                  std::abs(s.child.residual(b.childInertia()))});
            if(i<hz*8) {
                low=std::min(low,lab.error());
                if(first<0 && std::abs(lab.error())<=5) first=s.time;
            }
        }
        auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        auto &s=b.accepted();
        std::printf("%d,%d,%.2f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.4f,%.5f,%.5f,%.4f,%.5f,%.4f,%.6f,%.6f,%.6f,%.6f,%.6f,%.3g,%.3f\n",
            kit,hz,lab.drag(),b.carrierInertia(),b.childInertia(),q.carrier,q.childOnCarrier,q.spin,
            lab.held()?0:(q.carrier+q.childOnCarrier)/b.carrierInertia(),first,low,angle,rpm,lab.error(),
            s.child.speed*scale,s.carrier.supplied,s.carrier.returned,s.child.supplied,s.child.returned,
            s.carrier.heat+s.child.heat,error,us/960);
    }
}
