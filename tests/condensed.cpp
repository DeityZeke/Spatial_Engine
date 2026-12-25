#include "regional_air.hpp"
#include "condensed_air.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <source_location>
using namespace spatial;
using A=AirField;
using Clock=std::chrono::steady_clock;
static double ms(Clock::time_point t) {
    return std::chrono::duration<double,std::milli>(Clock::now()-t).count();
}
static void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Condensation invariant at "+std::to_string(at.line()));
}
static Burner fire(Vec p) {
    return {p,{.145,.18,21000,.065,21000/(13.1e6*(101325*.032/(8.314462618*298.15)))},18e6,true};
}
static std::vector<Burner> wide() {
    return {fire({64.25,.25,256.25}),fire({448.25,.25,256.25})};
}
static void census() {
    RegionalAir a(512,6);
    a.fires=wide();
    std::cout<<"tick,pages,guard,density,heat,oxygen_fraction,smoke,density_only,pressure_only,below,fine,unit,coarse,mean_ms,prepare_ms,pressure_ms,transfer_ms,publish_ms,summary_ms\n";
    for(int i=1;i<=12;++i) {
        double time=0;
        RegionalAir::Profile totals{};
        for(int j=0;j<100;++j) {
            RegionalAir::Profile p;
            auto start=Clock::now();
            a.step(RegionalAir::Policy::local,&p);
            time+=ms(start);
            totals.preparation+=p.preparation;totals.pressure+=p.pressure;totals.transfer+=p.transfer;
            totals.publish+=p.publish;totals.summary+=p.summary;
        }
        auto n=a.population();
        check(n.fine+n.unit+n.coarse==a.cellCount());
        std::cout<<100*i<<','<<a.pageCount()<<','<<n.guard<<','<<n.density<<','<<n.heat<<','<<n.oxygen
                 <<','<<n.smoke<<','<<n.densityOnly<<','<<n.pressureOnly<<','<<n.below<<','<<n.fine<<','<<n.unit
                 <<','<<n.coarse<<','<<time/100<<','<<totals.preparation/100<<','<<totals.pressure/100<<','
                 <<totals.transfer/100<<','<<totals.publish/100<<','<<totals.summary/100<<std::endl;
    }
}
struct Observation {
    double joules,heatExport,smokeExport;
    FieldReading sample[8];
    template<class Field> static Observation take(const Field &a) {
        Observation result{};
        Vec p;
        if constexpr(std::is_same_v<Field,IndependentAir>) p=a.burners().front().position;
        else p=a.fires.front().position;
        result.joules=a.production().joules;
        result.heatExport=a.exports().joules;
        result.smokeExport=a.exports().smoke;
        int i=0;
        for(auto offset:{Vec{},Vec{0,3,0},Vec{0,5,0},Vec{2,0,0},Vec{4,0,0},Vec{8,0,0},Vec{16,0,0},Vec{32,0,0}})
            result.sample[i++]=a.at(p+offset);
        return result;
    }
};
static void reference() {
    RegionalAir a(512,6);a.fires=wide();
    std::cout<<std::setprecision(17);
    for(int i=0;i<1200;++i) {
        a.step(RegionalAir::Policy::local);
        auto v=Observation::take(a);
        std::cout<<v.joules<<' '<<v.heatExport<<' '<<v.smokeExport;
        for(auto &r:v.sample) std::cout<<' '<<r.degrees<<' '<<r.oxygen<<' '<<r.smoke<<' '<<r.density;
        std::cout<<'\n';
    }
}
static std::vector<Observation> loadReference() {
    std::vector<Observation> data(1200);
    for(auto &v:data) {
        std::cin>>v.joules>>v.heatExport>>v.smokeExport;
        for(auto &r:v.sample) std::cin>>r.degrees>>r.oxygen>>r.smoke>>r.density;
        check(bool(std::cin));
    }
    return data;
}
struct Errors {
    double temp[8]{},smoke[8]{},oxygen{},density{},heatExport{},smokeExport{};
    int arrival{},referenceArrival{};
    void add(const Observation &a,const Observation &b,int tick) {
        auto update=[](double &m,double x){m=std::max(m,std::abs(x));};
        update(heatExport,a.heatExport-b.heatExport);
        update(smokeExport,a.smokeExport-b.smokeExport);
        if(!arrival && a.smokeExport>=.001) arrival=tick;
        if(!referenceArrival && b.smokeExport>=.001) referenceArrival=tick;
        for(int j=0;j<8;++j) {
            auto &x=a.sample[j],&y=b.sample[j];
            update(temp[j],x.degrees-y.degrees);update(smoke[j],x.smoke-y.smoke);
            update(oxygen,x.oxygen-y.oxygen);update(density,x.density-y.density);
        }
    }
};
template<class Field> static void balanced(const Field &a) {
    auto e=a.residual();
    check(std::abs(e.air)<1e-6 && std::abs(e.oxygen)<1e-6 && std::abs(e.smoke)<1e-7 && std::abs(e.joules)<1e-4);
}
template<class Field> static void restart(const Field &a,int n) {
    auto data=a.save();
    auto b=Field::load(data);
    check(data==b.save());
    auto original=a;
    for(int i=0;i<n;++i) {
        original.step();b.step();
        check(b.save()==original.save());
    }
}
template<class Field> static void sustained(const char *label,int rep,int windows) {
    Field a(512,6);a.fires=wide();
    for(int w=1;w<=windows;++w) {
        if(w==37) for(auto &f:a.fires) f.on=false;
        if(w==49) for(auto &f:a.fires) {f.position.z+=16;f.on=true;}
        std::vector<double> times;
        double total=0,peak=0;
        for(int i=0;i<100;++i) {
            auto start=Clock::now();
            a.step();
            double time=ms(start);
            times.push_back(time);total+=time;
            balanced(a);
            peak=std::max(peak,std::abs(a.residual().joules));
        }
        auto s=a.stats();
        std::sort(times.begin(),times.end());
        std::cout<<label<<','<<rep<<','<<100*w<<','<<total/100<<','<<times[98]<<','<<times[99]<<','
                 <<s.records<<','<<s.cells<<','<<s.faces<<','<<s.bytes;
        for(auto level:s.levels) std::cout<<','<<level;
        std::cout<<','<<a.production().joules<<','<<a.inventory().joules<<','<<a.exports().joules
                 <<','<<a.exports().smoke<<','<<peak<<std::endl;
        if(w%12==0 || w==windows) restart(a,11);
    }
}
static void runs() {
    std::cout<<"mode,repeat,tick,mean_ms,p99_ms,max_ms,records,cells,faces,bytes,h05,h1,h2,h4,h8,h16,h32,h64,h128,h256,h512,produced_J,stored_J,exported_J,exported_smoke,peak_residual_J\n";
    for(int r=1;r<=3;++r) {
        int n=r==1?54:12;
        sustained<CondensedHeat>("heat",r,n);
        sustained<CondensedAir>("air",r,n);
    }
}
template<class Field> static Errors measure(Field a) {
    auto ref=loadReference();
    Errors e;
    std::cout<<"tick,source_K,above3_K,above5_K,x2_K,x4_K,x8_K,x16_K,x32_K,oxygen,density,smoke,heat_export_J,smoke_export,arrival_tick,r8g_arrival_tick\n";
    for(int tick=1;tick<=1200;++tick) {
        a.step();balanced(a);
        auto v=Observation::take(a);
        check(v.joules==ref[tick-1].joules);
        e.add(v,ref[tick-1],tick);
        if(tick%100==0) {
            std::cout<<tick;
            for(double t:e.temp) std::cout<<','<<t;
            std::cout<<','<<e.oxygen<<','<<e.density<<','<<*std::max_element(e.smoke,e.smoke+8)<<','
                     <<e.heatExport<<','<<e.smokeExport<<','<<e.arrival<<','<<e.referenceArrival<<std::endl;
        }
    }
    return e;
}
static void compare() {
    CondensedAir a(512,6);a.fires=wide();
    auto e=measure(a);
    check(*std::max_element(e.temp,e.temp+8)<.1 && e.oxygen<1e-5 && e.heatExport<100 &&
          e.smokeExport<.001 && std::abs(e.arrival-e.referenceArrival)<=1);
}
template<class F> static void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
static void explain() {
    using Field=CondensedAir;
    Field empty(4,3,true);
    check(empty.retention().empty() && !empty.topologyAt({}));
    for(unsigned channels:{1u,2u,4u,5u}) {
        auto a=empty;
        auto b=fire({.25,.25,.25});
        if(!(channels&1)) b.model.watts=1e-20;
        if(!(channels&2)) b.model.oxygenRate=0;
        else b.model.oxygenRate=.01;
        if(!(channels&4)) b.model.smokeRate=0;
        a.fires={b};
        a.step();
        auto guarded=a.retention();
        check(guarded.front().source && !guarded.front().necessary);
        a.fires.clear();
        auto original=a.save();
        auto rows=a.retention();
        check(rows.size()==a.stats().cells && original==a.save());
        auto &r=rows.front();
        check(!r.source && r.blocked && !r.level && r.sufficient==channels);
        check(r.necessary==(channels==5?0:channels));
        // A root smaller than an 8 m patch must also see split changes.
        auto control=a;
        for(int i=0;i<31;++i) {
            a.step();control.step(false);
            check(a.save()==control.save());
        }
    }
    CondensedHeat weak(4,3,true);
    auto b=fire({.25,.25,.25});
    b.model.watts=1500;
    weak.fires={b};weak.step();weak.fires.clear();
    auto r=weak.retention().front();
    check(r.blocked && r.hysteresis && r.necessary==1);
}
template<class Field> static void localGraph() {
    Field a(96,6);
    Vec far{80.25,.25,80.25},adjacent{79.75,.25,80.25},near{8.25,.25,8.25};
    a.fires={fire(far)};
    a.step();
    auto snapshot=a;
    auto held=a.save();
    auto noSource=snapshot;
    noSource.fires.clear();
    auto census=noSource.retention();
    check(std::any_of(census.begin(),census.end(),[](auto &r){return r.structural;}));
    for(auto &r:census) if(r.structural) check(r.blocked && !r.sufficient && !r.necessary);
    auto edge=a.interfaceBetween(far,adjacent);
    check(edge && !a.interfaceBetween(far,near));
    a.fires.push_back(fire(near));
    auto fresh=a;
    typename Field::Profile profile;
    a.step(true,&profile);
    fresh.step(false);
    auto m=a.maintenance();
    check(m.retained && m.retained<m.patches && m.retainedFaces && m.retainedFaces<m.faces);
    check(!fresh.maintenance().retained && !fresh.maintenance().retainedFaces);
    check(a.topologyAt(far)==snapshot.topologyAt(far) && a.interfaceBetween(far,adjacent)==edge);
    check(a.topologyAt(near)!=snapshot.topologyAt(near) && fresh.topologyAt(far)!=a.topologyAt(far));
    check(a.save()==fresh.save() && snapshot.save()==held);
    for(int i=0;i<81;++i) {
        if(i==24) a.fires.back().position=fresh.fires.back().position={94.75,5.75,2.25};
        if(i==46) {a.fires.clear();fresh.fires.clear();}
        a.step();fresh.step(false);balanced(a);
        if(i%10==0) check(a.save()==fresh.save());
    }
    check(snapshot.save()==held);
}
static void checks() {
    explain();
    localGraph<CondensedHeat>();
    localGraph<CondensedAir>();
    CondensedHeat warm(100,100,true);
    warm.fill(30,2);
    check(warm.stats().records==125000);
    for(int i=0;i<=50;++i) {
        warm.step();
        check(warm.inventory().joules==21600000000. && warm.at({99,99,99}).degrees==30);
    }
    check(warm.stats().cells==1 && warm.stats().records==1);
    auto uniform=warm;
    warm.fires={fire({.25,.25,.25})};
    warm.step();
    check(warm.at({.25,.25,.25}).degrees==37 && warm.at({99,99,99}).degrees==30);
    check(uniform.stats().cells==1 && uniform.at({.25,.25,.25}).degrees==30);
    restart(warm,11);
    CondensedAir gas(64,64,true);
    gas.fill(30,32);
    check(gas.stats().records==8);
    gas.step();
    check(gas.stats().records==1 && gas.at({50,32,16}).degrees==30);
    check(gas.inventory().joules==64.*64*64*18*1200);

    CondensedHeat heat(512,6);
    heat.step();
    check(!heat.stats().cells && !heat.stats().records);
    heat.fires={fire({4.25,.25,4.25})};
    heat.step();
    check(heat.stats().records==1 && heat.at({4.25,.25,4.25}).degrees==19);
    heat.fires.clear();
    heat.step();
    // Five half-metre faces above a sealed floor. Diffusion is capped
    // at 0.018 * donor mass * area, with thermal factor 1.5.
    double d=7*1.5*.018*.25;
    check(std::abs(heat.at({4.25,.25,4.25}).degrees-(19-5*d))<1e-12);
    check(std::abs(heat.at({4.25,.75,4.25}).degrees-(12+d))<1e-12);
    check(heat.stats().records==6 && heat.exports().joules==0);
    balanced(heat);
    CondensedHeat faint(28,6,true);
    auto weak=fire({12.25,.25,12.25});weak.model.watts=2e-20;
    faint.fires.push_back(weak);
    faint.step();
    faint.fires.clear();
    for(int i=0;i<80;++i) faint.step();
    check(std::abs(faint.inventory().joules-1e-21)<1e-34 && faint.stats().records>0);
    restart(faint,13);

    CondensedAir mixed(29,7,true);
    mixed.fires={fire({.25,.25,.25}),fire({28.75,6.75,28.75})};
    for(int i=0;i<130;++i) {
        if(i==32) mixed.fires[0].position={14.75,3.25,4.75};
        if(i==76) mixed.fires.clear();
        mixed.step();
        balanced(mixed);
        check(mixed.exports()==Gas{});
        if(i==23 || i==37 || i==81) restart(mixed,11);
    }
    auto bytes=mixed.save();
    auto bad=bytes;bad.back()^=1;
    reject([&]{CondensedAir::load(bad);});
    reject([&]{CondensedHeat::load(bytes);});
    reject([&]{CondensedAir::load(records::View(bytes).first(12));});
    reject([&]{mixed.at({29,0,0});});
    mixed.fires.push_back(fire({0,7,0}));
    reject([&]{mixed.step();});
    mixed.fires.clear();
    check(mixed.save()==bytes);
    CondensedHeat huge(512,512);
    try {huge.fill(30,1);check(false);} catch(const std::length_error &) {}
    check(!huge.stats().cells);
}
template<class Field> static void relocation() {
    RegionalAir reference(37,7);
    Field trial(37,7);
    constexpr bool split=std::is_same_v<Field,IndependentAir>;
    auto &burners=[&]() -> std::vector<Burner> & {
        if constexpr(split) return trial.burners();
        else return trial.fires;
    }();
    reference.fires=burners={fire({7.75,.25,9.25})};
    std::cout<<"tick,lit,ref_cells,trial_cells,ref_heat_J,trial_heat_J,max_K,max_oxygen,max_density,max_smoke,max_heat_export_J,max_smoke_export\n";
    double temperature=0,oxygen=0,density=0,smoke=0,energy=0,exhaust=0;
    for(int i=0;i<1200;++i) {
        if(i==400) reference.fires[0].on=burners[0].on=false;
        if(i==600) {
            reference.fires[0].on=burners[0].on=true;
            reference.fires[0].position=burners[0].position={31.25,.25,30.75};
        }
        reference.step(RegionalAir::Policy::local);
        if constexpr(split) trial.step(IndependentAir::plume());
        else trial.step();
        balanced(reference);balanced(trial);
        for(auto site:{Vec{7.75,.25,9.25},Vec{31.25,.25,30.75}}) for(auto d:{Vec{},Vec{0,3,0},Vec{0,6,0},Vec{3,0,0}}) {
            auto a=reference.at(site+d),b=trial.at(site+d);
            temperature=std::max(temperature,std::abs(a.degrees-b.degrees));
            oxygen=std::max(oxygen,std::abs(a.oxygen-b.oxygen));
            density=std::max(density,std::abs(a.density-b.density));
            smoke=std::max(smoke,std::abs(a.smoke-b.smoke));
        }
        energy=std::max(energy,std::abs(reference.exports().joules-trial.exports().joules));
        exhaust=std::max(exhaust,std::abs(reference.exports().smoke-trial.exports().smoke));
        if((i+1)%100==0) {
            auto cells=[&] {
                if constexpr(split) return trial.stats().air.cells;
                else return trial.stats().cells;
            }();
            std::cout<<i+1<<','<<burners[0].on<<','<<reference.cellCount()<<','<<cells<<','
                     <<reference.thermal().total<<','<<trial.inventory().joules<<','<<temperature<<','<<oxygen
                     <<','<<density<<','<<smoke<<','<<energy<<','<<exhaust<<std::endl;
            check(temperature<.1 && oxygen<1e-5 && energy<100 && exhaust<.001);
            if constexpr(split) {
                auto x=trial,y=Field::load(trial.save());
                for(int j=0;j<11;++j) {
                    x.step(IndependentAir::plume());y.step(IndependentAir::plume());
                    check(x.save()==y.save());
                }
            } else restart(trial,11);
        }
    }
}
static void isolate() {
    using I=IndependentAir;
    auto ref=loadReference();
    std::cout<<std::setprecision(12)<<"carrier,smoke,air_cells,smoke_cells,max_K,max_oxygen,max_density,max_smoke,max_J,max_export_smoke,arrival,ref_arrival,coupled_K,coupled_oxygen,coupled_smoke,coupled_J,coupled_export_smoke\n";
    for(std::string_view name:{"replay","original","oxygen"}) {
        CondensedAir baseline(512,6);baseline.fires=wide();
        I aligned(512,6);aligned.burners()=wide();
        auto independent=aligned;
        Errors errors[2],vsCoupled[2];
        for(int tick=1;tick<=1200;++tick) {
            baseline.step();
            auto control=Observation::take(baseline);
            I::Policy p;
            if(name=="replay") p.layout=&baseline;
            if(name=="oxygen") p=I::plume();
            I::Flow flow[2];
            for(int j=0;j<2;++j) {
                auto &a=j?independent:aligned;
                p.smoke=j?I::Smoke::independent:I::Smoke::aligned;
                a.step(p,nullptr,&flow[j]);
                balanced(a);
                auto v=Observation::take(a);
                check(v.joules==ref[tick-1].joules);
                errors[j].add(v,ref[tick-1],tick);
                vsCoupled[j].add(v,control,tick);
            }
            check(flow[0]==flow[1]);
            check(aligned.inventory().joules==independent.inventory().joules &&
                  aligned.inventory().oxygen==independent.inventory().oxygen &&
                  aligned.exports().joules==independent.exports().joules);
        }
        for(int j=0;j<2;++j) {
            auto &e=errors[j],&c=vsCoupled[j];
            auto s=(j?independent:aligned).stats();
            auto peak=[](const double (&v)[8]){return *std::max_element(v,v+8);};
            if(name=="replay") {
                check(peak(c.temp)==0 && c.oxygen==0 && c.heatExport==0);
                if(!j) check(peak(c.smoke)<1e-12 && c.smokeExport<1e-12);
            }
            if(name=="oxygen" && j) check(peak(e.temp)<.1 && e.oxygen<1e-5 && e.heatExport<100 &&
                e.smokeExport<.001 && e.arrival && std::abs(e.arrival-e.referenceArrival)<=1);
            std::cout<<name<<','<<(j?"independent":"aligned")<<','<<s.air.cells<<','<<s.smoke.cells
                     <<','<<peak(e.temp)<<','<<e.oxygen<<','<<e.density<<','<<peak(e.smoke)<<','<<e.heatExport
                     <<','<<e.smokeExport<<','<<e.arrival<<','<<e.referenceArrival<<','<<peak(c.temp)
                     <<','<<c.oxygen<<','<<peak(c.smoke)<<','<<c.heatExport<<','<<c.smokeExport<<std::endl;
        }
    }
}
static void sensitivity() {
    auto ref=loadReference();
    std::cout<<std::setprecision(12)<<"guard_ppm,air_cells,smoke_cells,max_K,max_oxygen,max_J,max_export_smoke,arrival\n";
    for(double ppm:{10.,11.,11.25,11.3,11.4,11.5,12.}) {
        IndependentAir a(512,6);a.burners()=wide();
        Errors e;
        for(int tick=1;tick<=1200;++tick) {
            a.step(IndependentAir::Policy{ppm*1e-6});balanced(a);
            e.add(Observation::take(a),ref[tick-1],tick);
        }
        auto s=a.stats();
        std::cout<<ppm<<','<<s.air.cells<<','<<s.smoke.cells<<','<<*std::max_element(e.temp,e.temp+8)
                 <<','<<e.oxygen<<','<<e.heatExport<<','<<e.smokeExport<<','<<e.arrival<<std::endl;
    }
}
int main(int argc,char **argv) {
    std::string_view option=argc==2?argv[1]:"";
    if(option=="--sensitivity") sensitivity();
    else if(option=="--isolate") isolate();
    else if(option=="--census") census();
    else if(option=="--reference") reference();
    else if(option=="--compare") compare();
    else if(option=="--smoke-errors") {
        IndependentAir a(512,6);a.burners()=wide();
        measure(a);
    }
    else if(option=="--sustained") runs();
    else if(option=="--relocate") relocation<CondensedAir>();
    else if(option=="--plume-relocate") relocation<IndependentAir>();
    else {check(argc==1);checks();}
}
