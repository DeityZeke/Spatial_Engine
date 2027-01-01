#pragma once
#include "records.hpp"
#include "water.hpp"

namespace spatial {
class WinchGate;
// Two vented vertical columns of equal horizontal area. The gate spans the
// rectangular opening from sill to rim. Water in each column is well mixed.
struct SluiceSetup {
    Liquid left{800,800*WaterPool::specificHeat*15},right{200,200*WaterPool::specificHeat*15};
    double bladeKg=20,width=.25,travel=.30,area=1,height=1;
    double grip=.10,slide=.08,coefficient=.62;
};
struct SluiceDrive {
    double counterKg=28,force{},stop{}; // N upwards on blade, lower travel limit in m
};
struct SluiceLedger {
    double externalJ{},frictionJ{},stopJ{},headLossJ{},signedKg{},grossKg{};
};
struct SluiceStep {
    double signedKg{},stopImpulse{}; // +right, +up. Stop impulse includes support.
    unsigned intervals{},impacts{};
    bool retained{};
};

// A bilateral, massless 1:1 linkage raises the counterweight as the blade
// lowers. Hydrostatic thrust is horizontal and loads the vertical guides.
class Sluice {
public:
    explicit Sluice(SluiceSetup={},SluiceDrive={},double lift=0);
    const SluiceSetup &setup() const {return basin;}
    const SluiceDrive &drive() const {return input;}
    const SluiceLedger &ledger() const {return account;}
    double lift() const {return y;}
    double speed() const {return v;}
    double seconds() const {return time;}
    double area() const {return y*basin.width;}
    const Liquid &water(unsigned side) const;
    double level(unsigned side) const;
    double normal() const; // signed hydrostatic resultant in N, +right
    double thrust() const; // net drive before friction and stops in N, +up
    double rate() const; // instantaneous kg/s, +right
    bool resting() const; // both gate and water
    double energy() const; // gravitational plus kinetic, excludes sensible heat
    double residual() const;
    void configure(SluiceDrive); // replacement mass shares current velocity
    void swap(); // externally exchange complete stores at equal floor heights
    SluiceStep advance(double seconds=1./60);
    save::Bytes checkpoint() const;
    static Sluice restore(records::View);
private:
    friend class WinchGate;
    friend class Waterwheel;
    SluiceSetup basin;
    SluiceDrive input;
    SluiceLedger account;
    double y{},v{},time{},initialEnergy{};
    void validate() const;
    bool held(double extra=0,double brake=0) const;
    double transfer(double meanLift,double dt);
    void move(double dt,SluiceStep &,WinchGate *shaft=nullptr);
    SluiceStep integrate(double dt,WinchGate *);
    SluiceStep hold(double dt,double force);
    void checkInterval(double dt) const;
};

// Rigid geared rack winch. Positive input rotation raises the gate.
// Shaft inertias include gears. The gear pair reverses the output.
struct Winch {
    unsigned pinion=12,gear=36;
    double radius=.1,inputInertia=.012,outputInertia=.048; // m, kg m²
    double ratio() const {return double(gear)/pinion;}
    double radiansPerMetre() const {return ratio()/radius;}
    double reflectedKg() const {return (outputInertia+inputInertia*ratio()*ratio())/(radius*radius);}
    bool operator==(const Winch &) const =default;
};
struct ShaftLedger {
    double suppliedJ{},returnedJ{},brakeJ{},impactJ{},rackJ{};
};
class WinchGate {
    friend class Sluice;
    friend class Waterwheel;
    Sluice gate;
    Winch train;
    ShaftLedger work;
    double torque{},brake{};
    void validate() const;
public:
    // Attach once at rest. No live ratio change or shaft detachment.
    WinchGate(Sluice,Winch);
    const Sluice &body() const {return gate;}
    const Winch &winch() const {return train;}
    const ShaftLedger &ledger() const {return work;}
    void setDrive(double torqueNm,double brakeNm=0);
    void configure(SluiceDrive d) {gate.configure(d);}
    void swap() {gate.swap();}
    double inputTorque() const {return torque;}
    double brakeTorque() const {return brake;}
    double angle() const {return gate.lift()*train.radiansPerMetre();}
    double speed() const {return gate.speed()*train.radiansPerMetre();}
    double outputAngle() const {return -gate.lift()/train.radius;}
    double liftThreshold() const; // input torque at upward breakaway from rest
    bool resting() const;
    double kinetic() const;
    double residual() const;
    SluiceStep advance(double seconds=1./60);
    save::Bytes checkpoint() const;
    static WinchGate restore(records::View);
};
} // namespace spatial
