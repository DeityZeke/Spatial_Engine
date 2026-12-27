#include "gear_train.hpp"
#include <iostream>
#include <numbers>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
#define check(x) do {if(!(x)) throw std::runtime_error("train check failed at "+std::to_string(__LINE__));} while(false)
void near(double a,double b,double eps=1e-9) {
    if(!(std::abs(a-b)<eps)) {
        std::cerr<<a<<" expected "<<b<<std::endl;
        throw std::runtime_error("train discrepancy");
    }
}
template<class F> void rejects(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    throw std::runtime_error("accepted invalid operation");
}
void independent() {
    // No gear metadata. Two simultaneous constraints, one separating row.
    std::array<RotorLimit,3> limits{{{{-1,-1,0},0},{{0,1,1},0},{{1,0,1},0}}};
    auto s=solveRotors({1,2,4},{7,0,0},limits,0);
    near(s.speed.x,1);near(s.speed.y,-1);near(s.speed.z,1);
    near(s.impulse[0],6);near(s.impulse[1],4);near(s.impulse[2],0);
    auto loaded=solveRotors({1,2,4},{7,0,0},limits,2);
    near(loaded.speed.x,5./7);near(loaded.speed.y,-5./7);near(loaded.speed.z,5./7);
    near(loaded.resistance,-2);
    auto stalled=solveRotors({1,2,4},{7,0,0},limits,9);
    near(length(stalled.speed),0);near(stalled.resistance,-7);
    limits[0].minimumSpeed=-8;
    auto free=solveRotors({1,2,4},{7,0,0},limits,0);
    near(free.speed.x,7);near(free.speed.y,0);near(free.speed.z,0);
    // Unequal measured arms. Construct opening momenta by subtracting
    // known impulses from the intended final momenta.
    limits[0]={{-3,-2,0},0};
    limits[1]={{0,.5,1.5},0};
    auto p=Vec{2,-6,4}-limits[0].arms-limits[1].arms*3;
    auto result=solveRotors({1,2,4},p,limits,0);
    near(length(result.speed-Vec{2,-3,1}),0);
    near(result.impulse[0],1);near(result.impulse[1],3);
    std::reverse(limits.begin(),limits.end());
    auto other=solveRotors({1,2,4},p,limits,0);
    check(other.speed==result.speed);
    near(other.impulse[2],1);
    rejects([&]{solveRotors({1,0,1},p,limits,1);});
    limits[0].arms={};
    rejects([&]{solveRotors({1,2,4},p,limits,1);});
}
TrainRig fixture(unsigned n) {
    auto gear=[](unsigned id,unsigned teeth,double x) {
        Mount mount{id,{{x,0,0}},1,1,1,.025,7870,{{{2,-.39,.07},{3,.39,.07}}}};
        return Gear{mount,4,1,teeth,.025,0,.04,7870};
    };
    return {{gear(1,18,-.0125*(18+n)),gear(2,n,0),gear(3,18,.0125*(n+18))},{},.09};
}
void trial(unsigned n,bool adaptive) {
    auto r=fixture(n);
    GearTrain train(r);
    train.setAdaptive(adaptive);
    auto reversed=train;
    auto inertia=train.inertias();
    double ratio=18./n;
    double reflected=inertia.x+ratio*ratio*inertia.y+inertia.z;
    auto initial=train.accepted().angle;
    unsigned simultaneous=0;
    constexpr double tick=1./60;
    TrainInputs load{6,2,0};
    for(int i=0;i<180;++i) {
        auto old=train.accepted();
        train.advance(load,tick);
        reversed.advance(load,tick,true);
        auto m=train.accepted();
        auto q=train.last();
        check(train.checkpoint()==reversed.checkpoint());
        near(inertia.y*(m.speed.y-old.speed.y),q.middleA+q.middleC);
        near(m.residual(inertia),0,1e-7);
        auto angle=m.angle-initial;
        near(angle.y,-ratio*angle.x,.01);
        near(angle.z,-angle.y/ratio,.01);
        simultaneous+=q.coupled;
    }
    check(simultaneous>0);
    auto p=train.accepted();
    near(p.angle.x,.5*4*9/reflected,.05*std::abs(p.angle.x));
    near(p.useful,2*(p.angle.z-initial.z),.0001);
    auto bytes=train.checkpoint();
    auto replay=GearTrain::restore(r,bytes);
    rejects([&]{train.advance({5,-1,0},tick);});
    check(train.checkpoint()==bytes);
    for(int i=0;i<160;++i) {
        TrainInputs brake{6,0,20};
        train.advance(brake,tick);
        replay.advance(brake,tick);
        check(train.checkpoint()==replay.checkpoint());
    }
    check(train.accepted().speed==Vec{} && train.accepted().brakeHeat>0);
    train.advance({-6,0,0},.4);
    check(train.accepted().speed.z<0);
    check(train.insert(false));
    auto coast=train.accepted().speed.z;
    train.advance({6,0,0},.3);
    near(train.accepted().speed.z,coast);
    check(!train.last().mesh[1].tested && !train.last().middleC);
    train.stop();
    check(train.insert(true));
    near(train.accepted().residual(inertia),0,1e-7);
    bytes[24]^=1;
    rejects([&]{GearTrain::restore(r,bytes);});
}
}
int main() {
    independent();
    for(auto n:{18,22,27}) for(bool retain:{false,true}) trial(n,retain);
    auto bad=fixture(22);
    bad.gears[2].mount.id=bad.gears[0].mount.id;
    rejects([&]{GearTrain t(bad);});
}
