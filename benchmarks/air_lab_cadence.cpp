#ifdef CADENCE_PROFILE
#include "allocation_meter.hpp"
constexpr bool profile=true;
#else
constexpr bool profile=false;
namespace allocation {constexpr unsigned live=0;}
#endif
#include "air_lab_enclosure.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace enclosure;
namespace {
using Clock=std::chrono::steady_clock;
using Name=std::string_view;
using Gas=CombustionAir;
using Schedule=AirMixing::Schedule;
bool owners=false;
constexpr Name modes[]={"indexed","sweep","events","subcycle","hybrid"};
constexpr auto units=Gas::unitsPerSecond;
double cpuMs() {
#ifdef _WIN32
    FILETIME start,exit,kernel,user;
    valid(GetThreadTimes(GetCurrentThread(),&start,&exit,&kernel,&user));
    auto t=[](FILETIME f){return (uint64_t(f.dwHighDateTime)<<32)+f.dwLowDateTime;};
    return double(t(kernel)+t(user))*.0001;
#else
    return 1000.*std::clock()/CLOCKS_PER_SEC;
#endif
}
struct Stats {
    size_t solves{},holds{},deferred{},fresh{},retired{},peakTiles{},merges{},splits{},idle{};
    double pressure{},transfer{},mix{},oxygen{},films{},publish{},maintenance{};
    double mixOwners{},heatOwners{},sootOwners{},nextOwners{},ownerSignals{},ownerChecks{},heatChecks{},sootChecks{},ownerCrossings{},secondChecks{},mixCells{},mixTiles{},scheduleUs{};
    void add(const Gas::Work &w) {
        auto &a=w.air;
        mixOwners+=a.mixOwners;
        heatOwners+=a.heatOwners;
        sootOwners+=a.sootOwners;
        nextOwners+=a.nextOwners;
        ownerSignals+=a.ownerSignals;
        ownerChecks+=a.ownerChecks;
        heatChecks+=a.heatChecks;
        sootChecks+=a.sootChecks;
        ownerCrossings+=a.ownerCrossings;
        secondChecks+=a.secondChecks;
        mixCells+=a.mixCells;
        mixTiles+=a.mixTiles;
        scheduleUs+=a.scheduleUs;
        solves+=a.solves;
        holds+=a.holds;
        deferred+=a.deferredTiles;
        fresh+=a.advectedKeys+a.mixedKeys+a.sourceKeys+a.filmKeys;
        retired+=a.retired;
        peakTiles=std::max(peakTiles,a.cells);
        merges+=w.oxygenMerges;
        splits+=w.oxygenSplits;
        idle+=w.idle;
        pressure+=a.us[SharedAir::Work::projection];
        transfer+=a.us[SharedAir::Work::transfer];
        mix+=a.mixUs;
        oxygen+=w.oxygenUs+w.oxygenPackUs;
        films+=w.films.prepareUs+w.films.copyUs+w.films.exchangeUs+w.films.depositUs;
        publish+=a.us[SharedAir::Work::publication]+w.oxygenPublishUs;
        maintenance+=a.us[0]+a.us[1]+a.us[2]+a.us[3];
    }
};
struct Run {
    Name test;
    int edge,hz,pass;
    bool grouped,mix;
    size_t baseline;
    Vec shift;
    Gas gas;
    std::shared_ptr<const AirPanels> panels;
    AirMaterials walls;
    double input{},produced{},consumed{},exportJ{},exportG{},exportO{},fuel{};
    Schedule schedule=Schedule::indexed;
    unsigned metres=1;
    Run(Name name,int size,int rate,bool exact,bool enabled,int repeat):
        test(name),edge(size),hz(rate),pass(repeat),grouped(exact),mix(enabled),baseline(allocation::live),
        shift{size*.5-3,0,size*.5-3},
        gas(size,size==512?4:size,{{},{double(size),size==512?4.:double(size),size==512?4.:double(size)}},
            Gas::Profile::experimental,profile,ThermalFlow::maxRegionTiles) {
        gas.configureRate(hz);
        if(grouped) gas.groupOxygen(0);
        if(test=="tails") {
            gas.light({16.25,.25,2.25},1,1./3600);
        } else if(test=="pair") {
            for(double x:{64.25,448.25}) gas.light({x,.75,2.25},.6,4.5/3600);
        } else if(test=="array") {
            for(int i=0;i<20;++i) gas.light({8.25+i*24,.25,2.25},.5,(1.+i%4)/3600);
        } else if(test=="field") {
            gas.light({2.25,.25,3.25},1,1./3600);
        } else {
            Fixture setup(size,false);
            panels=IndependentAir::panels(size,size,setup.scene);
            walls=bindPanels(setup.stock,{},panels);
            gas.light(setup.fire.position,1,WoodRack::rates[2]/3600,WoodRack::charge(0));
        }
    }
    void charge(Vec p,double joules) {
        gas.relocate(0,p);
        gas.setCharge(0,FuelCharge{},joules,1./3600);
        gas.enable(0,true);
    }
    // Real, sub-deadband deposits. Reuse this cold initial state across policies.
    void seed() {
        for(int i=0;i<1600;++i) {
            charge({64.25+(i%800)*.5,.25+(i/800)*.5,1.25},.04);
            auto w=gas.advanceTo(gas.nextAppointment(),0);
            auto &use=w.first.used;
            input+=use.airJ;
            produced+=1000*use.sootKg;
            consumed+=use.oxygenKg/FuelCharge::oxygenKgPerM3;
            fuel+=use.fuelKg;
        }
        valid(gas.air().records()==1600);
        charge({16.25,.25,2.25},6);
    }
    void phase(Name label,double duration,double wind=0) {
        uint64_t begin=gas.timeUnits(),end=begin+std::llround(duration*units);
        AirMixing law=mix?AirMixing{.03375,.0225,.001,1e-6}:AirMixing{};
        law.schedule=schedule;
        law.ownerMetres=metres;
        if(schedule==Schedule::subcycle) law.fastEndX=edge/2;
        Stats stats;
        std::vector<double> times;
        times.reserve(size_t(duration*hz)+2);
        double full=-1,minFire=1,subUs=0,first=0;
        size_t deadlines=0,events=0,causes[4]{},maxTick=0;
        double worst=-1;
#ifdef CADENCE_PROFILE
        allocation::peak=allocation::live;
#endif
        auto cpu=cpuMs();
        while(gas.timeUnits()<end) {
            auto t=Clock::now();
            auto start=gas.timeUnits(),next=std::min(end,gas.nextAppointment());
            auto result=gas.advanceTo(next,wind,panels,panels?&walls:nullptr,law);
            double us=std::chrono::duration<double,std::micro>(Clock::now()-t).count();
            valid(gas.timeUnits()==next);
            if(us>worst) {worst=us;maxTick=next;}
            times.push_back(us);
            ++causes[int(result.cause)];
            if(result.second) subUs+=us;
            if(!first) first=double(next-start)/units;
            events+=next-start!=units/hz;
            deadlines+=us>1e6*(next-start)/units;
            for(auto w:{&result.first,result.second.get()}) if(w) {
                stats.add(*w);
                input+=w->used.airJ;
                produced+=1000*w->used.sootKg;
                consumed+=w->used.oxygenKg/FuelCharge::oxygenKgPerM3;
                fuel+=w->used.fuelKg;
                exportJ+=w->air.exported.joules;
                exportG+=w->air.exported.smoke;
                exportO+=w->exportedDeficit;
            }
            double intensity=gas.sources().front().intensity;
            if(full<0 && intensity>=.999) full=double(next-begin)/units;
            minFire=std::min(minFire,intensity);
        }
        cpu=cpuMs()-cpu;
        size_t retained=0,peak=0;
#ifdef CADENCE_PROFILE
        retained=allocation::live-baseline-times.capacity()*sizeof(double);
        peak=allocation::peak-baseline-times.capacity()*sizeof(double);
#endif
        std::sort(times.begin(),times.end());
        size_t n=times.size();
        auto p=[&](size_t q){return times[(n*q-1)/100];};
        double us=std::accumulate(times.begin(),times.end(),0.);
        auto &air=gas.air();
        auto v=air.inventory();
        auto shape=air.profile();
        double solid=panels?walls.stored():0,hot=AirField::ambient;
        for(auto &slot:walls.slots()) if(slot.installed) {
            auto &body=slot.owner->solid().body;
            for(auto &r:body.field().regions) hot=std::max(hot,body.degrees(r.value));
        }
        double ej=v.joules+solid+exportJ-input,eg=v.smoke+exportG-produced,eo=gas.deficit()+exportO-consumed;
        valid(std::abs(ej)<.001 && std::abs(eg)<1e-8 && std::abs(eo)<1e-8);
        auto &f=gas.sources().front();
        auto src=f.burner.position;
        auto probe=panels?shift+Vec{3.25,4.25,3.25}:src+Vec{0,2,0};
        double draft=0,in=0,out=0;
        if(panels) {
            for(double x:{3.25,3.75}) for(double z:{3.25,3.75}) draft+=air.flux(shift+Vec{x,3,z},1);
            for(double y:{.25,.75}) for(double z:{3.25,3.75}) {
                double q=air.flux(shift+Vec{2,y,z},0);
                if(q>0) in+=q;else out-=q;
            }
        }
        auto count=gas.census({{},{double(edge),double(edge),double(edge)}});
        auto storage=gas.oxygenStorage();
        std::cout<<test<<','<<edge<<','<<mix<<','<<grouped<<','<<hz<<','<<pass<<','<<label<<','<<double(end)/units<<','
            <<duration<<','<<n<<','<<events<<','<<causes[1]<<','<<causes[2]<<','<<causes[3]<<','<<subUs<<','<<deadlines<<','
            <<cpu/duration<<','<<us*.001/duration<<','<<us/n<<','<<p(50)<<','<<p(95)<<','<<p(99)<<','<<worst<<','<<double(maxTick)/units<<','
            <<stats.solves<<','<<stats.holds<<','<<stats.deferred<<','<<stats.idle<<','<<stats.peakTiles<<','
            <<stats.fresh<<','<<stats.retired<<','<<stats.merges<<','<<stats.splits<<','
            <<stats.pressure/n<<','<<stats.transfer/n<<','<<stats.mix/n<<','<<stats.oxygen/n<<','<<stats.films/n<<','
            <<stats.publish/n<<','<<stats.maintenance/n<<','<<retained<<','<<peak<<','<<storage.bytes()<<','
            <<air.records()<<','<<count.heat<<','<<count.soot<<','<<count.hot<<','<<storage.fine<<','<<storage.coarse<<','
            <<shape.centreX<<','<<shape.sigmaX<<','<<shape.peakSmoke<<','<<AirField::ambient+air.at(src).joules/150<<','
            <<AirField::ambient+air.at(probe).joules/150<<','<<air.at(probe).smoke*8<<','<<hot<<','<<draft<<','<<in<<','<<out<<','
            <<first<<','<<full<<','<<f.intensity<<','<<minFire<<','<<gas.oxygen(src)<<','<<fuel<<','<<v.joules<<','<<solid<<','
            <<exportJ<<','<<v.smoke<<','<<exportG<<','<<gas.deficit()<<','<<exportO<<','<<ej<<','<<eg<<','<<eo;
        if(owners) std::cout<<','<<modes[int(schedule)]<<','<<metres
            <<','<<stats.mixOwners/n<<','<<stats.heatOwners/n<<','<<stats.sootOwners/n<<','<<stats.nextOwners/n
            <<','<<stats.ownerSignals/n<<','<<stats.ownerChecks/n<<','<<stats.heatChecks/n<<','<<stats.sootChecks/n
            <<','<<stats.ownerCrossings/n<<','<<stats.secondChecks/n<<','<<stats.mixCells/n<<','<<stats.mixTiles/n
            <<','<<stats.scheduleUs/n;
        std::cout<<std::endl;
    }
    void spikes() {
        std::cout<<"hz,tick,seconds,us,cells,projections,solves,iterations,basis_add,basis_reset,projection_us,"
            "fit_us,solve_us,faces_us,transfer_us,publication_us,new_gas\n";
        for(int i=1;i<=200*hz;++i) {
            auto t=Clock::now();
            auto step=gas.advanceTo(gas.nextAppointment(),0,panels,&walls,{.03375,.0225,.001,1e-6});
            double us=std::chrono::duration<double,std::micro>(Clock::now()-t).count();
            auto &a=step.first.air;
            // Retain the final 20 seconds including non-spike controls.
            if(i<=180*hz && us<8000) continue;
            std::cout<<hz<<','<<i<<','<<double(i)/hz<<','<<us<<','<<a.cells<<','<<a.projections<<','<<a.solves<<','
                <<a.iterations<<','<<a.basisAdds<<','<<a.basisResets<<','<<a.us[SharedAir::Work::projection]<<','
                <<a.pressure.fitUs<<','<<a.pressure.solveUs<<','<<a.pressure.facesUs<<','<<a.us[SharedAir::Work::transfer]<<','
                <<a.us[SharedAir::Work::publication]<<','<<a.advectedKeys+a.mixedKeys+a.sourceKeys+a.filmKeys<<'\n';
        }
    }
    void run() {
        if(test=="tails") {
            phase("pulse",10);
            phase("relax",10);
            charge({64.25,.25,1.25},6);
            phase("wake",10);
            charge({16.25,.25,2.25},28000);
            phase("burn",10);
            phase("cool",20);
        } else if(test=="array") {
            phase("spread",5);
            for(int i=0;i<20;++i) gas.relocate(i,{20.25+i,.25,2.25});
            phase("cluster",5);
        } else if(owners && test=="chamber") {
            phase("warm",20);
            gas.enable(0,false);
            phase("cool",10);
        } else if(test=="pair") {
            phase("first",30);phase("late",30);
            gas.enable(0,false);gas.enable(1,false);
            phase("cool",120);
        } else if(test=="shutter") {
            DraftSite site(true,Style::grid,LabModels::all);
            site.arrange(9);
            for(int gap:{0,1,64}) {
                valid(site.slide(gap));
                panels=site.trial->policy.panels;
                walls=bindPanels(site.air,gap?walls:AirMaterials{},panels);
                phase(gap==0?"sealed":gap==1?"slit":"reopen",gap?60:240);
            }
        } else if(test=="cycle") {
            for(int i=0;i<5;++i) {
                gas.enable(0,true);phase("lit",60);
                gas.enable(0,false);phase("cool",60);
            }
        } else if(test=="field") {
            phase("single",10.037);
            gas.light({9.25,.25,9.25},1,4.5/3600);
            phase("two",9.963);
            for(double z:{4.25,7.25}) gas.light({6.25,.25,z},1,2.5/3600);
            phase("wind",15.021,.75);
            gas.relocate(1,{3.25,.25,3.25});
            phase("reverse",14.979,-.75);
            for(int i=0;i<4;++i) gas.enable(i,false);
            phase("cool",30);
        } else {
            phase("warm",180);
            phase("late",20);
        }
    }
};
}
// Isolated weak pulse below pressure activation, centred far from boundaries.
void pulse() {
    std::cout<<"hz,heat,soot,seconds,wind,records,active,source_J,centre_x,sigma_x,peak_g_m3,total_J,total_g\n";
    for(int hz:{20,12,10}) for(bool heat:{false,true}) for(bool soot:{false,true}) {
        SharedAir air(512,512,{{},{512,512,512}},{},{.pitch=.5,.persistent=true});
        Vec p{256.25,256.25,256.25};
        SharedAir::Deposit seed[]={{p,{.000025,6}}};
        air.advance(1./hz,0,{},seed);
        AirMixing law{heat?.03375:0,soot?.0225:0,.001,1e-6};
        for(int i=1;i<=60*hz;++i) {
            double wind=i<=20*hz?0:i<=40*hz?.25:-.25;
            auto w=air.advance(1./hz,wind,{}, {},law);
            if(i%(10*hz)) continue;
            auto v=air.inventory();
            auto shape=air.profile();
            valid(!w.regions && std::abs(v.joules-6)<1e-9 && std::abs(v.smoke-.000025)<1e-14);
            std::cout<<hz<<','<<heat<<','<<soot<<','<<i/hz<<','<<wind<<','<<air.records()<<','<<w.mixActive<<','
                <<air.at(p).joules<<','<<shape.centreX<<','<<shape.sigmaX<<','<<shape.peakSmoke<<','
                <<v.joules<<','<<v.smoke<<'\n';
        }
    }
}
int main(int argc,char **argv) try {
    std::cout<<std::setprecision(12);
    if(argc==2 && Name(argv[1])=="--pulse") {pulse();return 0;}
    if(argc==2 && profile && Name(argv[1])=="--spikes") {Run("chamber",12,20,true,true,1).spikes();return 0;}
    owners=argc==2 && Name(argv[1])=="--owners";
    if(!owners && argc!=1) return 2;
    std::cout<<"test,edge,mix,exact,hz,pass,phase,time_s,duration_s,advances,clipped,diffusion,advection,conduction,split_us,overruns,"
        "cpu_ms_s,wall_ms_s,mean_us,median_us,p95_us,p99_us,max_us,worst_s,solves,holds,deferred_tiles,idle,peak_tiles,"
        "new_gas,retired,merges,splits,pressure_us,transfer_us,mix_us,oxygen_us,walls_us,publish_us,maintenance_us,"
        "live_bytes,peak_bytes,oxygen_bytes,gas,heat,soot,hot,oxygen_fine,oxygen_coarse,centre_m,sigma_m,peak_g_m3,"
        "source_C,probe_C,probe_g_m3,solid_C,draft_m3_s,in_m3_s,out_m3_s,first_s,full_s,fire,min_fire,o2,fuel_kg,gas_J,solid_J,"
        "export_J,gas_g,export_g,deficit_m3,export_m3,error_J,error_g,error_m3";
    if(owners) std::cout<<",schedule,metres,mixOwners,heatOwners,sootOwners,nextOwners,ownerSignals,ownerChecks,heatChecks,sootChecks,ownerCrossings,secondChecks,mixCells,mixTiles,scheduleUs";
    std::cout<<'\n';
    if(owners) {
        Run seed("tails",512,20,true,true,0);
        seed.seed();
        struct Option {Schedule mode;unsigned metres;int hz;};
        constexpr Option options[]={{Schedule::indexed,1,20},{Schedule::events,1,20},{Schedule::events,2,20},{Schedule::hybrid,2,20},
            {Schedule::sweep,1,20},{Schedule::indexed,1,10},{Schedule::subcycle,1,10}};
        auto compareOwners=[&](Name test,int edge,int count) {
            for(int pass=0;pass<(profile?1:4);++pass) for(int i=0;i<count;++i) {
                auto [mode,width,rate]=options[(pass+i)%count];
                auto base=allocation::live;
                Run r=test=="tails"?seed:Run(test,edge,rate,true,true,pass+1);
                r.baseline=base;
                r.pass=pass+1;
                r.schedule=mode;
                r.metres=width;
                r.run();
            }
        };
        compareOwners("tails",512,profile?5:4);
        compareOwners("chamber",6,profile?7:4);
        if(profile) {
            compareOwners("chamber",12,7);
            compareOwners("shutter",6,4);
            compareOwners("field",12,4);
            compareOwners("pair",512,4);
            compareOwners("array",512,4);
        }
        return 0;
    }
    auto compare=[](Name name,int size,bool mix) {
        constexpr int rates[]={20,12,10};
        for(int pass=0;pass<(profile?1:3);++pass)
            for(int i=0;i<3;++i) for(int exact=1;exact>=int(!profile);--exact)
                Run(name,size,rates[(i+pass)%3],exact,mix,pass+1).run();
    };
    compare("pair",512,false);
    for(int w:{6,12}) for(bool mix:{false,true}) compare("chamber",w,mix);
    if(profile) {
        compare("shutter",6,true);
        compare("cycle",6,true);
        compare("field",12,false);
    }
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
