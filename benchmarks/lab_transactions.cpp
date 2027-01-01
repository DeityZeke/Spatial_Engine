// Headless 60 Hz station costs. Use LAB_ALLOCATIONS only for a separate
// allocation census. Counters here assume the single-threaded driver below.
#include "draft_site.hpp"
#include "heat_lab.hpp"
#include "replay_station.hpp"
#include "wheel_lab.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <stdexcept>

namespace {
struct Cost {
    std::size_t calls{},bytes{},largest{},live{},peak{};
};
Cost cost;
}
#ifdef LAB_ALLOCATIONS
struct alignas(std::max_align_t) Prefix {std::size_t size;};
void *operator new(std::size_t size) {
    if(size>SIZE_MAX-sizeof(Prefix))throw std::bad_alloc();
    auto *p=static_cast<Prefix *>(std::malloc(sizeof(Prefix)+size));
    if(!p)throw std::bad_alloc();
    p->size=size;
    ++cost.calls;
    cost.bytes+=size;
    cost.largest=std::max(cost.largest,size);
    cost.live+=size;
    cost.peak=std::max(cost.peak,cost.live);
    return p+1;
}
void *operator new[](std::size_t n) {return ::operator new(n);}
void operator delete(void *ptr) noexcept {
    if(ptr) {
        auto *p=static_cast<Prefix *>(ptr)-1;
        cost.live-=p->size;
        std::free(p);
    }
}
void operator delete(void *p,std::size_t) noexcept {::operator delete(p);}
void operator delete[](void *p) noexcept {::operator delete(p);}
void operator delete[](void *p,std::size_t) noexcept {::operator delete(p);}
#endif

namespace {
using namespace clearing;
using namespace clearing::shared;
using Clock=std::chrono::steady_clock;
using namespace std::chrono;
using enum Trial;
constexpr unsigned warm=12, spanTicks=228;
void require(bool condition) {
    if(!condition)throw std::runtime_error("invalid benchmark trace");
}
struct Series {
    const char *label,*path;
    unsigned round,owners,events;
    std::vector<long long> elapsed;
    void time(unsigned n,auto step,auto finish,std::size_t bodyBytes=0) {
        elapsed.resize(n);
        cost=Cost{.live=cost.live,.peak=cost.live};
        auto initial=cost.live;
        long long total=0;
        for(unsigned i=0;i<n;++i) {
#ifdef LAB_ALLOCATIONS
            step(i);
#else
            auto start=Clock::now();
            step(i);
            elapsed[i]=duration_cast<nanoseconds>(Clock::now()-start).count();
            total+=elapsed[i];
#endif
        }
        auto result=cost;
        auto bytes=finish();
        std::sort(elapsed.begin(),elapsed.end());
        auto p=[&](unsigned percent){return elapsed[(percent*n+99)/100-1];};
        std::printf("%s,%s,%u,%u,%u,%u,%lld,%lld,%lld,%lld,%lld,%zu,%zu,%zu,%zu,%lld,%zu,%u,%zu\n",
            label,path,round,owners,events,n,total,p(50),p(95),p(99),elapsed.back(),
            result.calls,result.bytes,result.largest,result.peak-initial,
            (long long)result.live-(long long)initial,bytes.size(),records::checksum(bytes),bodyBytes);
        std::fflush(stdout);
    }
};
unsigned index(Trial id) {return unsigned(stationIndex(unsigned(id)));}
save::Bytes snapshot(const Laboratory &lab) {
    records::Writer w;
    lab.write(w);
    return std::move(w.data);
}
save::Bytes stationRun(const char *label,std::initializer_list<Trial> ids,unsigned events,
                       unsigned round,bool staged) {
    using Mode=Laboratory::Advancement;
    Laboratory lab(staged?Mode::staged:Mode::reviewed);
    for(auto id:ids) {
        require(lab.operate(index(id),' '));
        if(id==clock)for(unsigned i=0;i<events;++i)require(lab.operate(index(id),'V'));
    }
    for(unsigned i=0;i<warm;++i)lab.advance();
    Series{label,staged?"staged":"reviewed",round,unsigned(ids.size()),events,{}}.time(
        spanTicks,[&](unsigned){lab.advance();},[&]{
            for(auto id:ids) {
                auto s=lab.inspect(index(id));
                require(!s.failed && s.steps==warm+spanTicks);
            }
            return snapshot(lab);
        });
    return snapshot(lab);
}
void station(const char *label,std::initializer_list<Trial> ids,unsigned events,unsigned round) {
    auto a=stationRun(label,ids,events,round,round%2==0);
    auto b=stationRun(label,ids,events,round,round%2!=0);
    require(a==b);
}
void refusal(Trial id,unsigned round) {
    // Include the first operation requiring a clean model after the refusal,
    // so that deferring reconstruction can never look like eliminating it.
    for(bool staged:{round%2==0,round%2!=0}) {
        using Mode=Laboratory::Advancement;
        Laboratory lab(staged?Mode::staged:Mode::reviewed);
        unsigned i=index(id),events=id==clock?512:1;
        int key=id==clock?'V':'F';
        require(lab.operate(i,' '));
        for(unsigned n=0;n<120;++n)lab.advance();
        for(unsigned n=0;n<events;++n)require(lab.operate(i,key));
        auto before=snapshot(lab);
        auto sample=lab.inspect(i);
        Series{id==clock?"refuse_full":"refuse_pulse",staged?"staged":"reviewed",round,1,events,{}}.time(
            100,[&](unsigned){
                require(!lab.operate(i,key) && lab.operate(i,' ') && lab.operate(i,' '));
            },[&]{
                require(lab.inspect(i).values==sample.values && snapshot(lab)==before);
                return before;
            });
    }
}
void recipe(unsigned ticks,unsigned events,unsigned round) {
    ReplayStation owner(clock);
    for(unsigned j=0;j<events;++j)require(owner.key('V'));
    for(unsigned j=0;j<ticks;++j)owner.advance();
    auto initial=owner.checkpoint();
    save::Bytes last;
    auto label=ticks?"recipe_240":"recipe_0";
    Series{label,"checkpoint",round,1,events,{}}.time(spanTicks,[&](unsigned){
        last=owner.checkpoint();
    },[&]{require(last==initial);return last;});
    std::optional<ReplayStation> replacement;
    Series{label,"restore",round,1,events,{}}.time(100,[&](unsigned){
        replacement=ReplayStation::restore(clock,initial);
    },[&]{
        require(replacement->sample()==owner.sample());
        return replacement->checkpoint();
    });
}
template<class T> void control(const char *label,T lab,auto step,unsigned round) {
    for(unsigned i=1;i<=warm;++i)step(lab,i);
    auto bytes=[&] {
        if constexpr(requires {lab.saveState();})return lab.saveState();
        else return lab.checkpoint();
    };
    // Keep each copy observable, including its destruction, across the timing window.
    const T *volatile escape=nullptr;
    Series{label,"copy",round,1,0,{}}.time(spanTicks,[&](unsigned){
        T copy(lab);
        escape=&copy;
        escape=nullptr;
    },bytes,sizeof(T));
    Series{label,"direct",round,1,0,{}}.time(spanTicks,[&](unsigned i){step(lab,i+warm+1);},bytes,sizeof(T));
}
void run(unsigned round) {
    control("wheel",WheelLab(2,{180,240}),[](WheelLab &m,unsigned){m.advance();},round);
    control("heat",HeatLab(Style::grid),[](HeatLab &m,unsigned){m.tick();},round);
    control("air",DraftSite(true,Style::grid,LabModels::all),
        [](DraftSite &m,unsigned step){if(step%3==0)m.step();},round);
    station("idle",{},0,round);
    station("pendulum",{pendulum},0,round);
    station("wheel",{wheel},0,round);
    station("heat",{heat},0,round);
    station("air",{air},0,round);
    station("range",{range},0,round);
    station("valley",{valley},0,round);
    station("event_air",{diffusion},0,round);
    for(unsigned count:{0,32,256,512}) {
        recipe(0,count,round);
        recipe(warm+spanTicks,count,round);
        station("clock",{clock},count,round);
    }
    station("mixed",{pendulum,wheel,heat,air,range,valley,diffusion,clock},256,round);
    refusal(clock,round);
    refusal(diffusion,round);
}
}

int main(int argc,char **argv) try {
    unsigned rounds=argc==2?unsigned(std::stoul(argv[1])):1;
    require(rounds>0 && rounds<100);
    std::puts("trial,path,round,owners,events,n,total_ns,p50_ns,p95_ns,p99_ns,max_ns,"
              "allocations,bytes,largest,peak_delta,live_delta,save_bytes,checksum,body_bytes");
    for(unsigned i=1;i<=rounds;++i)run(i);
} catch(const std::exception &e) {
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
