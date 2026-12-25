#include "allocation_meter.hpp"
#include "condensed_air.hpp"
#include "fuel.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>
using namespace spatial;
using Air=IndependentAir;
namespace {
void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Regional benchmark failed at line "+std::to_string(here.line()));
}
struct Run {
    Air air;
    AirMaterials wood;
    Air::Policy policy=Air::series();
    Air::Flow flow;
    bool rejected{};
    explicit Run(int w):air(w,6) {}
    void advance(Air::Profile *work=nullptr) {
        air.step(policy,work,&flow,nullptr,wood.slots().empty()?nullptr:&wood);
    }
};
struct Metrics {
    using Clock=std::chrono::steady_clock;
    size_t rows{},budget{},faces{},cross{},regions{},seeds{},wake{},kept{},relinked{},checked{};
    size_t peak{},calls{},farChanged{};
    double total{},prepare{},forcing{},solve{},transport{},material{},pack{},tracer{},ledger{},degrees{},soot{},oxygen{};
    double farEffect{};
    std::vector<double> times;
    void step(Run &r,Vec far) {
        auto before=r.air.pressureAt(far);
        auto live=allocation::live;
        allocation::peak=live;
        auto count=allocation::calls;
        Air::Profile w;
        auto start=Clock::now();
        r.advance(&w);
        double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        peak=std::max(peak,allocation::peak-live);
        calls+=allocation::calls-count;
        farChanged+=before!=r.air.pressureAt(far);
        times.push_back(ms);
        total+=ms;prepare+=w.prepareMs;forcing+=w.forcingMs;solve+=w.pressureMs;
        transport+=w.transportMs;material+=w.materialMs;pack+=w.packMs;
        tracer+=w.adapt+w.mapping+w.transfer+w.publication;
        rows+=w.pressureRows;budget+=w.pressureBudget;faces+=w.pressureFaces;cross+=w.propagationFaces;
        regions+=w.patches;seeds+=w.seeded;wake+=w.wakeups;kept+=w.retained;
        relinked+=w.relinked;checked+=w.inspected;
        auto residual=r.air.residual();
        ledger=std::max(ledger,std::abs(residual.joules+r.wood.stored()+r.air.materialImport()));
        check(ledger<.001 && std::abs(residual.air)<1e-6 && std::abs(residual.oxygen)<1e-6 &&
              std::abs(residual.smoke)<1e-6 && w.seeded+w.wakeups+w.retained==w.patches);
    }
    void compare(const Run &r,const Run &ref) {
        for(auto &b:r.air.burners()) for(double h:{0.,1.5}) {
            Vec p=b.position+Vec{0,h,0};
            auto a=r.air.at(p),x=ref.air.at(p);
            degrees=std::max(degrees,std::abs(a.degrees-x.degrees));
            soot=std::max(soot,std::abs(a.smoke-x.smoke)*1000);
            oxygen=std::max(oxygen,std::abs(a.oxygen-x.oxygen)*100);
        }
    }
    void report(const char *phase,const char *mode,const Run &r) {
        auto stats=r.air.stats();
        std::sort(times.begin(),times.end());
        double n=times.size();
        std::cout<<phase<<','<<mode<<','<<r.air.burners().size()<<','<<times.size()<<','<<total/n<<','
            <<times[times.size()*95/100]<<','<<prepare/n<<','<<forcing/n<<','<<solve/n<<','<<transport/n<<','
            <<material/n<<','<<pack/n<<','<<tracer/n<<','<<regions<<','<<relinked<<','<<seeds<<','<<wake<<','
            <<kept<<','<<checked<<','<<rows<<','<<budget<<','<<faces<<','<<cross<<','<<farChanged<<','
            <<stats.air.cells<<','<<stats.pressureBytes<<','<<stats.coefficientBytes<<','<<calls<<','<<peak
            <<','<<degrees<<','<<oxygen<<','<<soot<<','<<ledger<<','<<r.air.inventory().joules
            <<','<<r.wood.stored()<<','<<r.air.inventory().smoke<<','<<r.air.production().joules;
        if(!r.wood.slots().empty()) for(double x:{3.,387.})
            std::cout<<','<<r.flow.through(1,{{x,3,3},{x+1,3.01,4}});
        else std::cout<<",,";
        std::cout<<','<<farEffect<<','<<r.rejected<<'\n'<<std::flush;
    }
};
void setup(Run &r,std::string_view mode) {
    if(mode=="global") r.policy.reusePressure=.0001;
    if(mode=="regional" || mode=="unchanged") r.policy.regionalPressure=.0001;
    if(mode=="vertical") r.policy.forcing=Air::Forcing::vertical;
    if(mode=="prepared") r.policy.forcing=Air::Forcing::prepared;
    if(mode=="one") r.policy.sweeps=1;
    if(mode=="two") r.policy.sweeps=2;
    if(mode=="four") r.policy.sweeps=4;
}
void compare(const char *phase,int steps,std::vector<Run> &all,const std::vector<const char*> &names) {
    std::vector<Metrics> results(all.size());
    auto far=all.front().air.burners().back().position;
    for(int i=0;i<steps;++i) {
        for(size_t k=0;k<all.size();++k) {
            size_t j=(k+i)%all.size();
            if(all[j].rejected) continue;
            try {results[j].step(all[j],far);}
            catch(const std::invalid_argument &e) {
                std::cerr<<phase<<" / "<<names[j]<<" failed at "<<i+1<<" "<<e.what()<<"\n";
                if(all[j].policy.sweeps==8) throw;
                all[j].rejected=true;
            }
        }
        for(size_t j=1;j<all.size();++j) if(!all[j].rejected) {
            results[j].compare(all[j],all.front());
            if(std::string_view(names[j])=="unchanged") {
                auto &delta=results.back().farEffect;
                delta=std::max(delta,std::abs(all[j].air.at(far).degrees-all.back().air.at(far).degrees));
            }
        }
    }
    for(size_t j=0;j<all.size();++j) {
        if(results[j].times.empty()) continue;
        std::string_view mode=names[j];
        results[j].report(phase,names[j],all[j]);
        if(mode=="vertical" || mode=="prepared") check(all[j].air.save()==all.front().air.save());
    }
}
void light(Run &r,Vec p) {
    r.air.burners().push_back(FuelCharge{}.burner(p,1,.00125));
}
const std::vector<const char*> kernels{"full","vertical","prepared","one","two","four","global","regional"};
void population(int count,bool cluster,bool variants,bool weak=false) {
    Run start(cluster?16:512);
    for(int i=0;i<count;++i) {
        Vec p=cluster?Vec{7.25+i%5,.25,7.25+i/5}:
            i==count-1?Vec{448.25,.25,96.25}:Vec{64.25+32*(i%12),.25,96.25+32*(i/12)};
        if(weak) start.air.burners().push_back(FuelCharge{}.burner(p,1,.01/3600));
        else light(start,p);
    }
    for(int i=0;i<100;++i) start.advance();
    std::vector<const char*> names{"full","global","unchanged","regional"};
    if(weak) names={"full","unchanged","regional"};
    if(variants) names=kernels;
    std::vector<Run> runs(names.size(),start);
    for(size_t j=0;j<names.size();++j) {
        auto &r=runs[j];
        setup(r,names[j]);
        // Keep the same starting inventories in every branch. For the
        // population sweep prime regional and global policies for one tick.
        if(!variants) r.advance();
        if(std::string_view(names[j])!="unchanged") {
            auto &f=r.air.burners().front();
            if(weak) f.model=FuelCharge{}.burner(f.position,1,.00125).model;
            else f.on=false;
        }
    }
    compare(weak?"weak":variants?"kernels":cluster?"cluster":"separated",variants?400:40,runs,names);
}
// Physical 1 m timber panels, two identical open shafts. Change only the
// first cap and keep existing material inventories in their original slots.
void build(Run &r,bool cap) {
    Scene scene;
    std::vector<AirMaterials::Slot> slots;
    auto old=r.wood.slots();
    auto panel=[&](int x,int y,int z,int axis,bool present=true) {
        Vec n{double(axis==0),double(axis==1),double(axis==2)};
        Vec p{double(x),double(y),double(z)};
        Box b{p-n*(1./32),p+Vec{1,1,1}-n*(31./32)};
        unsigned id=unsigned(slots.size()+1);
        SolidOwner m;
        if(old.empty()) {
            auto fresh=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,id,Rigid{},
                std::vector<ThermalMaterial>{{b,600,1600,.15,12}},12);
            fresh->layers(axis,1./128);
            m=fresh;
        } else m=old[id-1].owner;
        slots.push_back({m,present});
        if(present) gridBox(scene,b,id,0);
    };
    for(int dx:{0,384}) {
        for(int i=2;i<4;++i) for(int j=0;j<2;++j) {
            if(i!=3 || j!=0) panel(dx+2,j,i,0);
            panel(dx+4,j,i,0);
            for(int z:{2,4}) panel(dx+i,j,z,2);
            if(i!=3 || j!=1) panel(dx+i,2,2+j,1);
        }
        for(int y=2;y<4;++y) for(int i:{3,4}) {
            panel(dx+i,y,3,0);
            panel(dx+3,y,i,2);
        }
        panel(dx+3,4,3,1,dx==0 && cap);
    }
    r.policy.panels=Air::panels(512,6,scene);
    r.wood=AirMaterials(r.policy.panels,std::move(slots));
}
void shafts() {
    Run start(512);
    build(start,false);
    for(double x:{3.25,387.25}) light(start,{x,.25,3.25});
    for(int i=0;i<600;++i) start.advance();
    std::vector<Run> runs(kernels.size(),start);
    for(size_t j=0;j<runs.size();++j) setup(runs[j],kernels[j]);
    compare("draft",200,runs,kernels);
    for(auto &r:runs) build(r,true);
    compare("cap",100,runs,kernels);
    for(auto &r:runs) {build(r,false);r.policy.wind=-.6;}
    compare("wind",100,runs,kernels);
    for(auto &r:runs) r.policy.wind=.6;
    compare("reverse",100,runs,kernels);
    for(auto &r:runs) {
        r.policy.wind=0;
        for(auto &f:r.air.burners()) f.on=false;
    }
    compare("extinguished",600,runs,kernels);
}
void history(const std::filesystem::path &root) {
    auto read=[&](int minute){return save::read(root/"still-wood"/(std::to_string(minute)+".ism"),save::Budget::largeField);};
    Run start(512);
    start.air=Air::load(read(60));
    for(auto &f:start.air.burners()) f.on=false;
    std::vector<const char*> names{"full","global","regional","prepared"};
    std::vector<Run> runs(names.size(),start);
    for(size_t j=0;j<runs.size();++j) setup(runs[j],names[j]);
    compare("shutdown61",1200,runs,names);
    check(runs.front().air.save()==read(61));
}
}
int main(int argc,char **argv) {
    std::cout<<std::setprecision(12)
      <<"phase,mode,fires,ticks,mean_ms,p95_ms,prepare_ms,forcing_ms,pressure_ms,transfer_ms,materials_ms,pack_ms,tracer_ms,"
        "regions,relinked,seeded,woken,retained,checked_cells,rows,budget,faces,propagation_faces,far_replaced,"
        "end_cells,pressure_bytes,coefficient_bytes,allocation_calls,peak_extra_bytes,max_C,max_O2_pp,max_soot_mg_m3,"
        "residual_J,air_J,wood_J,soot_g,generated_J,shaft1_m3_s,shaft2_m3_s,remote_effect_C,rejected\n";
    if(argc==2 && std::string_view(argv[1])=="--kernels") {population(2,false,true);shafts();return 0;}
    if(argc==2) {history(argv[1]);return 0;}
    for(int count:{2,10,50,144}) population(count,false,false,true);
    for(int count:{2,10,50,144}) population(count,false,false);
    population(10,true,false);
    population(2,false,true);
    shafts();
}
