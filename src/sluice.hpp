#pragma once
#include "records.hpp"
#include "water.hpp"

namespace spatial {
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
    SluiceSetup basin;
    SluiceDrive input;
    SluiceLedger account;
    double y{},v{},time{},initialEnergy{};
    void validate() const;
    bool held() const;
    double transfer(double meanLift,double dt);
    void move(double dt,SluiceStep &);
};
} // namespace spatial
