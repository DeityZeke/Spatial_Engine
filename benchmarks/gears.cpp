#include "gear_lab.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>

using namespace spatial::mechanics;
using Clock=std::chrono::steady_clock;
namespace {
void record(unsigned kit,const GearPair &pair,const char *phase,double time) {
    auto p=pair.sample(time);
    auto r=pair.read(p);
    if(std::abs(r.residual)>1e-8 || !std::isfinite(r.residual))
        throw std::runtime_error("gear energy error");
    // Passive reads of one retained pair, spread across the last interval.
    double check=0;
    auto start=Clock::now();
    constexpr int count=100000;
    for(int j=0;j<count;++j) {
        auto q=pair.sample(std::lerp(pair.accepted().a.time,time,(j+1.)/count));
        auto view=pair.read(q);
        check+=view.powerB+view.residual+q.a.radians+q.angleB+q.speedB;
    }
    double ns=std::chrono::duration<double,std::nano>(Clock::now()-start).count()/count;
    auto [a,b]=pair.settings();
    double rpm=30/std::numbers::pi;
    std::printf("%u,%u,%u,%s,%.2f,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.8g,%.2f,%.12g\n",
        kit,pair.driver().teeth,pair.driven().teeth,phase,time,int(p.engaged),a.drive,b.load,
        p.a.omega*rpm,p.speedB*rpm,r.torqueB,r.powerB,p.a.omega*a.drive,r.energyA,r.energyB,
        p.a.supplied,p.a.returned,p.a.useful,p.a.brakeHeat,p.a.bearingHeat,p.engagementHeat,r.residual,ns,check);
}
}
int main() {
    std::puts("kit,A_teeth,B_teeth,phase,time_s,engaged,drive_Nm,B_load_Nm,A_RPM,B_RPM,B_mesh_Nm,B_mesh_W,input_W,A_J,B_J,supply_J,returned_J,output_J,brake_J,bearing_J,capture_J,residual_J,ns_per_read,checksum");
    for(unsigned kit:{1,2,3}) {
        GearPair pair=clearing::GearLab(kit).body();
        record(kit,pair,"drive",3);
        pair.set(3,{{6},{0,0,-6/pair.speedRatio()}});
        record(kit,pair,"balanced",6);
        pair.connect(6,false);
        record(kit,pair,"separate",7);
        pair.set(7,{{0,20},{0,20}});
        record(kit,pair,"stop",12);
        if(!pair.connect(12,true,true)) throw std::runtime_error("refit failed");
        pair.set(12,{{6},{0,0,10}});
        record(kit,pair,"stall",13);
        pair.set(13,{{-6,0,0,0,.4},{0,0,1,0,.4}});
        record(kit,pair,"reverse",16);
        GearPair capture=clearing::GearLab(kit).body();
        capture.connect(0,false);
        double torque=4*std::numbers::pi*capture.shapeA().rotor.inertia/capture.driver().teeth;
        capture.set(0,{{torque},{}});
        if(!capture.connect(1,true)) throw std::runtime_error("phase error");
        capture.set(1,{});
        record(kit,capture,"capture",2);
    }
}
