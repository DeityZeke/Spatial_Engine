#include "condensed_air.hpp"
#include "fuel.hpp"
#include <source_location>
using namespace spatial;
namespace {
using Air=IndependentAir;
using Step=Air::PressureStep;
void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Pressure reuse failure at line "+std::to_string(here.line()));
}
Air::Policy policy() {
    auto p=Air::series();
    p.reusePressure=.001;
    return p;
}
Step advance(Air &a,Air::Policy p) {
    Air::Profile work;
    a.step(p,&work);
    if(work.pressureStep==Step::reused)
        check(!work.pressureRows && !work.pressureFaces && work.pressureBudget && work.faceBudget);
    else check(work.pressureRows==work.pressureBudget && work.pressureFaces==work.faceBudget);
    return work.pressureStep;
}
constexpr Vec fire{1.25,.25,1.25};
void lifecycle() {
    auto p=policy();
    p.maxPressureAge=1;
    Air a(4,4);
    a.step(p);
    check(!a.stats().pressureBytes && !a.stats().air.cells);
    a.burners().push_back(FuelCharge{}.burner(fire,.5,1e-6));
    check(advance(a,p)==Step::cold && a.stats().pressureBytes>0);
    check(advance(a,p)==Step::reused);
    check(advance(a,p)==Step::expired);
    auto saved=a.save();
    auto restored=Air::load(saved),copy=a;
    a.discardPressure();
    check(a.save()==saved && !a.stats().pressureBytes && !restored.stats().pressureBytes);
    check(copy.stats().pressureBytes && advance(copy,p)==Step::reused);
    check(advance(a,p)==Step::cold && advance(restored,p)==Step::cold && a.save()==restored.save());
    auto event=[&](Step expected) {
        auto fresh=a;
        auto off=p;
        off.reusePressure=0;
        check(advance(fresh,off)==Step::off && !fresh.stats().pressureBytes);
        check(advance(a,p)==expected && a.save()==fresh.save());
    };
    p.wind=.3;event(Step::forcing);
    p.wind=-.3;event(Step::forcing);
    a.burners()[0].on=false;event(Step::forcing);
    a.burners()[0].on=true;event(Step::forcing);
    a.burners()[0].model.watts*=2;event(Step::forcing);
    Scene wall;
    gridBox(wall,{{1./2-1./32,0,1},{1./2+1./32,1,2}},1,0);
    p.panels=Air::panels(4,4,wall);
    event(Step::topology);
    p.panels.reset();event(Step::topology);
    p.reusePressure=1e-12;
    event(Step::drift);
    auto before=a.save();
    auto invalid=[&](Air::Policy bad) {
        try {a.step(bad);check(false);} catch(const std::invalid_argument &) {}
        check(a.save()==before && a.stats().pressureBytes);
    };
    auto bad=p;bad.pressureTolerance=.001;invalid(bad);
    bad=p;bad.maxPressureAge=9;invalid(bad);
    bad=p;bad.reusePressure=.002;invalid(bad);
}
// Compare each step to a full solve from the same starting inventories.
// In this gentle case the donor cap is inactive, and internal face
// conductance is at most 12 times area (minimum centre distance 0.5 m).
void bound() {
    Air a(4,4);
    a.burners().push_back(FuelCharge{}.burner(fire,.5,.0001));
    auto p=policy();
    p.reusePressure=.0001;
    int hits=0;
    bool changed=false;
    auto observed=a;
    for(int i=0;i<600;++i) {
        auto fresh=a;
        Air::Flow x,y;
        Air::Profile work;
        BoundaryHeat heat;
        auto initial=a.exports();
        fresh.step(Air::series(),nullptr,&x);
        a.step(p,&work,&y,&heat);
        observed.step(p);
        check(std::abs(a.exports().joules-initial.joules-heat.total())<1e-7);
        check(a.production()==fresh.production() && std::abs(a.residual().joules)<1e-6);
        if(work.pressureStep!=Step::reused) {
            check(x==y && a.save()==fresh.save());
            continue;
        }
        ++hits;
        auto u=x.faces(),v=y.faces();
        check(u.size()==v.size() && !u.empty());
        for(size_t j=0;j<u.size();++j) {
            double delta=std::abs(u[j].rate-v[j].rate);
            check(delta<=24*u[j].area*p.reusePressure+1e-12);
            changed|=delta>1e-10;
        }
    }
    check(hits>0 && changed && a.save()==observed.save());
}
void receivers(bool regional) {
    constexpr Box panel{{1,0,2-1./32},{2,1,2+1./32}};
    Scene s;
    gridBox(s,panel,1,0);
    auto p=policy();
    if(regional) {
        p.reusePressure=0;
        p.regionalPressure=.001;
        p.forcing=Air::Forcing::prepared;
    }
    p.panels=Air::panels(4,4,s);
    auto owner=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,1,Rigid{},
        std::vector<ThermalMaterial>{{panel,600,1600,.15,52}},12);
    AirMaterials wood(p.panels,{{owner,true}});
    Air a(4,4);
    a.burners().push_back(FuelCharge{}.burner(fire,.5,.00005));
    int hits=0;
    for(int i=0;i<400;++i) {
        double fuel=a.burners().front().fuel,heat=wood.stored();
        auto old=a.production();
        Air::Profile work;
        a.step(p,&work,nullptr,nullptr,&wood);
        if(work.pressureStep==Step::reused || work.retained) {
            ++hits;
            check(a.production().smoke>old.smoke && a.production().oxygen<old.oxygen);
            check(fuel>a.burners().front().fuel && heat>wood.stored());
        }
        check(std::abs(heat-wood.stored()-wood.last().net())<1e-7);
        check(std::abs(a.residual().joules)<1e-6 && std::abs(a.residual().smoke)<1e-8);
    }
    check(hits>0);
    // A stiff film fails after preparing pressure. Neither the cache nor
    // previously published observations should advance with the failed step.
    auto copper=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,2,Rigid{},
        std::vector<ThermalMaterial>{{panel,8960,385,400,52}},12);
    AirMaterials stiff(p.panels,{{copper,true}},1e9);
    auto saved=a.save();
    auto untouched=a;
    Air::Profile out;
    out.pressureRows=42;
    auto other=p;other.wind=.5;
    try {a.step(other,&out,nullptr,nullptr,&stiff);check(false);} catch(const std::invalid_argument &) {}
    check(out.pressureRows==42 && stiff.slots()[0].owner==copper && a.save()==saved);
    if(regional) check(a.pressureAt(fire)==untouched.pressureAt(fire));
    auto same=wood;
    Air::Profile x,y;
    a.step(p,&x,nullptr,nullptr,&wood);
    untouched.step(p,&y,nullptr,nullptr,&same);
    check(x.pressureStep==y.pressureStep && a.save()==untouched.save() && wood.stored()==same.stored());
}
}
int main() {
    lifecycle();
    bound();
    receivers(false);
    receivers(true);
}
