#pragma once
#include "spatial.hpp"

namespace spatial::mechanics {
// A two-sided rectangular sheet in its owner's local frame. The edge
// vectors span the full face. The broad face is sampled once at its centre.
struct Panel {
    Vec centre,span,chord;
    double thickness,density,normalCoefficient;
    double axialInertia() const;
};
struct Air {
    Vec velocity;
    double density;
};
struct PressureLoad {
    Vec force{},moment{}; // world vectors, moment about the frame origin
    double area{},meanSpeed{},relativeLoss{};
};
// Pure observation of a prescribed air provider at one instant. Velocity
// and angular velocity are in world coordinates, SI throughout.
template<class Provider>
PressureLoad surfaceLoad(std::span<const Panel> panels,const Rigid &pose,
                         Vec velocity,Vec omega,Provider &&sample) {
    pose.validate();
    PressureLoad result{};
    for(auto &p:panels) {
        Vec r=pose.direction(p.centre);
        if(!std::isfinite(length(r))) throw std::invalid_argument("invalid panel centre");
        auto air=sample(pose.origin+r);
        Vec normal=pose.direction(cross(p.span,p.chord));
        double area=length(normal);
        if(!(area>0 && std::abs(dot(p.span,p.chord))<area*1e-10 && air.density>=0 && p.normalCoefficient>=0))
            throw std::invalid_argument("invalid surface or air");
        normal=normal*(1/area);
        double speed=dot(air.velocity-velocity-cross(omega,r),normal);
        double pressure=.5*air.density*p.normalCoefficient*speed*std::abs(speed);
        Vec force=normal*(area*pressure);
        result.force=result.force+force;
        result.moment=result.moment+cross(r,force);
        result.relativeLoss+=area*pressure*speed;
        result.area+=area;
        result.meanSpeed+=area*length(air.velocity);
    }
    if(result.area) result.meanSpeed/=result.area;
    if(!std::isfinite(length(result.force)+length(result.moment)+result.relativeLoss+
                      result.area+result.meanSpeed))
        throw std::invalid_argument("invalid pressure load");
    return result;
}
} // namespace spatial::mechanics
