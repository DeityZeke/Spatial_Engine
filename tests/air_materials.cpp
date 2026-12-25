#include "condensed_air.hpp"
#include <iomanip>
#include <iostream>
#include <source_location>
using namespace spatial;
namespace {
void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Air material failure at line "+std::to_string(here.line()));
}
constexpr Box panel{{0,0,-1./32},{1,1,1./32}};
constexpr Rigid pose{{1,0,2}};
constexpr double dt=AirField::dt;
IndependentAir::Policy fixture(Box b=panel) {
    Scene s;
    gridBox(s,{pose.point(b.lo),pose.point(b.hi)},1,0);
    auto policy=IndependentAir::series();
    policy.panels=IndependentAir::panels(4,4,s);
    return policy;
}
auto make(ThermalMaterial m) {
    return std::make_shared<MaterialAssembly>(SolidGeometry::boxes,1,pose,std::vector{m},12);
}
void contact() {
    auto m=make({panel,600,1600,.15,72});
    auto policy=fixture();
    for(int n:{1,16,1}) {
        if(n==16) m->refine(1,panel,.25);
        else m->compact(1);
        check(m->solid().body.field().regions.size()==size_t(n));
        AirMaterials solids(policy.panels,{{m,true}});
        IndependentAir air(4,4,true);
        air.step(policy,nullptr,nullptr,nullptr,&solids);
        // Four equal gas tiles on each broad face, no air motion at startup.
        double tile=.25*dt*60/(1./8+1./32/.15);
        for(double x:{1.25,1.75}) for(double y:{.25,.75}) for(double z:{1.75,2.25}) {
            Vec point{x,y,z};
            check(air.support(point).air==.5);
            check(std::abs(air.at(point).degrees-12-tile/(.125*1200))<1e-12);
        }
        check(std::abs(solids.last().toAir-8*tile)<1e-10 && !solids.last().fromAir);
        check(std::abs(air.inventory().joules-8*tile)<1e-10 && !air.production().joules);
        check(std::abs(m->budget().stored-solids.stored()-8*tile)<1e-8);
        check(IndependentAir::load(air.save()).save()==air.save());
    }
    // The last quarter metre occupies only half of its incident tiles.
    Box narrow=panel;
    narrow.hi.x=.75;
    policy=fixture(narrow);
    AirMaterials part(policy.panels,{{make({narrow,600,1600,.15,72}),true}});
    IndependentAir air(4,4,true);
    air.step(policy,nullptr,nullptr,nullptr,&part);
    double a=air.at({1.25,.25,1.75}).degrees-12,b=air.at({1.75,.25,1.75}).degrees-12;
    check(b>0 && std::abs(a-2*b)<1e-12);
}
auto heated(double density,double cp,double k) {
    auto m=make({panel,density,cp,k,12});
    m->layers(2,1./128);
    // Deposit an equal temperature rise on one skin. Input energy varies.
    m->advance(1,{dt,80*density*cp/128/dt,{{0,0,3./128},{1,1,4./128}}});
    return m;
}
void flip() {
    auto policy=fixture();
    auto m=heated(600,1600,.15);
    double first=0;
    for(bool reverse:{false,true}) {
        if(reverse) m->place(1,{{2,0,2},{-1,0,0},{0,1,0},{0,0,-1}});
        IndependentAir air(4,4,true);
        AirMaterials solids(policy.panels,{{m,true}});
        air.step(policy,nullptr,nullptr,nullptr,&solids);
        double high=air.at({1.25,.25,2.25}).degrees;
        double low=air.at({1.25,.25,1.75}).degrees;
        if(!reverse) {check(low==12 && high>12);first=high;}
        else check(low==first && high==12);
        // Release the carrier constraint while keeping the detached hot inventory.
        auto saved=solids.slots()[0].owner;
        AirMaterials parked(nullptr,{{saved,false}});
        for(int i=0;i<100;++i) air.step(IndependentAir::series(),nullptr,nullptr,nullptr,&parked);
        check(parked.slots()[0].owner==saved && parked.stored()==solids.stored());
        check(!parked.last().net() && air.support({1.25,.25,1.75}).air>.5);
    }
}
void rollback() {
    auto policy=fixture();
    auto m=heated(8960,385,400);
    IndependentAir air(4,4,true);
    auto before=air.save();
    AirMaterials solids(policy.panels,{{m,true}},1e9);
    // Film too stiff for the gas capacity even though the copper can take it.
    try {air.step(policy,nullptr,nullptr,nullptr,&solids);check(false);} catch(const std::invalid_argument &) {}
    check(air.save()==before && solids.slots()[0].owner==m && !solids.last().net());
    try {air.step(IndependentAir::series(),nullptr,nullptr,nullptr,&solids);check(false);}
    catch(const std::invalid_argument &) {}
    try {AirMaterials duplicate(policy.panels,{{m,true},{m,false}});check(false);}
    catch(const std::invalid_argument &) {}
    check(air.save()==before);
}
double trial(const char *name,double density,double cp,double k,bool report) {
    auto policy=fixture();
    auto m=heated(density,cp,k);
    AirMaterials solids(policy.panels,{{m,true}});
    IndependentAir air(4,4,true);
    double initial=solids.stored(),spread=0;
    for(int i=1;i<=1200;++i) {
        air.step(policy,nullptr,nullptr,nullptr,&solids);
        double residual=air.inventory().joules+solids.stored()-initial;
        check(std::abs(residual)<1e-6 && std::abs(air.residual().joules)<1e-6);
        if(i!=1 && i!=200 && i!=1200) continue;
        auto &body=solids.slots()[0].owner->solid().body;
        auto t=[&](int j) {return body.degrees(body.field().regions[j].value);};
        spread=t(2)-t(0);
        check(t(2)>12 && air.materialImport()>0);
        if(report) std::cout<<name<<','<<density<<','<<cp<<','<<k<<','<<i*dt<<','<<initial<<','
            <<t(0)<<','<<t(1)<<','<<t(2)<<','<<solids.stored()<<','<<air.inventory().joules<<','<<residual<<'\n';
    }
    return spread;
}
}
int main(int argc,char **argv) {
    bool report=argc==2 && std::string_view(argv[1])=="--report";
    if(report) std::cout<<std::setprecision(12)
        <<"material,density_kg_m3,cp_J_kgK,k_W_mK,time_s,input_J,low_C,core_C,high_C,solid_J,air_J,residual_J\n";
    contact();
    flip();
    rollback();
    double timber=trial("timber",600,1600,.15,report);
    double stone=trial("stone",2600,800,2.5,report);
    double copper=trial("copper",8960,385,400,report);
    double iron=trial("iron",7870,449,80,report);
    trial("insulator",50,1400,.04,report);
    check(copper<iron && iron<stone && stone<timber);
}
