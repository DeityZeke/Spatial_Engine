#include "condensed_air.hpp"
#include "fuel.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>

using namespace spatial;
using Clock=std::chrono::steady_clock;
static void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("boundary check failed at "+std::to_string(at.line()));
}

struct Audit {
    BoundaryHeat sums;
    double worstJ{},worstOther{},worstExport{};
    void add(BoundaryHeat b,Gas residual,double exported) {
        auto merge=[](auto &sum,auto part) {sum.add(part.advected,part.pressure,part.mixed);};
        merge(sums.top,b.top);
        merge(sums.other,b.other);
        double error=std::abs(exported-sums.total());
        check(error<1e-4 && std::abs(residual.joules)<.01 && std::abs(residual.air)<1e-6 &&
              std::abs(residual.smoke)<1e-6 && std::abs(residual.oxygen)<1e-6);
        worstJ=std::max(worstJ,std::abs(residual.joules));
        worstOther=std::max({worstOther,std::abs(residual.air),std::abs(residual.smoke),std::abs(residual.oxygen)});
        worstExport=std::max(worstExport,error);
    }
    static void header() {
        std::cout<<",top_advection_J,top_pressure_part_J,top_mixing_J,side_advection_J,side_pressure_part_J,side_mixing_J,max_residual_J,max_other_residual,max_export_check_J\n";
    }
    void print() const {
        for(auto x:{sums.top,sums.other}) std::cout<<','<<x.advected<<','<<x.pressure<<','<<x.mixed;
        std::cout<<','<<worstJ<<','<<worstOther<<','<<worstExport<<std::endl;
    }
};
static void history(const char *path,std::string_view mode) {
    auto base=CondensedAir::load(save::read(path,save::Budget::largeField));
    check(base.fires.size()==2);
    for(auto &f:base.fires) f.on=false;
    auto solve=[&](auto &field,auto step) {
        auto initial=field.exports();
        auto generated=field.production();
        Audit audit;
        std::cout<<"policy,seconds,stored_J,export_J,stored_tracer,export_tracer";
        Audit::header();
        for(int t=1;t<=6000;++t) {
            BoundaryHeat heat;
            step(heat);
            auto change=field.exports()+initial*(-1);
            check(field.production()==generated);
            audit.add(heat,field.residual(),change.joules);
            if(t%1200) continue;
            auto g=field.inventory();
            std::cout<<mode<<','<<t/20<<','<<g.joules<<','<<change.joules<<','<<g.smoke<<','<<change.smoke;
            audit.print();
        }
    };
    if(mode=="coupled") solve(base,[&](auto &b){base.step(true,nullptr,&b);});
    else {
        auto a=IndependentAir::separate(base);
        check(a.inventory()==base.inventory());
        auto policy=IndependentAir::plume();
        if(mode=="thermal") policy=IndependentAir::thermal();
        else if(mode=="series") policy=IndependentAir::series();
        else check(mode=="plume");
        solve(a,[&](auto &b){a.step(policy,nullptr,nullptr,&b);});
    }
}

// These runs start from ambient. Each minute alternates between burning
// and recovery. Keep the reference out of the timed part of each step.
struct Sample {
    double storedJ{},soot{};
    FieldReading source{},eye{},high{};
};
struct Errors {
    double K{},oxygen{},light{},storedJ{},soot{};
    void compare(const Sample &x,const Sample &y) {
        storedJ=std::max(storedJ,std::abs(x.storedJ-y.storedJ));
        soot=std::max(soot,std::abs(x.soot-y.soot));
        auto probe=[&](FieldReading a,FieldReading b) {
            K=std::max(K,std::abs(a.degrees-b.degrees));
            oxygen=std::max(oxygen,std::abs(a.oxygen-b.oxygen));
            light=std::max(light,std::abs(FuelCharge::transmission(a.smoke,1)-FuelCharge::transmission(b.smoke,1)));
        };
        probe(x.source,y.source);probe(x.eye,y.eye);probe(x.high,y.high);
    }
};
static IndependentAir::Policy selectPolicy(std::string_view mode) {
    if(mode=="series") return IndependentAir::series();
    auto p=IndependentAir::plume();
    if(mode=="thermal") return IndependentAir::thermal();
    if(mode=="plain" || mode=="local" || mode=="boundary") p.oxygenGuard=0;
    if(mode=="boundary" || mode=="plume_boundary") p.mixing=IndependentAir::Mixing::boundary;
    if(mode=="plume_series") p.mixing=IndependentAir::Mixing::series;
    if(mode=="edge" || mode=="local") p.boundaryGuard=.025;
    return p;
}
static void cycles(int width,double rate,bool recovery=false) {
    constexpr int minute=1200;
    std::vector<Sample> baseline;
    Vec p{width==8?2.25:6.25,.25,width/2+.25};
    auto fire=FuelCharge{}.burner(p,1,rate/3600);
    std::cout<<"policy,minute,on,air_cells,smoke_cells,bytes,mean_ms,p99_ms,stored_J,soot_g,source_C,oxygen,transmission_eye,transmission_high,half_heat_tick,half_soot_tick,peak_K,peak_oxygen,peak_transmission,peak_delta_J,peak_delta_g";
    Audit::header();
    auto run=[&](auto &field,std::string_view mode) {
        constexpr bool dense=std::is_same_v<std::decay_t<decltype(field)>,AirField>;
        auto policy=selectPolicy(mode);
        auto &fires=[&]() -> std::vector<Burner> & {
            if constexpr(dense) return field.fires;
            else return field.burners();
        }();
        fires={fire};
        Sample hot;
        Audit audit;
        double charged=0;
        int halfHeat=0,halfSmoke=0;
        for(int phase=0;phase<(recovery?6:10);++phase) {
            bool on=recovery?phase==0:phase%2==0;
            if(on) halfHeat=halfSmoke=0;
            fires[0].on=on;
            Sample now;
            Errors peak;
            std::array<double,minute> times{};
            double elapsed=0;
            for(int t=0;t<minute;++t) {
                BoundaryHeat heat;
                auto start=Clock::now();
                if constexpr(dense) field.step(true,nullptr,&heat);
                else field.step(policy,nullptr,nullptr,&heat);
                elapsed+=times[t]=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
                Gas g=field.inventory(),out,produced;
                if constexpr(dense) {out=field.exported;produced=field.generated;}
                else {out=field.exports();produced=field.production();}
                audit.add(heat,field.residual(),out.joules);
                if(on) charged+=fire.model.watts*AirField::dt;
                check(std::abs(produced.joules-charged)<1e-4 && std::abs(fires[0].fuel+charged-fire.fuel)<1e-4);
                now={g.joules,g.smoke,field.at(p),field.at(p+Vec{1,1.5,0}),field.at(p+Vec{0,5,0})};
                if constexpr(dense) baseline.push_back(now);
                else peak.compare(now,baseline[phase*minute+t]);
                if(!on) {
                    if(!halfHeat && now.storedJ<=.5*hot.storedJ) halfHeat=(recovery?phase-1:0)*minute+t+1;
                    if(!halfSmoke && now.soot<=.5*hot.soot) halfSmoke=(recovery?phase-1:0)*minute+t+1;
                }
            }
            if(on) hot=now;
            else check(now.storedJ<hot.storedJ && now.soot<hot.soot && now.source.degrees<hot.source.degrees);
            std::sort(times.begin(),times.end());
            std::cout<<mode<<','<<phase+1<<','<<on<<',';
            if constexpr(dense) std::cout<<field.cells.size()<<','<<field.smoke.size()<<','<<field.bytes();
            else {
                auto s=field.stats();
                std::cout<<s.air.cells<<','<<s.smoke.cells<<','<<s.air.bytes+s.smoke.bytes+s.mapBytes-s.sharedBytes;
            }
            std::cout<<','<<elapsed/minute<<','<<times[1187]<<','<<now.storedJ<<','<<now.soot<<','
                     <<now.source.degrees<<','<<now.source.oxygen<<','<<FuelCharge::transmission(now.eye.smoke,1)
                     <<','<<FuelCharge::transmission(now.high.smoke,1)<<','<<halfHeat<<','<<halfSmoke<<','
                     <<peak.K<<','<<peak.oxygen<<','<<peak.light<<','<<peak.storedJ<<','<<peak.soot;
            audit.print();
        }
    };
    AirField fixed(width,6,AirField::Resolution::fine);
    run(fixed,"fixed");
    for(auto mode:{"plain","plume","thermal","local","edge","boundary","series","plume_boundary","plume_series"}) {
        if(recovery && std::string_view(mode)!="plume" && std::string_view(mode)!="plain" &&
           std::string_view(mode)!="series" && std::string_view(mode)!="thermal") continue;
        IndependentAir a(width,6);
        run(a,mode);
    }
}
int main(int argc,char **argv) {
    std::cout<<std::setprecision(14);
    if(argc==4 && std::string_view(argv[1])=="history") history(argv[2],argv[3]);
    else if(argc==2 && std::string_view(argv[1])=="centre") cycles(12,4.5);
    else if(argc==2 && std::string_view(argv[1])=="side") cycles(8,1);
    else if(argc==2 && std::string_view(argv[1])=="recovery") cycles(12,4.5,true);
    else return 2;
}
