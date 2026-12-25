#include "allocation_meter.hpp"
#include "drift_air.hpp"
#include "condensed_air.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>

using namespace spatial;
namespace {
using Clock=std::chrono::steady_clock;
using Panels=std::shared_ptr<const AirPanels>;
constexpr double dt=.05;
constexpr Box strip{{0,0,0},{512,4,4}},hall{{0,0,0},{16,4,4}};
constexpr Box left{{62,0,0},{66,4,4}},right{{446,0,0},{450,4,4}};
constexpr Box farSide{{8,0,0},{16,4,4}};
void check(bool ok) {if(!ok) throw std::runtime_error("Drift air comparison failed");}
Panels wall(bool open) {
    Scene s;
    auto slab=[&](double y,double top,double z,double end) {
        gridBox(s,{{8-1./32,y,z},{8+1./32,top,end}},unsigned(s.items.size()+1),0);
    };
    if(open) {
        slab(0,4,0,1);
        slab(0,4,2,4);
        slab(1,4,1,2);
    } else slab(0,4,0,4);
    return IndependentAir::panels(16,4,s);
}
const SharedAir &grid(const DriftAir &a) {return a.numerical();}
const SharedAir &grid(const SharedAir &a) {return a;}
void seed(DriftAir &a,Vec p) {
    Vec half{.25,.25,.25};
    a.release({p-half,p+half},1);
}
void seed(SharedAir &a,Vec p) {
    SharedAir::Deposit s[]={{p,{1,0}}};
    a.advance(dt,0,{},s);
}
struct Phase {
    std::vector<double> times;
    double error{},peakG{},peakTime{},arrival{},last{},before{},crossed{},maxCentreError{},maxWidthError{};
    size_t peakBytes{},calls{},cells{},builds{},solves{},transfers{},slices{},maxMoving{},maxRecords{};
    explicit Phase(int n) {times.reserve(n);}
    template<class Air> void step(Air &a,double wind,Panels panels,Box target,double &lost,
                                   double expectedX=-1) {
        auto live=allocation::peak=allocation::live;
        auto request=allocation::calls;
        auto begin=Clock::now();
        auto receipt=a.advance(dt,wind,panels);
        auto &w=[&]() -> const SharedAir::Work & {
            if constexpr(std::is_same_v<Air,DriftAir>) return receipt.numerical;
            else return receipt;
        }();
        if constexpr(std::is_same_v<Air,DriftAir>) lost+=receipt.exported().smoke;
        else lost+=w.exported.smoke;
        auto total=a.inventory(),inside=a.inventory(target);
        error=std::max(error,std::abs(total.smoke+lost-1));
        check(error<1e-10 && std::isfinite(grid(a).flux({7.25,1,2.25},1)));
        double us=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
        peakBytes=std::max(peakBytes,allocation::peak-live);
        calls+=allocation::calls-request;
        cells=std::max(cells,w.cells);
        builds+=w.operators;solves+=w.solves;transfers+=w.transfers;
        maxRecords=std::max(maxRecords,grid(a).records());
        if constexpr(std::is_same_v<Air,DriftAir>) {
            slices+=receipt.slices;
            before+=receipt.beforeG;
            crossed+=receipt.crossedG;
            maxMoving=std::max(maxMoving,a.moving());
        }
        times.push_back(us);
        last=inside.smoke;
        if(last>peakG) {peakG=last;peakTime=times.size()*dt;}
        if(!arrival && last>=.01) arrival=times.size()*dt;
        // Additional oracle scans are outside the step timer.
        if(expectedX>=0) {
            auto p=[&] {
                if constexpr(std::is_same_v<Air,DriftAir>) return a.moments();
                else return a.profile();
            }();
            maxCentreError=std::max(maxCentreError,std::abs(p.centreX-expectedX));
            maxWidthError=std::max(maxWidthError,std::abs(p.sigmaX-.5/std::sqrt(12.)));
        }
    }
    template<class Air> void report(const Air &a,const char *fixture,const char *phase,const char *mode,
                                    double lost,size_t base,Vec probe,double batch=0) {
        auto bytes=allocation::live-base-times.capacity()*sizeof(double);
        size_t n=times.size(),moving=0;
        double centre,width,density;
        if constexpr(std::is_same_v<Air,DriftAir>) {
            auto p=a.moments();
            centre=p.centreX;width=p.sigmaX;density=a.density(probe);moving=a.moving();
        } else {
            auto p=a.profile();
            centre=p.centreX;width=p.sigmaX;density=a.at(probe).smoke/std::pow(a.pitch(probe),3);
        }
        std::sort(times.begin(),times.end());
        std::cout<<fixture<<','<<phase<<','<<mode<<','<<n<<','<<std::accumulate(times.begin(),times.end(),0.)/n
            <<','<<times[(n-1)/2]<<','<<times[(95*n-1)/100]<<','<<times[(99*n-1)/100]<<','<<times.back()
            <<','<<bytes<<','<<peakBytes<<','<<calls<<','<<cells<<','<<builds<<','<<solves<<','<<transfers
            <<','<<maxRecords<<','<<grid(a).records()<<','<<maxMoving<<','<<moving<<','<<slices<<','<<before
            <<','<<crossed<<','<<a.inventory().smoke<<','<<grid(a).inventory().smoke<<','<<lost<<','<<error
            <<','<<last<<','<<peakG<<','<<peakTime<<','<<arrival<<','<<centre<<','<<width<<','<<density
            <<','<<maxCentreError<<','<<maxWidthError<<','<<batch<<'\n';
    }
};
// Replay without per-step clock reads. The uniform case can finish
// within one Windows clock quantum, so time each whole leg as well.
template<class Factory> std::array<double,2> replay(Factory make) {
    auto a=make(512,strip);
    seed(a,{64.25,.75,2.25});
    double lost=0;
    std::array<double,2> result{};
    for(int back:{0,1}) {
        auto begin=Clock::now();
        double accumulated=0;
        for(int i=0;i<10240;++i) {
            auto w=a.advance(dt,back?-.75:.75);
            if constexpr(std::is_same_v<decltype(a),DriftAir>) lost+=w.exported().smoke;
            else lost+=w.exported.smoke;
            auto total=a.inventory();
            accumulated+=a.inventory(back?left:right).smoke;
            check(std::abs(total.smoke+lost-1)<1e-10 && std::isfinite(grid(a).flux({7.25,1,2.25},1)));
        }
        result[back]=std::chrono::duration<double,std::micro>(Clock::now()-begin).count()/10240;
        check(accumulated>1);
    }
    return result;
}
template<class Factory> void compare(const char *mode,Factory make) {
    {
        auto batch=replay(make);
        auto base=allocation::live;
        auto a=make(512,strip);
        seed(a,{64.25,.75,2.25});
        double lost=0;
        for(bool reverse:{false,true}) {
            Phase p(10240);
            for(int i=1;i<=10240;++i)
                p.step(a,reverse?-.75:.75,{},reverse?left:right,lost,64.25+(reverse?10240-i:i)*3./80);
            check(!p.cells && !p.solves && p.peakG>0);
            if constexpr(std::is_same_v<decltype(a),DriftAir>)
                check(p.maxCentreError<1e-10 && p.maxWidthError<1e-10 && p.last>.9999999999 &&
                      p.maxMoving==1 && !p.transfers && !p.maxRecords);
            p.report(a,"journey",reverse?"back":"out",mode,lost,base,{reverse?64.25:448.25,.75,2.25},batch[reverse]);
        }
    }
    for(bool open:{false,true}) {
        auto panels=wall(open);
        auto base=allocation::live;
        auto a=make(16,hall);
        seed(a,{4.25,.25,1.25});
        double lost=0;
        Phase p(240);
        for(int i=0;i<240;++i) p.step(a,.75,panels,farSide,lost);
        check(open?p.peakG>.1:p.peakG==0);
        p.report(a,"wall",open?"gap":"closed",mode,lost,base,{8.25,.25,1.25});
    }
}
void partial() {
    auto panels=wall(false);
    auto base=allocation::live;
    DriftAir a(16,4,hall);
    a.release({{5,.25,1.25},{6,.75,1.75}},1);
    double lost=0;
    for(int n:{1,9,10}) {
        Phase p(n);
        for(int i=0;i<n;++i) p.step(a,1,panels,farSide,lost);
        check(std::abs(p.crossed-n*.05)<1e-10 && p.peakG==0 && a.moving()==size_t(n!=10));
        p.report(a,"partial",n==1?"first":n==9?"half":"full","drift",lost,base,{5.75,.5,1.5});
    }
}
}
int main() try {
    std::cout<<std::setprecision(12)<<"case,phase,mode,ticks,mean_us,median_us,p95_us,p99_us,max_us,live_B,"
        "peak_extra_B,calls,max_cells,builds,solves,transfers,max_grid,end_grid,max_moving,end_moving,"
        "slices,before_g,crossed_g,stored_g,grid_g,export_g,error_g,end_target_g,peak_target_g,peak_s,"
        "first_10mg_s,centre_x_m,sigma_x_m,probe_g_m3,max_centre_error_m,max_sigma_error_m,batch_us\n";
    for(bool adaptive:{false,true}) {
        SharedAir::Policy p;
        p.pitch=adaptive?1:.5;
        p.adaptive=p.compact=adaptive;
        p.limited=p.persistent=true;
        compare(adaptive?"compact":"fine_direct",[&](int w,Box b){return SharedAir(w,4,b,{},p);});
    }
    compare("drift",[](int w,Box b){return DriftAir(w,4,b);});
    partial();
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
