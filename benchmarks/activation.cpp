#include "activation_fixture.hpp"
#include "drift_log.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>

namespace {
using namespace spatial;
using namespace spatial::examples::activity;
using Policy=MaterialActivity::Policy;
using Clock=std::chrono::steady_clock;
constexpr unsigned steps=90,release=51;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void check(bool yes) {
    if(!yes) throw std::runtime_error("activity mismatch");
}
struct Scenario {
    unsigned n,removed,perDeck,readers;
};
struct Trace {
    double reads{},loss{},impulse{},heightSum{},calendar{},water{},x{};
    unsigned wake{},impact{};
};
struct Sample {
    Trace trace;
    size_t bytes{},checkpoint{},evaluations{},calls{},queries{},visits{},maxCalls{};
    double setup{},first{},edit{},discovery{},solve{},publish{},read{},save{},restore{},revalidate{};
    std::vector<double> ticks;
};

Sample run(Scenario s,Policy policy) {
    Sample out;
    out.ticks.reserve(steps);
    auto &a=out.trace;
    auto start=Clock::now();
    Stand stand(s.n,s.perDeck);
    MaterialActivity packet(stock(s.n),policy);
    examples::DriftLog reach;
    out.setup=us(start);
    for(unsigned i=1;i<=steps;++i) {
        auto tick=Clock::now();
        if(i==release) {
            stand.drop(s.removed);
            out.edit=us(tick);
        }
        MaterialActivity::Timing split;
        auto q=packet.advance(1000,stand.fixed,stand.log,{}, {},&split);
        reach.advance();
        auto began=Clock::now();
        for(unsigned j=0;j<s.readers;++j) {
            auto id=1+(j*31)%s.n;
            a.reads+=packet.body(id).centre(id).y+packet.body(id).velocity(id).y;
        }
        out.read+=us(began);
        auto cost=us(tick);
        out.ticks.push_back(cost);
        if(i==1) out.first=cost;
        if(i==release) {
            out.discovery=split.discoveryUs;
            out.solve=split.solveUs;
            out.publish=split.publicationUs;
        }
        out.queries+=q.queries;
        out.visits+=q.visits;
        out.evaluations+=q.evaluated;
        out.calls+=q.solved;
        out.maxCalls=std::max(out.maxCalls,q.solved);
        a.impulse+=q.normalImpulse;
        a.loss+=q.lossJ;
        if(!a.wake && packet.body(1).velocity(1).y<0) a.wake=i;
        if(q.impacts) a.impact=i;
        if(i==release || i==1 || i==steps) {
            for(unsigned j=1;j<=s.n;++j) {
                check(packet.time(j).physical==i*1000);
                double y=height;
                if(i>=release && j<=s.removed*s.perDeck) {
                    double elapsed=(i-release+1)/60.;
                    y=std::max(0.,height-.5*9.81*elapsed*elapsed);
                }
                auto p=packet.body(j).stock().solid().body.pose().origin;
                check(std::abs(p.y-y)<1e-10 && p.x==x(j-1));
                a.heightSum+=p.y;
            }
        }
    }
    a.x=reach.motion().centre(reach.id).x;
    a.water=reach.water().m3();
    a.calendar=double(packet.clock().calendar());
    double kg=packet.body(1).mass(1).kg;
    check(std::abs(a.loss-s.removed*s.perDeck*kg*height*9.81)<1e-6);
    check(std::abs(a.impulse-s.n*kg*9.81*steps/60.)<1e-6);
    check(a.wake==release && a.impact==release+23 && a.x<31 && std::abs(a.water-108)<1e-9);
    out.bytes=packet.storageBytes();
    start=Clock::now();
    auto bytes=packet.checkpoint();
    out.save=us(start);
    out.checkpoint=bytes.size();
    start=Clock::now();
    auto copy=MaterialActivity::restore(bytes,policy);
    out.restore=us(start);
    check(copy.checkpoint()==bytes);
    start=Clock::now();
    auto first=copy.advance(1000,stand.fixed,stand.log);
    out.revalidate=us(start);
    check(first.evaluated==s.n && std::abs(first.normalImpulse-kg*9.81*s.n/60.)<1e-6);
    return out;
}

void emit(Scenario s,Policy policy,unsigned repeat,const Sample &r) {
    auto &a=r.trace;
    auto sorted=r.ticks;
    auto quiet=std::accumulate(sorted.begin()+1,sorted.begin()+release-1,0.)/(release-2);
    std::sort(sorted.begin(),sorted.end());
    auto percentile=[&](unsigned p){return sorted[(p*steps+99)/100-1];};
    auto total=std::accumulate(sorted.begin(),sorted.end(),0.);
    const char *mode=policy==Policy::selective?"selective":policy==Policy::poll?"poll":
                     policy==Policy::retained?"retained":"eager";
    std::cout<<s.n<<','<<s.removed<<','<<s.perDeck<<','<<s.readers<<','<<mode<<','<<repeat<<','
        <<steps<<','<<r.evaluations<<','<<r.calls<<','<<r.maxCalls<<','<<r.queries<<','<<r.visits<<','
        <<r.bytes<<','<<r.checkpoint<<','<<a.wake<<','<<a.impact<<','<<a.loss<<','<<a.impulse<<','
        <<a.heightSum<<','<<a.reads<<','<<a.calendar<<','<<a.water<<','<<a.x<<','
        <<r.setup<<','<<r.first<<','<<quiet<<','<<r.ticks[release-1]<<','<<r.edit<<','
        <<r.discovery<<','<<r.solve<<','<<r.publish<<','<<r.read/steps<<','
        <<total/steps<<','<<percentile(95)<<','<<percentile(99)<<','<<sorted.back()<<','
        <<total*.06/steps<<','<<r.save<<','<<r.restore<<','<<r.revalidate<<std::endl;
}
void compare(Scenario s,unsigned repeat) {
    auto a=run(s,Policy::poll);
    auto b=run(s,repeat%2?Policy::selective:Policy::retained);
    auto c=run(s,repeat%2?Policy::retained:Policy::selective);
    if(!(repeat%2)) std::swap(b,c);
    auto checkTrace=[&](const Trace &t) {
        auto &ref=a.trace;
        check(t.heightSum==ref.heightSum && t.reads==ref.reads && t.calendar==ref.calendar &&
              t.x==ref.x && t.water==ref.water && t.loss==ref.loss && std::abs(t.impulse-ref.impulse)<1e-6);
    };
    checkTrace(b.trace);
    checkTrace(c.trace);
    emit(s,Policy::poll,repeat,a);
    emit(s,Policy::retained,repeat,c);
    emit(s,Policy::selective,repeat,b);
    if(s.n==512 && !s.readers && s.removed==1 && s.perDeck==1) {
        auto c=run(s,Policy::eager);
        checkTrace(c.trace);
        emit(s,Policy::eager,repeat,c);
    }
}
}
int main() {
    std::cout<<std::setprecision(12)
        <<"owners,removed,per_support,readers,mode,repeat,ticks,evaluated,solver_calls,peak_calls,probes,visits,"
          "tracked_B,save_B,wake_tick,impact_tick,loss_J,support_Ns,height_sum,reads,calendar_units,water_m3,log_x_m,"
          "setup_us,cold_us,quiet_us,wake_us,edit_us,discovery_us,solve_us,publication_us,reads_us,"
          "mean_us,p95_us,p99_us,max_us,ms_per_physical_s,save_us,restore_us,first_after_restore_us\n";
    run({100,1,1,0},Policy::selective);
    for(unsigned repeat=1;repeat<=3;++repeat) {
        for(unsigned n:{1,100,512,1000,10000}) compare({n,1,1,0},repeat);
        for(unsigned readers:{1,128}) compare({512,1,1,readers},repeat);
        compare({512,1,16,0},repeat);
        compare({512,16,1,0},repeat);
        compare({512,512,1,0},repeat);
    }
    compare({10000,100,1,0},1);
    compare({10000,10000,1,0},1);
}
