#pragma once
#include "surface_force.hpp"

namespace spatial::mechanics {
// Intersecting axes. The carrier rotates about base Y. The child rotates
// about carrier Z. Both panel sets use the intersection as their origin.
struct BearingGeometry {
    Rigid base{};
    std::vector<Panel> carrier,child;
    // Inertias of the bare fixtures, excluding all panels. Include the
    // transverse inertia of the bare child in carrierInertia.
    double carrierInertia{},childInertia{};
};
struct BearingAxis {
    double radians{},speed{},supplied{},returned{},heat{};
    double residual(double inertia) const {
        return supplied-returned-heat-.5*inertia*speed*speed;
    }
};
struct BearingState {
    BearingAxis carrier,child;
    double time{};
};
struct BearingLoads {
    double carrier{},childOnCarrier{},spin{}; // external moments, N m
};
// Both moments are about the shared pivot. Also usable with angles
// and speeds owned by a contact solver.
template<class Provider>
BearingLoads bearingLoads(const Rigid &parent,double yawRate,double spinAngle,double spinRate,
                          std::span<const Panel> fixed,std::span<const Panel> rotating,Provider &&sample) {
    auto child=parent.compose(Rigid::rotation({0,0,1},spinAngle));
    Vec omega=parent.y*yawRate;
    auto a=surfaceLoad(fixed,parent,{},omega,sample);
    auto b=surfaceLoad(rotating,child,{},omega+child.z*spinRate,sample);
    return {dot(a.moment,parent.y),dot(b.moment,parent.y),dot(b.moment,child.z)};
}
class BearingPair {
    BearingGeometry shape;
    double transverse{},axial{};
    BearingState state{};
    void solve(BearingLoads,double seconds,double carrierDrag,double childDrag);
public:
    explicit BearingPair(BearingGeometry,BearingState initial={});
    const auto &geometry() const {return shape;}
    double carrierInertia() const {return transverse;}
    double childInertia() const {return axial;}
    const auto &accepted() const {return state;}
    Rigid frame() const {
        return shape.base.compose(Rigid::rotation({0,1,0},state.carrier.radians));
    }
    template<class Provider> BearingLoads loads(Provider &&sample) const {
        return bearingLoads(frame(),state.carrier.speed,state.child.radians,state.child.speed,
                            shape.carrier,shape.child,sample);
    }
    template<class Provider>
    void advance(Provider &&sample,double seconds,double carrierDrag,double childDrag,bool locked=false) {
        auto q=loads(sample);
        if(locked) {
            if(state.carrier.speed!=0) throw std::invalid_argument("stop carrier before locking");
            q.carrier=q.childOnCarrier=0;
        }
        solve(q,seconds,carrierDrag,childDrag);
    }
    void stop(bool both=false);
};
} // namespace spatial::mechanics
