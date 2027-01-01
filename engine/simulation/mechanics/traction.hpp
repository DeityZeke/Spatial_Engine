#pragma once
#include "records.hpp"

namespace spatial::mechanics {
// Uniform solid disc in the XY plane, positive rotation about +Z.
// SI units. The stationary track has a horizontal floor at y=0.
struct Disc {
    double radius=.17,width=.09,density=2600;
    double x{},y=.17,angle{},vx{},vy{},omega{};
    double mass() const;
    double inertia() const;
    double slip() const {return vx+radius*omega;}
    double kinetic() const;
};
struct Traction {
    double gravity=9.81,grip=.45,slide=.30;
    double force{},torque{}; // constant horizontal axle force and applied couple
    double limit{}; // smooth end planes at +/-limit, zero disables
    bool operator==(const Traction &) const = default;
};
struct TractionStep {
    // Forces averaged across the interval including impulses. Signed
    // friction and wall reactions point along X, support along Y.
    double support{},friction{},wall{};
    double work{},impactLoss{},slidingLoss{},residual{};
    unsigned intervals{},impacts{};
    bool retained{};
};
class DiscRig {
public:
    explicit DiscRig(Disc,Traction={});
    const Disc &body() const {return disc;}
    const Traction &settings() const {return track;}
    double seconds() const {return time;}
    bool resting() const {return asleep;}
    void configure(Traction);
    TractionStep advance(double seconds=1./60);
    void restUntil(double seconds);
    save::Bytes checkpoint() const;
    static DiscRig restore(records::View);
private:
    Disc disc;
    Traction track;
    double time{};
    bool asleep{};
    void validate() const;
};
} // namespace spatial::mechanics
