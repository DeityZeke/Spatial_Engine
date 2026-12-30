#include "lakes.hpp"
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
using namespace formations;
using namespace spatial;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("lake measurement at "+std::to_string(at.line()));
}
struct Audit {
    double maxKg{},maxJ{};
    void observe(const Lakes &w) {
        auto &s=w.state();
        Liquid total=s.reserve;
        for(int p=0;p<3;++p) {
            total.add(s.pools[p]);
            check(s.pools[p].kg<=w.limitKg(p));
        }
        maxKg=std::max(maxKg,std::abs(total.kg-Lakes::supplyKg));
        maxJ=std::max(maxJ,std::abs(total.joules-Lakes::initialJ));
        check(maxKg<1.e-5 && maxJ<1.);
    }
};
void trace(const Landscape &land,bool edit) {
    std::cout<<"case,step,ticks,asleep,cuts,soil_kg,displaced_kg,sill_m,area_m2,rate_m3_s,"
        "west_kg,east_kg,pond_kg,reserve_kg,west_stage_m,east_stage_m,pond_stage_m,"
        "west_limit_kg,east_limit_kg,pond_limit_kg,forward_kg,reverse_kg,peak_error_kg,peak_error_J\n";
    auto output=[](const char *name,const char *step,const Lakes &w,Audit &a) {
        a.observe(w);
        auto &s=w.state();
        std::cout<<name<<','<<step<<','<<s.ticks<<','<<w.asleep()<<','<<s.cuts<<','<<w.soilKg()<<','
                 <<s.displaced<<','<<w.sill()<<','<<w.area()<<','<<w.discharge()<<',';
        for(auto v:s.pools)std::cout<<v.kg<<',';
        std::cout<<s.reserve.kg<<',';
        for(int p=0;p<3;++p)std::cout<<w.level(p)<<',';
        for(int p=0;p<3;++p)std::cout<<w.limitKg(p)<<',';
        std::cout<<s.forward<<','<<s.reverse<<','<<a.maxKg<<','<<a.maxJ<<'\n';
    };
    Lakes start(land);
    if(edit) {
        auto w=start;
        Audit a;
        for(int edit=0;edit<=8;++edit) {
            if(edit>0)check(edit<=4?w.cut(land):w.restoreCut(land));
            output("cycle","before",w,a);
            for(int i=0;i<600;++i){w.advance();a.observe(w);}
            output("cycle","after",w,a);
        }
        check(w.cut(land) && w.pump(0,Lakes::supplyKg));
        auto prior=w.checkpoint();
        check(!w.restoreCut(land) && w.checkpoint()==prior);
        output("overflow","refused",w,a);
        return;
    }
    struct Scenario {const char *name; int cuts; double west,east;};
    for(auto test:{Scenario{"baseline",0,0,0}, {"natural_spill",0,1000000,0},
                   {"dry_east",0,1000000,-Lakes::supplyKg},{"one_cut",1,0,0},
                   {"two_cuts",2,0,0},{"three_cuts",3,0,0},{"four_cuts",4,0,0},
                   {"natural_reverse",0,0,3000000},{"backwater",4,0,1000000},
                   {"wet_reverse",4,0,2000000}}) {
        auto w=start;
        for(int i=0;i<test.cuts;++i)check(w.cut(land));
        if(test.west)check(w.pump(0,test.west));
        if(test.east)check(w.pump(1,test.east));
        Audit a;
        auto isolated=w.state().pools[2];
        auto initial=w.state().pools[0].kg;
        for(int second:{0,1,10,60,600,3600}) {
            while(w.state().ticks<unsigned(second)*60){w.advance();a.observe(w);}
            check(w.state().pools[2].kg==isolated.kg && w.state().pools[2].joules==isolated.joules);
            check(std::abs(initial-w.state().pools[0].kg-w.state().forward+w.state().reverse)<1.e-5);
            output(test.name,"run",w,a);
        }
    }
}
struct Cost {
    double us;
    size_t calls,extra,bytes;
};
template<class F> Cost measure(F f) {
    auto base=heap::live,prior=heap::calls;
    heap::peak=base;
    auto start=Clock::now();
    size_t size=f();
    auto delta=Clock::now()-start;
    return {std::chrono::duration<double,std::micro>(delta).count(),heap::calls-prior,heap::peak-base,size};
}

void profile(const Landscape &land) {
    Lakes original(land);
    auto active=original;
    check(active.cut(land));
    auto state=active.checkpoint();
    std::cout<<"operation,repeat,batch,us_per_call,heap_requests,peak_added_bytes,last_bytes\n";
    for(int pass=0;pass<=9;++pass) {
        auto run=[&](const char *name,int steps,auto &&f) {
            auto c=measure(f);
            if(pass)std::cout<<name<<','<<pass<<','<<steps<<','<<c.us/steps<<','<<c.calls
                             <<','<<c.extra<<','<<c.bytes<<'\n';
        };
        run("qualify",1,[&]{return Lakes(land).storageBytes();});
        auto w=original;
        run("lower",1,[&]{check(w.cut(land));return w.storageBytes();});
        run("repair",1,[&]{check(w.restoreCut(land));return w.storageBytes();});
        run("restore",1,[&]{return Lakes::restore(land,state).storageBytes();});
        run("save",256,[&]{
            size_t n=0;
            for(int k=0;k<256;++k)n=active.checkpoint().size();
            return n;
        });
        auto ref=active,trial=active;
        run("rebuild",2,[&]{
            for(int k=0;k<2;++k) {
                ref=Lakes::restore(land,ref.checkpoint());
                ref.advance();
            }
            return ref.storageBytes();
        });
        for(int k=0;k<2;++k)trial.advance();
        check(ref.checkpoint()==trial.checkpoint());
        run("active",3000,[&]{
            for(int k=0;k<3000;++k)trial.advance();
            check(!trial.asleep());
            return trial.storageBytes();
        });
        run("quiet",100000,[&]{
            for(int k=0;k<100000;++k)w.advance();
            return w.storageBytes();
        });
        Audit a;
        a.observe(trial);
        a.observe(w);
    }
}

void population(const Landscape &land) {
    // Independent numerical replicas of the same terrain. The edit is
    // derived once then copied, including all support bands per instance.
    Lakes quiet(land),active=quiet,dry=quiet;
    check(active.cut(land));
    for(int i=0;i<3;++i)check(dry.pump(i,-Lakes::supplyKg));
    std::cout<<"sets,mode,repeat,wet_pools,active_pairs,ticks,us_per_world_tick,heap_requests,"
               "peak_added_bytes,owned_bytes,forward_kg\n";
    for(int n:{1,10,100,1000})for(std::string_view mode:{"dry","still","cluster","spread","full"}) {
        for(int pass=0;pass<=7;++pass) {
            auto base=heap::live;
            std::vector<Lakes> world;
            world.reserve(n);
            int activeCount=0;
            for(int k=0;k<n;++k) {
                bool flowing=mode=="full" || (mode=="cluster" && k<(n+9)/10) || (mode=="spread" && k%10==0);
                activeCount+=flowing;
                auto &w=world.emplace_back(mode=="dry"?dry:flowing?active:quiet);
                if(flowing)check(w.pump(0,500.*activeCount));
            }
            auto bytes=heap::live-base;
            int steps=std::min(1000,std::max(12,12000/n));
            auto c=measure([&]{
                for(int i=0;i<steps;++i)for(auto &w:world)w.advance();
                return world.size();
            });
            double forward=0.;
            Audit audit;
            for(auto &w:world) {
                audit.observe(w);
                check(w.state().ticks==unsigned(steps));
                forward+=w.state().forward;
            }
            check((forward>0)==(activeCount>0) && !c.calls);
            if(pass)std::cout<<n<<','<<mode<<','<<pass<<','<<(mode=="dry"?0:3*n)<<','<<activeCount<<','
                             <<steps<<','<<c.us/steps<<','<<c.calls<<','<<c.extra<<','<<bytes<<','<<forward<<'\n';
        }
    }
}
} // namespace

int main(int argc,char **argv) {
    std::cout<<std::setprecision(14);
    Landscape land(Geology{});
    if(argc==1)trace(land,false);
    else if(argc==2 && std::string_view(argv[1])=="--edits")trace(land,true);
    else if(argc==2 && std::string_view(argv[1])=="--profile")profile(land);
    else if(argc==2 && std::string_view(argv[1])=="--scale")population(land);
    else return 2;
}
