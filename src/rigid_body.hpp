#pragma once
#include "records.hpp"

namespace spatial::mechanics {
// M3a headless reference. SI quantities. Uniform principal frame at COM.
// Ball uses radius in x, cylinder uses radius x and full axial length y,
// box uses all three full extents. Unused dimensions must be zero.
enum class Solid : unsigned { ball, box, cylinder };
struct ContactLaw {
    double bounce{},grip{},slide{}; // coefficients for this material pair
};
struct Wrench {
    Vec force{},moment{}; // world frame, moment about centre
    void add(Vec f,Vec arm) {force=force+f;moment=moment+cross(arm,f);}
};
struct BodyContact {
    unsigned hits{};
    double normalImpulse{},lossJ{},captureJ{}; // capture records numerical settling separately
    Vec tangentImpulse{};
    bool supported{};
};
struct Body3 {
    DomainId id{};
    unsigned material{};
    Solid shape{};
    Vec size{};
    double density{};
    Rigid pose{};
    Vec velocity{},spinMomentum{}; // world angular momentum about COM
    double time{};
    void validate() const;
    double mass() const;
    Vec principal() const;
    Vec omega() const;
    Vec velocityAt(Vec arm) const {return velocity+cross(omega(),arm);}
    double kinetic() const;
    void impulse(Vec impulse,Vec arm={}); // world offset from centre
    void fly(double dt,Vec gravity,Wrench={});
    // The plane has unit inward normal and dot(point,normal)=offset.
    // Spheres roll or slide. Flat box and cylinder support is restricted
    // to a face parallel to the plane, no initial spin or applied couple.
    BodyContact onPlane(double dt,Vec gravity,Vec normal,double offset,ContactLaw,Wrench={});
    save::Bytes checkpoint() const;
    static Body3 restore(records::View);
};
// Caller supplies one independent pair with common gravity. Swept contact.
BodyContact collideBalls(Body3 &,Body3 &,double dt,Vec gravity,ContactLaw);
// Frictionless impact at a known common witness. Normal points from B to A.
BodyContact strike(Body3 &a,Body3 &b,Vec point,Vec normal,double restitution);
// Limited M3b control. Homogeneous pair law, common gravity and synchronized
// clocks. Overlapping and simultaneous shared witnesses reject atomically.
struct BallSweep {
    unsigned passes{},hits{};
    std::uint64_t axisCandidates{},sweptPairs{};
    double lossJ{};
};
enum class SweepAxis {fixedX,adaptive};
BallSweep sweepBalls(std::span<Body3>,double dt,Vec gravity,ContactLaw,SweepAxis=SweepAxis::fixedX);
} // namespace spatial::mechanics
