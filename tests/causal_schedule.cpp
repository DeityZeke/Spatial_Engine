#include "causal_schedule.hpp"
#include "activation_fixture.hpp"
#include "activity_mask.hpp"
#include "evidence.hpp"
#include <algorithm>
#include <array>
#include <barrier>
#include <chrono>
#include <utility>
#include <iostream>
#include <stdexcept>
#include <numeric>
#include <random>
#include <source_location>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {
using namespace spatial;
using namespace spatial::examples::activity;
using Clock=std::chrono::steady_clock;
using Time=CausalSchedule::Time;
constexpr Time second=1'000'000'000;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("schedule line "+std::to_string(at.line()));
}
void rejects(auto action,std::source_location at=std::source_location::current()) {
    try {action();}catch(const std::exception &){return;}
    check(false,at);
}
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}

void exact() {
    CausalSchedule scheduler;
    auto noop=[](Time){};
    rejects([&]{scheduler.periodic(0,1,noop);});
    rejects([&]{scheduler.periodic(1,0,noop);});
    rejects([&]{scheduler.periodic(1,1,noop,false,CausalSchedule::never);});
    rejects([&]{scheduler.event({});});
    rejects([&]{scheduler.run(CausalSchedule::never);});
    Time observations=0,updates=0;
    auto publish=scheduler.periodic(20,1,[&](Time due){
        check(updates==due*60/second);
        ++observations;
    },true);
    scheduler.periodic(60,1,[&](Time){++updates;});
    rejects([&]{scheduler.cancel(publish);});
    check(scheduler.nextDeadline()==16666667);
    check(scheduler.run(16666666)==0);
    check(scheduler.run(second)==4 && scheduler.stats().debt==56);
    check(scheduler.stats().coalesced==19 && !observations);
    while(scheduler.nextDeadline()<=second)scheduler.run(second);
    check(observations==1 && updates==60 && scheduler.stats().debt==0);
    check(scheduler.stats().late==59);
    rejects([&]{scheduler.run(0);});
    rejects([&]{scheduler.event(noop);});
    for(unsigned i=1;i<=60;++i)scheduler.run(second+(second*i+59)/60,0);
    check(scheduler.stats().budgetSkips==20 && observations==1 && updates==120);
    check(scheduler.stats().late && scheduler.stats().maxLatenessNs==second-16666667);

    // 40 years of elapsed deadlines without iterative rounding or large
    // products. The independent oracle uses an exact whole-second interval.
    constexpr Time years=40*365*86400ull;
    for(auto [num,den]:std::array<std::pair<unsigned,unsigned>,7>{
            {{15,2},{10,1},{20,1},{30,1},{50,1},{60,1},{120,1}}}) {
        CausalSchedule fast;
        Time last=0;
        fast.periodic(num,den,[&](Time due){last=due;},true,139);
        check(fast.run(years*second+139)==1);
        check(last==years*second+139 && fast.stats().coalesced==years*num/den-1);
        check(fast.nextDeadline()==last+(second*den+num-1)/num);
    }
    CausalSchedule edge;
    edge.periodic(999999937,999999937,noop,true);
    edge.run(CausalSchedule::never-1);
    check(edge.nextDeadline()==CausalSchedule::never);
}

// Register committed producer before slow consumer at a shared deadline.
// Physical inputs arrive between observation deadlines. A slow reader must
// consume the integrated contribution even when both endpoint powers are 0.
void coupling() {
    Time delivered=0,energy=0,ticks=0,seen=0;
    bool hot=false;
    CausalSchedule s;
    s.periodic(60,1,[&](Time){if(hot)energy+=8000;++ticks;});
    auto start=s.event([&](Time){hot=true;});
    auto stop=s.event([&](Time){hot=false;});
    s.periodic(1,1,[&](Time){
        check(!hot && energy%60==0);
        delivered+=std::exchange(energy,0)/60;
    });
    s.periodic(15,2,[&](Time){++seen;},true);
    s.wake(start,200'000'000);
    s.wake(stop,400'000'000);
    for(Time now=0;now<=second*3;now+=second/100)s.run(now);
    check(delivered==1600 && ticks==180 && seen==22);
}

void events() {
    CausalSchedule s;
    Journal journal;
    EvidenceLine line;
    EvidenceSlot<int,Channel::geometry> slot(0,{{0,0,0},{1,1,1}});
    auto ticket=slot.request(line,journal);
    unsigned work=0;
    CausalSchedule::Job dirty;
    dirty=s.event([&](Time due){
        ++work;
        if(work==1) {
            // A second change arrives during preparation. An obsolete
            // result must not consume the newer request.
            auto old=ticket;
            ticket=slot.request(line,journal);
            check(!slot.publish(old,line,journal,3));
            s.wake(dirty,due);
        } else {
            auto published=slot.publish(ticket,line,journal,5);
            check(published && *published==5);
        }
    });
    check(s.nextDeadline()==CausalSchedule::never);
    CausalSchedule replacement;
    replacement.event([](Time){});
    check(!replacement.wake(dirty,1) && !replacement.depth());
    s.wake(dirty,70);s.wake(dirty,33);s.wake(dirty,40);
    check(s.depth()==1 && s.nextDeadline()==33 && s.stats().coalesced==2);
    check(s.run(34)==1 && s.nextDeadline()==35);
    check(s.run(35)==1 && work==2);
    auto ready=slot.lookup(line,journal);
    check(ready && *ready==5);
    s.wake(dirty,99);
    check(s.cancel(dirty) && !s.cancel(dirty));
    s.wake(dirty,100);
    s.reset();
    EvidenceLine next;
    auto fails=s.event([](Time){throw std::runtime_error("prepare failed");});
    s.wake(fails,0);
    check(!s.wake(dirty,1) && s.stats().obsolete==1);
    check(!slot.lookup(next,journal));
    rejects([&]{s.run(0);});
    check(s.nextDeadline()==CausalSchedule::never);
    rejects([&]{s.run(1);});
    s.reset();
    check(s.run(0)==0);
}

void appointments(unsigned n,bool burst=false) {
    // Within a 1024-slot horizon compare a packed direct bucket, a full
    // scan and an indexed heap. Include registration and 1/5 cancellation.
    constexpr unsigned slots=1024;
    std::mt19937 rng(77);
    std::vector<unsigned> when(n);
    for(auto &i:when)i=burst?slots:1+rng()%slots;
    using Fired=std::pair<Time,unsigned>;
    std::vector<Fired> expected,actual;
    expected.reserve(n);
    actual.reserve(n);
    auto start=Clock::now();
    for(unsigned t=1;t<=slots;++t)for(unsigned i=0;i<n;++i)
        if(i%5 && when[i]==t)expected.emplace_back(t,i);
    double direct=us(start);
    start=Clock::now();
    std::array<std::vector<unsigned>,slots+1> buckets;
    for(unsigned i=0;i<n;++i)buckets[when[i]].push_back(i);
    for(unsigned t=1;t<=slots;++t)for(auto i:buckets[t])if(i%5)actual.emplace_back(t,i);
    double bucket=us(start);
    check(actual==expected);
    actual.clear();
    start=Clock::now();
    CausalSchedule s;
    std::vector<CausalSchedule::Job> jobs;
    jobs.reserve(n);
    for(unsigned i=0;i<n;++i) {
        jobs.push_back(s.event([&,i](Time due){actual.emplace_back(due,i);}));
        s.wake(jobs.back(),when[i]);
    }
    double add=us(start);
    start=Clock::now();
    for(unsigned i=0;i<n;i+=5)check(s.cancel(jobs[i]));
    double cancel=us(start);
    start=Clock::now();
    while(s.nextDeadline()<=slots)s.run(s.nextDeadline());
    double expire=us(start);
    check(expected==actual && s.stats().peakDepth==n);
    std::cout<<"events "<<n<<" burst "<<burst<<" scan_us "<<direct<<" bucket_us "<<bucket<<" arm_us "<<add
             <<" cancel_us "<<cancel<<" expire_us "<<expire<<" schedule_B "<<s.storageBytes()<<"\n";
}

void support(unsigned n,unsigned removed) {
    MaterialActivity physics(stock(n));
    Stand stand(n,removed);
    using Activity=MaterialActivity;
    Activity::Timing timing;
    auto step=[&]{return physics.advance(Activity::maxStep,stand.fixed,stand.log,{},{},&timing);};
    step(); // qualify existing contacts
    check(step().evaluated==0);
    auto snapshot=physics;
    auto control=stand;
    auto t=Clock::now();
    control.drop(1);
    auto direct=snapshot.advance(Activity::maxStep,control.fixed,control.log,{},{},&timing);
    double manual=us(t);
    CausalSchedule s;
    auto remove=s.event([&](Time){stand.drop(1);});
    auto dirty=s.event([&](Time){check(physics.body(1).velocity(1).y<0);});
    s.periodic(60,1,[&](Time due){
        auto result=step();
        check(result.evaluated==removed && result.evaluated==direct.evaluated);
        s.wake(dirty,due);
    });
    auto deadline=s.nextDeadline();
    t=Clock::now();
    s.wake(remove,deadline);
    check(s.run(deadline)==3);
    double driven=us(t);
    for(unsigned i=1;i<=n;++i) {
        check(physics.body(i).centre(i)==snapshot.body(i).centre(i));
        check(physics.body(i).velocity(i)==snapshot.body(i).velocity(i));
        check(physics.body(i).revision()==snapshot.body(i).revision());
    }
    check(physics.clock().physical()==snapshot.clock().physical());
    std::cout<<"owners "<<n<<" removed "<<removed<<" manual_us "<<manual
             <<" scheduled_us "<<driven<<" evaluated "<<direct.evaluated
             <<" discovery_us "<<timing.discoveryUs<<" solve_us "<<timing.solveUs
             <<" publish_us "<<timing.publicationUs<<"\n";
}

void rates() {
    // One hour of full obligations including one dirty event and one
    // redundant request per physical commit and an independent observer.
    CausalSchedule s;
    Time deliveries=0,publications=0,ticks=0;
    auto dirty=s.event([&](Time){++deliveries;});
    s.periodic(60,1,[&](Time t){
        ++ticks;
        s.wake(dirty,t);s.wake(dirty,t);
    });
    s.periodic(20,1,[&](Time){++publications;},true);
    auto capacity=s.storageBytes();
    auto start=Clock::now();
    while(s.nextDeadline()<=3600*second)s.run(s.nextDeadline());
    double elapsed=us(start);
    check(s.storageBytes()==capacity && s.stats().coalesced==216000);
    check(ticks==216000 && deliveries==ticks && publications==72000 && !s.stats().debt);
    std::cout<<"ticks "<<ticks<<" deliveries "<<deliveries<<" publications "<<publications
             <<" callbacks "<<s.stats().executed<<" coalesced "<<s.stats().coalesced
             <<" us_per_tick "<<elapsed/ticks<<" peak_depth "<<s.stats().peakDepth
             <<" schedule_B "<<s.storageBytes()<<"\n";
}

// Diagnostics only. Simulated independent periodic maintenance has the
// same count and arithmetic in every run. A flexible initial deadline is
// necessary here. Physical production transitions are never staggered.
std::uint32_t mix(std::uint32_t x,unsigned cost) {
    while(cost--)x=(x^(x>>16))*0x7feb352d;
    return x;
}
void distribution(std::vector<double> &samples) {
    std::sort(samples.begin(),samples.end());
    std::cout<<" mean_us "<<std::accumulate(samples.begin(),samples.end(),0.)/samples.size()
             <<" p95_us "<<samples[samples.size()*95/100]<<" p99_us "<<samples[samples.size()*99/100]
             <<" max_us "<<samples.back()<<"\n";
}
void phases() {
    constexpr unsigned n=3000,cycles=20;
    std::vector<std::uint32_t> control;
    for(auto mode:{"together","id","hash","cost"}) {
        std::string_view policy=mode;
        CausalSchedule s(4,n);
        std::vector<std::uint32_t> values(n);
        std::array<unsigned,60> loads{};
        for(unsigned i=0;i<n;++i) {
            unsigned cost=i%60==0?500:8;
            unsigned bin=policy=="together"?0:policy=="id"?i%60:policy=="hash"?mix(i,4)%60:
                unsigned(std::min_element(loads.begin(),loads.end())-loads.begin());
            loads[bin]+=cost;
            s.periodic(1,1,[&,i,cost](Time){values[i]=mix(values[i]+i+1,cost);},
                       false,Time(bin)*second/60);
        }
        std::vector<double> samples;
        samples.reserve(cycles*60);
        unsigned peak=0;
        for(Time i=60;i<(cycles+1)*60;++i) {
            auto t=Clock::now();
            peak=std::max(peak,s.run((i*second+59)/60));
            samples.push_back(us(t));
        }
        check(s.stats().executed==cycles*n && !s.stats().debt);
        if(control.empty())control=values;
        check(values==control);
        std::cout<<"phase "<<mode<<" peak_jobs "<<peak<<" peak_units "
                 <<*std::max_element(loads.begin(),loads.end())<<" max_lag_ns "<<s.stats().maxLatenessNs;
        distribution(samples);
    }
}

// Only immutable input and non-overlapping output ranges cross the barrier.
// Compare traversal and partition costs on an identical synthetic kernel.
// A ready sorted list or a ready mask is assumed. No activation cost here.
void traversal(unsigned n) {
    constexpr unsigned total=10000,sweeps=100;
    std::array<std::uint64_t,(total+63)/64> dirty{};
    std::vector<unsigned> indices(total);
    std::iota(indices.begin(),indices.end(),0);
    std::mt19937 rng(443);
    std::shuffle(indices.begin(),indices.end(),rng);
    indices.resize(n);
    std::sort(indices.begin(),indices.end());
    for(auto i:indices)dirty[i/64]|=UINT64_C(1)<<(i%64);
    std::vector<std::uint32_t> values(total),reference;
    auto visit=[&](unsigned i){values[i]=mix(values[i]+i+1,32);};
    auto process=[&](unsigned first,unsigned last) {
        for(unsigned i=first;i<last;++i)visit(indices[i]);
    };
    auto trial=[&](auto action) {
        std::fill(values.begin(),values.end(),0);
        auto t=Clock::now();
        for(unsigned i=0;i<sweeps;++i)action();
        double elapsed=us(t);
        if(reference.empty())reference=values;
        check(values==reference);
        return elapsed/sweeps;
    };
    double dense=trial([&]{
        for(unsigned i=0;i<total;++i)if((dirty[i/64]>>(i%64))&1)visit(i);
    });
    double bits=trial([&]{eachSetBit(dirty,visit);});
    double list=trial([&]{process(0,n);});
    std::barrier sync(2);
    std::jthread worker([&]{
        for(unsigned i=0;i<sweeps;++i) {
            sync.arrive_and_wait();
            process(n/2,n);
            sync.arrive_and_wait();
        }
    });
    double split=trial([&]{
        sync.arrive_and_wait();
        process(0,n/2);
        sync.arrive_and_wait();
    });
    std::cout<<"dirty "<<n<<" dense_us "<<dense<<" mask_us "<<bits
             <<" list_us "<<list<<" split_us "<<split<<"\n";
}

// Replay a timestamped command trace. A replay counts host opportunities,
// including empty probes. It deliberately removes kernel sleep jitter.
void opportunities() {
    constexpr std::array<Time,9> trace{131,80000,250000,50000001,70000002,
                                     278100000,772200000,772201000,999999999};
    for(bool active:{false,true})for(auto strategy:{"poll","periodic","deadline","signal"}) {
        std::string_view mode=strategy;
        unsigned count=0,probes=0,commits=0,drains=0;
        std::size_t received=0,consumed=0;
        Time maxWait=0,t=0;
        CausalSchedule s;
        auto deliver=s.event([&](Time) {
            ++drains;
            while(consumed<received)maxWait=std::max(maxWait,t-trace[consumed++]);
        });
        if(active)s.periodic(60,1,[&](Time){++commits;});
        auto started=Clock::now();
        for(;;) {
            while(received<trace.size() && trace[received]<=t) {
                s.wake(deliver,trace[received]);
                ++received;
            }
            ++probes;
            count+=s.run(t);
            if(t==second)break;
            if(mode=="poll")t+=1000;
            else if(mode=="periodic")t=(Time(probes)*second+59)/60;
            else {
                t=std::min(s.nextDeadline(),second);
                if(mode=="signal" && received<trace.size())t=std::min(t,trace[received]);
            }
        }
        check(consumed==trace.size() && commits==(active?60u:0u));
        check(count==drains+commits);
        std::cout<<"host "<<mode<<" active "<<active<<" probes "<<probes<<" commits "<<commits
                 <<" drains "<<drains<<" worst_command_ns "<<maxWait<<" replay_us "<<us(started)<<"\n";
    }
}

}
int main(int argc,char **argv) {
    exact(); coupling(); events(); appointments(128); support(128,1); rates();
    if (argc==2 && std::string_view(argv[1])=="--bench") {
        appointments(10000); appointments(10000,true); support(10000,1); support(10000,10000);
        phases();
        opportunities();
        for(unsigned n:{1,32,512,2000,5000,10000})traversal(n);
    }
}
