#pragma once
#include "mechanics.hpp"
#include "sluice.hpp"

namespace spatial {
// Mean jet striking a row of radial paddle faces at a fixed effective radius.
// A linked rotor drives the gate down for positive (left to right) flow.
struct PaddleRotor {
    double radius=.38,inertia=1.6,intercept=.68;
    bool operator==(const PaddleRotor &) const =default;
};
struct WheelStep {
    double seconds{},kg{},headJ{},shaftJ{},loadJ{},torque{}; // last interval torque
    unsigned intervals{},evaluations{};
};
class Waterwheel {
    WinchGate assembly;
    PaddleRotor rotor;
    mechanics::Motion spin; // standalone only
    double load{},brake{};
    bool coupled{};
    void validate() const;
    void interval(double,WheelStep &);
public:
    // Attach at rest to a fresh gate. In coupled mode the rotor inertia
    // is added to the supplied train's bare input inertia exactly once.
    Waterwheel(Sluice,PaddleRotor={},bool linked=false,Winch={});
    const Sluice &gate() const {return assembly.body();}
    const WinchGate &train() const {return assembly;}
    const PaddleRotor &paddles() const {return rotor;}
    bool linked() const {return coupled;}
    void configure(SluiceDrive);
    void swap() {assembly.swap();}
    void resist(double loadNm,double brakeNm);
    double resistance() const {return load;}
    double braking() const {return brake;}
    double angle() const {return coupled?-assembly.angle():spin.radians;}
    double speed() const {return coupled?-assembly.speed():spin.omega;}
    double kinetic() const {return coupled?assembly.kinetic():spin.energy(rotor.inertia);}
    double supplied() const {return coupled?assembly.ledger().suppliedJ:spin.supplied;}
    double returned() const {return coupled?assembly.ledger().returnedJ:spin.returned;}
    double shaftWork() const {return supplied()-returned();}
    double delivery() const {return coupled?assembly.ledger().rackJ:spin.useful;}
    double mechanicalLoss() const;
    double flowLoss() const {return gate().ledger().headLossJ-shaftWork();}
    double residual() const;
    bool resting() const;
    WheelStep advance(double dt=1./60);
    save::Bytes checkpoint() const;
    static Waterwheel restore(records::View);
};
} // namespace spatial
