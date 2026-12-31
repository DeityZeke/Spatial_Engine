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
enum class Transmission { standard, rim, phase, phaseRim, phaseShort };
struct Encounter {
    OutputDelivery output{};
    Vec driveWork{},contactWork{};
    Vec point{},normal{},reaction{}; // strongest witness and total signed angular impulses
    unsigned steps{},tests{},touches{},pushes{},endPushes{};
    uint64_t candidates{}; // pairs visited, including endpoint validation
    unsigned reused{},entries{},exits{},flanks{}; // qualified steps, transitions, side rows
    unsigned rims{},retries{};
    unsigned flights{},boundSteps{},boundaries{},fallbacks{};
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
    // Optional derived evidence. A slot is one angular pitch on a regular
    // ring. Only three neighbouring slots can enter the crossing per side.
    struct Crossing {
        double slotsPerRadian{},inputZero{},outputZero{},reach{};
        int count{};
    } crossing;
    struct PhaseProfile;
    std::shared_ptr<const PhaseProfile> profile;
    bool phaseStep(RotaryState &,Encounter &,double &remaining,RotaryDrive,bool shortFlight) const;
    bool requested{},usingCrossing{};
    Crossing qualify() const;
    void discover(RotaryState &,Encounter &,double h,RotaryDrive,double trialArc=0,bool rim=false) const;
    void integrate(RotaryState &,Encounter &,double h,RotaryDrive,Vec velocity) const;
public:
    explicit CylinderRig(std::vector<Spindle>,std::optional<Carrier> = {});
    const auto &support() const {return carrier;}
    const auto &geometry() const {return mounts;}
    Vec inertias() const {return inertia;}
    RotaryState accepted() const {return state;}
    Encounter last() const {return stats;}
    bool setRetained(bool enable);
    bool retained() const {return crossing.count!=0;}
    bool requestedRetention() const {return requested;}
    bool preparePhase();
    // Attach immutable limits from an independently qualified twin.
    // A rejected match leaves both choices and all physical state intact.
    bool sharePhase(const CylinderRig &source);
    bool phaseReady() const {return bool(profile);}
    size_t phaseBytes() const;
    // Local arc trials change the numerical path. The default always uses
    // the original energy bound, even when the crossing is retained.
    void advance(RotaryDrive,double seconds,double maxTurn=.003,bool localArc=false,
                 Transmission=Transmission::standard);
    // Instantaneous fixture edit at fixed angles. Test the entire translation.
    bool reposition(std::span<const Vec> origins);
    // Translate an off-axis output cylinder along its own spindle axis at
    // a tick boundary. The fixture owns axial actuation. Mass, radius of
    // rotation and all rotary accounts stay fixed. A blocked sweep is atomic.
    bool slideOutputPeg(size_t part,double localZ);
    void stop();
    void stopBearings(bool input,bool head);
    save::Bytes checkpoint() const;
    static CylinderRig restore(std::vector<Spindle>,records::View,std::optional<Carrier> = {});
};
} // namespace spatial::mechanics
