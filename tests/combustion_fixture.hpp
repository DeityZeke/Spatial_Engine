#pragma once
#include "condensed_air.hpp"

// Shared physical fixture for the numerical checks and replay. No authored
// room or connectivity data reaches either atmosphere.
namespace hearth_fixture {
using namespace spatial;
constexpr Box world{{0,0,0},{6,4,6}};
constexpr Vec source{3.25,.25,3.25},inlet{2,.25,3.25},flue{3.25,2.5,3.25};
constexpr double dt=AirField::dt,rate=4.5/3600;
inline Scene structure(double opening,bool capped,bool mesh=false) {
    Scene scene;
    constexpr double t=1./32;
    auto slab=[&](Box b) {
        unsigned id=unsigned(scene.items.size()+1);
        if(mesh) meshBox(scene,b,id,0);
        else gridBox(scene,b,id,0);
    };
    // 1.5 x 1.5 x 1 m box, with the world floor as its sixth side.
    for(double z:{2.5,3.5}) slab({{2,0,z-t},{3.5,1.5,z+t}});
    slab({{3.5-t,0,2.5},{3.5+t,1.5,3.5}});
    slab({{2-t,.5,2.5},{2+t,1.5,3.5}});
    slab({{2-t,0,2.5},{2+t,.5,3.5-.5*opening}});
    slab({{2,1.5-t,2.5},{3,1.5+t,3.5}});
    slab({{3,1.5-t,2.5},{3.5,1.5+t,3}});
    for(double x:{3.,3.5}) slab({{x-t,1.5,3},{x+t,2.5,3.5}});
    for(double z:{3.,3.5}) slab({{3,1.5,z-t},{3.5,2.5,z+t}});
    if(capped) slab({{3,2.5-t,3},{3.5,2.5+t,3.5}});
    return scene;
}
inline auto room(double opening,bool capped,bool mesh=false) {
    return IndependentAir::panels(6,4,structure(opening,capped,mesh));
}
}
