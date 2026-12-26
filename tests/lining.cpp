#include "lining_fixture.hpp"
#include <iostream>
#include <source_location>

using namespace hearth_fixture;
namespace {
using R=SharedAir::Resolution;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Lining test failure at line "+std::to_string(loc.line()));
}
void near(double a,double b,double eps=1e-10,std::source_location loc=std::source_location::current()) {
    check(std::abs(a-b)<eps,loc);
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
constexpr double t=1./32;
constexpr Box panel{{1,0,2-t},{1.75,1,2+t}};
auto geometry(Box b,bool mesh=false) {
    Scene s;
    if(mesh) meshBox(s,b,1,0);
    else gridBox(s,b,1,0);
    return IndependentAir::panels(6,4,s);
}
void contact() {
    // Two 0.25 m² and two 0.125 m² patches per side. Analytical
    // first step from one uniform solid and undisturbed air.
    for(bool mesh:{false,true}) for(double temp:{72.,-8.}) {
        auto p=geometry(panel,mesh);
        auto solid=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,1,Rigid{},
            std::vector<ThermalMaterial>{{panel,600,1600,.15,temp}},12);
        AirMaterials m(p,{{solid,true}});
        CombustionAir air(6,4,world);
        auto initial=m.stored();
        air.advance(0,p,&m);
        double q=.25*dt*(temp-12)/(1./8+t/.15);
        near(m.last().net(),6*q);
        near(air.air().inventory().joules,6*q);
        near(initial-m.stored(),6*q,1e-8);
        check(!air.oxygenRecords() && air.air().records()==8);
        for(double z:{1.75,2.25}) for(double y:{.25,.75}) {
            near(air.air().at({1.25,y,z}).joules,q);
            near(air.air().at({1.75,y,z}).joules,q*.5);
        }
        // Same film rule on the original variable-density receiver at rest.
        AirMaterials old(p,{{solid,true}});
        IndependentAir baseline(6,4);
        auto policy=IndependentAir::series();
        policy.panels=p;
        baseline.step(policy,nullptr,nullptr,nullptr,&old);
        near(old.last().net(),m.last().net());
    }
}
void opposing() {
    Scene scene;
    std::vector<AirMaterials::Slot> stock;
    for(unsigned id:{1u,2u}) {
        double x=id==1?1:1.5;
        Box b{{x-t,0,1},{x+t,.5,1.5}};
        gridBox(scene,b,id,0);
        auto m=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,id,Rigid{},
            std::vector<ThermalMaterial>{{b,600,1600,.15,id==1?42.:-18.}},12);
        stock.push_back({m,true});
    }
    auto p=IndependentAir::panels(6,4,scene);
    AirMaterials m(p,stock);
    CombustionAir air(6,4,world);
    air.advance(0,p,&m);
    double q=.25*dt*30/(1./8+t/.15);
    // Two films on one receiver see the same ambient state. Opposing
    // receipts cancel there without hiding either gross transfer.
    near(m.last().toAir,2*q);
    near(m.last().fromAir,2*q);
    near(air.air().at({1.25,.25,1.25}).joules,0);
    near(air.air().at({.75,.25,1.25}).joules,q);
    near(air.air().at({1.75,.25,1.25}).joules,-q);
    check(air.air().records()==2);
}
void timing() {
    // One tile on each side. Wind carries a low-heat pulse parallel to
    // the slab into a previously unrepresented receiver.
    Box slab{{1,0,2-t},{1.5,.5,2+t}};
    auto p=geometry(slab);
    AirMaterials m(p,{{layered(slab,1,timber),true}});
    CombustionAir air(6,4,world);
    Vec up{.75,.25,1.75},down{1.25,.25,1.75};
    air.light(up,1./10080000,rate);
    auto w=air.advance(.5,p,&m);
    near(w.used.airJ,1);
    near(m.stored(),0);
    near(air.air().at(down).joules,0);
    air.advance(.5,p,&m);
    // Even a small heat pulse contributes to the existing panel projection.
    double transfer=air.air().flux({1,.25,1.75},0)*dt/.125;
    check(transfer>.04 && transfer<.06);
    double q=.25*dt*(transfer/150)/(1./8+1./256/.15);
    near(m.last().fromAir,q);
    near(air.air().at(down).joules,transfer-q);
    near(m.stored(),q);
    near(air.air().inventory().joules+m.stored(),1);
    check(!air.sources()[0].burner.fuel);
}
void relocation() {
    auto p=geometry(panel);
    auto solid=layered(panel,1,timber);
    AirMaterials m(p,{{solid,true}});
    CombustionAir air(6,4,world);
    air.light({1.25,.25,2.25},dt*rate,rate);
    auto w=air.advance(0,p,&m);
    near(m.stored(),0);
    near(air.air().inventory().joules,w.used.airJ);
    check(w.used.materialJ>0 && w.used.radiantJ>0);
    auto held=m;
    air.advance(0,p,&m);
    auto hot=m.slots()[0].owner;
    check(hot!=solid && m.stored()>0 && held.slots()[0].owner==solid && !held.stored());
    auto energy=m.stored();
    AirMaterials parked(nullptr,{{hot,false}});
    for(int i=0;i<5;++i) air.advance(0,{},&parked);
    check(parked.stored()==energy && parked.slots()[0].owner==hot && !parked.last().net());
    auto moved=std::make_shared<MaterialAssembly>(*hot);
    Vec shift{3,0,0};
    moved->place(1,{shift});
    auto next=geometry({panel.lo+shift,panel.hi+shift});
    AirMaterials placed(next,{{moved,true}});
    check(placed.stored()==energy);
    auto local=moved->solid().body.field().regions;
    for(size_t i=0;i<3;++i)
        check(local[i].value.joules==hot->solid().body.field().regions[i].value.joules);
    check(local[2].value.joules>0 && local[0].value.joules==0);
    CombustionAir fresh(6,4,world);
    fresh.advance(0,next,&placed);
    check(fresh.air().at({4.25,.25,2.25}).joules>0 && fresh.air().at({4.25,.25,1.75}).joules==0);
    near(placed.stored()+fresh.air().inventory().joules,energy);
}
void rollback() {
    auto p=geometry(panel);
    auto solid=layered(panel,1,copper);
    AirMaterials m(p,{{solid,true}}),stiff(p,{{solid,true}},1e9);
    CombustionAir air(6,4,world);
    Vec pos{1.25,.25,2.25};
    air.light(pos,.1,rate);
    reject([&]{air.advance(0,geometry(panel),&m);});
    reject([&]{air.advance(0,p,&stiff);});
    check(!air.air().records() && !air.oxygenRecords() && stiff.slots()[0].owner==solid);
    air.advance(0,p,&m);
    air.advance(0,p,&m);
    check(m.last().fromAir>0);
    FuelProperties excess;
    excess.joules=1e10;
    air.light(pos,1,.1,FuelCharge(excess));
    auto old=air;
    auto saved=m;
    // Fail final gas validation after staging exchange and both fires.
    reject([&]{air.advance(.5,p,&m);});
    check(air.air().inventory()==old.air().inventory() && air.deficit()==old.deficit());
    check(air.air().operatorAt(pos)==old.air().operatorAt(pos));
    check(air.sources()[0].burner.fuel==old.sources()[0].burner.fuel);
    check(m.slots()[0].owner==saved.slots()[0].owner && m.last().net()==saved.last().net());
    old.enable(1,false);
    air.enable(1,false);
    old.advance(.5,p,&saved);
    air.advance(.5,p,&m);
    check(m.stored()==saved.stored() && air.air().inventory()==old.air().inventory());
}
void observation() {
    // The read-only census and phase clocks cannot drive the simulation.
    Chamber a(timber),b=a;
    CombustionAir plain(6,4,world),measured(6,4,world,CombustionAir::Profile::experimental,true);
    for(auto *sim:{&plain,&measured}) sim->light(source,.1,rate);
    size_t copies=0;
    for(int tick=0;tick<120;++tick) {
        auto left=plain.advance(0,a.panels,&a.lining);
        auto right=measured.advance(0,b.panels,&b.lining);
        auto c=measured.census(world);
        check(!left.oxygenUs && !left.films.copies);
        copies+=right.films.copies;
        check(!c.outsideGas && !c.outsideOxygen && !c.outsideRegions);
        check(c.heat<=plain.air().records() && c.soot<=plain.air().records());
        check(plain.air().inventory()==measured.air().inventory() && a.lining.stored()==b.lining.stored());
        check(plain.deficit()==measured.deficit() && plain.sources()[0].burner.fuel==measured.sources()[0].burner.fuel);
        check(plain.air().flux(flue,1)==measured.air().flux(flue,1));
    }
    check(copies>0);
}
void wake(CombustionAir::Execution method) {
    auto p=geometry(panel);
    auto hot=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,1,Rigid{},
        std::vector<ThermalMaterial>{{panel,600,1600,.15,72}},12);
    AirMaterials contact(p,{{hot,true}}),reference=contact;
    CombustionAir local(6,4,world,R::fine,false,method),scan(6,4,world,R::fine,false,CombustionAir::Execution::scan);
    Vec pos{1.25,.25,2.25};
    for(auto *a:{&local,&scan}) {
        a->light(pos,1e-7,rate);
        for(int i=0;i<3;++i) a->advance(0);
    }
    check(local.advance(0).idle);
    scan.advance(0);
    auto held=local;
    reject([&]{local.advance(0,{},&contact);});
    check(local.advance(0).idle && contact.slots()[0].owner==hot);
    for(int i=0;i<60;++i) {
        auto w=local.advance(0,p,&contact);
        scan.advance(0,p,&reference);
        check(!w.idle && w.air.regions==1);
        // The wall immediately adds heat-only addresses. Later flow may
        // carry oxygen deficits into all of those same cells.
        if(!i) check(local.air().records()>local.oxygenRecords());
        check(local.air().inventory()==scan.air().inventory() && local.deficit()==scan.deficit());
        check(local.air().at(pos)==scan.air().at(pos) && local.oxygen(pos)==scan.oxygen(pos));
        check(contact.stored()==reference.stored() && contact.last().net()==reference.last().net());
    }
    check(local.oxygenRecords()>1);
    check(held.advance(0).idle && held.air().at(pos).joules<local.air().at(pos).joules);
    check(!held.advance(0,p).idle && held.air().operatorAt(pos));
}
// Keep the region populated while the aperture, flow direction and
// material binding change. A valid address never implies a valid rate.
void boundaries(CombustionAir::Execution method) {
    using E=CombustionAir::Execution;
    Chamber box(timber),reference=box;
    CombustionAir a(6,4,world,R::fine,false,method),scan(6,4,world,R::fine,false,E::scan);
    for(auto *s:{&a,&scan}) s->light(source,1,rate);
    bool cached=false,shared=false;
    for(int i=0;i<480;++i) {
        if(i==80 || i==320 || i==400) {
            box.bind(i==320);
            reference.bind(i==320);
        }
        if(i==360) for(auto *s:{&a,&scan}) s->enable(0,false);
        double wind=i<160?0:i<240?.75:i<380?-.75:0;
        auto x=a.advance(wind,box.panels,&box.lining);
        auto y=scan.advance(wind,reference.panels,&reference.lining);
        check(x.air.transfers==y.air.transfers && x.air.exported==y.air.exported);
        check(x.exportedDeficit==y.exportedDeficit && a.deficit()==scan.deficit());
        check(a.air().inventory()==scan.air().inventory() && box.lining.stored()==reference.lining.stored());
        check(box.lining.last().net()==reference.lining.last().net());
        check(a.air().flux(flue,1)==scan.air().flux(flue,1));
        if(i<80 || (i>=320 && i<400)) check(a.air().flux(flue,1)==0);
        cached|=i>=160 && x.air.preparedDonors && !x.air.routeBuilds;
        shared|=x.sharedFaces>0;
    }
    check(cached && shared==(method==E::shared));
}
void interruptPlan() {
    using E=CombustionAir::Execution;
    CombustionAir a(6,4,world,R::fine,false,E::predicted),b(6,4,world,R::fine,false,E::distributedIncremental);
    for(auto *p:{&a,&b}) p->light(source,.5,rate);
    for(int i=0;i<10000;++i) {
        if(i==400) for(auto *p:{&a,&b}) p->enable(0,false);
        auto w=a.advance(0);
        b.advance(0);
        if(!w.air.guardSkips || w.air.oldest!=4) continue;
        Chamber box(timber),ref(timber);
        for(int j=0;j<40;++j) {
            if(j==20) {box.bind(false);ref.bind(false);}
            auto x=a.advance(0,box.panels,&box.lining);
            auto y=b.advance(0,ref.panels,&ref.lining);
            if(!j) check(x.air.settledTiles==w.air.deferredTiles && x.air.invalidated==1);
            check(x.air.exported==y.air.exported && x.exportedDeficit==y.exportedDeficit);
            check(a.air().inventory()==b.air().inventory() && a.deficit()==b.deficit());
            check(box.lining.stored()==ref.lining.stored());
            check(box.lining.last().net()==ref.lining.last().net());
        }
        return;
    }
    check(false);
}
void residual(R mode) {
    Chamber box(timber);
    CombustionAir air(6,4,world,mode);
    air.light(source,.6,rate);
    double supplied=0,lost=0;
    auto step=[&] {
        auto w=air.advance(0,box.panels,&box.lining);
        supplied+=w.used.airJ;
        lost+=w.air.exported.joules;
        near(air.air().inventory().joules+box.lining.stored()+lost,supplied,1e-5);
    };
    for(int i=0;i<3000;++i) step();
    check(box.lining.stored()>0 && air.sources()[0].intensity<.5);
    auto before=box.lining.stored();
    box.bind(false);
    near(box.lining.stored(),before);
    for(int i=0;i<600;++i) step();
    near(air.sources()[0].intensity,1);
    air.enable(0,false);
    auto isolated=air;
    double returned=0;
    for(int i=0;i<2400;++i) {
        step();
        returned+=box.lining.last().net();
        isolated.advance(0,box.panels);
        check(!air.sources()[0].last.airJ);
    }
    check(returned>0 && air.air().flux(flue,1)>isolated.air().flux(flue,1)+.01);
}
}
int main() {
    contact();
    opposing();
    timing();
    relocation();
    rollback();
    observation();
    interruptPlan();
    using E=CombustionAir::Execution;
    for(auto method:{E::selective,E::indexed,E::shared,E::movement,E::interval,E::distributedMovement,E::distributedInterval,E::incremental,E::distributedIncremental,E::deferred,E::predicted}) wake(method);
    for(auto method:{E::indexed,E::shared,E::movement,E::interval,E::distributedMovement,E::distributedInterval,E::incremental,E::distributedIncremental,E::deferred,E::predicted}) boundaries(method);
    for(auto r:{R::fine,R::mixed}) residual(r);
}
