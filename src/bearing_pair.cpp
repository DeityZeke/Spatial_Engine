#include "bearing_pair.hpp"

namespace spatial::mechanics {
namespace {
void require(bool ok) {
    if(!ok) throw std::invalid_argument("invalid nested bearing configuration or state");
}
void check(const BearingAxis &a,double inertia) {
    require(std::isfinite(a.radians) && std::isfinite(a.speed) &&
        std::isfinite(a.supplied+a.returned+a.heat) && a.supplied>=0 && a.returned>=0 && a.heat>=0 &&
        std::abs(a.residual(inertia))<1e-8*(1+a.supplied));
}
// Sum second moments of mass about the pivot, including thickness.
struct Moments {
    double xx{},yy{},zz{},xy{},xz{},yz{};
    void add(Vec v,double m) {
        xx+=m*v.x*v.x; yy+=m*v.y*v.y; zz+=m*v.z*v.z;
        xy+=m*v.x*v.y; xz+=m*v.x*v.z; yz+=m*v.y*v.z;
    }
    void include(const Panel &p) {
        p.axialInertia(); // same rectangular shape and material checks as Spindle
        Vec normal=cross(p.span,p.chord);
        double area=length(normal),mass=area*p.density*p.thickness;
        add(p.centre,mass);
        add(p.span,mass/12);
        add(p.chord,mass/12);
        add(normal*(p.thickness/area),mass/12);
    }
};
}
BearingPair::BearingPair(BearingGeometry g,BearingState initial):shape(std::move(g)),state(initial) {
    shape.base.validate();
    require(shape.carrierInertia>=0 && shape.childInertia>=0 && initial.time>=0 && std::isfinite(initial.time));
    Moments a,b;
    for(auto &p:shape.carrier) a.include(p);
    for(auto &p:shape.child) b.include(p);
    // Constant diagonal generalized inertia requires a balanced transverse
    // tensor. Reject e.g. a missing arm instead of freezing it at angle zero.
    double tol=1e-10*(b.xx+b.yy);
    require(std::abs(b.xx-b.yy)<=tol && std::abs(b.xy)<=tol &&
            std::abs(b.xz)<=tol && std::abs(b.yz)<=tol);
    transverse=shape.carrierInertia+a.xx+a.zz+b.xx+b.zz;
    axial=shape.childInertia+b.xx+b.yy;
    require(std::isfinite(transverse+axial) && transverse>1e-8 && axial>1e-8);
    check(state.carrier,transverse);
    check(state.child,axial);
}
void BearingPair::solve(BearingLoads loads,double dt,double carrierDrag,double childDrag) {
    require(dt>0 && std::isfinite(dt));
    auto next=state;
    auto integrate=[dt](BearingAxis &a,double inertia,double torque,double drag) {
        require(drag>=0 && std::isfinite(drag));
        // Hold pressure for this interval. Evaluate viscous resistance at
        // midpoint speed so work and kinetic energy use the same travel.
        double mid=(inertia*a.speed+.5*dt*torque)/(inertia+.5*dt*drag);
        double turn=mid*dt,work=torque*turn;
        a.radians+=turn;
        a.speed=2*mid-a.speed;
        a.supplied+=std::max(0.,work);
        a.returned+=std::max(0.,-work);
        a.heat+=drag*mid*turn;
        check(a,inertia);
    };
    integrate(next.carrier,transverse,loads.carrier+loads.childOnCarrier,carrierDrag);
    integrate(next.child,axial,loads.spin,childDrag);
    next.time+=dt;
    require(std::isfinite(next.time) && next.time>state.time);
    state=next;
}
void BearingPair::stop(bool both) {
    auto brake=[](BearingAxis &a,double inertia) {
        a.heat+=.5*inertia*a.speed*a.speed;
        a.speed=0;
    };
    brake(state.carrier,transverse);
    if(both) brake(state.child,axial);
}
} // namespace spatial::mechanics
