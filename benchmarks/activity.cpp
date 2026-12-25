#include "condensed_air.hpp"
#include "fuel.hpp"
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <new>

using namespace spatial;
using Air=IndependentAir;
namespace fs=std::filesystem;

// Single-threaded benchmark only. Measure requested bytes through ordinary
// C++ allocations, including the overlap of old, staged and scratch state.
namespace allocation {
struct alignas(std::max_align_t) Header {size_t size;};
size_t live{},peak{};
}
void *operator new(size_t n) {
    using namespace allocation;
    if(n>SIZE_MAX-sizeof(Header)) throw std::bad_alloc();
    auto p=static_cast<Header*>(std::malloc(sizeof(Header)+n));
    if(!p) throw std::bad_alloc();
    p->size=n;
    live+=n;peak=std::max(live,peak);
    return p+1;
}
void operator delete(void *ptr) noexcept {
    if(!ptr) return;
    auto p=static_cast<allocation::Header*>(ptr)-1;
    allocation::live-=p->size;
    std::free(p);
}
void *operator new[](size_t n) {return ::operator new(n);}
void operator delete[](void *p) noexcept {::operator delete(p);}
void operator delete(void *p,size_t) noexcept {::operator delete(p);}
void operator delete[](void *p,size_t) noexcept {::operator delete(p);}

namespace {
void require(bool ok) {
    if(!ok) throw std::runtime_error("Atmospheric activity check failed");
}
save::Bytes snapshot(const fs::path &dir,int minute) {
    return save::read(dir/(std::to_string(minute)+".ism"),save::Budget::largeField);
}
struct Window {
    std::vector<double> times;
    double total{},error{};
    size_t rows{},budget{},faces{},possible{},wake{},built{},reused{},extra{};
    void advance(Air &a,Air::Policy policy,int ticks) {
        times.resize(ticks);
        for(auto &ms:times) {
            Air::Profile p;
            auto initial=allocation::live;
            allocation::peak=initial;
            auto start=std::chrono::steady_clock::now();
            a.step(policy,&p);
            ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            extra=std::max(extra,allocation::peak-initial);
            total+=ms;
            rows+=p.pressureRows;budget+=p.pressureBudget;
            faces+=p.pressureFaces;possible+=p.faceBudget;
            wake+=p.wakeups;built+=p.builtRanges;reused+=p.reusedRanges;
            auto r=a.residual();
            error=std::max(error,std::abs(r.joules));
            require(std::abs(r.joules)<.01 && std::abs(r.air)<1e-6 &&
                    std::abs(r.oxygen)<1e-6 && std::abs(r.smoke)<1e-6 &&
                    p.pressureRows<=p.pressureBudget && p.pressureFaces<=p.faceBudget);
        }
        std::sort(times.begin(),times.end());
    }
    void report(const Air &a,std::string_view scenario,std::string_view mode,int minute,
                const Air *control=nullptr) const {
        auto s=a.stats();
        double temp=0,oxygen=0,smoke=0;
        if(control) for(int k=0;k<20;++k) for(double x:{64.25,448.25})
            for(auto d:{Vec{},Vec{0,3,0},Vec{0,5,0},Vec{2,0,0},Vec{4,0,0},Vec{8,0,0}}) {
                auto p=Vec{x,.25,96.25+16*k}+d;
                auto u=a.at(p),v=control->at(p);
                temp=std::max(temp,std::abs(u.degrees-v.degrees));
                oxygen=std::max(oxygen,std::abs(u.oxygen-v.oxygen));
                smoke=std::max(smoke,std::abs(u.smoke-v.smoke));
            }
        auto g=a.inventory();
        std::cout<<scenario<<','<<mode<<','<<minute<<','<<times.size()<<','<<total/times.size()
                 <<','<<times[(times.size()*99+99)/100-1]<<','<<times.back()
                 <<','<<rows<<','<<budget<<','<<faces<<','<<possible<<','<<wake<<','<<built<<','<<reused
                 <<','<<s.air.cells<<','<<s.smoke.cells<<','<<s.air.dense<<','<<s.air.sparse
                 <<','<<s.smoke.dense<<','<<s.smoke.sparse<<','<<s.air.retained<<','<<s.smoke.retained
                 <<','<<s.air.payloadBytes+s.smoke.payloadBytes<<','<<s.air.bytes+s.smoke.bytes+s.mapBytes-s.sharedBytes
                 <<','<<extra<<','<<a.production().joules<<','<<g.joules<<','<<g.smoke<<','<<error;
        if(control) std::cout<<','<<g.joules-control->inventory().joules<<','<<g.smoke-control->inventory().smoke
                             <<','<<temp<<','<<oxygen<<','<<smoke;
        else std::cout<<",,,,,";
        std::cout<<std::endl;
    }
};
void historical(const fs::path &root,Air::Policy policy,std::string_view mode,bool cooling) {
    for(auto name:{"still-legacy","still-wood","move-legacy","move-wood"}) {
        bool move=std::string_view(name).starts_with("move");
        auto dir=root/name;
        int last=move?63:60;
        if(cooling) {
            auto a=Air::load(snapshot(dir,last));
            for(auto &b:a.burners()) b.on=false;
            for(int i=1;i<=5;++i) {
                Window w;
                w.advance(a,policy,1200);
                auto ref=Air::load(snapshot(dir,last+i));
                require(a.production()==ref.production());
                w.report(a,name,mode,last+i,&ref);
            }
            continue;
        }
        for(int minute:{1,30,60,last+5}) {
            auto a=Air::load(snapshot(dir,minute));
            if(minute>=last) for(auto &b:a.burners()) b.on=false;
            else if(move && minute%3==0) for(auto &b:a.burners()) {
                b.position.z=96.25+16*((minute/3)%20);b.on=true;
            }
            Window w;
            w.advance(a,policy,minute==60?1200:100);
            if(minute==60) {
                auto bytes=snapshot(dir,61);
                if(mode=="exact") require(a.save()==bytes);
                auto ref=Air::load(bytes);
                w.report(a,name,mode,minute,&ref);
            } else w.report(a,name,mode,minute);
        }
    }
}
// Shorter dwell than the R8n histories to expose repeat versus new
// coverage at equal delivered energy. Route coordinates never depend on view.
void circuit(Air::Policy policy,std::string_view mode) {
    for(bool fresh:{false,true}) {
        Air a(512,6);
        auto name=fresh?"new":"revisit";
        for(int i=0;i<2;++i) a.burners().push_back(FuelCharge{}.burner({},6,.00125));
        for(int stop=0;stop<60;++stop) {
            double offset=fresh?16*(stop/20):0;
            for(int j=0;j<2;++j)
                a.burners()[j].position={j?448.25-offset:64.25+offset,.25,96.25+16*(stop%20)};
            Window w;
            w.advance(a,policy,100);
            require(std::abs(a.production().joules-126000.*(stop+1))<.01);
            w.report(a,name,mode,stop+1);
        }
        for(auto &b:a.burners()) b.on=false;
        for(int i=1;i<=5;++i) {
            Window w;
            w.advance(a,policy,240);
            w.report(a,name,mode,60+i);
        }
    }
}
void isolated(Air::Policy policy,std::string_view mode) {
    Air empty(512,6);
    Window idle;
    idle.advance(empty,policy,1200);
    require(!idle.rows && !empty.stats().air.cells && !empty.stats().smoke.cells);
    idle.report(empty,"empty",mode,0);
    for(int count:{1,16,64,128}) {
        Air a(512,6);
        for(int i=0;i<count;++i)
            a.burners().push_back(FuelCharge{}.burner({64.25+8*(i%16),.25,96.25+8*(i/16)},1,.00125));
        // Off the periodic adaptation boundary. The first plumes have
        // evolved since their source supports were created.
        for(int i=0;i<5;++i) a.step(policy);
        auto snapshot=a;
        auto prior=a.save();
        a.burners().push_back(FuelCharge{}.burner({448.25,.25,256.25},1,.00125));
        auto direct=a;
        Window w;
        w.advance(a,policy,1);
        auto uncached=policy;
        uncached.mapping=Air::Mapping::direct;
        direct.step(uncached);
        require(snapshot.save()==prior && a.save()==direct.save() && w.built && w.reused);
        w.report(a,"isolated",mode,count);
    }
}
void population(Air::Policy policy,std::string_view mode) {
    for(int d:{6,1}) {
        Air a(72,6);
        for(int z=0;z<12;++z) for(int x=0;x<12;++x)
            a.burners().push_back(FuelCharge{}.burner({(72-11*d)/2+.25+d*x,.25,(72-11*d)/2+.25+d*z},1,.00125));
        Window w;
        w.advance(a,policy,400);
        w.report(a,d==6?"spread":"cluster",mode,0);
    }
}
}
int main(int argc,char **argv) {
    require(argc==3 || argc==4);
    std::string_view mode=argv[1],test=argv[2];
    require(mode=="local" || mode=="exact");
    auto policy=mode=="local"?Air::localPressure():Air::series();
    std::cout<<std::setprecision(13)
             <<"scenario,mode,minute_or_stop,ticks,mean_ms,p99_ms,max_ms,rows,full_rows,faces,full_faces,wakes,built,reused,air_cells,soot_cells,air_dense,air_sparse,soot_dense,soot_sparse,air_kept,soot_kept,payload_B,retained_B,peak_extra_B,generated_J,stored_J,tracer,max_residual_J,delta_J,delta_tracer,max_K,max_O2,max_concentration\n";
    if(test=="population") population(policy,mode);
    else if(test=="isolated") isolated(policy,mode);
    else if(test=="circuit") circuit(policy,mode);
    else {
        require(argc==4 && (test=="history" || test=="cooling"));
        historical(argv[3],policy,mode,test=="cooling");
    }
}
