#include "chamber_water.hpp"
#include <source_location>
#include <string>

namespace {
using namespace spatial;
using namespace formations;
using W=ChamberWater;
using C=Chamber;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("chamber water at "+std::to_string(at.line()));
}
void near(double a,double b,double tol=1e-8,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<=tol,at);
}
void balance(const W &w) {
    auto &s=w.state();
    near(s.pools[0].kg+s.pools[1].kg+s.reserve.kg,W::supplyKg);
    near(s.pools[0].joules+s.pools[1].joules+s.reserve.joules,W::energy,.001);
    for(int i=0;i<2;++i)check(s.pools[i].kg>=0 && s.pools[i].kg<=w.limitKg(i));
}
void opening(const BasinSite &base,double kg,bool slope) {
    auto site=base;
    auto w=W::create(site).value();
    check(w.pump(0,kg));
    for(int i=0;i<100;++i)w.advance();
    check(w.asleep() && w.state().pools[1].kg==0);
    check(w.edit(site,C::tool,slope,false));
    near(w.opening().area(),slope?.125:.25);
    near(w.opening().sill(),C::sill);
    double h=w.level(0)-C::sill;
    double halfVoid=slope?.125*h*h:.125*h;
    near(kg,4000*(1+h)+1000*(h>0?halfVoid:0));
    for(int i=0;i<3600;++i)w.advance();
    balance(w);
    if(kg<=4000) {
        check(w.asleep() && w.state().pools[1].kg==0 && w.state().forward==0);
    } else {
        check(w.state().forward>0 && w.asleep());
        near(w.level(0),w.level(1));
        // Volumes have matched submerged channel halves. At equal level
        // their difference only depends on room and shaft footprints.
        near(w.state().pools[0].kg-w.state().pools[1].kg,3750*(w.level(0)-C::room.lo.y));
    }
    auto before=w.state();
    double wet=0;
    for(int i=0;i<2;++i) {
        double d=std::clamp(w.level(i)-C::sill,0.,.5);
        wet+=125*(slope?d*d:d);
    }
    check(w.edit(site,C::tool,false,true));
    near(w.state().displaced,wet);
    check(w.opening().area()==0 && site.scars()==base.scars());
    for(int i=0;i<2;++i) {
        near(w.state().pools[i].kg,before.pools[i].kg,0);
        near(w.state().pools[i].joules,before.pools[i].joules,0);
    }
    check(w.pump(0,-1000));
    for(int i=0;i<100;++i)w.advance();
    check(w.state().pools[1].kg==before.pools[1].kg);
    balance(w);
}
void transactions(const BasinSite &base) {
    auto site=base;
    auto w=W::create(site).value();
    check(w.edit(site,C::tool,false,false));
    check(w.pump(0,8500));
    check(w.state().pools[0].kg==8062.5);
    check(w.pump(1,700));
    check(w.level(1)>w.level(0) && w.discharge()==0);
    auto full=w.checkpoint();
    w.advance();
    check(w.asleep() && w.state().reverse==0);
    w=W::restore(site,full);
    check(w.discharge()==0);
    check(w.pump(1,-700) && w.discharge()>0);
    auto bytes=site.checkpoint(),water=w.checkpoint();
    check(!w.edit(site,C::tool,false,true));
    check(site.checkpoint()==bytes && w.checkpoint()==water);
    check(w.pump(0,-62.5) && w.edit(site,C::tool,false,true));
    near(w.state().displaced,62.5);
    check(w.state().pools[0].kg==8000);
    check(w.pump(0,-8000) && w.pump(1,450));
    check(w.edit(site,C::tool,true,false));
    for(int i=0;i<300;++i)w.advance();
    check(w.state().reverse>0 && w.state().forward==0);
    check(w.edit(site,W::lower,false,false));
    near(w.opening().sill(),C::sill-.75);
    near(w.opening().area(),.375);
    check(w.edit(site,W::lower,false,true));
    near(w.opening().sill(),C::sill);
    balance(w);
    auto other=base;
    check(other.carve(other.generation(),C::tool));
    auto fork=base;
    auto branch=W::create(fork).value();
    check(branch.edit(fork,C::tool,true,false) && fork.generation()==other.generation());
    check(!branch.current(other) && !branch.edit(other,C::tool,false,true));
    auto unrelated=Outcrop::cell({-109,-9.4,628.2},.5);
    check(branch.edit(fork,unrelated,false,false));
    check(branch.current(fork) && branch.opening().area()==.125);
    auto protectedBox=Outcrop::cell(C::inside,.5);
    check(!branch.edit(fork,protectedBox,false,false));
    check(fork.mend(fork.generation()) && !branch.current(fork));
    check(!branch.edit(fork,C::tool,false,false));
    check(branch.requalify(fork));
    auto state=branch.checkpoint();
    state.back()^=1;
    try {W::restore(fork,state);check(false);}catch(const std::invalid_argument &) {}
    auto incomplete=base;
    check(incomplete.carve(incomplete.generation(),Outcrop::cell({-103.9,-9.,630.2},.5)));
    check(!W::create(incomplete));
}
}
int main() {
    BasinSite base(Geology{});
    check(!W::create(base));
    check(C::prepare(base));
    for(bool slope:{false,true})for(double kg:{3750.,4000.,5000.})opening(base,kg,slope);
    transactions(base);
}
