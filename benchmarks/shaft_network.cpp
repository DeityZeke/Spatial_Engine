#include "shaft_network.hpp"
#include <chrono>
#include <cstdio>

using namespace spatial::mechanics;
namespace {
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point t) {
    return std::chrono::duration<double,std::micro>(Clock::now()-t).count();
}
void check(bool ok) {
    if(!ok) throw std::runtime_error("network benchmark mismatch");
}
// Concrete mounting centres on a rectangular gear lattice. Alternating
// 24:36 pitch circles use 0.75 m spacing on both axes.
void run(unsigned cols,unsigned rows,unsigned repeat) {
    unsigned count=cols*rows;
    std::vector<SpurStation> s;
    std::vector<Inputs> u(count);
    for(unsigned y=0;y<rows;++y) for(unsigned x=0;x<cols;++x) {
        unsigned i=y*cols+x;
        bool odd=(x+y)%2;
        u[i]={0,0,1,.01,.08};
        s.push_back({i+1,.75*x,.75*y,odd?36u:24u,odd?std::numbers::pi/36:0.,u[i]});
    }
    s[0].input.drive=u[0].drive=2.*count;
    auto start=Clock::now();
    ShaftNetwork base(s);
    double setup=elapsed(start);
    auto edges=base.contacts();
    check(edges==2*count-cols-rows && base.components()==1);
    start=Clock::now();
    // Measure batches to reduce the effect of the host timer resolution.
    constexpr unsigned batch=32;
    std::vector<ShaftNetwork> owners(batch,base);
    auto &n=owners.front();
    double clone=elapsed(start)/batch;
    std::array<double,720> times{},readouts{};
    double energyError=0,deliveryError=0,maxEdit=0,peak=0,loadBrake=0,isolated=0,total=0;
    double speed=0,heavy=0,checksum=0;
    for(unsigned k=0;k<times.size();++k) {
        auto t=Clock::now();
        if(k==120) {
            for(unsigned j=1;j<count;j+=3) u[j].load=2;
        }
        if(k==240) {
            u.back().brake=count*20;
        }
        if(k==480) {
            u[0].drive=-3.*count;
        }
        if(k==600) {
            u[2].drive=1.*count;
        }
        for(auto &machine:owners) {
            if(k==360) machine.slide(count-1,true);
            else if(k && !(k%120)) machine.controls(u);
            machine.advance(1./60);
        }
        times[k]=elapsed(t)/batch;
        total+=times[k];
        if(k && !(k%120)) maxEdit=std::max(maxEdit,times[k]);
        if(k==119) speed=n.read(0).speed;
        if(k==239) heavy=n.read(0).speed;
        if(k==359) loadBrake=n.read(0).speed;
        if(k==479) isolated=n.read(0).speed;
        t=Clock::now();
        for(auto &machine:owners) {
            double kinetic=0,delivered=0,phase=0;
            for(unsigned j=0;j<count;++j) {
                auto v=machine.read(j);
                kinetic+=v.kinetic();
                delivered+=machine.delivered(j);
                phase+=v.angle;
            }
            checksum+=phase;
            energyError=std::max(energyError,std::abs(machine.ledger().residual(kinetic)));
            deliveryError=std::max(deliveryError,std::abs(machine.ledger().useful-delivered));
        }
        readouts[k]=elapsed(t)/batch;
        peak=std::max(peak,std::abs(n.read(0).speed));
    }
    check(!loadBrake && isolated>0 && n.read(0).speed<0 && energyError<1e-5 && deliveryError<1e-5);
    auto t=Clock::now();
    auto data=n.checkpoint();
    double save=elapsed(t);
    t=Clock::now();
    auto again=ShaftNetwork::restore(data);
    double restore=elapsed(t);
    auto work=n.ledger();
    n.advance(.5);
    again.advance(.5);
    check(n.checkpoint()==again.checkpoint());
    std::sort(times.begin(),times.end());
    std::sort(readouts.begin(),readouts.end());
    if(!repeat) return;
    std::printf("%u,%u,%u,%u,%u,%zu",repeat,cols,rows,count,edges,data.size());
    for(double x:{setup,clone,total/times.size(),times[359],times[683],times[712],times.back(),maxEdit,
                  readouts[359],readouts[683],readouts[712],readouts.back(),save,restore,
                  speed,heavy,loadBrake,isolated,peak,work.supplied,work.returned,work.useful,work.brake,work.bearing,
                  energyError,deliveryError,checksum}) std::printf(",%.12g",x);
    std::puts("");
}
}
int main() {
    std::puts("repeat,cols,rows,shafts,meshes,save_B,setup_us,clone_us,mean_us,median_us,p95_us,p99_us,max_us,"
              "max_edit_us,read_median_us,read_p95_us,read_p99_us,read_max_us,save_us,restore_us,"
              "speed_2_rad_s,speed_4_rad_s,speed_6_rad_s,speed_8_rad_s,peak_rad_s,supplied_J,returned_J,"
              "delivered_J,brake_J,bearing_J,max_energy_error_J,max_delivery_error_J,batch_phase_sum_rad");
    for(unsigned r=0;r<=5;++r) {
        run(5,2,r);
        run(10,5,r);
        run(10,10,r);
        run(20,20,r);
    }
}
