#pragma once
#include "spill.hpp"
#include <algorithm>
#include <cmath>

// Shared by the one-dimensional reference channel and both horizontal
// directions on resolved terrain. Arguments are normal to the face.
namespace spatial::shallow {
inline constexpr double g=SpillField::gravity;
inline double pressure(double h) {return .5*g*h*h;} // depth-integrated per unit density
struct Flux {
    double q,left,right; // m²/s, m³/s² applied at either side
};

// Hydrostatic reconstruction at a step plus a local Lax-Friedrichs flux.
// Subtract each cell's own still pressure on both faces. Those terms
// cancel over the cell, leaving exactly zero force at a level surface.
inline Flux interfaceFlux(double ha,double hb,double u,double v,double bedStep,double open) {
    double a=std::max(0.,ha-std::max(0.,bedStep));
    double b=std::max(0.,hb+std::min(0.,bedStep));
    // A dry crest has no transmitting section. Water below it still
    // strikes the exposed riser, as at a closed gate.
    if(!a && !b) open=0;
    // Split the Lax-Friedrichs flux into one-way contributions. At a
    // receding wet edge the wave speed can be smaller than one ulp of
    // the velocity. Cancel opposing velocities before adding that wave,
    // and use the same discharge for mass and advected momentum.
    double ca=std::sqrt(g*a),cb=std::sqrt(g*b);
    double forward=.5*a*std::max((std::abs(u)+u)+ca,(std::abs(v)+u)+cb);
    double reverse=.5*b*std::max((std::abs(u)-v)+ca,(std::abs(v)-v)+cb);
    double q=forward-reverse;
    double advected=forward*u-reverse*v;
    double head=.25*g*(b-a)*(b+a);
    // Reflect against blocked width using a ghost with opposite velocity.
    double left=ha*u*(u+std::abs(u)+std::sqrt(g*ha));
    double right=hb*v*(v-std::abs(v)-std::sqrt(g*hb));
    return {open*q,open*(advected+head)+(1-open)*left,
                   open*(advected-head)+(1-open)*right};
}
} // namespace spatial::shallow
