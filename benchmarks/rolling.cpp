#include "rolling_rig.hpp"
#include <chrono>
#include <cstdio>
#include <numeric>

using namespace spatial;
using namespace spatial::mechanics;
using Rig=examples::RollingRig;
namespace {
using Clock=std::chrono::steady_clock;
struct Samples {
    std::vector<double> us;
    void take(Clock::time_point start) {
        us.push_back(std::chrono::duration<double,std::micro>(Clock::now()-start).count());
    }
    double mean() const {return std::accumulate(us.begin(),us.end(),0.)/us.size();}
    double percentile(unsigned p) const {return us[(us.size()*p+99)/100-1];}
};
void run(unsigned hz,unsigned law,unsigned preset) {
    auto fixed=Rig::stand();
    auto plate=fixed->world(101);
    auto ball=Rig::ball(*fixed,1,preset);
    auto c=Rig::laws[law];
    auto gravity=examples::Runout::gravity;
    Journal journal;
    // Standalone infinite-plane control. All launches stay on the face.
    // Its support routine splits a collinear skid at zero contact speed.
    auto reference=ball;
    auto control=reference.onPlane(1,gravity,plate.y,dot(plate.origin,plate.y),c);
    Samples setup,step,read;
    constexpr unsigned repeats=12;
    step.us.reserve(repeats*hz);
    for(unsigned repeat=0;repeat<=repeats;++repeat) {
        auto begin=Clock::now();
        LocalSupport local({ball},c);
        if(repeat) setup.take(begin);
        double loss=0,work=0,defect=0;
        size_t sliding=0,sticking=0,iterations=0;
        for(unsigned j=0;j<hz;++j) {
            begin=Clock::now();
            auto q=local.step(1./hz,gravity,fixed,journal);
            if(repeat) step.take(begin);
            records::valid(q.active==1 && q.faces==1 && q.contacts==1 && local.supportId(ball.id)==101);
            loss+=q.lossJ;
            defect+=q.integrationJ;
            work+=q.frictionJ;
            iterations+=q.iterations;
            sliding+=q.sliding;
            sticking+=q.sticking;
        }
        begin=Clock::now();
        auto final=local.bodies().front();
        if(repeat) read.take(begin);
        double residual=ball.kinetic()+dot(gravity,final.pose.origin-ball.pose.origin)*ball.mass()
                        -final.kinetic()-loss-defect;
        records::valid(std::abs(residual)<1e-9);
        if(repeat!=repeats) continue;
        std::sort(step.us.begin(),step.us.end());
        std::printf("%s,%s,%u,%u,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%zu,%zu,%zu,%zu,"
                    "%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.3g\n",
                    Rig::launch[preset],Rig::surface[law],hz,repeats,setup.mean(),step.mean(),
                    step.percentile(95),step.percentile(99),step.us.back(),step.mean()*hz/1000,read.mean(),
                    local.bytes(),iterations,sliding,sticking,plate.localPoint(final.pose.origin).x-Rig::start,
                    dot(plate.x,final.velocity),final.omega().z,Rig::slip(plate,final),work,defect,control.lossJ,
                    length(reference.pose.origin-final.pose.origin)*1000,length(reference.velocity-final.velocity),
                    length(reference.omega()-final.omega()),residual);
    }
}
}
int main() {
    std::puts("launch,surface,hz,repeats,setup_us,mean_us,p95_us,p99_us,worst_us,ms_per_sim_s,read_us,"
              "local_bytes,iterations,sliding_steps,sticking_steps,travel_m,speed_m_s,spin_rad_s,slip_m_s,"
              "endpoint_friction_J,integration_J,plane_loss_J,plane_position_error_mm,plane_velocity_error_m_s,"
              "plane_spin_error_rad_s,residual_J");
    for(unsigned hz:{60u,120u,240u,480u,960u})
        for(unsigned law=0;law<std::size(Rig::laws);++law)
            for(unsigned p=0;p<std::size(Rig::spin);++p) run(hz,law,p);
}
