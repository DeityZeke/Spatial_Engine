#include "drift_log.hpp"
#include "moving_fixture.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>

namespace {
using namespace spatial;
using examples::MovingFixture;
using examples::DriftLog;
using Clock=std::chrono::steady_clock;
constexpr unsigned duration=MovingFixture::duration,release=91,repeats=12;
static_assert(OpenChannel::dt==1./60 && duration>=release+30 && duration<=DriftLog::duration);
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool ok) {
    if(!ok) throw std::runtime_error("activity control mismatch");
}

// Compare the physical state. Fixture counters record local step calls,
// which intentionally differ when a constant interval is skipped.
struct Bar {
    Vec origin,x,y,z,velocity;
    double spin,kg,loss;
    Revision revision;
    bool platform;
    bool operator==(const Bar &) const =default;
};
Bar sample(const MovingFixture &f) {
    auto &p=f.stock().solid().body.pose();
    auto &m=f.motion();
    return {p.origin,p.x,p.y,p.z,m.velocity(1),m.yawRate(1),m.mass(1).kg,f.lossJ(),m.revision(),f.supported()};
}

struct Frame {
    Bar released,steady;
    save::Bytes water,log;
};
// The first bar loses its support. Every other independent fixture
// receives the same empty command stream and has the same initial state.
std::vector<Frame> reference() {
    MovingFixture first(1),steady(1);
    DriftLog log;
    std::vector<Frame> frames;
    for(unsigned t=1;t<=duration;++t) {
        if(t==release) first.key('X');
        first.advance();
        steady.advance();
        log.advance();
        frames.push_back({sample(first),sample(steady),log.water().checkpoint(),log.motion().checkpoint()});
    }
    const auto &last=frames.back().released;
    check(last.velocity==Vec{} && std::abs(last.origin.y-MovingFixture::floor.hi.y)<1e-10);
    check(std::abs(last.loss-last.kg*9.81*(MovingFixture::platform.hi.y-last.origin.y))<1e-8);
    return frames;
}

struct Stats {
    double setup{},wall{},read{},first{},edit{},quiet{};
    std::vector<double> ticks;
};
struct Result {
    unsigned calls{},reused{},wake{},impact{};
    double observed{},x{},volume{},loss{},normal{};
    bool operator==(const Result &) const =default;
};

Result trial(unsigned n,unsigned readers,bool skip,const std::vector<Frame> &ref,Stats *stats) {
    auto start=Clock::now();
    std::vector<MovingFixture> bars;
    bars.reserve(n);
    for(unsigned i=0;i<n;++i) bars.emplace_back(1);
    std::vector<unsigned> active(n);
    std::iota(active.begin(),active.end(),0u);
    DriftLog log;
    // Sleeping bars exert the same support impulse on every unchanged
    // interval. Keep that aggregate visible without visiting each owner.
    double held=0;
    if(stats) stats->setup+=elapsed(start);
    Result result;
    auto begin=Clock::now();
    for(unsigned t=1;t<=duration;++t) {
        auto tick=Clock::now();
        if(t==release) {
            bars.front().key('X');
            if(skip) {
                check(active.empty());
                held-=bars.front().report().normalImpulse;
                active.push_back(0);
            }
        }
        // This closed input stream has constant gravity and no external
        // loads. Only the command above can invalidate a reused contact.
        size_t keep=0;
        double normal=held;
        for(unsigned i:active) {
            auto &bar=bars[i];
            bar.advance();
            ++result.calls;
            auto &q=bar.report();
            normal+=q.normalImpulse;
            result.reused+=unsigned(q.reused);
            if(!i && !result.wake && bar.motion().velocity(1).y<0) result.wake=t;
            if(q.impacts) result.impact=t;
            if(!skip || !q.reused) active[keep++]=i;
            else held+=q.normalImpulse;
        }
        result.normal+=normal;
        active.resize(keep);
        log.advance();
        auto observe=Clock::now();
        // Read only the local fixtures. No reader subscribes to the reach.
        for(unsigned i=0;i<readers;++i) {
            const auto &m=bars[(i*37)%n].motion();
            result.observed+=m.centre(1).y+m.velocity(1).y;
        }
        if(stats) {
            stats->read+=elapsed(observe);
            auto dt=elapsed(tick);
            stats->ticks.push_back(dt);
            if(t==1) stats->first+=dt;
            if(t==release) stats->edit+=dt;
            if(t>2 && t<release) stats->quiet+=dt;
        } else {
            const auto &frame=ref.at(t-1);
            for(unsigned i=0;i<n;++i) check(sample(bars[i])==(i?frame.steady:frame.released));
            check(log.water().checkpoint()==frame.water && log.motion().checkpoint()==frame.log);
        }
    }
    if(stats) stats->wall+=elapsed(begin);
    for(unsigned i=0;i<n;++i) check(sample(bars[i])==(i?ref.back().steady:ref.back().released));
    check(result.wake==release && result.impact>release && log.motion().ticks()==duration &&
          log.water().checkpoint()==ref.back().water && log.motion().checkpoint()==ref.back().log);
    result.x=log.motion().centre(log.id).x;
    result.volume=log.water().m3();
    result.loss=bars.front().lossJ();
    check(std::abs(result.normal-n*bars.front().motion().mass(1).kg*9.81*duration/60)<1e-7);
    return result;
}

void measure(unsigned n,unsigned readers,const std::vector<Frame> &ref) {
    std::array<Stats,2> stats;
    std::array<Result,2> expected;
    for(unsigned mode:{0,1}) {
        stats[mode].ticks.reserve(repeats*duration);
        expected[mode]=trial(n,readers,mode,ref,nullptr);
    }
    check(expected[0].observed==expected[1].observed && expected[0].impact==expected[1].impact &&
          std::abs(expected[0].normal-expected[1].normal)<1e-7 &&
          expected[0].calls==duration*n && expected[1].calls<expected[0].calls);
    for(unsigned repeat=0;repeat<repeats;++repeat)
        for(unsigned i:{0,1}) {
            unsigned mode=(repeat+i)%2;
            check(trial(n,readers,mode,ref,&stats[mode])==expected[mode]);
        }
    for(unsigned mode:{0,1}) {
        auto &s=stats[mode];
        auto &r=expected[mode];
        std::sort(s.ticks.begin(),s.ticks.end());
        auto tail=[&](unsigned p) {return s.ticks[(p*s.ticks.size()+99)/100-1];};
        std::cout<<n<<','<<readers<<','<<(mode?"skip":"poll")<<','<<repeats<<','<<duration<<','
            <<r.calls<<','<<r.reused<<','<<r.wake<<','<<r.impact<<','<<r.loss<<','<<r.x<<','<<r.volume<<','
            <<r.normal<<','<<r.observed<<','<<s.setup/repeats<<','<<s.first/repeats<<','<<s.quiet/repeats/(release-3)<<','
            <<s.edit/repeats<<','<<s.read/s.ticks.size()<<','<<s.wall/repeats<<','<<s.wall/s.ticks.size()<<','
            <<tail(95)<<','<<tail(99)<<','<<s.ticks.back()<<'\n';
    }
}
}

int main() {
    const auto ref=reference();
    std::cout<<std::setprecision(11)
        <<"bars,readers,mode,repeats,ticks,bar_calls,reused,wake_tick,impact_tick,loss_J,log_x_m,water_m3,"
          "support_Ns,read_sum,setup_us,first_us,quiet_us,edit_us,read_us,run_us,mean_us,p95_us,p99_us,max_us\n";
    for(unsigned n:{1,512})
        for(unsigned readers:{0,1,128}) measure(n,readers,ref);
}
