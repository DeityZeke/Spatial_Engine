#include "air_lab_storage.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace enclosure;
namespace {
using Name=std::string_view;
struct Trial { Name name; AirMixing law; bool storage=false; };
// Fine-grid comparison at 50 ms. Bounded Series mixing on a .25 m²
// interface moves .018 * .125 * .25 m³, with 1.5x for heat.
constexpr double heat=.03375,soot=.0225;
constexpr Trial cases[]{
    {"off",{}},{"heat",{heat,0,.001,0}},{"soot",{0,soot,0,1e-6}},
    {"both",{heat,soot,.001,1e-6}},{"half",{heat/2,soot/2,.001,1e-6}},
    {"zeroBand",{heat,soot}},{"wideBand",{heat,soot,.01,1e-5}}
};
struct Run {
    int edge;
    Trial trial;
    Vec offset;
    CombustionAir gas;
    std::shared_ptr<const AirPanels> panels;
    AirMaterials walls;
    double seed{},exportJ{},exportG{},exportO2{},transferJ{},transferG{};
    size_t peakRecords{},peakScratch{};
    Run(int w,Trial t,bool warm):edge(w),trial(t),offset{w*.5-3,0,w*.5-3},
        gas(w,w,{{},{double(w),double(w),double(w)}},CombustionAir::Profile::experimental,
            t.storage,ThermalFlow::maxRegionTiles) {
        Fixture setup(w,warm);
        panels=IndependentAir::panels(w,w,setup.scene);
        walls=bindPanels(setup.stock,{},panels);
        seed=setup.seed;
        gas.light(setup.fire.position,.5,WoodRack::rates[2]/3600,WoodRack::charge(0));
        gas.enable(0,!warm);
    }
    void shutter(DraftSite &site,int gap,bool fresh=false) {
        valid(edge==6 && site.slide(gap));
        panels=site.trial->policy.panels;
        walls=bindPanels(site.air,fresh?AirMaterials{}:walls,panels);
    }
    void phase(Name label,int seconds,double wind=0) {
        StorageWork cost;
        using Clock=std::chrono::steady_clock;
        std::vector<double> times;
        times.reserve(400);
        double elapsed=0;
        for(int i=1;i<=seconds*20;++i) {
            auto start=Clock::now();
            auto w=gas.advance(wind,panels,&walls,trial.law);
            double us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            if(trial.storage) cost.add(w);
            times.push_back(us);
            elapsed+=us;
            exportJ+=w.air.exported.joules;
            exportG+=w.air.exported.smoke;
            exportO2+=w.exportedDeficit;
            transferJ+=w.air.mixed.joules;
            transferG+=w.air.mixed.smoke;
            peakRecords=std::max(peakRecords,gas.air().records());
            peakScratch=std::max(peakScratch,w.air.mixBytes);
            if(i%400 && i!=seconds*20 && !(label=="reopen" && i%20==0 && i<=400)) continue;
            auto &fire=gas.sources().front();
            auto used=WoodRack{}.spent(fire.burner);
            auto &air=gas.air();
            auto v=air.inventory();
            double err=v.joules+walls.stored()+exportJ-used.airJ-seed;
            valid(std::abs(err)<.001 && std::abs(v.smoke+exportG-1000*used.sootKg)<1e-8 &&
                  std::abs(gas.deficit()+exportO2-used.oxygenKg/FuelCharge::oxygenKgPerM3)<1e-8);
            StorageSurvey survey;
            CombustionAir::Observer inspect;
            if(trial.storage) inspect=[&](Vec p,CombustionAir::Channel c,double x){survey.observe(p,c,x);};
            auto count=gas.census(moveBox({{},{6,6,6}},offset),inspect);
            double shaft=0;
            for(double x:{3.25,3.75}) for(double z:{3.25,3.75})
                shaft+=air.flux(offset+Vec{x,3,z},1);
            double intake=0,reverse=0;
            for(double y:{.25,.75}) for(double z:{3.25,3.75}) {
                double q=air.flux(offset+Vec{2,y,z},0);
                if(q>0) intake+=q;
                else reverse-=q;
            }
            auto plume=air.at(offset+Vec{3.25,4.25,3.25});
            std::sort(times.begin(),times.end());
            auto law=trial.law;
            std::cout<<trial.name<<','<<law.heat<<','<<law.soot<<','<<law.minK<<','<<law.minGramsPerM3<<','
                <<edge<<','<<label<<','<<i*AirField::dt<<','<<seed<<','<<used.airJ<<','<<fire.intensity<<','
                <<gas.oxygen(fire.burner.position)<<','<<shaft<<','<<12+plume.joules/150<<','<<plume.smoke/.125<<','
                <<v.smoke<<','<<exportG<<','<<v.joules<<','<<walls.stored()<<','<<exportJ<<','<<err<<','
                <<transferJ<<','<<transferG<<','<<air.records()<<','<<count.heat<<','<<count.soot<<','
                <<gas.oxygenRecords()<<','<<count.recordBytes<<','<<peakRecords<<','<<peakScratch<<','
                <<intake<<','<<reverse<<','<<w.air.mixCells<<','<<w.air.mixActive<<','<<w.air.mixTiles<<','<<w.air.mixArrivals<<','<<elapsed/times.size()<<','
                <<times[(times.size()*95-1)/100];
            if(trial.storage) {
                cost.report(law.indexed,times.size(),w.air);
                survey.report(edge,gas,*panels);
            }
            std::cout<<std::endl;
            elapsed=0;
            times.clear();
        }
    }
};
// Isolate the growth caused by diffusion alone below pressure activation.
// 512 m per axis would have over a billion possible fine addresses.
void pulse() {
    std::cout<<"case,seconds,records,active,tiles,bytes,centre_J,centre_g,total_J,total_g\n"<<std::setprecision(12);
    for(auto t:cases) {
        if(t.name!="both" && t.name!="wideBand" && t.name!="zeroBand" && t.name!="off") continue;
        SharedAir air(512,512,{{},{512,512,512}},{},{.pitch=.5,.persistent=true});
        Vec p{256.25,256.25,256.25};
        SharedAir::Deposit source[]={{p,{.000025,6}}};
        air.advance(AirField::dt,0,{},source);
        // The unrestricted front approaches the inventory budget in
        // another second. Compare on a common horizon before continuing.
        for(int i=1;i<=(t.name=="zeroBand"?40:1200);++i) {
            auto w=air.advance(AirField::dt,0,{}, {},t.law);
            if(i!=1 && i!=10 && i!=20 && i!=40 && i%200) continue;
            auto v=air.inventory(),c=air.at(p);
            valid(!w.regions && std::abs(v.joules-6)<1e-9 && std::abs(v.smoke-.000025)<1e-14);
            std::cout<<t.name<<','<<i*AirField::dt<<','<<air.records()<<','<<w.mixActive<<','<<w.mixTiles<<','
                     <<w.mixBytes<<','<<c.joules<<','<<c.smoke<<','<<v.joules<<','<<v.smoke<<std::endl;
        }
    }
}
// Reuse the independent SharedAir adaptive implementations as live
// comparisons. Both channels still share the same partition here.
void tails() {
    std::cout<<"layout,seconds,records,fine,source_J,downwind_J,peak_g_m3,centre_x,sigma_x,heat_J,soot_g,"
               "splits,merges,mean_us\n"<<std::setprecision(12);
    for(Name layout:{"reference","indexed","adaptive","packed","compact","guarded"}) {
        bool fixed=layout=="reference" || layout=="indexed";
        SharedAir::Policy policy{.pitch=fixed?.5:1.,.adaptive=!fixed,
            .persistent=layout!="adaptive",.compact=layout=="compact",.refineNeighbours=layout=="guarded"};
        SharedAir air(512,512,{{},{512,512,512}},{},policy);
        AirMixing law{heat,soot,.001,1e-6,layout!="reference"};
        Vec p{256.25,256.25,256.25};
        SharedAir::Deposit pulse[]={{p,{.000025,6}}};
        air.advance(AirField::dt,0,{},pulse);
        double elapsed=0;
        int previous=0;
        size_t splits=0,merges=0;
        for(int i=1;i<=2000;++i) {
            auto start=std::chrono::steady_clock::now();
            auto w=air.advance(AirField::dt,i>1200 && i<=1600?.25:0,{},std::span(pulse).first(i==1601),law);
            elapsed+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
            splits+=w.splits;
            merges+=w.merges;
            if(i!=40 && i%400 && i!=1601) continue;
            auto v=air.inventory();
            int charges=1+(i>1600);
            valid(!w.regions && std::abs(v.joules-6*charges)<1e-9 && std::abs(v.smoke-.000025*charges)<1e-14);
            auto stats=air.profile();
            auto probe=[&](double x) {return air.inventory({{x,256,256},{x+.5,256.5,256.5}}).joules;};
            std::cout<<layout<<','<<i*AirField::dt<<','<<air.records()<<','<<stats.fineRecords<<','
                <<probe(256)<<','<<probe(261)<<','<<stats.peakSmoke<<','<<stats.centreX<<','<<stats.sigmaX<<','
                <<v.joules<<','<<v.smoke<<','<<splits<<','<<merges<<','<<elapsed/(i-previous)<<std::endl;
            elapsed=0;
            previous=i;
        }
    }
}

void run(Trial t,Name scenario) {
    if(scenario=="cycle") {
        Run r(12,t,false);
        r.phase("light",60);
        r.gas.enable(0,false);
        r.phase("cool",60);
        r.phase("wind",20,.25);
        r.gas.enable(0,true);
        r.phase("relight",60);
    } else if(scenario=="shutter") {
        DraftSite site(true,Style::grid,LabModels::all);
        site.arrange(9);
        Run r(6,t,false);
        r.shutter(site,0,true);
        r.phase("sealed",240);
        r.shutter(site,1);
        r.phase("narrow",60);
        r.shutter(site,64);
        r.phase("reopen",60);
    } else if(scenario=="seed" || scenario=="seed12") {
        Run(scenario=="seed"?6:12,t,true).phase("seed",300);
    } else if(scenario=="burn6" || scenario=="burn12") {
        Run(scenario=="burn6"?6:12,t,false).phase("burn",200);
    } else valid(false);
}
}
int main(int argc,char **argv) try {
    if(argc==2 && Name(argv[1])=="--tails") {tails();return 0;}
    if(argc==2 && Name(argv[1])=="--pulse") {pulse();return 0;}
    bool storage=argc==2 && Name(argv[1])=="--storage";
    if(!storage && argc!=1 && argc!=3) return 2;
    std::cout<<"case,heat_m2_s,soot_m2_s,band_K,band_g_m3,edge_m,phase,seconds,seed_J,input_J,fire,source_O2,"
               "shaft_m3_s,mouth_C,mouth_g_m3,gas_g,export_g,gas_J,panels_J,export_J,error_J,gross_mix_J,gross_mix_g,"
               "records,heat_records,soot_records,oxygen_records,record_bytes,peak_records,peak_mix_bytes,"
               "intake_in_m3_s,intake_out_m3_s,mix_cells,mix_active,mix_tiles,arrival_tiles,mean_us,p95_us";
    if(storage) StorageWork::header();
    std::cout<<'\n'<<std::setprecision(12);
    if(storage) {
        for(auto t:cases) {
            if(t.name!="off" && t.name!="soot" && t.name!="both") continue;
            t.storage=true;
            for(bool indexed:{false,true}) {
                if(t.name=="off" && !indexed) continue;
                t.law.indexed=indexed;
                run(t,"burn12");
                if(t.name=="both") for(auto scene:{"burn6","seed12","shutter","cycle"}) run(t,scene);
            }
        }
        return 0;
    }
    for(auto t:cases) {
        if(argc==3) {
            if(t.name==argv[1]) {run(t,argv[2]);return 0;}
        } else {
            run(t,"burn6");
            run(t,"burn12");
            if(t.name=="off" || t.name=="both" || t.name=="half") {
                run(t,"seed");
                run(t,"seed12");
                run(t,"shutter");
            }
        }
    }
    return argc==1?0:2;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
