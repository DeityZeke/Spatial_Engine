#include "dry_fork.hpp"
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <new>
#include <source_location>
#include <string_view>

// Same accounting scope as mechanical_scale.cpp. Process-local and
// single-threaded. Includes ordinary new/new[] requests and vector slack.
namespace heap {
struct alignas(std::max_align_t) Header {size_t bytes;};
size_t live{},peak{},calls{};
void *allocate(size_t n) {
    if(n>SIZE_MAX-sizeof(Header))throw std::bad_alloc();
    auto p=static_cast<Header *>(std::malloc(sizeof(Header)+n));
    if(!p)throw std::bad_alloc();
    p->bytes=n;
    ++calls;
    live+=n;
    peak=std::max(peak,live);
    return p+1;
}
void release(void *p) {
    if(!p)return;
    auto h=static_cast<Header *>(p)-1;
    live-=h->bytes;
    std::free(h);
}
}
void *operator new(size_t n){return heap::allocate(n);}
void *operator new[](size_t n){return heap::allocate(n);}
void operator delete(void *p) noexcept {heap::release(p);}
void operator delete[](void *p) noexcept {heap::release(p);}
void operator delete(void *p,size_t) noexcept {heap::release(p);}
void operator delete[](void *p,size_t) noexcept {heap::release(p);}

namespace {
using namespace spatial;
using namespace formations;
using F=DryFork;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Dry Fork measurement at "+std::to_string(at.line()));
}

struct Audit {
    double maxKg{},maxJ{},maxSpeed{},forward{},back{};
    unsigned firstGate{},firstExit{},onePercent{},half{},empty{};
    void observe(const F &f) {
        auto &s=f.state();
        auto sum=s.supply;
        sum.add(s.side);sum.add(s.exit);
        for(unsigned j=0;j<F::rows;++j) {
            sum.add(f.contents(j));
            maxSpeed=std::max(maxSpeed,std::abs(f.velocity(j)));
            check(f.level(j)<=f.ceiling(j));
        }
        maxKg=std::max(maxKg,std::abs(sum.kg-F::supplyKg));
        maxJ=std::max(maxJ,std::abs(sum.joules-F::initialJ));
        check(maxKg<1.e-5 && maxJ<1.);
        forward+=std::max(0.,s.flux)*F::dt;
        back+=std::max(0.,-s.flux)*F::dt;
        if(!firstGate && forward+back>=1.)firstGate=s.ticks;
        if(!firstExit && s.exit.kg>=1000.)firstExit=s.ticks;
        if(!onePercent && s.exit.kg>=F::supplyKg*.01)onePercent=s.ticks;
        if(!half && s.exit.kg>=F::supplyKg*.5)half=s.ticks;
        if(!empty && !f.stored())empty=s.ticks;
    }
};
void history(const F &base) {
    std::cout<<"trial,s,ticks,feed,closed,branch,supply_m3,transit_m3,exit_m3,diverted_m3,"
        "gate_m3_s,exit_m3_s,branch_m3_s,forward_m3,reverse_m3,upstream_m,gate_upper_m,gate_lower_m,"
        "exit_m,gate_row_m_s,max_speed_m_s,max_error_kg,max_error_J,gate_1m3_s,exit_1m3_s,exit_12m3_s,"
        "exit_600m3_s,empty_s\n";
    for(std::string_view trial:{"open","blocked","open_at_60","divert","split","reverse","pulse","pulse_no_momentum"}) {
        auto f=base;
        if(trial=="blocked" || trial=="open_at_60" || trial=="divert")f.toggleGate();
        if(trial=="divert" || trial=="split")f.toggleBranch();
        f.release(trial=="reverse");
        Audit a;
        for(int sec=1;sec<=3600;++sec) {
            if(sec==61 && trial=="open_at_60")f.toggleGate();
            if(sec==11 && trial.starts_with("pulse"))f.stop();
            for(int k=0;k<60;++k) {
                if(trial=="pulse_no_momentum")f.advanceWithoutMomentum();
                else f.advance();
                a.observe(f);
            }
            if(sec>1 && sec!=5 && sec!=61 && sec!=45 && !(sec<=120 && sec%10==0) &&
               sec!=180 && sec!=240 && sec!=300 && sec!=600 && sec!=3600)continue;
            auto &s=f.state();
            std::cout<<trial<<','<<sec<<','<<s.ticks<<','<<s.feed<<','<<s.closed<<','<<s.branch<<','
                     <<s.supply.kg/1000.<<','<<f.stored()/1000.<<','<<s.exit.kg/1000.<<','<<s.side.kg/1000.
                     <<','<<s.flux<<','<<s.outflow<<','<<s.diversion<<','<<a.forward<<','<<a.back
                     <<','<<f.level(0)<<','<<f.level(15)<<','<<f.level(16)<<','<<f.level(31)<<','<<f.velocity(15)
                     <<','<<a.maxSpeed<<','<<a.maxKg<<','<<a.maxJ<<','<<a.firstGate/60.<<','<<a.firstExit/60.
                     <<','<<a.onePercent/60.<<','<<a.half/60.<<','<<a.empty/60.<<'\n';
        }
    }
}
void geometry(const F &f) {
    std::cout<<"row,z0_m,z1_m,exit_center_x_m,floor_m,ceiling_m,capacity_m3,one_metre_m3,one_metre_exit_m2\n";
    for(unsigned j=0;j<F::rows;++j)
        std::cout<<j<<','<<F::z0+F::pitch*j<<','<<F::z0+F::pitch*(j+1)<<','<<f.centerX(j)
                 <<','<<f.bottom(j)<<','<<f.ceiling(j)<<','<<f.capacity(j,f.ceiling(j))<<','
                 <<f.capacity(j,f.bottom(j)+1.)<<','<<f.area(j,f.bottom(j)+1.)<<'\n';
}
void scale(const F &base) {
    std::cout<<"total,active,steps,sample,us_per_tick,peak_extra_B,heap_calls,retained_B,gate_sum_m3_s\n";
    auto flow=base;
    flow.release();
    for(unsigned k=0;k<1800;++k)flow.advance();
    for(unsigned n:{1,10,100,1000})for(unsigned active:{0u,n/10,n}) {
        if(n==1 && !active)continue;
        constexpr unsigned steps=60;
        for(unsigned i=0;i<=7;++i) {
            std::vector<F> items(n,base);
            size_t bytes=0;
            for(unsigned k=0;k<n;++k) {
                if(k<active)items[k]=flow;
                bytes+=items[k].storageBytes();
            }
            auto start=Clock::now();
            auto held=heap::live,calls=heap::calls;
            heap::peak=held;
            for(unsigned t=0;t<steps;++t)for(auto &item:items)item.advance();
            auto us=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/steps;
            auto added=heap::calls-calls,peak=heap::peak-held;
            double sum=0;
            for(auto &item:items)sum+=item.state().flux;
            check(!added && !peak && (active?sum>0:sum==0));
            if(i)std::cout<<n<<','<<active<<','<<steps<<','<<i<<','<<us<<','<<peak<<','<<added<<','
                          <<bytes<<','<<sum<<'\n';
        }
    }
}
void profile(const Landscape &land,const F &base) {
    std::cout<<"case,batch,sample,us_per_op,heap_calls,peak_extra_B,retained_B,record_B,check\n";
    F input=base;
    input.release();
    for(unsigned t=0;t<1800;++t)input.advance();
    auto record=input.checkpoint();
    for(unsigned i=0;i<=9;++i) {
        auto time=[&](const char *label,unsigned n,auto action) {
            auto bytes=heap::live,calls=heap::calls;
            heap::peak=bytes;
            double verify=0;
            auto start=Clock::now();
            for(unsigned k=0;k<n;++k)verify+=action();
            auto elapsed=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            auto usage=heap::peak-bytes,added=heap::calls-calls;
            check(heap::live==bytes);
            if(i)std::cout<<label<<','<<n<<','<<i<<','<<elapsed/n<<','<<added<<','<<usage<<','
                       <<input.storageBytes()<<','<<record.size()<<','<<verify<<'\n';
        };
        time("prepare",2,[&]{F f(land);return f.capacity(5,100);});
        time("save",256,[&]{auto bytes=input.checkpoint();return double(bytes.back());});
        time("restore",2,[&]{auto f=F::restore(land,record);return f.stored();});
        auto advance=[&](const char *name,unsigned steps,F current,bool motion) {
            time(name,steps,[&]{
                if(motion)current.advance();else current.advanceWithoutMomentum();
                return current.state().flux+current.state().outflow+current.state().diversion;
            });
        };
        advance("dry",100000,base,true);
        advance("moving",600,input,true);
        advance("without_momentum",600,input,false);
        auto blocked=input;blocked.toggleGate();
        advance("gate",600,blocked,true);
        blocked.toggleBranch();
        advance("diversion",600,blocked,true);
    }
}
}
int main(int argc,char **argv) {
    Landscape land(Geology{});
    F control(land);
    std::cout<<std::setprecision(14);
    if(argc==1)history(control);
    else if(argc==2 && std::string_view(argv[1])=="--scale")scale(control);
    else if(argc==2 && std::string_view(argv[1])=="--geometry")geometry(control);
    else if(argc==2 && std::string_view(argv[1])=="--profile")profile(land,control);
    else return 1;
}
