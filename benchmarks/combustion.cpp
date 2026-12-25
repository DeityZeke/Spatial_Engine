#include "fuel.hpp"
#include "regional_air.hpp"
#include "condensed_air.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>

using namespace spatial;
using Clock=std::chrono::steady_clock;
static void require(bool ok) {if(!ok) throw std::runtime_error("combustion benchmark invariant");}

struct Comparison {
    double heat{},oxygen{},tracer{},balance{},mass{};
    void check(Gas r) {
        balance=std::max(balance,std::abs(r.joules));
        mass=std::max({mass,std::abs(r.air),std::abs(r.oxygen),std::abs(r.smoke)});
        require(std::abs(r.joules)<.01 && std::abs(r.air)<1e-6 &&
                std::abs(r.oxygen)<1e-6 && std::abs(r.smoke)<1e-6);
    }
    void probe(FieldReading a,FieldReading b) {
        heat=std::max(heat,std::abs(a.degrees-b.degrees));
        oxygen=std::max(oxygen,std::abs(a.oxygen-b.oxygen));
        tracer=std::max(tracer,std::abs(a.smoke-b.smoke));
    }
};

static void cool(const char *path,IndependentAir::Policy policy) {
    auto ref=CondensedAir::load(save::read(path,save::Budget::largeField));
    require(ref.fires.size()==2);
    for(auto &f:ref.fires) f.on=false;
    auto a=IndependentAir::separate(ref);
    auto initial=ref.production();
    require(a.inventory()==ref.inventory() && a.exports()==ref.exports());
    std::cout<<"seconds,air_cells,smoke_cells,coupled_cells,stored_J,ref_stored_J,export_diff_J,export_diff_oxygen,export_diff_tracer,peak_K,peak_oxygen,peak_tracer,max_balance_J,max_component_residual\n";
    Comparison c;
    for(int t=0;t<=6000;++t) {
        if(t) {ref.step();a.step(policy);}
        c.check(a.residual());c.check(ref.residual());
        require(ref.production()==initial && a.production()==initial);
        for(int i=0;i<20;++i) for(int side:{0,1}) for(double y:{.25,2.25,5.75}) {
            Vec p{64.25+384*side,y,96.25+16*i};
            c.probe(a.at(p),ref.at(p));
        }
        if(t%1200==0) {
            auto s=a.stats();
            auto d=a.exports()+ref.exports()*(-1);
            std::cout<<t/20<<','<<s.air.cells<<','<<s.smoke.cells<<','<<ref.stats().cells<<','
                     <<a.inventory().joules<<','<<ref.inventory().joules<<','<<d.joules<<','<<d.oxygen<<','
                     <<d.smoke<<','<<c.heat<<','<<c.oxygen<<','<<c.tracer<<','<<c.balance<<','<<c.mass<<std::endl;
        }
    }
}

// One fire with the historical wide-pair probe offsets. Enough room
// for the previous eight probes without paying for the second fire.
static void profiles(IndependentAir::Policy policy) {
    std::cout<<"case,seconds,air_cells,smoke_cells,bytes,mean_ms,fuel_kg,added_water_kg,oxygen_kg,soot_g,released_J,drying_J,air_J,radiant_J,material_J,stored_J,export_J,stored_g,export_g,source_C,transmission_1m,peak_K,peak_oxygen,peak_g_m3,peak_export_J,peak_export_g,arrival_tick,ref_arrival_tick,max_balance_J,max_component_residual\n";
    auto run=[policy](const char *name,double kgHour,FuelProperties p) {
        FuelCharge charge(p);
        Vec origin{16.25,.25,24.25};
        IndependentAir a(56,6);
        RegionalAir ref(56,6);
        ref.fires=a.burners()={charge.burner(origin,.25,kgHour/3600)};
        Comparison c;
        int arrival=0,control=0;
        double heat=0,smoke=0,ms=0;
        for(int t=1;t<=4800;++t) {
            if(t==1201) a.burners()[0].on=ref.fires[0].on=false;
            ref.step(RegionalAir::Policy::local);
            auto start=Clock::now();
            a.step(policy);
            ms+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            c.check(a.residual());c.check(ref.residual());
            require(a.production()==ref.production());
            for(Vec d:{Vec{},Vec{0,3,0},Vec{0,5,0},Vec{2,0,0},Vec{4,0,0},Vec{8,0,0},Vec{16,0,0},Vec{32,0,0}})
                c.probe(a.at(origin+d),ref.at(origin+d));
            auto out=a.exports();
            heat=std::max(heat,std::abs(out.joules-ref.exports().joules));
            smoke=std::max(smoke,std::abs(out.smoke-ref.exports().smoke));
            if(!arrival && out.smoke>=.001) arrival=t;
            if(!control && ref.exports().smoke>=.001) control=t;
            if(t%1200) continue;
            auto s=a.stats();
            auto stock=a.inventory(),g=a.production();
            auto u=charge.use(g.joules);
            require(std::abs(u.fuelKg-kgHour/60)<1e-10 &&
                    std::abs(u.sootKg*1000-g.smoke)<1e-10 &&
                    std::abs(u.oxygenKg+g.oxygen*FuelCharge::oxygenKgPerM3)<1e-10 &&
                    std::abs(u.releasedJ-u.airJ-u.materialJ-u.dryingJ-u.radiantJ)<1e-6);
            auto x=a.at(origin);
            std::cout<<name<<','<<t/20<<','<<s.air.cells<<','<<s.smoke.cells<<','
                     <<s.air.bytes+s.smoke.bytes+s.mapBytes-s.sharedBytes<<','<<ms/1200<<','
                     <<u.fuelKg<<','<<u.waterKg<<','<<u.oxygenKg<<','<<g.smoke<<','<<u.releasedJ<<','
                     <<u.dryingJ<<','<<u.airJ<<','<<u.radiantJ<<','<<u.materialJ<<','
                     <<stock.joules<<','<<out.joules<<','<<stock.smoke<<','<<out.smoke<<','
                     <<x.degrees<<','<<FuelCharge::transmission(x.smoke,1)<<','
                     <<c.heat<<','<<c.oxygen<<','<<c.tracer<<','<<heat<<','<<smoke<<','
                     <<arrival<<','<<control<<','<<c.balance<<','<<c.mass<<std::endl;
            ms=0;
        }
    };
    run("small",1,{});
    run("medium",3,{});
    run("large",4.5,{});
    run("damp",4.5,{.addedWaterKg=.25});
    run("no_soot",4.5,{.sootKg=0});
    run("high_soot",4.5,{.sootKg=.0084});
    run("half_oxygen",4.5,{.oxygenKg=.622});
    run("double_oxygen",4.5,{.oxygenKg=2.488});
}

// Hold the control grid fixed so changing soot cannot change its airflow.
static void fine() {
    std::cout<<"kg_hour,solver,cells,peak_K,peak_oxygen,peak_g_m3,peak_export_J,peak_export_g,peak_transmission_1m,max_balance_J,max_component_residual\n";
    for(double kgHour:{1.,3.,4.5}) {
        AirField ref(12,6,AirField::Resolution::fine);
        RegionalAir regional(12,6);
        IndependentAir a(12,6),b=a,c=a,d=a;
        Vec p{6.25,.25,6.25};
        a.burners()=b.burners()=c.burners()=d.burners()=ref.fires=regional.fires={FuelCharge{}.burner(p,.25,kgHour/3600)};
        auto policy=IndependentAir::plume();
        policy.oxygenGuard=0;
        struct Error:Comparison {double exportedJ{},exportedG{},light{};} errors[5];
        auto compare=[&](int i,const auto &field) {
            auto &e=errors[i];
            e.check(field.residual());e.check(ref.residual());
            require(field.production()==ref.generated);
            e.exportedJ=std::max(e.exportedJ,std::abs(field.exports().joules-ref.exported.joules));
            e.exportedG=std::max(e.exportedG,std::abs(field.exports().smoke-ref.exported.smoke));
            for(Vec d:{Vec{},Vec{0,3,0},Vec{0,5,0},Vec{2,0,0},Vec{4,0,0}}) {
                auto x=field.at(p+d),y=ref.at(p+d);
                e.probe(x,y);
                e.light=std::max(e.light,std::abs(FuelCharge::transmission(x.smoke,1)-
                                                 FuelCharge::transmission(y.smoke,1)));
            }
        };
        for(int t=0;t<1200;++t) {
            ref.step(true);
            regional.step(RegionalAir::Policy::local);
            a.step(IndependentAir::plume());b.step(policy);
            auto thermal=IndependentAir::thermal();
            c.step(thermal);thermal.thermalGuard=.025;d.step(thermal);
            compare(3,c);compare(4,d);
            compare(0,regional);compare(1,a);compare(2,b);
        }
        auto print=[&](const char *name,size_t cells,Error e) {
            std::cout<<kgHour<<','<<name<<','<<cells<<','<<e.heat<<','<<e.oxygen<<','<<e.tracer<<','
                     <<e.exportedJ<<','<<e.exportedG<<','<<e.light<<','<<e.balance<<','<<e.mass<<std::endl;
        };
        print("regional",regional.cellCount(),errors[0]);
        print("plume",a.stats().air.cells,errors[1]);
        print("unguarded",b.stats().air.cells,errors[2]);
        print("thermal",c.stats().air.cells,errors[3]);
        print("quarter",d.stats().air.cells,errors[4]);
    }
}
int main(int argc,char **argv) {
    std::cout<<std::setprecision(13);
    if(argc==3 && std::string_view(argv[1])=="cool") cool(argv[2],IndependentAir::plume());
    else if(argc==3 && std::string_view(argv[1])=="weighted") {
        auto p=IndependentAir::plume();p.energyWeight=8;
        cool(argv[2],p);
    }
    else if(argc==3 && std::string_view(argv[1])=="thermal-cool") cool(argv[2],IndependentAir::thermal());
    else if(argc==2 && std::string_view(argv[1])=="profiles") profiles(IndependentAir::plume());
    else if(argc==2 && std::string_view(argv[1])=="thermal") profiles(IndependentAir::thermal());
    else if(argc==2 && std::string_view(argv[1])=="unguarded") {
        auto p=IndependentAir::plume();p.oxygenGuard=0;
        profiles(p);
    }
    else if(argc==2 && std::string_view(argv[1])=="fine") fine();
    else return 2;
}
