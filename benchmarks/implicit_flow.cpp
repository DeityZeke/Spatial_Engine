#include "allocation_meter.hpp"
#include "implicit_flow.hpp"
#include "condensed_air.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
using namespace spatial;

namespace {
using Clock=std::chrono::steady_clock;
using Panels=std::shared_ptr<const AirPanels>;
using Work=ImplicitFlow::Work;
using Air=IndependentAir;
constexpr double thin=1./32;
void check(bool condition) {
    if(!condition) throw std::runtime_error("Implicit flow benchmark failed");
}
struct Counts {
    size_t rows{},solves{},reused{},unknowns{},faces{},cells{},transfers{};
    double imbalance{},soot{},energy{},probe{};
    void add(Work w) {
        rows+=w.rows;solves+=w.built;reused+=w.reused;
        unknowns+=w.unknowns;faces+=w.interfaces;
        imbalance=std::max(imbalance,w.maxImbalance);
    }
};
template<class Step>
void measure(const char *name,int width,int count,int batch,int population,int halo,double pitch,
             size_t start,Step step) {
    std::vector<double> times(count);
    Counts c;
    size_t calls=0,peak=0;
    for(int i=0;i<count;++i) {
        size_t base=allocation::live;
        allocation::peak=base;
        auto before=allocation::calls;
        auto t=Clock::now();
        for(int j=0;j<batch;++j) step(i*batch+j,c);
        times[i]=std::chrono::duration<double,std::micro>(Clock::now()-t).count()/batch;
        peak=std::max(peak,allocation::peak-base);
        calls+=allocation::calls-before;
    }
    auto retained=allocation::live-start-times.capacity()*sizeof(double);
    std::sort(times.begin(),times.end());
    auto mean=std::accumulate(times.begin(),times.end(),0.)/count;
    std::cout<<name<<','<<width<<','<<population<<','<<halo<<','<<pitch<<','<<count<<','<<batch<<','
        <<mean<<','<<times[(count-1)/2]<<','<<times[(count*95-1)/100]<<','<<times[(count*99-1)/100]<<','
        <<times.back()<<','<<retained<<','<<peak<<','<<calls<<','<<c.cells<<','<<c.solves<<','<<c.reused
        <<','<<c.unknowns<<','<<c.rows<<','<<c.faces<<','<<c.transfers<<','<<c.imbalance<<','
        <<c.soot<<','<<c.energy<<','<<c.probe/(count*batch)<<'\n';
}
Scene walls(int count,double gap=0,bool split=false) {
    Scene s;
    for(int i=0;i<count;++i) {
        double x=8+32*(i%12),z=6+32*(i/12);
        auto add=[&](double bottom,double top,double start,double end) {
            gridBox(s,{{x-thin,bottom,start},{x+thin,top,end}},unsigned(s.items.size()+1),0);
        };
        if(split) {
            for(double y=0;y<3;y+=.25) for(double k=z;k<z+4;k+=.5) add(y,y+.25,k,k+.5);
        } else add(i==0?gap:0,3,z,z+4);
    }
    return s;
}
void ambient(int w,const char *name,double speed,bool reverse=false) {
    auto start=allocation::live;
    ImplicitFlow f(w,6);
    measure(name,w,200,1000,0,4,0,start,[&](int i,Counts &c) {
        c.add(f.update(reverse && i%2?-speed:speed));
        c.probe+=f.velocity({double(i%w),1,1}).x;
    });
    check(!f.cells());
}
void panelBuild(bool split) {
    auto scene=walls(1,0,split);
    auto start=allocation::live;
    Panels p;
    measure(split?"compile96":"compile1",512,100,1,1,4,0,start,[&](int,Counts &){
        p=Air::panels(512,6,scene);
    });
}
constexpr Vec sample{8.25,1.25,8.25};
double opening(const ImplicitFlow &f) {
    double q=0;
    for(double y=.25;y<1.5;y+=.5)
        for(double z=6.25;z<10;z+=.5) q+=.25*f.velocity({8,y,z}).x;
    return q;
}
void wallTest(int halo,Panels a,Panels b,const char *name,bool gap=false) {
    auto start=allocation::live;
    ImplicitFlow f(512,6,halo);
    measure(name,512,25,1,1,halo,0,start,[&](int i,Counts &c) {
        f=ImplicitFlow(512,6,halo);
        c.add(f.update(.75,i%2?a:b));
        c.probe+=gap?opening(f):f.velocity(sample).x;
        c.cells=f.cells();
    });
}
void steady(Panels gap) {
    auto start=allocation::live;
    ImplicitFlow f(512,6);
    f.update(.75,gap);
    measure("hold_gap",512,200,100,1,4,0,start,[&](int,Counts &c) {
        c.add(f.update(.75,gap));
        c.probe+=opening(f);
        c.cells=f.cells();
    });
}
void population(int n) {
    auto a=Air::panels(512,6,walls(n));
    auto b=Air::panels(512,6,walls(n,1.25));
    auto start=allocation::live;
    ImplicitFlow f(512,6);
    f.update(.75,a);
    auto cells=f.cells();
    measure("reverse",512,200,500,n,4,0,start,[&](int i,Counts &c) {
        c.add(f.update(i%2?.75:-.75,a));
        c.probe+=f.velocity(sample).x;
        c.cells=cells;
    });
    measure("edit",512,50,1,n,4,0,start,[&](int i,Counts &c) {
        auto work=f.update(.75,i%2?a:b);
        check(work.built==1 && work.reused==size_t(n-1));
        c.add(work);
        c.probe+=opening(f);
        c.cells=cells;
    });
}
void reference(Panels gap,bool prepared) {
    auto start=allocation::live;
    Air f(32,6);
    auto p=Air::series();
    p.wind=.75;
    if(prepared) p.forcing=Air::Forcing::prepared;
    p.panels=gap;
    Air::Flow flow;
    for(int i=0;i<100;++i) f.step(p,nullptr,&flow);
    auto cells=f.stats().air.cells;
    measure(prepared?"series_prepared":"series",32,200,1,gap?1:0,0,0,start,[&](int,Counts &c) {
        Air::Profile work;
        f.step(p,&work,&flow);
        c.rows+=work.pressureRows;
        c.unknowns+=work.pressureBudget/8;
        c.faces+=work.faceBudget/8;
        c.solves+=1;
        c.cells=cells;
        c.probe+=flow.through(0,{{7.99,0,6},{8.01,1.5,10}});
    });
}
void passive(double h,Panels a) {
    auto start=allocation::live;
    ImplicitFlow f(512,6);
    FlowParcelGrid g({{6,0,6},{10,3,10}},h);
    g.set({6.25,1.25,8.25},{1,-100});
    f.update(.75,a);
    double soot=0,energy=0;
    measure("pulse",512,160,1,a?1:0,4,h,start,[&](int,Counts &c) {
        c.add(f.update(.75,a));
        auto r=g.advance(f,.05);
        c.transfers+=r.transfers;
        c.probe+=r.moved;
        c.cells=f.cells();
        soot+=r.exported.smoke;
        energy+=r.exported.joules;
        auto inv=g.inventory();
        c.soot=std::max(c.soot,std::abs(1-soot-inv.smoke));
        c.energy=std::max(c.energy,std::abs(100+energy+inv.joules));
        check(c.soot<1e-10 && c.energy<1e-8);
    });
}
void thermal(int count,bool cluster) {
    std::vector<ImplicitFlow::Thermal> t;
    for(int i=0;i<count;++i) {
        double distance=count==2?384:cluster?1:32;
        t.push_back({{8.25+distance*(i%12),1.25,8.25+distance*(i/12)},60});
    }
    auto start=allocation::live;
    ImplicitFlow f(512,6);
    f.update(0,{},t);
    auto cells=f.cells();
    measure(cluster?"near_heat":"far_heat",512,40,1,count,4,0,start,[&](int i,Counts &c) {
        t[0].degrees=i%2?60:30;
        c.add(f.update(0,{},t));
        c.probe+=f.velocity(sample).y;
        c.cells=cells;
    });
    check(f.update(0).retired>0 && !f.cells());
}
}
int main() {
    std::cout<<std::setprecision(10)<<"case,width_m,disturbances,halo_cells,passive_pitch_m,samples,batch,"
        "mean_us,median_us,p95_us,p99_us,max_us,retained_B,peak_extra_B,allocations,cells,builds,reuses,"
        "unknowns,rows,interfaces,transfers,max_imbalance_m3s,smoke_error,energy_error_J,mean_probe\n";
    for(int w:{512,10000}) {
        ambient(w,"calm",0);ambient(w,"steady",.75);ambient(w,"reverse",.75,true);
    }
    panelBuild(false);panelBuild(true);
    auto a=Air::panels(512,6,walls(1)),b=Air::panels(512,6,walls(1,0,true));
    auto gap=Air::panels(512,6,walls(1,1.25));
    for(int halo:{2,4,8,12}) {
        wallTest(halo,a,a,"wall");
        wallTest(halo,gap,gap,"gap",true);
    }
    wallTest(4,b,b,"tiled");
    steady(gap);
    for(int n:{1,10,50,144}) population(n);
    for(double h:{.5,.25,.125}) {passive(h,{});passive(h,gap);}
    for(int n:{2,10,50,144}) thermal(n,false);
    thermal(10,true);
    for(bool prepared:{false,true}) reference(Air::panels(32,6,walls(1,1.25)),prepared);
}
