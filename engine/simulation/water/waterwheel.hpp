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
    double arrivedKg{}; // signed mass at wheel. kg is signed gate discharge
    unsigned governorTrials{};
};
// Opposed radial sliders and a cam. Total mass of both weights, radial
// travel per metre of gate closure, open radius and return spring rate.
struct Flyweights {
    double kg{},slope=1,radius=.105,spring=850;
    bool operator==(const Flyweights &) const =default;
};
struct RacePacket {
    Liquid water;
    double headJ{};
};
struct Race {
    unsigned slots{},hz=240; // plug transit in whole transport intervals
    bool operator==(const Race &) const =default;
};
enum class JetSolve {iterate,linear};
class Waterwheel {
    WinchGate assembly;
    PaddleRotor rotor;
    mechanics::Motion spin; // when linked, radians stores the rotor phase at rack angle zero
    struct Clutch {
        double transferJ{},heatJ{},rackBiasJ{};
        bool used{};
    } clutch;
    double load{},brake{};
    bool coupled{};
    Flyweights weights;
    bool jammed{};
    WinchGate staticDrive() const;
    double inertiaAt(double lift) const;
    bool regulate(double,WinchGate &,double &,WheelStep &) const;
    Race race;
    std::vector<RacePacket> line;
    unsigned first{},receiver{};
    RacePacket pending{};
    void inventory();
    void transport(WheelStep &,JetSolve);
    void validate(bool fromSave=false) const;
    void interval(double,WheelStep &,JetSolve,double arriving=0,double energy=0);
public:
    // Attach at rest to a fresh gate. In coupled mode the rotor inertia
    // is added to the supplied train's bare input inertia exactly once.
    Waterwheel(Sluice,PaddleRotor={},bool linked=false,Winch={},Race={},Flyweights={});
    // Gate pressure includes reserved tailwater. Use tank() for liquid
    // physically present. Slot zero arrives in the next transport step.
    Race channel() const {return race;}
    size_t channelBytes() const {return line.capacity()*sizeof(RacePacket);}
    const RacePacket &packet(unsigned slot) const;
    const RacePacket &transit() const {return pending;}
    unsigned destination() const {return receiver;}
    Liquid tank(unsigned side) const;
    // Withdraw mixed water at a tank boundary. Wait for the race to
    // drain so outstanding packets retain their reserved arrival heads.
    Liquid withdraw(unsigned side,double kg);
    double storedInRace() const; // reserved elevation plus jet energy
    const Sluice &gate() const {return assembly.body();}
    const WinchGate &train() const {return assembly;}
    const PaddleRotor &paddles() const {return rotor;}
    bool linked() const {return coupled;}
    // Change the input coupling between intervals. Release preserves both
    // velocities. Engagement is inelastic and rejects motion into a stop,
    // a governor, a separate shaft load or a manual blade force.
    void link(bool);
    double clutchHeat() const {return clutch.heatJ;} // included in mechanicalLoss()
    bool governed() const {return weights.kg>0;}
    const Flyweights &governor() const {return weights;}
    double radiusAt(double lift) const {return weights.radius+weights.slope*(gate().setup().travel-lift);}
    double inertia() const {return inertiaAt(gate().lift());}
    double springEnergy() const;
    double governorWork() const;
    bool obstructed() const {return jammed;}
    void obstruct(bool);
    void configure(SluiceDrive);
    void swap();
    void resist(double loadNm,double brakeNm);
    double resistance() const {return load;}
    double braking() const {return brake;}
    double angle() const {return coupled?spin.radians-assembly.angle():spin.radians;}
    double speed() const {return coupled?-assembly.speed():spin.omega;}
    double kinetic() const {return coupled?assembly.kinetic():spin.energy(inertia());}
    // The separate train also spins when the rotor is disconnected.
    double rotationalEnergy() const {return assembly.kinetic()+(coupled?0:kinetic());}
    double supplied() const;
    double returned() const;
    double shaftWork() const {return supplied()-returned();}
    // Load work while free plus signed rack work while linked.
    double delivery() const {return spin.useful+clutch.rackBiasJ+(coupled?assembly.ledger().rackJ:0);}
    double independentLoadJ() const {return spin.useful;}
    double mechanicalLoss() const;
    double flowLoss() const {return gate().ledger().headLossJ-pending.headJ-shaftWork();}
    double residual() const;
    bool resting() const;
    WheelStep advance(double dt=1./60,JetSolve=JetSolve::iterate);
    save::Bytes checkpoint() const;
    static Waterwheel restore(records::View);
};
} // namespace spatial
