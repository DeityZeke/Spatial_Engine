#include "waterwheel.hpp"
#include <random>
#include <source_location>
#include <string>

using namespace spatial;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("wheel line "+std::to_string(loc.line()));
}
void reject(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}
void controlled() {
    // Fully submerged and balanced. Independent falling-head integral.
    SluiceSetup s;
    s.travel=.1;
    Waterwheel a(Sluice(s,{20},.1));
    auto b=a;
    b.swap();
    auto locked=a;
    locked.resist(0,200);
    double first=0;
    for(int j=1;j<=120;++j) {
        auto q=a.advance(),r=b.advance(),k=locked.advance();
        if(j==1) first=q.torque;
        double root=std::sqrt(.6)-.62*.25*.1*std::sqrt(2*9.81)*j/60;
        double kg=500*(.6-root*root);
        check(std::abs(a.gate().water(1).kg-200-kg)<1e-8);
        check(std::abs(a.gate().ledger().headLossJ-9.81*kg*(.6-kg/1000))<1e-8);
        check(a.speed()==-b.speed() && q.kg==-r.kg && q.shaftJ==r.shaftJ);
        check(q.shaftJ<=.34*q.headJ+1e-9);
        check(!locked.speed() && !locked.shaftWork() && k.torque>0 && k.kg==q.kg);
        check(a.residual()<1e-8 && a.flowLoss()>=0);
    }
    check(first>0 && a.speed()>0 && a.shaftWork()>0);
    // A stalled rotor sees momentum flux times moment arm.
    auto fixed=Waterwheel(Sluice(s,{20},.1));
    fixed.resist(200,0);
    auto trial=fixed.advance(1./240);
    check(std::abs(trial.torque-.68*.38*trial.kg*240*std::sqrt(2*trial.headJ/trial.kg))<1e-8);
    check(!fixed.delivery());
    fixed.resist(0,0);
    fixed.advance();
    check(fixed.speed()>0);
    a.swap();
    check(a.advance().shaftJ<0 && a.returned()>0);
    a.advance(1);
    check(a.speed()<0);
    Waterwheel dry(Sluice({{},{}} ,{20},.1));
    check(!dry.advance(1).kg && !dry.speed() && dry.resting());
}
void feedback() {
    SluiceSetup s;
    s.travel=.14;s.width=.15;
    Waterwheel a(Sluice(s,{32}),{},true,Winch{20,20});
    auto locked=a;
    locked.resist(0,70);
    check(!locked.advance(.5).kg && locked.resting());
    bool back=false,drive=false;
    for(int i=0;i<600;++i) {
        if(i==90) {
            check(a.gate().lift()>0 && a.gate().lift()<s.travel && back);
            a.configure({20}); // remove the opening bias under live flow
        }
        auto q=a.advance();
        back|=q.shaftJ<0;
        drive|=q.shaftJ>0;
        check(a.angle()==-a.train().angle() && a.kinetic()==a.train().kinetic());
        check(a.residual()<1e-7 && a.flowLoss()>=0);
    }
    check(back && drive);
    auto before=a.checkpoint();
    reject([&]{a.configure({32,50});});
    reject([&]{a.resist(1,1);});
    reject([&]{a.advance(-1);});
    reject([&]{a.configure({-2});});
    check(before==a.checkpoint());
    before.back()^=1;
    reject([&]{Waterwheel::restore(before);});
    reject([]{Waterwheel bad(Sluice{},PaddleRotor{.4,1,2});});
    std::mt19937 random(521);
    for(int i=0;i<2400;++i) {
        if(i%43==0) a.configure({double(10+random()%41)});
        if(i%59==0) a.swap();
        if(i%89==0) a.resist(0,random()%2?70:0);
        auto b=Waterwheel::restore(a.checkpoint());
        a.advance();
        b.advance();
        check(a.checkpoint()==b.checkpoint());
        check(std::abs(a.gate().water(0).kg+a.gate().water(1).kg-1000)<1e-8);
    }
}
}
int main() {controlled();feedback();}
