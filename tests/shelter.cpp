#include "shelter_fixture.hpp"
#include <iostream>
#include <source_location>

using namespace shelter_fixture;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Shelter failure at line "+std::to_string(loc.line()));
}
void compare(const CombustionAir &a,const CombustionAir &b,Vec p) {
    check(a.air().at(p)==b.air().at(p) && a.oxygen(p)==b.oxygen(p));
    for(int d=0;d<3;++d) {
        auto face=p+Vec{d==0?.25:0,d==1?.25:0,d==2?.25:0};
        check(a.air().flux(face,d)==b.air().flux(face,d));
    }
}
void combined() {
    Trial mixed(Variant::candidate,Layout::mixed),cabin(Variant::candidate,Layout::cabin,true),
          remote(Variant::candidate,Layout::remote);
    auto &field=mixed.air.air();
    for(auto phase:script) {
        size_t shared=0,deferred=0;
        double flow=0;
        for(int t=0;t<phase.ticks;++t) {
            auto w=mixed.tick(phase),a=cabin.tick(phase),b=remote.tick(phase);
            mixed.audit(w);
            cabin.audit(a);
            remote.audit(b);
            auto &s=w.air;
            check(s.panelRegions==size_t(bool(mixed.panels)) && s.panelChanges==a.air.panelChanges);
            check(s.sharedProjections==b.air.sharedProjections && s.holds==b.air.holds &&
                  s.deferredTiles==b.air.deferredTiles && s.settledTiles==b.air.settledTiles);
            check(s.operators==a.air.operators+b.air.operators);
            check(s.oldest<=8 && !s.sparseWindows && !s.fractionRows);
            check(mixed.lining.stored()==cabin.lining.stored());
            check(mixed.air.sources()[mixed.hearth].burner.fuel==cabin.air.sources()[0].burner.fuel);
            for(double y:{.25,.75,1.25,1.75,2.25,2.75})
                compare(mixed.air,cabin.air,{3.25,y,3.25});
            check(field.flux(inlet,0)==cabin.air.air().flux(inlet,0));
            flow+=field.flux(flue,1);
            for(int i=0;i<6;++i) {
                check(!field.sameRegion(source,site(i)));
                check(mixed.air.sources()[i].burner.fuel==remote.air.sources()[i].burner.fuel);
                for(double y:{0.,.5,1.}) compare(mixed.air,remote.air,site(i)+Vec{0,y,0});
            }
            check(!field.sameRegion(site(0),site(1)));
            if(mixed.panels && !phase.wind && s.sharedProjections)
                check(field.operatorAt(site(0))==field.operatorAt(site(1)));
            shared+=s.sharedProjections;
            deferred+=s.deferredTiles;
        }
        if(phase.wind) check(!deferred);
        else check(shared && deferred);
        if(phase.shape==Structure::sealed || phase.shape==Structure::capped) check(flow==0);
        if(phase.shape==Structure::vent) check(flow/phase.ticks>.05);
    }
}
constexpr double half=1./32;
Box plate(double x,double height) {
    return {{x-half,0,3},{x+half,height,3.5}};
}
auto screens(double height) {
    Scene scene;
    gridBox(scene,plate(3.5,height),1,0);
    gridBox(scene,plate(32.5,.5),2,0);
    return IndependentAir::panels(128,4,scene);
}
void edit() {
    CombustionAir air(128,4,bounds);
    Vec other{32.25,.25,3.25};
    auto first=air.advance(0,screens(.5));
    check(first.air.panelRegions==2 && first.air.operators==2);
    auto before=air;
    auto same=air.advance(0,screens(.5));
    check(!same.air.panelChanges && !same.air.operators && !same.air.projections);
    // Partial tile changes the aperture but preserves the support box.
    auto changed=air.advance(0,screens(.25));
    check(changed.air.panelChanges==1 && changed.air.operators==1 && changed.air.projections==1);
    check(air.air().operatorAt(source)!=before.air().operatorAt(source));
    check(air.air().operatorAt(other)==before.air().operatorAt(other));
}
void interrupt() {
    CombustionAir air(128,4,bounds);
    air.light(source,5e-6,rate);
    air.light(site(0),5e-6,rate);
    for(int t=0;t<60;++t) {
        auto prior=air.advance(0);
        if(!prior.air.deferredTiles || prior.air.holds!=2) continue;
        Scene scene;
        auto slab=plate(3.5,.5);
        gridBox(scene,slab,1,0);
        auto p=IndependentAir::panels(128,4,scene);
        auto owner=layered(slab,1,timber);
        AirMaterials contact(p,{{owner,true}}),control=contact;
        auto old=air;
        FuelProperties bad;
        bad.joules=1e10;
        auto id=air.light(source,1,.1,FuelCharge(bad));
        bool rejected=false;
        try {air.advance(0,p,&contact);} catch(const std::invalid_argument &) {rejected=true;}
        check(rejected && contact.slots()[0].owner==owner && !contact.stored());
        check(air.air().inventory()==old.air().inventory() && air.deficit()==old.deficit());
        check(air.air().operatorAt(source)==old.air().operatorAt(source));
        air.enable(id,false);
        auto w=air.advance(0,p,&contact),expected=old.advance(0,p,&control);
        check(expected.air.settledTiles && expected.air.invalidated==1 && w.air.panelRegions==1);
        check(w.air.deferredTiles && w.air.holds==1 && w.air.panelChanges==1);
        check(contact.stored()>0 && contact.stored()==control.stored());
        check(air.air().inventory()==old.air().inventory() && air.deficit()==old.deficit());
        compare(air,old,source);
        compare(air,old,site(0));
        return;
    }
    check(false);
}
}
int main() {
    try {
        edit();
        interrupt();
        combined();
    } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
