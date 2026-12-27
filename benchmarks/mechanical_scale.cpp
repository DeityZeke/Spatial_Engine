// Population measurements for independently advanced M1 assemblies.
#include "mechanical_lab.hpp"
#include "gear_lab.hpp"
#include "train_lab.hpp"
#include "peg_lab.hpp"
#include "mill_lab.hpp"
#include <chrono>
#include <cstddef>
#include <type_traits>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <limits>
#include <new>
#include <string_view>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

// Single-threaded executable only. Requested C++ heap bytes, without
// allocator padding. No changes to any library's allocator or data layout.
namespace heap {
struct alignas(std::max_align_t) Header { size_t bytes; };
size_t live,peak,calls;
void *acquire(size_t size) {
    if(size>std::numeric_limits<size_t>::max()-sizeof(Header)) throw std::bad_alloc();
    auto p=static_cast<Header *>(std::malloc(sizeof(Header)+size));
    if(!p) throw std::bad_alloc();
    p->bytes=size;
    live+=size;
    ++calls;
    peak=std::max(peak,live);
    return p+1;
}
void release(void *pointer) noexcept {
    if(!pointer) return;
    auto p=static_cast<Header *>(pointer)-1;
    live-=p->bytes;
    std::free(p);
}
}
void *operator new(size_t n) {return heap::acquire(n);}
void *operator new[](size_t n) {return heap::acquire(n);}
void operator delete(void *p) noexcept {heap::release(p);}
void operator delete[](void *p) noexcept {heap::release(p);}
void operator delete(void *p,size_t) noexcept {heap::release(p);}
void operator delete[](void *p,size_t) noexcept {heap::release(p);}

namespace {
using namespace clearing;
using namespace spatial::mechanics;
using Clock=std::chrono::steady_clock;
constexpr double dt=1./60;

double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
double cpuMs() {
#ifdef _WIN32
    FILETIME create,exit,kernel,user;
    if(!GetProcessTimes(GetCurrentProcess(),&create,&exit,&kernel,&user))
        throw std::runtime_error("GetProcessTimes");
    auto ms=[](FILETIME t){return (double(t.dwHighDateTime)*4294967296.+t.dwLowDateTime)*.0001;};
    return ms(kernel)+ms(user);
#else
    return double(std::clock())*1000/CLOCKS_PER_SEC;
#endif
}
size_t resident() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS info{};
    if(GetProcessMemoryInfo(GetCurrentProcess(),&info,sizeof(info))) return info.WorkingSetSize;
#endif
    return 0;
}
struct Counts {
    uint64_t candidates{},tests{},steps{},pushes{},reuse{},entries{},exits{};
};
struct Reading {
    double speed,work,balance;
};
Reading read(const Assembly &a,double t) {
    auto m=a.sample(t);
    return {m.omega,m.useful,m.residual(a.properties().inertia)};
}
Reading read(const ToothContact &a,double) {
    auto s=a.accepted();
    return {s.motion.speedB,s.motion.a.useful,s.residual(a.shapeA().rotor.inertia,a.shapeB().rotor.inertia)};
}
Reading read(const GearTrain &a,double) {
    auto s=a.accepted();
    return {s.speed.z,s.useful,s.residual(a.inertias())};
}
template<class Lab>
Reading read(const Lab &a,double) {
    auto s=a.body().accepted();
    return {s.speed.z,s.useful,s.residual(a.body().inertias())};
}
void advance(Assembly &a,int tick,bool change,Counts &) {
    if(change && !a.settings().drive) a.set(tick*dt,{4,0,2});
    a.set((tick+1)*dt,a.settings());
}
void advance(ToothContact &a,int,bool change,Counts &n) {
    bool held=a.last().retained;
    a.advance({{6},{0,0,change?3.:2.}},dt);
    auto s=a.last();
    n.candidates+=s.candidates;
    n.tests+=s.tested;
    n.steps+=s.steps;
    n.pushes+=s.impulses;
    n.reuse+=s.retained;
    n.entries+=!held && s.retained;
    n.exits+=held && !s.retained;
}
void advance(GearTrain &a,int,bool change,Counts &n) {
    a.advance({6,change?3.:2.,0},dt);
    auto s=a.last();
    n.steps+=s.steps;
    for(int i:{0,1}) {
        n.candidates+=s.mesh[i].candidates;
        n.tests+=s.mesh[i].tested;
        n.pushes+=s.mesh[i].impulses;
        n.reuse+=s.held[i];
    }
}
template<class Lab>
void cylinders(Lab &a,Counts &n) {
    a.advance();
    auto &g=a.body().geometry();
    auto s=a.body().last();
    // One full nested pair loop per substep and one end check.
    n.candidates+=g.front().parts.size()*g.back().parts.size()*(s.steps+1);
    n.steps+=s.steps;
    n.tests+=s.tests;
    n.pushes+=s.pushes;
}
void advance(PegLab &a,int,bool,Counts &n) {cylinders(a,n);}
void advance(MillLab &a,int,bool change,Counts &n) {
    if(change && !a.speed()) a.key(' ');
    else if(change) {
        for(int k=0;k<6;++k) a.key('Q');
        a.key('L');
    }
    cylinders(a,n);
}

enum class Disturb { none,together,stagger };
struct Case {
    const char *name;
    int count,scheduled;
    Disturb event{};
    double spacing{};
};
void step(auto &a,int i,int tick,Disturb event,Counts &counts) {
    int at=120+(event==Disturb::stagger?i%30:0);
    bool change=event!=Disturb::none && tick>=at;
    // For mills the controls are relative edits. Pair and train inputs
    // describe absolute settings for the whole appointment.
    if constexpr(std::is_same_v<std::decay_t<decltype(a)>,MillLab>) change=change && tick==at;
    advance(a,tick,change,counts);
}
struct Phase {
    const char *name;
    int begin,end;
    Counts stats{};
    std::array<double,90> ms{};
    double cpu{},total{},work{},error{};
    size_t live{},extra{},calls{},rss{};
    int moving{};
};

template<class Make>
void run(Case c,int repeat,Make make) {
    using T=decltype(make(0));
    auto before=heap::live;
    auto initCalls=heap::calls;
    heap::peak=before;
    auto start=Clock::now();
    std::vector<T> population;
    population.reserve(c.count);
    for(int i=0;i<c.count;++i) population.emplace_back(make(i));
    auto setup=elapsed(start);
    auto setupCalls=heap::calls-initCalls;
    auto setupPeak=heap::peak-before;
    Phase phases[]={{"start",0,30},{"running",30,120},
                    {c.event==Disturb::none?"continued":"changed",120,180}};
    for(auto &p:phases) {
        auto calls=heap::calls;
        heap::peak=heap::live;
        double cpu=cpuMs();
        for(int tick=p.begin;tick<p.end;++tick) {
            auto t=Clock::now();
            for(int i=0;i<c.scheduled;++i) step(population[i],i,tick,c.event,p.stats);
            p.ms[tick-p.begin]=elapsed(t);
            p.total+=p.ms[tick-p.begin];
        }
        p.cpu=cpuMs()-cpu;
        p.live=heap::live-before;
        p.extra=heap::peak-heap::live;
        p.calls=heap::calls-calls;
        p.rss=resident();
        for(auto &a:population) {
            auto r=read(a,p.end*dt);
            if(!std::isfinite(r.speed+r.work+r.balance) || std::abs(r.balance)>1e-6)
                throw std::runtime_error("ledger");
            p.work+=r.work;
            p.error=std::max(p.error,std::abs(r.balance));
            p.moving+=r.speed!=0;
        }
    }
    // Independent observation, checkpoint extraction and scene creation
    // after physics. No retained output buffers between assemblies.
    double checksum=0;
    start=Clock::now();
    for(int k=0;k<16;++k) for(auto &a:population) {
        auto r=read(a,180*dt);
        checksum+=r.speed+r.work+r.balance;
    }
    double scan=elapsed(start)/16;
    size_t bytes=0;
    start=Clock::now();
    for(auto &a:population) bytes+=a.checkpoint().size();
    double save=elapsed(start);
    double scene=0;
    size_t items=0;
    if constexpr(std::is_same_v<T,MillLab> || std::is_same_v<T,PegLab>) {
        start=Clock::now();
        for(auto &a:population) items+=a.scene(Style::grid,true).items.size();
        scene=elapsed(start);
    }
    // Exact three-second single-owner replay, with extra reads every tick.
    for(int i:{0,c.scheduled-1}) {
        auto a=make(i);
        Counts scratch;
        for(int tick=0;tick<180;++tick) {
            step(a,i,tick,c.event,scratch);
            auto r=read(a,(tick+1)*dt);
            if(!std::isfinite(r.speed+r.work+r.balance)) throw std::runtime_error("sample");
        }
        if constexpr(std::is_same_v<T,Assembly>) {
            double t=c.event==Disturb::none?3.:(60-(c.event==Disturb::stagger?i%30:0))*dt;
            double w=2*t/a.properties().inertia;
            if(std::abs(a.accepted().omega-w)>1e-10 || std::abs(a.accepted().useful-w*t)>1e-10)
                throw std::runtime_error("constant acceleration");
        }
        if(a.checkpoint()!=population[i].checkpoint()) throw std::runtime_error("population changed history");
    }
    if(!repeat) return;
    for(auto &p:phases) {
        int n=p.end-p.begin;
        std::sort(p.ms.begin(),p.ms.begin()+n);
        auto q=[&](int pct){return p.ms[(pct*n+99)/100-1];};
        std::printf("%s,%d,%d,%d,%.0f,%d,%s,%d,%d",c.name,c.count,c.scheduled,c.count-c.scheduled,
                    c.spacing*(c.count-1),repeat,p.name,n,p.moving);
        for(double value:{setup,p.total,p.cpu,p.total*60/n,p.cpu*60/n,p.total/n,q(50),q(95),q(99),q(100)})
            std::printf(",%.7g",value);
        auto &s=p.stats;
        std::printf(",%zu,%zu,%zu,%zu,%zu,%zu",setupCalls,setupPeak,p.live,p.extra,p.calls,p.rss);
        for(auto v:{s.steps,s.candidates,s.tests,s.pushes,s.reuse,s.entries,s.exits})
            std::printf(",%llu",static_cast<unsigned long long>(v));
        std::printf(",%.10g,%.6g,%.8g,%.8g,%zu,%.8g,%zu,%.12g\n",p.work,p.error,scan,save,bytes,scene,items,checksum);
    }
    std::fflush(stdout);
}
void suite() {
    auto bare=MechanicalLab().body();
    for(int n:{1,10,100,1000,10000,100000}) {
        for(int mode:{0,1,2}) {
            if(mode==1 && n!=10000) continue;
            if(mode==2 && n<100) continue;
            int scheduled=mode==2?10:n;
            double spacing=mode==1?65536:2;
            Case c{mode==2?"shaft_ten":mode==1?"shaft_far":"shaft",n,scheduled,Disturb::none,spacing};
            auto make=[&](int i) {
                auto mount=bare.mount();
                mount.frame.origin.x=i*spacing;
                mount.id=i+1;
                Assembly a(mount,{bare.parts().front()});
                if(i<scheduled) a.set(0,{4,0,2});
                return a;
            };
            for(int repeat=1;repeat<=(n==10000?3:1);++repeat) run(c,repeat,make);
        }
    }
    GearPair pair=GearLab(1).body();
    auto train=TrainLab(1).body().recipe();
    for(int n:{1,10,100,1000}) {
        for(int rep=1;rep<=(n==100?3:1);++rep) {
            for(bool adaptive:{false,true}) {
                if(n>100 && !adaptive) continue;
                auto gears=[&](int) {
                    ToothContact a(pair);
                    a.setAdaptive(adaptive);
                    return a;
                };
                run({adaptive?"adaptive":"geometry",n,n,Disturb::together},rep,gears);
                if(adaptive && n==100) run({"adaptive_stagger",n,n,Disturb::stagger},rep,gears);
                if(n<=100) run({adaptive?"train_adaptive":"train_geometry",n,n,Disturb::together},rep,
                    [&](int) { GearTrain a(train); a.setAdaptive(adaptive); return a; });
            }
            if(n>100) continue;
            run({"peg",n,n},rep,[](int){return PegLab(2);});
            run({"sail",n,n},rep,[](int){return PegLab(2,true,true);});
            run({"mill_fixed",n,n},rep,[](int){return MillLab(1);});
            run({"mill_yaw",n,n,Disturb::together},rep,[](int){return MillLab(2);});
            if(n==100) run({"mill_stagger",n,n,Disturb::stagger},rep,[](int){return MillLab(2);});
            run({"mill_rest",n,n},rep,[](int){MillLab a(2); a.key(' ');return a;});
            run({"mill_mixed",n,n},rep,[](int i) {
                MillLab a(i%4==1?4:i%4==2?5:2);
                if(i%4==3) a.key(' ');
                return a;
            });
        }
    }
}

// Control for synchronized work and the higher speeds reached later in
// the trial. Reconstruct all machines from the same 8 s state.
void extension() {
    MillLab mill;
    for(int k=0;k<480;++k) mill.advance();
    auto snapshot=mill.checkpoint();
    auto prime=[&](int){return MillLab::restore(snapshot);};
    auto calm=[](int){MillLab a; a.key(' ');return a;};
    for(int rep=1;rep<=3;++rep) {
        run({"mill_late",100,100},rep,prime);
        run({"mill_wake",100,100,Disturb::together},rep,calm);
        run({"mill_wake_stagger",100,100,Disturb::stagger},rep,calm);
        auto bare=MechanicalLab().body();
        auto resting=[&](int i) {
            auto mount=bare.mount();
            mount.frame.origin.x=i*2;
            mount.id=i+1;
            return Assembly(mount,{bare.parts().front()});
        };
        run({"shaft_wake",10000,10000,Disturb::together,2},rep,resting);
        run({"shaft_wake_stagger",10000,10000,Disturb::stagger,2},rep,resting);
    }
}
}
int main(int argc,char **argv) {
    bool late=argc==2 && std::string_view(argv[1])=="--late";
    if(argc!=1 && !late) return 2;
    std::puts("case,resident,scheduled,skipped,extent_m,repeat,phase,ticks,moving_output,"
              "setup_ms,advance_ms,cpu_ms,ms_per_sim_s,cpu_ms_per_sim_s,mean_ms,median_ms,p95_ms,p99_ms,max_ms,"
              "setup_allocs,setup_peak_B,live_B,step_peak_extra_B,step_allocs,process_resident_B,"
              "substeps,candidates,tests,impulses,reused,entries,exits,"
              "cumulative_load_J,max_endpoint_residual_J,read_ms,save_ms,save_B,grid_scene_ms,items,read_checksum");
    run({"warm",2,2,Disturb::together},0,[](int){return MillLab(2);});
    if(late) extension();
    else suite();
}
