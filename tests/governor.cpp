#include "waterwheel.hpp"
#include <source_location>
#include <string>
using namespace spatial;
namespace {
void check(bool b,std::source_location loc=std::source_location::current()) {
    if(!b) throw std::runtime_error("governor "+std::to_string(loc.line()));
}
template<class Fn> void reject(Fn f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Waterwheel rig(unsigned delay,bool reverse=false) {
    SluiceSetup s;
    s.area=1.5;s.width=.15;s.travel=.14;s.grip=.032;s.slide=.025;
    s.left={1200,1200*4180*15}; s.right={300,300*4180*15};
    if(reverse) std::swap(s.left,s.right);
    Waterwheel w(Sluice(s,{22},.14),{},false,Winch{20,20},{delay},Flyweights{12});
    w.resist(9,0);
    return w;
}
void history(unsigned delay) {
    auto a=rig(delay),reverse=rig(delay,true),fast=rig(delay),fixed=rig(delay);
    fixed.obstruct(true);
    auto &g=a.gate();
    double start=g.energy(),minimum=.14,maxDifference=0;
    bool back=false,closing=false;
    for(unsigned i=0;i<12*240;++i) {
        if(i==700 || i==1100)
            for(auto w:{&a,&reverse,&fast}) w->resist(9,i==700?70:0);
        double prevL=a.inertia()*a.speed(),oldI=a.inertia(),oldWork=a.governorWork();
        auto q=a.advance(1./240);
        reverse.advance(1./240);
        fast.advance(1./240,JetSolve::linear);
        fixed.advance(1./240);
        check(a.speed()==-reverse.speed() && g.lift()==reverse.gate().lift());
        check(fixed.gate().lift()==.14 && !fixed.governorWork());
        maxDifference=std::max(maxDifference,std::abs(a.angle()-fast.angle()));
        minimum=std::min(minimum,g.lift());
        if(i==699) check(a.delivery()>0 && a.angle()>6.284);
        if(i==1099) check(!a.speed());
        if(i<delay) check(!q.shaftJ && !a.speed() && g.lift()==.14);
        // The radial step has no external axial impulse. Recover its exact
        // work independently from momentum before applying jet and load.
        double work=.5*prevL*prevL*(1/oldI-1/a.inertia());
        check(std::abs(work-(a.governorWork()-oldWork))<1e-9);
        closing|=work>1e-6;
        back|=work< -1e-6;
        // No external actuator here. Sum all physical energy stores,
        // excluding the two internal transfers across rack and governor.
        double x=.14-g.lift();
        double stored=.5*(a.tank(0).kg*a.tank(0).kg+a.tank(1).kg*a.tank(1).kg)/1500*9.81+
            (20*g.lift()+22*x)*9.81+.5*(42+6+12)*g.speed()*g.speed()+
            .5*850*x*x+a.kinetic()+a.storedInRace();
        double sink=a.flowLoss()+g.ledger().stopJ+g.ledger().frictionJ+a.mechanicalLoss()+a.delivery();
        check(std::abs(start-stored-sink)<1e-7);
        check(q.shaftJ<=.34*q.headJ+1e-9);
        if(i%41==0) {
            auto b=Waterwheel::restore(a.checkpoint()),c=a;
            b.advance(); c.advance();
            check(b.checkpoint()==c.checkpoint());
        }
    }
    check(maxDifference<1e-6 && closing && back && minimum<.11);
}
}
int main() {
    for(unsigned slots:{0,60,180,360}) history(slots);
    auto w=rig(180);
    w.advance(1);
    w.obstruct(true);
    auto copy=Waterwheel::restore(w.checkpoint());
    check(copy.obstructed());
    copy.advance();
    w.advance();
    check(w.checkpoint()==copy.checkpoint());
    auto saved=w.checkpoint();
    reject([&]{w.advance(.001);});
    reject([&]{w.resist(-1,0);});
    check(saved==w.checkpoint());
    reject([]{Waterwheel bad(Sluice{}, {},false,{}, {},Flyweights{12});});
    reject([]{Waterwheel bad(Sluice({},{},.3),{},true,{},{},Flyweights{12});});
    reject([]{Waterwheel bad(Sluice({},{},.3),{},false,{},{},Flyweights{-2});});
    auto shut=rig(0);
    shut.configure({22,-250});
    for(int i=0;i<12;++i) shut.advance(1);
    check(shut.resting() && !shut.advance().intervals);
    shut.configure({22});
    check(!shut.resting() && shut.advance().kg>0);
}
