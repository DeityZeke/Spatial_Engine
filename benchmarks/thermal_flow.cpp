#include "allocation_meter.hpp"
#include "thermal_flow.hpp"
#include "condensed_air.hpp"
#include "fuel.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>

using namespace spatial;
namespace {
using Mode=ThermalFlow::Mode;
using Boundary=ThermalFlow::Boundary;
using Grid=FlowParcelGrid;
using Air=IndependentAir;
constexpr int half=600;
constexpr double dt=AirField::dt;
struct Variant {const char *name; Mode mode; double tol=0;};
constexpr Variant fresh{"fresh",Mode::fresh},retained{"retained",Mode::retained},
    warm{"warm",Mode::warm},split{"split",Mode::split},exact{"basis",Mode::basis},
    small{"fit005",Mode::basis,.005},medium{"fit02",Mode::basis,.02},large{"fit05",Mode::basis,.05};
struct Case {
    const char *name;
    bool shaft{},wind{};
    int width=4,height=4;
    double pitch=.5;
    Boundary boundary=Boundary::open;
    double speed(int tick) const {
        return !wind?0:tick<300?.5:tick<600?-.5:tick<900?0:.25;
    }
    double centre() const {return width*.5;}
    Vec source() const {return {centre()+.25,.25,centre()+.25};}
    Box bounds() const {return {{},{double(width),double(height),double(width)}};}
    std::shared_ptr<const AirPanels> panels() const {
        if(!shaft) return {};
        Scene scene;
        double a=centre()-.5,b=a+1,h=height-.5,t=1./32;
        for(double c:{a,b}) {
            gridBox(scene,{{c-t,.5,a},{c+t,h,b}},1,0);
            gridBox(scene,{{a,.5,c-t},{b,h,c+t}},2,0);
        }
        return Air::panels(width,height,scene);
    }
};
void check(bool ok) {
    if(!ok) throw std::runtime_error("Feedback audit failed");
}
struct Reading {
    double heat{},smoke{},heatOut{},smokeOut{},draft{},temperature{};
};
struct Metrics {
    using Clock=std::chrono::steady_clock;
    size_t count{},peak{},calls{},builds{},solves{},wind{},rows{},hits{},transfers{},patterns{};
    double imbalance{},errorJ{},errorG{},fit{},maxJ{},maxG{},maxQ{},maxT{};
    double time[half]{};
    size_t live{},allocs{};
    Clock::time_point start;
    void begin() {
        live=allocation::peak=allocation::live;
        allocs=allocation::calls;
        start=Clock::now();
    }
    void end(const Reading &r,const Reading &ref,double injectedJ,double injectedG) {
        double j=std::abs(injectedJ-r.heat-r.heatOut),g=std::abs(injectedG-r.smoke-r.smokeOut);
        check(j<1e-5 && g<1e-9);
        time[count++]=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        peak=std::max(peak,allocation::peak-live);
        calls+=allocation::calls-allocs;
        errorJ=std::max(errorJ,j);
        errorG=std::max(errorG,g);
        maxJ=std::max(maxJ,std::abs(r.heat-ref.heat));
        maxG=std::max(maxG,std::abs(r.smoke-ref.smoke));
        maxQ=std::max(maxQ,std::abs(r.draft-ref.draft));
        maxT=std::max(maxT,std::abs(r.temperature-ref.temperature));
    }
    void add(ThermalFlow::Work w) {
        builds+=w.builds;solves+=w.solves;wind+=w.windSolves;rows+=w.rows;
        hits+=w.reusedPattern;transfers+=w.transport.transfers;
        patterns=std::max(patterns,w.patterns);
        imbalance=std::max(imbalance,w.maxImbalance);
        fit=std::max(fit,w.relativeResidual);
    }
    void report(const char *fixture,const char *name,int tick,const Reading &r,size_t base) {
        auto retainedBytes=allocation::live-base;
        std::sort(time,time+count);
        std::cout<<fixture<<','<<name<<','<<tick<<','<<std::accumulate(time,time+count,0.)/count
            <<','<<time[count/2-1]<<','<<time[count*95/100-1]<<','<<time[count*99/100-1]<<','<<time[count-1]
            <<','<<retainedBytes<<','<<peak<<','<<calls<<','<<builds<<','<<solves<<','<<wind<<','<<rows
            <<','<<hits<<','<<patterns<<','<<fit<<','<<transfers<<','<<imbalance<<','<<errorJ<<','<<errorG
            <<','<<r.heat<<','<<r.heatOut<<','<<r.smoke<<','<<r.smokeOut<<','<<r.draft<<','<<r.temperature
            <<','<<maxJ<<','<<maxG<<','<<maxQ<<','<<maxT<<'\n';
        *this={};
    }
};

using History=std::array<Reading,half*2>;
void candidate(Case c,Variant v,History &ref) {
    auto p=c.panels();
    auto source=c.source();
    auto charge=FuelCharge{}.burner(source,1,.00125);
    auto base=allocation::live;
    Grid g(c.bounds(),c.pitch);
    // Keep the physical injection volume fixed when refining the tracer.
    std::vector<Grid::Deposit> deposits;
    int factor=int(.5/c.pitch);
    double scale=dt/(factor*factor*factor);
    for(int x=0;x<factor;++x) for(int y=0;y<factor;++y) for(int z=0;z<factor;++z) {
        Vec pos=source-Vec{.25,.25,.25}+Vec{x+.5,y+.5,z+.5}*c.pitch;
        deposits.push_back({pos,{charge.model.smokeRate*scale,charge.model.watts*scale}});
    }
    ThermalFlow f(c.width,c.height,c.bounds(),v.mode,c.boundary,v.tol);
    Metrics m;
    Reading r;
    double j=0,grams=0;
    for(int i=0;i<2*half;++i) {
        m.begin();
        auto work=f.advance(g,dt,c.speed(i),p,std::span(deposits).first(i<half?deposits.size():0));
        if(i<half) {j+=charge.model.watts*dt;grams+=charge.model.smokeRate*dt;}
        m.add(work);
        r.heatOut+=work.transport.exported.joules;
        r.smokeOut+=work.transport.exported.smoke;
        auto stored=g.inventory();
        r.heat=stored.joules;r.smoke=stored.smoke;
        r.draft=0;
        for(double x:{-.25,.25}) for(double z:{-.25,.25})
            r.draft+=f.flux({c.centre()+x,2,c.centre()+z},1);
        r.temperature=AirField::ambient;
        for(auto &d:deposits) r.temperature+=g.at(d.point).joules/(AirField::capacity*.125);
        if(v.mode==Mode::fresh) ref[i]=r;
        m.end(r,ref[i],j,grams);
        if(!v.tol) check(m.maxJ<.001 && m.maxG<1e-8 && m.maxQ<1e-6 && m.maxT<.001);
        if((i+1)%half==0) m.report(c.name,v.name,i+1,r,base);
    }
}
// Explicitly independent open supports. The timings do not include a
// common exterior atmosphere, material exchange or combustion.
void pair(Variant v,std::span<Reading> reference) {
    auto base=allocation::live;
    Box a{{62,0,94},{66,4,98}},b{{446,0,94},{450,4,98}};
    Grid grids[]={Grid(a,.5),Grid(b,.5)};
    ThermalFlow flows[]={ThermalFlow(512,6,a,v.mode,Boundary::open,v.tol),
                         ThermalFlow(512,6,b,v.mode,Boundary::open,v.tol)};
    Metrics m;
    Reading r;
    double j=0,grams=0;
    for(int i=0;i<int(reference.size());++i) {
        m.begin();
        r.heat=r.smoke=r.draft=0;
        for(int k=0;k<2;++k) {
            Vec source{64.25+384*k,.25,96.25};
            Grid::Deposit d[]={{source,{.002625*dt,12600*dt}}};
            bool active=(i+2*half-100*k)%(2*half)<half;
            auto work=flows[k].advance(grids[k],dt,0,{},std::span(d).first(active?1:0));
            if(active) {j+=d[0].amount.joules;grams+=d[0].amount.smoke;}
            m.add(work);
            auto stored=grids[k].inventory();
            r.heat+=stored.joules;r.smoke+=stored.smoke;
            r.heatOut+=work.transport.exported.joules;
            r.smokeOut+=work.transport.exported.smoke;
            for(double x:{-.25,.25}) for(double z:{-.25,.25})
                r.draft+=flows[k].flux({64+x+384*k,2,96+z},1);
            if(!k) r.temperature=AirField::ambient+grids[k].at(source).joules/(AirField::capacity*.125);
        }
        if(v.mode==Mode::fresh) reference[i]=r;
        m.end(r,reference[i],j,grams);
        if((i+1)%half==0) m.report("pair",v.name,i+1,r,base);
    }
}
void series(Case c,const History &ref) {
    auto policy=Air::series();
    policy.panels=c.panels();
    auto source=c.source();
    auto base=allocation::live;
    Air f(c.width,c.height);
    f.burners().push_back(FuelCharge{}.burner(source,1,.00125));
    Metrics m;
    Reading r;
    for(int i=0;i<2*half;++i) {
        m.begin();
        policy.wind=c.speed(i);
        f.burners().front().on=i<half;
        Air::Profile profile;
        Air::Flow flow;
        f.step(policy,&profile,&flow);
        m.rows+=profile.pressureRows;
        ++m.solves;
        double a=c.centre()-.5;
        r.draft=flow.through(1,{{a,2,a},{a+1,2.01,a+1}});
        auto stored=f.inventory(),out=f.exports(),in=f.production();
        r.heat=stored.joules;r.smoke=stored.smoke;r.heatOut=out.joules;r.smokeOut=out.smoke;
        r.temperature=f.at(source).degrees;
        m.end(r,ref[i],in.joules,in.smoke);
        if((i+1)%half==0) m.report(c.name,"series",i+1,r,base);
    }
}
}
int main() try {
    std::cout<<std::setprecision(10)<<"case,mode,tick,mean_us,median_us,p95_us,p99_us,max_us,live_B,peak_extra_B,"
        "allocations,builds,solves,wind_solves,rows,hits,patterns,fit_residual,transfers,imbalance_m3s,error_J,error_g,"
        "J,export_J,g,export_g,draft_m3s,temp_C,max_delta_J,max_delta_g,max_delta_m3s,max_delta_C\n";
    for(Case c:{Case{"plume"},Case{"shaft",true},Case{"wind",true,true},
                Case{"fixed",false,false,4,4,.5,Boundary::fixed},Case{"wide",false,false,6,4},
                Case{"tall",false,false,4,6},Case{"fine",false,false,4,4,.25}}) {
        History ref{};
        candidate(c,fresh,ref);
        if(c.width==4 && c.height==4 && c.pitch==.5 && c.boundary==Boundary::open) {
            for(auto v:{retained,warm,split,exact,small,large}) candidate(c,v,ref);
            series(c,ref);
        }
        candidate(c,medium,ref);
    }
    std::vector<Reading> paired(6*half);
    for(auto v:{fresh,small,medium}) pair(v,paired);
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
