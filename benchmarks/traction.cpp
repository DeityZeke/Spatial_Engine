#include "traction.hpp"
#include "cylinder_contact.hpp"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <string_view>

using namespace spatial::mechanics;
namespace {
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}

void trial(const char *name,Disc d,Traction t,int hz) {
    DiscRig owner(d,t);
    OrbitWheel reference{.32,d.radius,d.width,d.density};
    double work=0,impact=0,slide=0,residual=0,maxSlip=std::abs(d.slip()),peakPhase=0;
    unsigned intervals=0,impacts=0,retained=0;
    for(int tick=0;tick<hz*3;++tick) {
        auto step=owner.advance(1./hz);
        auto &b=owner.body();
        work+=step.work;
        impact+=step.impactLoss;
        slide+=step.slidingLoss;
        residual=std::max(residual,std::abs(step.residual));
        maxSlip=std::max(maxSlip,std::abs(b.slip()));
        peakPhase=std::max(peakPhase,std::abs(b.angle-d.angle+reference.roll((b.x-d.x)/reference.orbit)));
        intervals+=step.intervals;
        impacts+=step.impacts;
        retained+=step.retained;
    }
    auto &b=owner.body();
    if(residual>1e-8) throw std::runtime_error("disc ledger");
    std::printf("%s,%d,%u,%u,%u",name,hz,intervals,impacts,retained);
    for(double v:{b.mass(),b.inertia(),b.x,b.angle,b.vx,b.omega,maxSlip,peakPhase,
                  work,b.kinetic(),impact,slide,residual})
        std::printf(",%.12g",v);
    std::puts("");
}
void trajectories() {
    std::puts("case,hz,intervals,impacts,retained,kg,kg_m2,x_m,angle_rad,vx_m_s,omega_rad_s,"
              "peak_abs_slip_m_s,max_abs_roll_error_rad,work_J,final_kinetic_J,impact_J,slide_J,max_residual_J");
    for(int hz:{60,240}) {
        trial("standard",{}, {.force=20},hz);
        trial("wide",{.width=.144},{.force=20},hz);
        trial("launch",{.vx=.65},{},hz);
        trial("frictionless",{.vx=.65},{.grip=0,.slide=0},hz);
        trial("reverse",{.vx=.72,.omega=14},{},hz);
        trial("drop",{.y=.39,.vx=.75,.omega=-9},{},hz);
        trial("under",{}, {.grip=.12,.slide=.08,.force=70},hz);
        trial("over",{}, {.grip=.12,.slide=.08,.force=80},hz);
        trial("torque",{}, {.torque=-6.8},hz);
        trial("stop",{.vx=2,.omega=-2/.17},{.limit=1.4},hz);
        trial("balanced",{}, {.force=20,.torque=.17*20},hz);
    }
}

enum class Mode { active,poll,skip };
auto population(Mode mode,int count,int repeat) {
    // Exactly representable appointment times. One previously balanced
    // load changes after half a second. Other owners have no dependencies.
    constexpr double dt=1./64;
    std::vector<DiscRig> owners;
    owners.reserve(count);
    Traction balanced{.force=20,.torque=.17*20};
    for(int i=0;i<count;++i) owners.emplace_back(Disc{},mode==Mode::active?Traction{.force=20}:balanced);
    std::array<double,192> times;
    unsigned events=0;
    double residual=0;
    auto start=Clock::now();
    for(auto &a:owners) a.advance(dt);
    double first=us(start);
    double sum=0;
    for(int tick=0;tick<192;++tick) {
        start=Clock::now();
        if(tick==32 && mode!=Mode::active) {
            if(mode==Mode::skip) owners[0].restUntil((tick+1)*dt);
            owners[0].configure({.force=20});
        }
        int n=mode==Mode::skip?int(tick>=32):count;
        for(int i=0;i<n;++i) {
            auto s=owners[i].advance(dt);
            events+=s.intervals;
            residual=std::max(residual,std::abs(s.residual));
        }
        times[tick]=us(start);
        sum+=times[tick];
    }
    start=Clock::now();
    if(mode==Mode::skip) for(int i=1;i<count;++i) owners[i].restUntil(193*dt);
    double finish=us(start);
    uint32_t signature=0;
    auto end=owners.back().checkpoint();
    for(int i=0;i<count;++i) {
        auto bytes=owners[i].checkpoint();
        if(i && bytes!=end) throw std::runtime_error("unrelated owner changed");
        signature=signature*16777619u+spatial::records::checksum(bytes);
    }
    if(residual>1e-8) throw std::runtime_error("population ledger");
    if(repeat) {
        std::sort(times.begin(),times.end());
        std::printf("%s,%d,%d,%zu,%u,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%u\n",
            mode==Mode::active?"rolling":mode==Mode::poll?"poll":"skip",count,repeat,
            sizeof(DiscRig)*owners.capacity(),events,first,sum/192,times[95],times[182],times[190],
            times[191],finish,(sum+finish)/192,residual,signature);
    }
    return std::pair{owners.front().checkpoint(),std::move(end)};
}
}

int main(int argc,char **argv) {
    if(argc==1) {trajectories();return 0;}
    if(argc!=2 || std::string_view(argv[1])!="--population") return 2;
    std::puts("case,count,repeat,owner_bytes,intervals,qualify_us,mean_us,median_us,p95_us,p99_us,max_us,"
              "catchup_us,mean_with_catchup_us,max_residual_J,state_checksum");
    for(int repeat=0;repeat<=3;++repeat) for(int count:{1,100,10000}) {
        population(Mode::active,count,repeat);
        auto expected=population(Mode::poll,count,repeat);
        if(expected!=population(Mode::skip,count,repeat)) return 1;
    }
}
