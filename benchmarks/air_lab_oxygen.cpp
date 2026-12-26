#include "air_lab_enclosure.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>

using namespace enclosure;
namespace {
using Name=std::string_view;
using Clock=std::chrono::steady_clock;
using Gas=CombustionAir;
struct Sample {
    std::vector<double> ppm;
    double source,fire,fuel;
};
struct Interval {
    std::vector<double> times;
    double transport{},pack{},burn{},publish{},worst{},shift{};
    size_t created{},retired{},split{},merge{},skipped{},deferred{};
    void add(const Gas::Work &w,double us) {
        times.push_back(us);
        transport+=w.oxygenUs;
        pack+=w.oxygenPackUs;
        burn+=w.oxygenBurnUs;
        publish+=w.oxygenPublishUs;
        worst=std::max(worst,w.oxygenWorstPpm);
        shift+=w.oxygenShift;
        created+=w.oxygenCreated;
        retired+=w.oxygenRetired;
        split+=w.oxygenSplits;
        merge+=w.oxygenMerges;
        skipped+=w.oxygenSkipped;
        deferred+=w.air.deferredTiles;
    }
};
struct Run {
    int edge,repeat;
    Name test;
    double tolerance;
    bool mixing,profile;
    Name rule;
    Vec offset;
    Gas gas;
    std::shared_ptr<const AirPanels> panels;
    AirMaterials walls;
    std::vector<Sample> &reference;
    size_t cursor{};
    double heat{},soot{},missing{},exportJ{},exportG{},exportO2{},fuel{},shifted{};
    Run(int w,Name name,double ppm,bool mix,int pass,std::vector<Sample> &samples,bool gradient=false):
        edge(w),repeat(pass),test(name),tolerance(ppm),mixing(mix),profile(!pass),
        rule(ppm<0?"fixed":ppm==0?"exact":gradient?"gradient":"tail"),offset{w*.5-3,0,w*.5-3},
        gas(w,w,{{},{double(w),double(w),double(w)}},Gas::Profile::experimental,!pass,ThermalFlow::maxRegionTiles),
        reference(samples) {
        if(ppm>=0) gas.groupOxygen(ppm,gradient?Gas::Grouping::gradient:Gas::Grouping::nearAmbient);
        if(name=="field") {
            gas.light({2.25,.25,4.25},1,1./3600);
            gas.light({13.25,.25,12.25},1,4.5/3600);
        } else {
            Fixture setup(w,false);
            panels=IndependentAir::panels(w,w,setup.scene);
            walls=bindPanels(setup.stock,{},panels);
            gas.light(setup.fire.position,1,WoodRack::rates[2]/3600,WoodRack::charge(0));
        }
    }
    void sample(Name label,int seconds,Interval &a,double full,const Gas::Work &work) {
        auto &fire=gas.sources().front();
        auto amount=gas.air().inventory();
        double solid=panels?walls.stored():0;
        double errJ=amount.joules+solid+exportJ-heat,errG=amount.smoke+exportG-soot,
               errO2=gas.deficit()+exportO2-missing;
        valid(std::abs(errJ)<.001 && std::abs(errG)<1e-8 && std::abs(errO2)<1e-8);
        auto storage=gas.oxygenStorage();
        valid(storage.coarse+storage.fine==gas.oxygenRecords());
        double source=gas.oxygen(fire.burner.position)*1e6;
        double peak=0,l1=0,sourceDiff=0,fireDiff=0,fuelDiff=0;
        if(profile) {
            Sample current{{},source,fire.intensity,fuel};
            for(double z=.25;z<edge;z+=.5) for(double y=.25;y<edge;y+=.5) for(double x=.25;x<edge;x+=.5)
                current.ppm.push_back(gas.oxygen({x,y,z})*1e6);
            if(tolerance<0) reference.push_back(std::move(current));
            else {
                auto &fixed=reference.at(cursor++);
                for(size_t i=0;i<current.ppm.size();++i) {
                    double d=std::abs(fixed.ppm[i]-current.ppm[i]);
                    peak=std::max(peak,d);
                    l1+=d*.125;
                }
                sourceDiff=source-fixed.source;
                fireDiff=fire.intensity-fixed.fire;
                fuelDiff=fuel-fixed.fuel;
            }
        }
        std::sort(a.times.begin(),a.times.end());
        auto n=a.times.size();
        auto percentile=[&](size_t p){return a.times[(p*n-1)/100];};
        double mean=std::accumulate(a.times.begin(),a.times.end(),0.)/n;
        shifted+=a.shift;
        std::cout<<test<<','<<edge<<','<<mixing<<','<<repeat<<','<<rule<<','<<tolerance<<','<<label<<','<<seconds<<','
            <<gas.ticks()<<','<<n<<','<<mean<<','<<percentile(95)<<','<<percentile(99)<<','<<a.times.back()<<','
            <<a.transport/n<<','<<a.pack/n<<','<<a.burn/n<<','<<a.publish/n<<','<<storage.fine<<','<<storage.coarse<<','
            <<storage.valuesBytes<<','<<storage.directoryBytes<<','<<storage.workspaceBytes<<','<<storage.bytes()<<','
            <<a.created<<','<<a.retired<<','<<a.merge<<','<<a.split<<','<<a.skipped<<','<<a.deferred<<','
            <<a.worst<<','<<shifted<<','<<peak<<','<<l1<<','<<sourceDiff<<','<<fireDiff<<','<<fuelDiff<<','
            <<source<<','<<fire.intensity<<','<<full<<','<<fuel<<','<<gas.deficit()<<','<<exportO2<<','
            <<amount.joules<<','<<solid<<','<<amount.smoke<<','<<errJ<<','<<errG<<','<<errO2<<','
            <<gas.air().records()<<','<<work.air.regions<<std::endl;
    }
    void phase(Name label,int seconds,double wind=0) {
        AirMixing law=mixing?AirMixing{.03375,.0225,.001,1e-6}:AirMixing{};
        Interval a;
        double full=-1;
        for(int t=1;t<=seconds*20;++t) {
            auto start=Clock::now();
            auto w=gas.advance(wind,panels,panels?&walls:nullptr,law);
            double us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            a.add(w,us);
            heat+=w.used.airJ;
            soot+=1000*w.used.sootKg;
            missing+=w.used.oxygenKg/FuelCharge::oxygenKgPerM3;
            fuel+=w.used.fuelKg;
            exportJ+=w.air.exported.joules;
            exportG+=w.air.exported.smoke;
            exportO2+=w.exportedDeficit;
            if(full<0 && gas.sources().front().intensity>=.999) full=t*.05;
            if(t%400 && t!=seconds*20 && !(label=="reopen" && t<=400 && t%20==0)) continue;
            sample(label,t/20,a,full,w);
            a={};
        }
    }
    void run() {
        if(test=="shutter") {
            DraftSite site(true,Style::grid,LabModels::all);
            site.arrange(9);
            for(auto gap:{0,1,64}) {
                valid(site.slide(gap));
                panels=site.trial->policy.panels;
                walls=bindPanels(site.air,gap?walls:AirMaterials{},panels);
                phase(gap==0?"sealed":gap==1?"slit":"reopen",gap?60:240);
            }
        } else if(test=="cycle") {
            for(int i=0;i<5;++i) {
                gas.enable(0,true);
                phase("lit",60);
                gas.enable(0,false);
                phase("cool",60);
            }
        } else if(test=="field") {
            phase("separate",40);
            gas.relocate(1,{3.25,.25,4.25});
            phase("join",20,.25);
            phase("reverse",20,-.25);
            gas.enable(0,false);
            gas.enable(1,false);
            phase("cool",40);
            gas.relocate(1,{13.25,.25,12.25});
            gas.enable(1,true);
            phase("return",20);
        } else phase("burn",200);
        if(profile && tolerance>=0) valid(cursor==reference.size());
    }
};
}
int main(int argc,char **argv) try {
    if(argc!=2 || (Name(argv[1])!="--profile" && Name(argv[1])!="--repeat")) return 2;
    bool profile=Name(argv[1])=="--profile";
    std::cout<<"test,edge,mix,repeat,rule,ppm,phase,seconds,tick,n,mean_us,p95_us,p99_us,max_us,"
        "transport_us,pack_us,burn_us,publish_us,fine,coarse,value_bytes,index_bytes,scratch_bytes,total_bytes,"
        "created,retired,merges,splits,skipped,deferred_tiles,worst_merge_ppm,shift_m3,peak_ppm,l1_ml,"
        "source_diff_ppm,fire_diff,fuel_diff_kg,source_ppm,fire,full_s,fuel_kg,deficit_m3,export_m3,"
        "air_J,solid_J,air_g,error_J,error_g,error_m3,gas_records,regions\n"<<std::setprecision(12);
    auto run=[&](Name test,int w,bool mix) {
        std::vector<Sample> reference;
        if(profile) {
            for(double ppm:{-1.,0.,.1,1.,10.}) Run(w,test,ppm,mix,0,reference,ppm>0).run();
            Run(w,test,1,mix,0,reference).run();
        } else for(int i=1;i<=3;++i) for(int j=0;j<3;++j)
            Run(w,test,(i+j-1)%3-1,mix,i,reference).run();
    };
    run("chamber",12,true);
    for(int w:{6,12}) for(bool mix:{false,true}) if(w!=12 || !mix) run("chamber",w,mix);
    if(profile) {
        run("shutter",6,true);
        run("cycle",6,true);
        run("field",16,false);
    }
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
