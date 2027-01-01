#pragma once
#include "records.hpp"

namespace spatial::mechanics {
// Uniform rectangular beam pinned at the origin. Positive rotation about
// +Z raises the right-hand load. Both guided loads slide vertically and
// their horizontal pin slots are frictionless. SI units throughout.
struct Lever {
    double left=.65,right=.65,height=.08,depth=.09,density=680,limit=.48;
    double mass() const;
    double inertia() const; // bare beam around the pin
    double centre() const {return (right-left)*.5;} // signed offset along beam
};
struct LeverLoads {
    double left=8,right=8,torque{},gravity=9.81; // kg each, axle N m, downward g
    bool operator==(const LeverLoads &) const = default;
};
struct LeverState {
    double angle{},omega{},time{};
};
struct LeverStep {
    double work{},stopLoss{},residual{},stopImpulse{}; // signed stop impulse includes holding
    unsigned intervals{},impacts{};
    bool retained{};
    double leftSupport{},rightSupport{}; // mean pin forces on the loads, positive up
    Vec pivot{}; // mean force of the hinge on the beam
};
class LeverRig {
public:
    explicit LeverRig(Lever={},LeverLoads={},LeverState={});
    const Lever &beam() const {return bar;}
    const LeverLoads &loads() const {return applied;}
    LeverState state() const {return current;}
    bool resting() const {return asleep;}
    double inertia() const; // effective about the hinge, including the slides
    double kinetic() const;
    double potential() const; // zero at level
    double momentum() const; // generalized angular momentum
    double drive() const; // axle and weight moments before stop reactions
    // Signed external change in mechanical energy at fixed pose and speed.
    // Added and removed mass shares the corresponding carriage velocity.
    double configure(LeverLoads);
    LeverStep advance(double seconds=1./60);
    void restUntil(double seconds);
    save::Bytes checkpoint() const;
    static LeverRig restore(records::View);
private:
    Lever bar;
    LeverLoads applied;
    LeverState current;
    bool asleep{};
    bool held() const;
    void validate() const;
};
} // namespace spatial::mechanics
