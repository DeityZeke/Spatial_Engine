#include "bearing_pair.hpp"
#include <numbers>
using namespace spatial;
using namespace spatial::mechanics;
namespace {
void check(bool pass) {if(!pass) throw std::runtime_error("nested bearing control failed");}
void near(double a,double b) {check(std::abs(a-b)<1e-10);}
void reject(auto test) {
    try {test();} catch(const std::invalid_argument &) {return;}
    check(false);
}
}
int main() {
    BearingGeometry g;
    g.carrierInertia=1;
    g.childInertia=1;
    g.carrier.push_back({{0,0,-2},{0,1,0},{0,0,1},.02,50,1});
    BearingPair single(g);
    double inertia=1+4+(1+.02*.02)/12;
    near(single.carrierInertia(),inertia);
    auto wind=[](Vec p){
        near(p.z,-2);
        return Air{{-4,0,0},1};
    };
    near(single.loads(wind).carrier,16);
    single.advance(wind,.01,0,0);
    near(single.accepted().carrier.speed,.16/inertia);
    near(single.accepted().carrier.radians,.0008/inertia);
    near(single.accepted().carrier.residual(inertia),0);

    // Four 1 kg radial sheets facing tangentially at radius 1, offset
    // 1 m along the child axis. Distinct panel speeds in still air.
    g.carrier.clear();
    for(Vec d:{Vec{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}})
        g.child.push_back({d+Vec{0,0,1},d,{0,0,1},.02,50,1});
    BearingPair rest(g);
    double spin=4*(1+(1+.02*.02)/12);
    near(rest.childInertia(),1+spin);
    near(rest.carrierInertia(),1+spin*.5+4*(1+1./12));
    BearingState start;
    start.carrier.speed=2; start.carrier.supplied=2*rest.carrierInertia();
    start.child.speed=3; start.child.supplied=4.5*rest.childInertia();
    BearingPair moving(g,start);
    auto calm=[](Vec){return Air{{},2};};
    // 3,3,1,5 m/s. Drag opposes both rotations. Power = -180 W.
    auto q=moving.loads(calm);
    near(q.childOnCarrier,-24);
    near(q.spin,-44);
    near(q.childOnCarrier*2+q.spin*3,-(27+27+1+125));
    g.base=Rigid::rotation({1,0,0},.39,{3,1,-7});
    start.carrier.radians=.37;
    start.child.radians=std::numbers::pi/2;
    BearingPair rotated(g,start);
    int samples=0;
    auto r=rotated.loads([&](Vec p){
        if(!samples++) near(length(g.base.localPoint(p)-Vec{std::sin(.37),1,std::cos(.37)}),0);
        return calm(p);
    });
    check(samples==4);
    near(r.spin,q.spin);
    near(r.childOnCarrier,q.childOnCarrier);
    reject([&]{moving.advance(calm,.01,0,-1);});
    reject([&]{moving.advance(calm,.01,0,0,true);});
    reject([&]{moving.advance([](Vec){return Air{{},-1};},.01,0,0);});
    near(moving.accepted().time,0);
    near(moving.accepted().carrier.speed,2);
    near(moving.accepted().child.speed,3);
    moving.stop();
    moving.advance(calm,.01,0,0,true);
    near(moving.accepted().carrier.speed,0);
    check(moving.accepted().child.speed>0 && moving.accepted().child.speed<3);
    moving.stop(true);
    near(moving.accepted().carrier.residual(rest.carrierInertia()),0);
    near(moving.accepted().child.residual(rest.childInertia()),0);
    g.child.pop_back();
    reject([&]{BearingPair bad(g);});
}
