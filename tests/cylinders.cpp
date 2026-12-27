#include "cylinder_contact.hpp"
#include <numbers>
using namespace spatial;
using namespace spatial::mechanics;

namespace {
void check(bool ok) {if(!ok) throw std::runtime_error("cylinder control failed");}
void near(double a,double b) {check(std::abs(a-b)<1e-10);}
void reject(auto f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
}
int main() {
    // Two tangent masses, each one kilogram, offset on opposite sides of
    // the bearings. Equal normal arms imply equal and opposite speeds.
    constexpr double r=.025,density=1/(std::numbers::pi*r*r*.1);
    Spindle a{{0,0,0},{{{0,.1,0},r,.1,density}}};
    Spindle b{{2*r,.2,0},{{{0,-.1,0},r,.1,density}}};
    constexpr double inertia=.01+.5*r*r,h=.0001;
    RotaryDrive drive{{-1,0,0}};
    CylinderRig rig({a,b});
    near(rig.inertias().x,inertia);
    rig.advance(drive,h);
    auto s=rig.accepted();
    near(s.speed.x,-.5*h/inertia);
    near(s.speed.z,.5*h/inertia);
    near(rig.last().reaction.x,h*.5);
    near(rig.last().reaction.z,h*.5);
    near(s.residual(rig.inertias()),0);
    // Reverse sign at rest. Opposing bodies cannot pull each other.
    CylinderRig free({a,b});
    free.advance({{1,0,0}},h);
    near(free.accepted().speed.x,h/inertia);
    near(free.accepted().speed.z,0);
    check(!free.last().pushes);
    CylinderRig held({a,b});
    held.advance({{-1,0,0},0,0,2},.01);
    near(length(held.accepted().speed),0);
    check(held.last().pushes);
    auto apart=b;
    apart.origin.z=.1;
    CylinderRig separated({a,apart});
    separated.advance(drive,h);
    near(separated.accepted().speed.z,0);
    check(!separated.last().touches);
    // Contact discovery must also find nonadjacent list entries.
    auto distant=a;
    distant.origin.x=2;
    CylinderRig triple({a,distant,b});
    triple.advance(drive,h);
    near(triple.accepted().speed.z,s.speed.z);
    near(triple.accepted().speed.y,0);
    auto data=rig.checkpoint();
    check(!rig.reposition(std::array{a.origin,Vec{-.2,.2,0}})); // free endpoint, blocked path
    reject([&]{CylinderRig::restore({a,apart},data);});
    reject([&]{rig.advance({{0,1,0}},.01);});
    reject([&]{rig.advance(drive,.02,1e-8);}); // work limit after partial progress
    check(data==rig.checkpoint());
    rig.stop();
    near(rig.accepted().residual(rig.inertias()),0);
    reject([&]{CylinderRig overlap({a,a});});
    a.parts.push_back(a.parts[0]);
    reject([&]{CylinderRig duplicate({a,b});});
}
