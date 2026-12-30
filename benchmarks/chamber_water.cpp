#include "chamber_water.hpp"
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
using W=ChamberWater;
void require(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("wet chamber at "+std::to_string(at.line()));
}
void near(double a,double b,double tolerance=1.e-10,std::source_location at=std::source_location::current()) {
    require(std::abs(a-b)<=tolerance,at);
}

struct Trial {
    const char *label;
    unsigned upper; // 0 sealed, 1 triangular, 2 square
    bool lower;
    double roomKg,shaftKg;
    double sill() const {return lower?.25:upper?1.:INFINITY;}
    // Independent analytical section in metres above the room floor.
    double aperture(double h) const {
        double t=std::clamp(h-1.,0.,.5);
        return (upper==1?.5*t*t:upper==2?.5*t:0.)+(lower?.5*std::clamp(h-.25,0.,.5):0.);
    }
    double volume(unsigned side,double h) const {
        return (side?.25:4.)*h+.25*aperture(h);
    }
    // Integrate width x sqrt(pressure head) using its antiderivative.
    double rate(double room,double shaft) const {
        const double a=std::max(room,shaft),b=std::min(room,shaft);
        if(a-std::max(b,sill())<=1.e-12)return 0.;
        double q=std::sqrt(a-b)*aperture(b);
        auto face=[&](double floor,bool slope) {
            double lo=std::max(floor,b),hi=std::min(a,floor+.5);
            if(lo>=hi)return 0.;
            auto primitive=[&](double h) {
                double x=a-h;
                return x*std::sqrt(x)*((2./3.)*(slope?a-floor:.5)-(slope?.4*x:0.));
            };
            return primitive(lo)-primitive(hi);
        };
        if(upper)q+=face(1.,upper==1);
        if(lower)q+=face(.25,false);
        return std::copysign(.43*std::sqrt(2*9.81)*q,room-shaft);
    }
    // Equilibrium head if both sides reach the sill. Otherwise stop
    // each spilling donor at its own sill inventory.
    double targetRoom() const {
        if(!upper && !lower)return roomKg;
        double combined=roomKg+shaftKg;
        auto total=[&](double h){return 1000*(volume(0,h)+volume(1,h));};
        if(combined<total(sill())) {
            if(roomKg>volume(0,sill())*1000)return volume(0,sill())*1000;
            if(shaftKg>volume(1,sill())*1000)return combined-volume(1,sill())*1000;
            return roomKg;
        }
        double lo=sill(),hi=2.;
        for(int i=0;i<56;++i) {
            double h=.5*(lo+hi);
            if(total(h)<combined)lo=h;
            else hi=h;
        }
        return volume(0,.5*(lo+hi))*1000;
    }
};
W setup(BasinSite &s,Trial f) {
    auto owner=W::create(s);
    require(owner.has_value());
    auto w=std::move(*owner);
    if(f.upper)require(w.edit(s,Chamber::tool,f.upper==1,false));
    if(f.lower)require(w.edit(s,W::lower,false,false));
    if(f.roomKg)require(w.pump(0,f.roomKg));
    if(f.shaftKg)require(w.pump(1,f.shaftKg));
    return w;
}
void trace(BasinSite s,Trial f) {
    auto w=setup(s,f);
    double target=f.targetRoom(),worstKg=0,worstJ=0;
    auto &v=w.state();
    near(v.pools[0].kg,f.roomKg);
    near(v.pools[1].kg,f.shaftKg);
    if(f.upper || f.lower)near(w.opening().sill()-Chamber::room.lo.y,f.sill());
    else require(std::isinf(w.opening().sill()));
    near(w.opening().area(),f.aperture(4.));
    for(unsigned seconds:{0u,1u,10u,60u,600u,3600u}) {
        while(v.ticks<60*seconds) {
            double before=v.pools[0].kg;
            w.advance();
            require(std::abs(v.pools[0].kg-target)<=std::abs(before-target)+1.e-9);
            worstKg=std::max(worstKg,std::abs(v.pools[0].kg+v.pools[1].kg+v.reserve.kg-W::supplyKg));
            worstJ=std::max(worstJ,std::abs(v.pools[0].joules+v.pools[1].joules+v.reserve.joules-W::energy));
        }
        require(worstKg<1.e-7 && worstJ<.01);
        double a=w.level(0),b=w.level(1);
        auto x=a-Chamber::room.lo.y,y=b-Chamber::room.lo.y;
        near(f.volume(0,x)*1000,v.pools[0].kg,1.e-8);
        near(f.volume(1,y)*1000,v.pools[1].kg,1.e-8);
        near(w.opening().area(std::max(a,b)),f.aperture(std::max(x,y)));
        near(w.opening().rate(a,b),f.rate(x,y));
        near(v.pools[0].kg,f.roomKg-v.forward+v.reverse,1.e-7);
        if(w.asleep())near(v.pools[0].kg,target,1.e-5);
        std::cout<<f.label<<','<<seconds<<','<<v.pools[0].kg<<','<<x<<','<<v.pools[1].kg<<','<<y
                 <<','<<v.reserve.kg<<','<<w.opening().area(std::max(a,b))<<','<<w.opening().rate(a,b)*1000
                 <<','<<v.forward<<','<<v.reverse<<','<<target<<','<<w.asleep()<<','<<worstKg<<','<<worstJ<<'\n';
    }
}
void trials(const BasinSite &sealed) {
    std::cout<<"case,seconds,room_kg,room_depth_m,shaft_kg,shaft_depth_m,reserve_kg,donor_area_m2,rate_L_s,"
                "forward_kg,reverse_kg,limit_room_kg,asleep,max_mass_error_kg,max_energy_error_J\n";
    const Trial fixtures[]{
        {"sealed",0,false,5000,0},{"below",1,false,3500,0},{"sill",1,false,4000,0},
        {"trickle",1,false,4100,0},{"small_box",2,false,4100,0},
        {"wedge_equal_depth",1,false,5007.8125,0},{"box_equal_depth",2,false,5031.25,0},
        {"wedge",1,false,5000,0},{"box",2,false,5000,0},
        {"upper_only",1,false,2000,0},{"two_low",1,true,2000,0},{"two",1,true,5000,0},
        {"precharged",1,false,5000,300},{"reverse",1,false,0,450},{"reverse_box",2,false,0,450}
    };
    for(auto f:fixtures)trace(sealed,f);
}
void edits(BasinSite s) {
    auto w=setup(s,{"",0,false,5000,300});
    double base=Strata::total(s.chips()).mass;
    auto log=[&](const char *label,Trial shape) {
        auto &state=w.state();
        auto &p=state.pools;
        double stock=Strata::total(s.chips()).mass-base;
        auto a=w.level(0),b=w.level(1);
        near(stock,.5*1650*shape.aperture(2.),1.e-8);
        near(p[0].kg+p[1].kg+state.reserve.kg,W::supplyKg,1.e-7);
        near(p[0].joules+p[1].joules+state.reserve.joules,W::energy,.01);
        std::cout<<label<<','<<state.ticks<<','<<stock<<','<<p[0].kg<<','<<a-Chamber::room.lo.y
                 <<','<<p[1].kg<<','<<b-Chamber::room.lo.y<<','<<w.opening().area(std::max(a,b))
                 <<','<<w.opening().rate(a,b)*1000<<','<<state.displaced<<','<<state.forward
                 <<','<<state.reverse<<','<<w.asleep()<<'\n';
    };
    Trial shape{"",0,false,5000,300};
    std::cout<<"step,tick,sand_kg,room_kg,room_depth_m,shaft_kg,shaft_depth_m,donor_area_m2,"
                "rate_L_s,last_edit_displaced_kg,forward_kg,reverse_kg,asleep\n";
    log("initial",shape);
    auto edit=[&](const char *label,bool low,bool wedge,bool undo,unsigned upper,bool lower) {
        auto before=w.state();
        Trial next{"",upper,lower,0,0};
        double displaced=0.;
        for(unsigned i:{0u,1u}) {
            double stage=w.level(i)-Chamber::room.lo.y;
            displaced+=250*std::max(0.,shape.aperture(stage)-next.aperture(stage));
        }
        require(w.edit(s,low?W::lower:Chamber::tool,wedge,undo));
        near(w.state().displaced,displaced,1.e-8);
        for(unsigned i:{0u,1u}) {
            require(w.state().pools[i].kg==before.pools[i].kg);
            require(w.state().pools[i].joules==before.pools[i].joules);
        }
        shape=next;
        log(label,shape);
        for(int i=0;i<600;++i)w.advance();
        log("after_10s",shape);
    };
    edit("cut",false,true,false,1,false);
    edit("enlarge",false,false,false,2,false);
    edit("second",true,false,false,2,true);
    edit("close_second",true,false,true,2,false);
    edit("restore_incline",false,false,true,1,false);
    edit("seal",false,true,true,0,false);
    require(w.asleep());
    require(w.edit(s,Chamber::tool,true,false));
    require(w.pump(0,8020-w.state().pools[0].kg));
    const auto water=w.checkpoint(),rock=s.checkpoint();
    require(!w.edit(s,Chamber::tool,false,true));
    require(water==w.checkpoint() && rock==s.checkpoint());
    log("rejected",{"",1,false,0,0});
}

// Timed work excludes constructing the initial state for each repetition.
// Return measured statistics only after the operation to avoid timing I/O.
template<class Setup,class Run> void measure(const char *name,int batch,Setup make,Run operate) {
    using Clock=std::chrono::steady_clock;
    for(int i=0;i<=13;++i) {
        auto state=make();
        size_t live=heap::live,calls=heap::calls;
        heap::peak=live;
        auto start=Clock::now();
        auto bytes=operate(state,batch);
        double elapsed=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/batch;
        auto count=heap::calls-calls,peak=heap::peak-live;
        if(i)std::cout<<name<<','<<i<<','<<batch<<','<<elapsed<<','<<count<<','<<peak<<','<<bytes<<'\n';
    }
}
void perf(const Geology &g,const BasinSite &sealed) {
    std::cout<<"operation,repeat,batch,per_operation_us,batch_heap_requests,batch_peak_added_bytes,result_bytes\n";
    auto blank=[](){return 0;};
    measure("dig",1,[&]{return BasinSite(g);},[](auto &site,int) {
        require(Chamber::prepare(site));
        return site.cutBytes();
    });
    BasinSite site=sealed;
    auto water=setup(site,{"",1,false,5000,0});
    auto state=[&]{return water;};
    const auto checkpoint=water.checkpoint();
    const auto geology=site.checkpoint();
    measure("prepare",1,blank,[&](auto &,int) {
        auto w=W::create(site).value();
        require(w.current(site));
        return w.storageBytes();
    });
    auto first=water;
    for(int step=0;step<60;++step)first.advance();
    auto retained=[&](auto &w,int n) {
        for(int j=0;j<n;++j)w.advance();
        require(!w.asleep() && w.state().forward==first.state().forward);
        return w.storageBytes();
    };
    measure("retained",60,state,retained);
    measure("requalify",60,state,[&](auto &w,int n) {
        for(int j=0;j<n;++j) {
            require(w.requalify(site));
            w.advance();
        }
        require(!w.asleep() && w.state().forward==first.state().forward);
        return w.storageBytes();
    });
    auto settled=water;
    for(int j=0;j<36000 && !settled.asleep();++j)settled.advance();
    require(settled.asleep());
    measure("rest",16384,[&]{return settled;},[](auto &w,int n) {
        for(int j=0;j<n;++j)w.advance();
        require(w.asleep());
        return w.storageBytes();
    });
    measure("save",512,blank,[&](auto &,int n) {
        size_t bytes=0;
        for(int j=0;j<n;++j)bytes+=water.checkpoint().size();
        return bytes/n;
    });
    measure("restore",1,blank,[&](auto &,int) {
        return W::restore(site,checkpoint).storageBytes();
    });
    measure("save_pair",32,blank,[&](auto &,int n) {
        size_t bytes=0;
        for(int i=0;i<n;++i)bytes+=water.checkpoint().size()+site.checkpoint().size();
        return bytes/n;
    });
    measure("restore_pair",1,blank,[&](auto &,int) {
        auto loaded=BasinSite::restore(g,geology,true,true);
        return W::restore(loaded,checkpoint).storageBytes();
    });
    auto wet=[&]{return std::pair{site,water};};
    auto edit=[&](const char *name,auto initial,Box b,bool wedge,bool undo,bool success=true) {
        measure(name,1,initial,[&](auto &pair,int) {
            auto &[s,w]=pair;
            require(w.edit(s,b,wedge,undo)==success && w.current(s));
            return w.storageBytes();
        });
    };
    edit("cut_wedge",[&]{
        auto s=sealed;
        auto w=setup(s,{"",0,false,5000,0});
        return std::pair{std::move(s),std::move(w)};
    },Chamber::tool,true,false);
    edit("enlarge",wet,Chamber::tool,false,false);
    edit("open_lower",wet,W::lower,false,false);
    edit("close",wet,Chamber::tool,false,true);
    auto over=water;
    require(over.pump(0,3020) && over.state().pools[0].kg>8000);
    edit("reject",[&]{return std::pair{site,over};},Chamber::tool,false,true,false);
}
} // namespace
int main(int argc,char **argv) {
    std::cout<<std::setprecision(14);
    Geology g;
    BasinSite sealed(g);
    require(Chamber::prepare(sealed));
    if(argc==2 && std::string_view(argv[1])=="--guard") {
        std::cout<<"height_m,collar_m,measured_m3,expected_m3,extra_m3\n";
        for(double h:{2.5,2.4375,2.375,2.3125,2.25}) {
            auto box=W::guard;
            box.hi.y=Chamber::room.lo.y+h;
            double free=sealed.space(box).capacity().value(),expected=8.+h*.25;
            std::cout<<h<<','<<Chamber::room.lo.y-box.lo.y<<','<<free<<','<<expected<<','<<free-expected<<'\n';
        }
    }
    else if(argc==2 && std::string_view(argv[1])=="--edits")edits(sealed);
    else if(argc==1)trials(sealed);
    else if(argc==2 && std::string_view(argv[1])=="--perf")perf(g,sealed);
    else return 2;
}

