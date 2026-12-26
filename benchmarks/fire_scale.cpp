#include "allocation_meter.hpp"
#include "combustion_air.hpp"
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>

using namespace spatial;
namespace {
using Clock=std::chrono::steady_clock;
using E=CombustionAir::Execution;
constexpr double rate=4.5/3600,stock=1;
constexpr int height=6;
size_t regionTiles=ThermalFlow::defaultRegionTiles;
std::ofstream trace;
bool profile=false,compare=false,connected=false,separable=false;
TransportOptions options;
const char *variant=nullptr;
struct Pressure {
    size_t probes{},appended{},retained{},prepared{},replayed{},oxygen{};
    double binding{},gas{},oxygenTime{},publication{};
    void routing(const CombustionAir::Work &w) {
        auto &s=w.air;
        probes+=s.routeTiles;
        appended+=s.insertedInputs;
        retained+=s.retainedInputs;
        prepared+=s.fractionRows;
        replayed+=s.fractionReplays;
        oxygen+=w.sharedDonors;
        binding+=s.bindingUs;
        gas+=s.gasUs;
        oxygenTime+=w.oxygenUs;
        publication+=s.us[SharedAir::Work::publication];
    }
    size_t projections{},shared{},builds{},solves{},rows{},skipped{};
    size_t iterations{},rowsCG{},direct{},fallbacks{};
    double residual{},balance{};
    double projection{},settle{},gather{},lookup{},prepare{},fit{},solve{},faces{},plan{},receivers{};
    void add(const SharedAir::Work &w) {
        iterations+=w.iterations;
        rowsCG+=w.rows;
        direct+=w.directSolves;
        fallbacks+=w.fallbacks;
        residual=std::max(residual,w.maxResidual);
        balance=std::max(balance,w.imbalance);
        projections+=w.projections;
        shared+=w.sharedProjections;
        builds+=w.sharedBuilds;
        solves+=w.skippedSolves;
        rows+=w.skippedRows;
        skipped+=w.uncached;
        projection+=w.us[SharedAir::Work::projection];
        settle+=w.settleUs;
        gather+=w.gatherUs;
        lookup+=w.pressure.lookupUs;
        prepare+=w.pressure.prepareUs;
        fit+=w.pressure.fitUs;
        solve+=w.pressure.solveUs;
        faces+=w.pressure.facesUs;
        plan+=w.planUs;
        receivers+=w.receiverUs;
    }
    void print(double n) const {
        std::cout<<','<<projections<<','<<shared<<','<<builds<<','<<solves<<','<<rows<<','<<skipped;
        for(double t:{projection,settle,gather,lookup,prepare,fit,solve,faces,plan,receivers})
            std::cout<<','<<t/n;
        if(connected) std::cout<<','<<iterations<<','<<rowsCG<<','<<direct<<','<<fallbacks
                              <<','<<residual<<','<<balance;
        if(variant) std::cout<<','<<probes<<','<<appended<<','<<retained<<','<<prepared<<','<<replayed<<','<<oxygen
                            <<','<<binding/n<<','<<gas/n<<','<<oxygenTime/n<<','<<publication/n;
    }
};
struct Tick {
    size_t regions,tiles,builds,solves,rows,deferred,settled;
    double imbalance;
    size_t iterations,direct,fallbacks;
    double residual,prepare,solve;
    double projection,gas,oxygen,publication,bind,gather,receiver,fit,plan;
    size_t gasRows,oxygenRows,merged,probes,appended,retained,prepared,replayed,oxygenReplayed;
};
struct Layout {
    int cols,rows,spacing;
    int count() const {return cols*rows;}
    int width() const {return spacing>6?512:72;}
    Vec source(int i) const {
        if(spacing==384)
            return {i==1?448.25:64.25,.25,i==2?448.25:64.25};
        return {(width()-(cols-1)*spacing)/2+.25+(i%cols)*spacing,.25,
                (width()-(rows-1)*spacing)/2+.25+(i/cols)*spacing};
    }
};
constexpr Layout layouts[]={{0,0,0},{1,1,0},{2,1,384},{3,1,384},
    {5,2,6},{5,4,6},{10,5,6},{10,10,6},{12,12,6},
    {5,2,1},{5,4,1},{10,5,1},{10,10,1},{12,12,1}};
struct Ledger {
    double kg{},outJ{},outG{},outO{},errJ{},errG{},errO{},errKg{};
    void audit(const CombustionAir &a,const CombustionAir::Work &w) {
        kg+=w.used.fuelKg;
        outJ+=w.air.exported.joules;
        outG+=w.air.exported.smoke;
        outO+=w.exportedDeficit;
        auto gas=a.air().inventory();
        double left=0;
        for(auto &s:a.sources()) left+=s.charge.use(s.burner.fuel).fuelKg;
        auto check=[](double &peak,double delta,double tolerance) {
            if(!(std::abs(delta)<tolerance)) throw std::runtime_error("Fire scale ledger failed");
            peak=std::max(peak,std::abs(delta));
        };
        check(errKg,kg+left-stock*a.sources().size(),1e-8);
        check(errJ,kg*16.8e6*.6-gas.joules-outJ,.01);
        check(errG,kg*2.1-gas.smoke-outG,1e-7);
        check(errO,kg*1.244/FuelCharge::oxygenKgPerM3-a.deficit()-outO,1e-7);
    }
};
void populate(CombustionAir &air,Layout layout,int strengths) {
    for(int i=0;i<layout.count();++i) {
        double scale=strengths==1?1:.75+.5*(i%strengths)/(strengths-1);
        air.light(layout.source(i),stock,rate*scale);
    }
}

// Untimed replay. Inspect all half-metre cells and both traces of each
// incident face after joining, including cold gaps between the sources.
void verify(Layout layout,int strengths,bool exact=false) {
    constexpr Box domain{{},{72,6,72}};
    auto make=[&](ThermalFlow::Solver solver,TransportOptions tuning={}) {
        CombustionAir a(72,6,domain,SharedAir::Resolution::fine,false,E::equivalent,8,
                        ThermalFlow::maxRegionTiles,solver,CombustionAir::Coverage::dense,tuning);
        populate(a,layout,strengths);
        return a;
    };
    auto a=make(exact?ThermalFlow::Solver::separable:ThermalFlow::Solver::conjugate);
    auto b=make(ThermalFlow::Solver::separable,{exact,exact});
    Ledger first,second;
    bool joined=false;
    for(int step=1;step<=400;++step) {
        auto x=a.advance(0),y=b.advance(0);
        first.audit(a,x);
        second.audit(b,y);
        if(x.air.regions!=y.air.regions || x.air.cells!=y.air.cells)
            throw std::runtime_error("Pressure support mismatch");
        if(exact) {
            if(a.air().inventory()!=b.air().inventory() || a.deficit()!=b.deficit() ||
               a.air().records()!=b.air().records() || a.oxygenRecords()!=b.oxygenRecords() ||
               x.air.exported!=y.air.exported || x.exportedDeficit!=y.exportedDeficit)
                throw std::runtime_error("Routing inventory mismatch");
            for(size_t i=0;i<a.sources().size();++i)
                if(a.sources()[i].burner.fuel!=b.sources()[i].burner.fuel)
                    throw std::runtime_error("Routing fuel mismatch");
        }
        bool sample=exact && (step==2 || step==200);
        if(!sample && (y.air.regions!=1 || (joined && step%100 && !y.air.directSolves))) continue;
        joined|=y.air.regions==1;
        double flow=0,heat=0,smoke=0,oxygen=0;
        auto compare=[](double &worst,double diff) {
            if(!std::isfinite(diff)) throw std::runtime_error("Nonfinite sample");
            worst=std::max(worst,std::abs(diff));
        };
        for(double z=.25;z<72;z+=.5) for(double h=.25;h<6;h+=.5) for(double l=.25;l<72;l+=.5) {
            Vec p{l,h,z};
            auto u=a.air().at(p),v=b.air().at(p);
            compare(heat,(u.joules-v.joules)/(AirField::capacity*.125));
            compare(smoke,(u.smoke-v.smoke)/.125);
            compare(oxygen,a.oxygen(p)-b.oxygen(p));
            for(int d=0;d<3;++d) for(double sign:{-.25,.25}) {
                Vec q=p+Vec{d==0?sign:0,d==1?sign:0,d==2?sign:0};
                compare(flow,a.air().flux(q,d)-b.air().flux(q,d));
            }
        }
        std::cout<<layout.count()<<','<<layout.spacing<<','<<step<<','<<y.air.cells<<','<<y.air.directSolves
                 <<','<<flow<<','<<heat<<','<<smoke<<','<<oxygen<<','<<x.air.imbalance<<','<<y.air.imbalance<<std::endl;
        if(exact && (flow || heat || smoke || oxygen)) throw std::runtime_error("Routing field mismatch");
        if(flow>1e-9 || heat>1e-7 || smoke>1e-9 || oxygen>1e-10)
            throw std::runtime_error("Connected pressure comparison failed");
    }
    if(!joined) throw std::runtime_error("Expected connected pressure support");
}
constexpr auto header="method,repeat,region_limit,count,spacing_m,width_m,phase,ticks,status,mean_ms,late_ms,p50_ms,p95_ms,p99_ms,max_ms,worst_tick,over50,audit_ms,"
    "end_regions,end_tiles,max_tiles,mean_tiles,mean_gathers,mean_deferred,mean_settled,mean_skips,mean_gas_writes,mean_O2_writes,solves,builds,retries,"
    "gas_records,O2_records,live_bytes,peak_bytes,source_C,hottest_C,min_O2,pairs,gap_C,warm,air_kW,fuel_kg,heat_J,soot_g,missing_m3,out_J,out_g,out_m3,"
    "error_J,error_g,error_m3,error_kg";
const char *name(E mode) {
    if(variant) return variant;
    if(mode==E::equivalent) return separable?"separable":"equivalent";
    if(mode==E::incremental) return "core";
    return mode==E::predicted?"predicted":mode==E::distributedIncremental?"eager":"indexed";
}
bool trial(Layout layout,E mode,int repeat,bool cool,int burnTicks=400,bool stagger=false,int strengths=1) {
    auto base=allocation::live;
    int width=layout.width(),count=layout.count();
    // Core is a separate resolution experiment. Interval reuse requires fine movement.
    auto resolution=mode==E::incremental?SharedAir::Resolution::core:SharedAir::Resolution::fine;
    CombustionAir air(width,height,{{},{double(width),height,double(width)}},resolution,profile,mode,8,regionTiles,
                      separable?ThermalFlow::Solver::separable:ThermalFlow::Solver::conjugate,
                      CombustionAir::Coverage::dense,options);
    populate(air,layout,strengths);
    Ledger ledger;
    auto phase=[&](const char *label,int steps,bool on) {
        for(int i=0;i<count;++i) air.enable(i,on && !stagger);
        std::vector<Tick> records;
        if(trace.is_open() && repeat) records.reserve(steps);
        std::vector<double> times;
        times.reserve(steps);
        size_t overhead=base+times.capacity()*sizeof(double)+records.capacity()*sizeof(Tick);
        allocation::peak=allocation::live;
        size_t solves=0,builds=0,retries=0,maximum=0;
        double audit=0,tiles=0,gathers=0,deferred=0,settled=0,skips=0,gas=0,oxygen=0;
        CombustionAir::Work last;
        Pressure pressure;
        std::string_view status="ok";
        auto ms=[](Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();};
        for(int i=0;i<steps;++i) {
            if(stagger && i<9)
                for(int j=i;j<count;j+=9) air.enable(j,true);
            auto start=Clock::now();
            try {
                last=air.advance(0);
            } catch(const std::length_error &e) {
                auto why=std::string_view(e.what());
                if(why=="Thermal projection cell budget") status="region_limit";
                else if(why=="Shared air movement budget") status="movement_limit";
                else if(why=="Shared air inventory budget") status="gas_limit";
                else if(why=="Oxygen record budget") status="oxygen_limit";
                else throw;
                break;
            } catch(const std::runtime_error &e) {
                std::cerr<<count<<" fires at "<<layout.spacing<<" m, "<<label<<" tick "<<i+1<<": ";
                throw;
            }
            times.push_back(ms(start));
            start=Clock::now();
            ledger.audit(air,last);
            audit+=ms(start);
            auto &s=last.air;
            if(records.capacity()) records.push_back({s.regions,s.cells,s.operators,s.solves,s.rows,
                                                       s.deferredTiles,s.settledTiles,s.imbalance,s.iterations,s.directSolves,
                                                       s.fallbacks,s.maxResidual,s.pressure.prepareUs,s.pressure.solveUs,
                                                       s.us[SharedAir::Work::projection],s.gasUs,last.oxygenUs,
                                                       s.us[SharedAir::Work::publication],s.bindingUs,s.gatherUs,
                                                       s.receiverUs,s.pressure.fitUs,s.planUs,
                                                       s.gasDonors,last.oxygenDonors,s.mergedGas,s.routeTiles,s.insertedInputs,
                                                       s.retainedInputs,s.fractionRows,s.fractionReplays,last.sharedDonors});
            if(variant) pressure.routing(last);
            if(compare) pressure.add(s);
            maximum=std::max(maximum,s.cells);
            tiles+=s.cells;
            gathers+=s.gathered;
            deferred+=s.deferredTiles;
            settled+=s.settledTiles;
            skips+=s.guardSkips;
            gas+=s.gasPublished+s.settledTiles;
            oxygen+=last.oxygenPublished+s.settledTiles;
            solves+=s.solves;
            builds+=s.operators;
            retries+=last.oxygenRetries;
        }
        if(times.empty()) throw std::runtime_error("No completed tick");
        if(!repeat) return status=="ok";
        auto live=allocation::live-overhead,peak=allocation::peak-overhead;
        double n=times.size(),mean=std::accumulate(times.begin(),times.end(),0.)/n;
        int tail=std::min<int>(100,times.size());
        double late=std::accumulate(times.end()-tail,times.end(),0.)/tail;
        auto worst=std::max_element(times.begin(),times.end())-times.begin()+1;
        auto missed=std::count_if(times.begin(),times.end(),[](double x){return x>50;});
        for(size_t i=0;i<records.size();++i) {
            auto &r=records[i];
            trace<<name(mode)<<','<<repeat<<','<<count<<','<<layout.spacing<<','<<label<<','<<i+1<<','
                 <<times[i]<<','<<r.regions<<','<<r.tiles<<','<<r.builds<<','<<r.solves<<','<<r.rows
                 <<','<<r.deferred<<','<<r.settled<<','<<r.imbalance;
            if(connected) trace<<','<<r.iterations<<','<<r.direct<<','<<r.fallbacks<<','<<r.residual
                               <<','<<r.prepare<<','<<r.solve<<','<<r.projection<<','<<r.gas<<','<<r.oxygen<<','<<r.publication
                               <<','<<r.bind<<','<<r.gather<<','<<r.receiver<<','<<r.fit<<','<<r.plan
                               <<','<<r.gasRows<<','<<r.oxygenRows<<','<<r.merged;
            if(variant) trace<<','<<r.probes<<','<<r.appended<<','<<r.retained<<','<<r.prepared<<','<<r.replayed<<','<<r.oxygenReplayed;
            trace<<'\n';
        }
        std::sort(times.begin(),times.end());
        auto rank=[&](int p){return times[(times.size()*p+99)/100-1];};
        auto degrees=[&](Vec p){return AirField::ambient+air.air().at(p).joules/(AirField::capacity*.125);};
        double source=0,hottest=0,gap=0,minO=AirField::oxygen;
        int pairs=0,warm=0;
        for(int i=0;i<count;++i) {
            Vec p=layout.source(i);
            source+=degrees(p);
            hottest=std::max(hottest,degrees(p));
            minO=std::min(minO,air.oxygen(p));
            auto midpoint=[&](int j) {
                auto q=(p+layout.source(j))*.5;
                q.y=1.25;
                double t=degrees(q);
                gap+=t;
                warm+=t>=AirField::ambient+5;
                ++pairs;
            };
            if(layout.spacing==384) {
                if(!i) for(int j=1;j<count;++j) midpoint(j);
            } else {
                if(i%layout.cols+1<layout.cols) midpoint(i+1);
                if(i+layout.cols<count) midpoint(i+layout.cols);
            }
        }
        auto total=air.air().inventory();
        auto &l=ledger;
        std::cout<<name(mode)<<','<<repeat<<','<<regionTiles<<','<<count<<','<<layout.spacing<<','<<width<<','<<label<<','<<n<<','<<status
            <<','<<mean<<','<<late<<','<<rank(50)<<','<<rank(95)<<','<<rank(99)<<','<<times.back()<<','<<worst<<','<<missed<<','<<audit/n
            <<','<<last.air.regions<<','<<last.air.cells<<','<<maximum<<','<<tiles/n<<','<<gathers/n<<','<<deferred/n<<','<<settled/n<<','<<skips/n
            <<','<<gas/n<<','<<oxygen/n<<','<<solves<<','<<builds<<','<<retries<<','<<air.air().records()<<','<<air.oxygenRecords()<<','<<live<<','<<peak
            <<','<<source/std::max(count,1)<<','<<hottest<<','<<minO<<','<<pairs<<','<<gap/std::max(pairs,1)<<','<<warm
            <<','<<last.used.airJ/(1000*AirField::dt)<<','<<l.kg<<','<<total.joules<<','<<total.smoke<<','<<air.deficit()
            <<','<<l.outJ<<','<<l.outG<<','<<l.outO<<','<<l.errJ<<','<<l.errG<<','<<l.errO<<','<<l.errKg;
        if(compare) pressure.print(n);
        std::cout<<std::endl;
        return status=="ok";
    };
    auto label=stagger?"offset":strengths==1?"burn":strengths==count?"unique":"groups";
    if(!phase(label,burnTicks,true)) return false;
    if(!cool || !count) return true;
    return phase("cool",3600,false) && phase("residual",400,false) && phase("relight",100,true);
}
}
int main(int argc,char **argv) try {
    if(argc==2 && std::string_view(argv[1])=="verify-matrix") {
        std::cout<<std::setprecision(15)<<"count,spacing_m,tick,tiles,direct,max_flow_m3s,max_K,max_g_m3,max_O2,base_imbalance,both_imbalance\n";
        verify({12,12,6},1,true);
        return 0;
    }
    if(argc==2 && std::string_view(argv[1])=="verify") {
        std::cout<<std::setprecision(15)<<"count,spacing_m,tick,tiles,direct,max_flow_m3s,max_K,max_g_m3,max_O2,cg_imbalance,box_imbalance\n";
        verify({12,12,6},1);
        verify({10,10,3},8);
        return 0;
    }
    if(argc<4 || argc>6) {
        std::cerr<<"fire_scale_bench matrix|matrix-profile|controls base|retain|fractions|both|solo|indexed|core stock|expanded [1|2|3 [trace.csv]]\n"
                 <<"fire_scale_bench verify|verify-matrix\nfire_scale_bench grid|far|spacing|recovery|mature|cycle|largest|ignition|pressure|variety|profile|connected|connected-profile equivalent|separable|predicted|indexed|eager|core stock|expanded [1|2|3 [trace.csv]]\n";
        return 2;
    }
    int repeat=1;
    if(argc>=5) {
        if(std::string_view(argv[4]).size()!=1 || argv[4][0]<'1' || argv[4][0]>'3') return 2;
        repeat=argv[4][0]-'0';
    }
    if(std::string_view(argv[3])=="expanded") regionTiles=ThermalFlow::maxRegionTiles;
    else if(std::string_view(argv[3])!="stock") return 2;
    std::string_view which=argv[1],method=argv[2];
    connected=which=="connected" || which=="connected-profile";
    separable=method=="separable";
    profile=which=="profile" || which=="connected-profile";
    compare=connected || separable || profile || which=="pressure" || which=="variety" || method=="equivalent";
    E mode=(separable || method=="equivalent")?E::equivalent:method=="indexed"?E::indexed:method=="eager"?E::distributedIncremental:
           method=="core"?E::incremental:E::predicted;
    bool matrix=which=="matrix" || which=="matrix-profile";
    bool controls=which=="controls";
    if(matrix || controls) {
        if(method!="base" && method!="retain" && method!="fractions" && method!="both" &&
           method!="solo" && method!="indexed" && method!="core") return 2;
        variant=argv[2];
        profile=which=="matrix-profile";
        connected=compare=separable=true;
        mode=method=="solo"?E::predicted:method=="indexed"?E::indexed:method=="core"?E::incremental:E::equivalent;
        options.retainInputs=method=="retain" || method=="both";
        options.commonFractions=method=="fractions" || method=="both";
    }
    if(name(mode)!=method) return 2;
    if(argc==6) {
        trace.exceptions(std::ios::failbit|std::ios::badbit);
        trace.open(argv[5]);
        trace<<"method,repeat,count,spacing_m,phase,tick,ms,regions,tiles,builds,solves,rows,deferred,settled,imbalance";
        if(connected) trace<<",iterations,direct,fallbacks,max_residual,prepare_us,solve_us,projection_us,gas_us,oxygen_us,publication_us,binding_us,gather_us,receiver_us,fit_us,plan_us,gas_donors,O2_donors,merged_gas";
        if(variant) trace<<",probes,inserted,retained,prepared,gas_replays,oxygen_replays";
        trace<<'\n';
    }
    std::cout<<std::setprecision(15)<<header;
    if(compare) std::cout<<",projections,shared,avoided_builds,avoided_solves,avoided_rows,uncached,"
        "projection_us,settle_us,gather_us,lookup_us,prepare_us,fit_us,solve_us,faces_us,plan_us,receiver_us";
    if(connected) std::cout<<",iterations,cg_rows,direct,fallbacks,max_residual,max_imbalance";
    if(variant) std::cout<<",probes,inserted,retained,prepared,gas_replays,oxygen_replays,binding_us,gas_us,oxygen_us,publication_us";
    std::cout<<std::endl;
    trial(layouts[1],mode,0,false);
    if(matrix) {
        trial({12,12,6},mode,repeat,false);
        trial({12,12,32},mode,repeat,false);
    } else if(controls) {
        trial({5,4,32},mode,repeat,false);
        trial({5,4,32},mode,repeat,false,400,false,8);
        trial({5,4,32},mode,repeat,false,400,false,20);
        trial({5,4,2},mode,repeat,false);
    } else if(connected) {
        trial({12,12,6},mode,repeat,false);
        trial({10,10,5},mode,repeat,false);
        trial({10,10,3},mode,repeat,false,400,false,8);
        trial({12,12,1},mode,repeat,false);
        trial({5,4,32},mode,repeat,false);
    } else if(which=="pressure") {
        for(auto layout:{Layout{1,1,0},Layout{2,1,384},Layout{3,1,384},Layout{5,2,32},Layout{5,4,32},
                         Layout{10,5,32},Layout{10,10,32},Layout{12,12,32},Layout{12,12,6},Layout{12,12,1}})
            trial(layout,mode,repeat,false);
    } else if(which=="variety") {
        trial({12,12,32},mode,repeat,false,404,true);
        for(int strengths:{8,144}) trial({12,12,32},mode,repeat,false,400,false,strengths);
    } else if(profile) {
        trial({5,4,32},mode,repeat,true,1200);
        trial({12,12,32},mode,repeat,false);
        trial({12,12,6},mode,repeat,false);
    } else if(which=="grid" || which=="cycle") {
        for(auto layout:layouts) trial(layout,mode,repeat,which=="cycle");
    } else if(which=="far" || which=="recovery") {
        for(auto layout:layouts) {
            if(layout.spacing==1 || !layout.count()) continue;
            if(layout.spacing==6) layout.spacing=32;
            trial(layout,mode,repeat,which=="recovery");
        }
        if(which=="recovery") trial({12,12,1},mode,repeat,true);
    } else if(which=="mature") {
        for(auto layout:{Layout{2,1,384},Layout{3,1,384},Layout{5,4,32},Layout{12,12,32}})
            trial(layout,mode,repeat,true,1200);
    } else if(which=="largest") {
        trial({12,12,6},mode,repeat,false);
    } else if(which=="ignition") {
        // Nine equal groups, delayed 0..8 ticks. Equal total burner time.
        trial({12,12,32},mode,repeat,false);
        trial({12,12,32},mode,repeat,false,404,true);
    } else if(which=="spacing") {
        for(int d=6;d>=1;--d) trial({10,10,d},mode,repeat,false);
    } else return 2;
    if(trace.is_open()) trace.close();
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
