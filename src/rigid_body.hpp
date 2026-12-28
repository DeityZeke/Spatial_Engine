#pragma once
#include "records.hpp"
#include "bounds_query.hpp"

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
// Synchronized spherical bodies under common gravity. Contacts in a shared
// island use coupled frictionless normal impulses. Independent pairs also
// support friction. Invalid input or a failed solve leaves the packet intact.
struct BallSweep {
    unsigned passes{},hits{};
    std::uint64_t axisCandidates{},sweptPairs{};
    double lossJ{};
    unsigned islands{},largestIsland{},iterations{},contacts{};
};
using SweepAxis=PairSearch; // Preserve the M3a reference call sites.
BallSweep sweepBalls(std::span<Body3>,double dt,Vec gravity,ContactLaw,SweepAxis=SweepAxis::fixedX);

// Fixed half-space, dot(centre, inward) >= offset + radius.
struct BallPlane {
    Vec inward;
    double offset{};
    bool operator==(const BallPlane &) const=default;
};
struct SupportStep {
    unsigned contacts{},islands{},largestIsland{},iterations{};
    std::uint64_t candidates{};
    Vec wallImpulse{};
    double lossJ{},integrationJ{}; // endpoint contact work and implicit step dissipation
    bool reused{};
    unsigned sliding{};
    double maxSlip{},frictionJ{};
};
namespace contacts { struct Row; }
class BallRest {
    // One qualified stationary population. No cached pointer into the caller.
    struct Site {DomainId id;Vec centre;double radius,density;};
    std::vector<Site> sites;
    std::vector<BallPlane> planes;
    Vec acceleration{};
    double duration{};
    SupportStep receipt{};
    friend SupportStep settleBalls(std::span<Body3>,double,Vec,std::span<const BallPlane>,BallRest *);
    friend SupportStep settle(std::span<Body3>,double,Vec,std::span<const BallPlane>,BallRest *,
                              std::span<const std::vector<BallPlane>>,std::vector<contacts::Row> &,ContactLaw);
};
// First-order frictionless settling. One bounded step, no bounce. Rejects
// displacement exceeding half a radius. The caller can retry at smaller dt.
SupportStep settleBalls(std::span<Body3>,double dt,Vec gravity,std::span<const BallPlane>,BallRest *cache=nullptr);

// Optional spatial adapter. Only fixed, axis-aligned slabs spanning the
// working region qualify. All spheres must remain inside it for this step.
SupportStep settleRegion(std::span<Body3>,double dt,Vec gravity,const Domains &fixed,Box region,
                         BallRest *cache=nullptr);
} // namespace spatial::mechanics
