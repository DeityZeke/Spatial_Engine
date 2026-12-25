#include "condensed_air.hpp"
#include "fuel.hpp"
#include "pressure.hpp"
#include <source_location>
using namespace spatial;
using Air=IndependentAir;
namespace {
void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Regional pressure failure at line "+std::to_string(here.line()));
}
Air::Policy regional(double tolerance=0) {
    auto p=Air::series();
    p.regionalPressure=tolerance;
    return p;
}
Burner fire(Vec p,double kgPerHour=4.5) {
    return FuelCharge{}.burner(p,1,kgPerHour/3600);
}
void exact(Air::Forcing forcing) {
    Air a(32,10);
    a.burners()={fire({7.75,7.75,7.75}),fire({23.25,.25,7.75})};
    auto b=a;
    auto p=regional();
    p.forcing=forcing;
    size_t saved=0,woken=0;
    for(int i=0;i<180;++i) {
        if(i==8 || i==33 || i==86) {
            Scene s;
            for(double x:{8.,24.}) if(i!=86 || x==24)
                gridBox(s,{{x-1./32,7,7},{x+1./32,9,i==33?8.75:9.}},int(x),0);
            p.panels=Air::panels(32,10,s);
        }
        if(i==60) p.wind=.6;
        if(i==65) p.wind=-.6;
        if(i==69) p.wind=0;
        if(i==96) p.panels.reset();
        if(i==120) a.burners()[0].position={3.75,1.25,3.25};
        b.burners()=a.burners();
        auto full=p;full.regionalPressure.reset();full.forcing=Air::Forcing::original;
        Air::Profile work;
        Air::Flow x,y;
        a.step(p,&work,&x);
        b.step(full,nullptr,&y);
        check(x==y && a.inventory()==b.inventory() && a.exports()==b.exports());
        check(work.seeded+work.wakeups+work.retained==work.patches && work.pressureRows<=work.pressureBudget);
        woken+=work.wakeups;
        saved+=work.pressureBudget-work.pressureRows;
        if(i%18==0) check(a.save()==b.save());
        if(i==98) a=Air::load(a.save());
        if(i==142) a.discardPressure();
    }
    check(saved && woken && a.save()==b.save());
}
void isolation() {
    Vec far{448.25,.25,96.25},near{64.25,.25,96.25};
    Air a(512,6);
    a.burners().push_back(fire(far,.0001));
    auto p=regional(.0001);
    a.step(p);
    auto first=a;
    auto id=first.pressureAt(far);
    check(id);
    a.burners().push_back(fire(near));
    Air::Profile work;
    a.step(p,&work);
    check(work.relinked && work.retained && id==a.pressureAt(far));
    auto previous=a;
    a.step(p,&work);
    check(work.seeded && work.retained && work.inspected<a.stats().air.cells);
    check(a.pressureAt(near)!=previous.pressureAt(near) && id==a.pressureAt(far));
    Scene s;
    gridBox(s,{{64-1./32,0,96},{64+1./32,1,97}},1,0);
    p.panels=Air::panels(512,6,s);
    a.step(p,&work);
    check(id==a.pressureAt(far) && work.relinked);
    auto before=a.save();
    auto invalid=p;invalid.reusePressure=.0001;
    try {a.step(invalid);check(false);} catch(const std::invalid_argument &) {}
    check(a.save()==before && id==a.pressureAt(far));
    auto cold=Air::load(before);
    a.discardPressure();
    check(!a.stats().pressureBytes && a.save()==before && first.pressureAt(far)==id);
    cold.step(p);a.step(p);
    check(a.save()==cold.save());
}
void barrier() {
    Scene s;
    gridBox(s,{{8-1./32,0,0},{8+1./32,4,16}},1,0);
    auto p=regional();
    p.panels=Air::panels(16,4,s);
    p.forcing=Air::Forcing::prepared;
    Air a(16,4,true);
    a.burners().push_back(fire({7.75,.25,3.25}));
    a.step(p);
    auto held=a;
    Vec point{8.25,.25,3.25};
    check(held.pressureAt(point) && a.stats().coefficientBytes);
    for(int i=0;i<35;++i) {
        a.step(p);
        check(a.pressureAt(point)==held.pressureAt(point) && a.at(point).degrees==12);
    }
    // An open face reconnects the two patches immediately.
    p.panels.reset();
    a.step(p);
    check(a.pressureAt(point)!=held.pressureAt(point) && a.at(point).degrees>12);
    auto before=a.save();
    auto bad=p;bad.sweeps=4;
    try {a.step(bad);check(false);} catch(const std::invalid_argument &) {}
    check(a.save()==before);
}
void approximation() {
    Air a(16,6);
    a.burners()={fire({7.75,.25,7.75}),fire({8.25,.25,8.25})};
    size_t reused=0;
    for(int i=0;i<400;++i) {
        auto p=regional(i<200?.001:.0001);
        if(i==103) a.burners()[0].on=false;
        if(i==226) a.burners()[1].position={2.25,.25,2.25};
        auto fresh=a;
        Air::Profile work;
        Air::Flow x,y;
        a.step(p,&work,&x);
        fresh.step(Air::series(),nullptr,&y);
        reused+=work.retained;
        auto u=x.faces(),v=y.faces();
        check(u.size()==v.size());
        for(size_t j=0;j<u.size();++j)
            check(std::abs(u[j].rate-v[j].rate)<=24*u[j].area*(*p.regionalPressure)+1e-12);
        auto r=a.residual();
        check(std::abs(r.joules)<1e-5 && std::abs(r.oxygen)<1e-7 && std::abs(r.smoke)<1e-7);
    }
    check(reused>0);
}
}
int main() {
    for(auto mode:{Air::Forcing::original,Air::Forcing::vertical,Air::Forcing::prepared}) exact(mode);
    isolation();
    barrier();
    approximation();
}
