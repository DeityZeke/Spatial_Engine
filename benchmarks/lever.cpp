#include "lever.hpp"
#include <chrono>
#include <cstdio>
#include <string_view>

using namespace spatial::mechanics;
namespace {
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
constexpr Lever bar{.8,.8,.08,.10,600,.52};
constexpr Lever unequal{.5,1,.08,.10,600,.52};

void trial(const char *name,int hz,LeverRig rig,bool change=false) {
    double initial=rig.kinetic()+rig.potential(),drive=rig.drive();
    double edits=0,work=0,loss=0,peak=0,maxError=0,minAngle=rig.state().angle,maxAngle=minAngle;
    unsigned intervals=0,retained=0,hits=0;
    int first=-1;
    for(int i=0;i<6*hz;++i) {
        if(change && i>0 && i<=6*hz/4 && i%(hz/4)==0) {
            auto u=rig.loads();
            ++u.left;
            edits+=rig.configure(u);
        }
        if(change && i==4*hz) edits+=rig.configure({7,9});
        auto q=rig.advance(1./hz);
        auto s=rig.state();
        if(first<0 && s.omega) first=i;
        intervals+=q.intervals;
        retained+=q.retained;
        hits+=q.impacts;
        work+=q.work;
        loss+=q.stopLoss;
        peak=std::max(peak,std::abs(s.omega));
        minAngle=std::min(minAngle,s.angle);
        maxAngle=std::max(maxAngle,s.angle);
        double error=initial+edits+work-loss-rig.kinetic()-rig.potential();
        if(!std::isfinite(error) || std::abs(error)>1e-7) throw std::runtime_error("lever ledger");
        maxError=std::max(maxError,std::abs(error));
    }
    std::printf("%s,%d,%u,%u,%u,%d",name,hz,intervals,retained,hits,first);
    for(double v:{drive,minAngle,maxAngle,rig.state().angle,peak,initial,edits,work,loss,
                  rig.kinetic(),rig.potential(),maxError})
        std::printf(",%.12g",v);
    std::puts("");
}

void histories() {
    std::puts("case,hz,intervals,retained,impacts,first_moving_tick_0_based,initial_Nm,"
              "min_rad,max_rad,end_rad,peak_rad_s,initial_J,edit_J,work_J,stop_J,"
              "end_kinetic_J,end_potential_J,peak_cumulative_error_J");
    for(int hz:{60,480}) {
        trial("lift",hz,LeverRig(bar,{9,8}));
        trial("level",hz,LeverRig(bar));
        trial("offset",hz,LeverRig(unequal,{6,3}));
        trial("balanced",hz,LeverRig(unequal,{9.6,3}));
        auto shortTravel=bar;
        shortTravel.limit=.26;
        trial("short",hz,LeverRig(shortTravel,{9,8}));
        trial("torque",hz,LeverRig(bar,{8,8,-10}));
        trial("launch",hz,LeverRig(bar,{7,9},{-.2,1}));
        trial("inclined",hz,LeverRig(bar,{8,8},{.31}));
        trial("held",hz,LeverRig(bar,{6,9},{-bar.limit}));
        trial("changing",hz,LeverRig(bar,{6,9},{-bar.limit}),true);
    }
}

enum class Mode {moving,poll,skip};
auto population(int count,Mode mode,int repeat) {
    // Binary time keeps explicit and deferred clocks directly comparable.
    constexpr double dt=1./64;
    auto start=Clock::now();
    std::vector<LeverRig> owners;
    owners.reserve(count);
    for(int i=0;i<count;++i)
        owners.emplace_back(bar,LeverLoads{},LeverState{0,mode==Mode::moving?.08:0.});
    double setup=us(start);
    start=Clock::now();
    for(auto &a:owners) a.advance(dt);
    double first=us(start);
    double maxError=0,sum=0;
    unsigned intervals=0;
    std::array<double,192> times{};
    for(int tick=0;tick<192;++tick) {
        start=Clock::now();
        if(tick==32 && mode!=Mode::moving) {
            if(mode==Mode::skip) owners[0].restUntil((tick+1)*dt);
            owners[0].configure({9,8});
        }
        int n=mode==Mode::skip?int(tick>=32 && !owners[0].resting()):count;
        for(int i=0;i<n;++i) {
            auto q=owners[i].advance(dt);
            intervals+=q.intervals;
            maxError=std::max(maxError,std::abs(q.residual));
        }
        times[tick]=us(start);
        sum+=times[tick];
    }
    start=Clock::now();
    if(mode==Mode::skip) for(auto &a:owners) a.restUntil(193*dt);
    double catchup=us(start);
    start=Clock::now();
    auto end=owners.back().checkpoint();
    for(int i=1;i<count;++i) if(owners[i].checkpoint()!=end)
        throw std::runtime_error("unrelated owner changed");
    auto changed=owners.front().checkpoint();
    double compare=us(start);
    if(maxError>1e-7) throw std::runtime_error("population ledger");
    if(repeat) {
        std::sort(times.begin(),times.end());
        std::printf("%s,%d,%d,%zu,%u",mode==Mode::moving?"moving":mode==Mode::poll?"poll":"skip",
                    count,repeat,owners.capacity()*sizeof(LeverRig),intervals);
        for(double v:{setup,first,sum/192,times[95],times[182],times[190],times.back(),catchup,
                      (sum+catchup)/192,compare,maxError})
            std::printf(",%.9g",v);
        std::puts("");
    }
    return std::pair{std::move(changed),std::move(end)};
}
}
int main(int argc,char **argv) {
    if(argc==1) {histories();return 0;}
    if(argc!=2 || std::string_view(argv[1])!="--population") return 2;
    std::puts("case,count,repeat,owner_bytes,intervals,setup_us,first_us,mean_us,median_us,"
              "p95_us,p99_us,max_us,catchup_us,mean_with_catchup_us,checkpoint_and_compare_us,max_step_residual_J");
    for(int repeat=0;repeat<=3;++repeat) for(int n:{1,100,10000}) {
        population(n,Mode::moving,repeat);
        auto full=population(n,Mode::poll,repeat);
        if(population(n,Mode::skip,repeat)!=full) throw std::runtime_error("rest mismatch");
    }
}
