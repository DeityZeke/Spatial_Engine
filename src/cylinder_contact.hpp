#pragma once
#include "rotor_contact.hpp"
#include "surface_force.hpp"
#include "records.hpp"

namespace spatial::mechanics {
// Solid cylinders rigidly fixed to a common local +Z axis. Centres are
// offsets from that shaft, in metres. Each part owns its mass once.
struct Cylinder {
    Vec centre;
    double radius, length, density;
};
// A radial wheel carried by the last bearing. The stationary track is
// toward local +Z. Ideal rolling at the tread centre removes one DOF.
struct OrbitWheel {
    double orbit,radius,width,density;
    double reflectedInertia() const;
    double roll(double sweep) const {return sweep*orbit/radius;}
    // Relative to the shaft at axle height, wheel Z points radially outward.
    Rigid pose(double sweep) const;
};
struct Spindle {
    Vec origin{};
    std::vector<Cylinder> parts;
    Rigid orientation{}; // rotation only, local +Z is the bearing axis
    std::vector<Panel> panels{}; // mass and pressure, excluded from cylinder contacts
    std::optional<OrbitWheel> wheel{}; // constrained external load, outside contact search
    Vec at(Vec local) const {return origin+orientation.direction(local);}
};
// The input spins about carrier Z. The output has a fixed bearing on
// the same line as carrier Y, directed along -Y.
struct Carrier {
    double fixtureInertia{};
    std::vector<Panel> panels;
};
struct RotaryDrive {
    Vec torque{};
    double drag{}, load{}, brake{}; // viscous support per axis, dry torques on last
    double carrierDrag{}; // additional viscous drag on steering
    bool lockInput{},lockCarrier{};
};
struct RotaryState {
    Vec angle{},speed{};
    double time{},supplied{},returned{},useful{},heat{},contactLoss{},stepLoss{};
    double residual(Vec inertia) const;
};
// Interval quantities on the stationary-supported output. A future load
// can consume the accepted work once, including within-tick reversals.
struct OutputDelivery {
    double positiveRadians{},negativeRadians{},work{},brakeHeat{};
};
struct Encounter {
    OutputDelivery output{};
    Vec driveWork{},contactWork{};
    Vec point{},normal{},reaction{}; // strongest witness and total signed angular impulses
    unsigned steps{},tests{},touches{},pushes{},endPushes{};
    double depth{},peakImpulse{};
    std::array<size_t,2> owners{},parts{}; // indices of the strongest witness
};
class CylinderRig {
    std::vector<Spindle> mounts;
    std::optional<Carrier> carrier;
    Vec inertia{};
    double relativeOutput(Vec a) const {return carrier?a.z+a.y:a.z;}
    double radius{},offset{};
    bool oriented{},panelled{};
    RotaryState state;
    Encounter stats;
    void discover(RotaryState &,Encounter &,double h,RotaryDrive) const;
public:
    explicit CylinderRig(std::vector<Spindle>,std::optional<Carrier> = {});
    const auto &support() const {return carrier;}
    const auto &geometry() const {return mounts;}
    Vec inertias() const {return inertia;}
    RotaryState accepted() const {return state;}
    Encounter last() const {return stats;}
    void advance(RotaryDrive,double seconds,double maxTurn=.003);
    // Instantaneous fixture edit at fixed angles. Test the entire translation.
    bool reposition(std::span<const Vec> origins);
    void stop();
    void stopBearings(bool input,bool head);
    save::Bytes checkpoint() const;
    static CylinderRig restore(std::vector<Spindle>,records::View,std::optional<Carrier> = {});
};
} // namespace spatial::mechanics
