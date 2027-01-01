#pragma once
#include "mechanics.hpp"

namespace spatial::mechanics {
// Standard 20 degree external spur gears. At zero phase a tooth points along
// local +X. The slide moves B along +Z away from the mesh plane.
struct Gear {
    Mount mount;
    unsigned id{}, material{}, teeth{};
    double module{}, centre{}, width{}, density{};
    double pitchRadius() const { return module*teeth*.5; }
    double root() const { return pitchRadius()-1.25*module; }
    double tip() const { return pitchRadius()+module; }
};
struct GearShape {
    std::vector<Vec> outline;
    double hub{}, rim{}, windowAngle{}; // six annular sector cutouts
    Properties rotor; // including axle
};
GearShape gearProfile(const Gear &,double stroke,uint32_t missing=0,unsigned detail=1);
struct PairInputs {
    Inputs a,b; // A is driven, both support passive loads
    bool operator==(const PairInputs &) const = default;
};
Inputs reflectedInputs(PairInputs,double magnitude);
struct PairState {
    Motion a; // time, input angle and speed, combined work and dissipation
    double angleB{}, speedB{}, engagementHeat{};
    bool engaged=true;
    bool operator==(const PairState &) const = default;
};
struct PairReading {
    double alphaA{},alphaB{}, torqueA{},torqueB{}; // mesh reactions
    double powerB{}, energyA{},energyB{}, residual{};
};
class GearPair {
    Gear first,second;
    GearShape left,right;
    double ratio, slide;
    PairInputs inputs{};
    PairState anchor{};
    Inputs reflected() const;
    void validate(const PairState &) const;
public:
    GearPair(Gear a,Gear b,double stroke);
    const Gear &driver() const {return first;}
    const Gear &driven() const {return second;}
    const GearShape &shapeA() const {return left;}
    const GearShape &shapeB() const {return right;}
    double stroke() const {return slide;}
    double speedRatio() const {return ratio;}
    double inertia() const {return left.rotor.inertia+ratio*ratio*right.rotor.inertia;}
    double phaseError(const PairState &) const; // B radians to nearest tooth alignment
    PairInputs settings() const {return inputs;}
    PairState accepted() const {return anchor;}
    PairState sample(double time) const;
    PairReading read(const PairState &) const;
    void set(double time,PairInputs);
    // At rest the operator may index B by at most half a tooth pitch.
    // A moving engagement must be in phase. Capture is perfectly inelastic.
    bool connect(double time,bool engaged,bool indexAtRest=false);
    save::Bytes checkpoint() const;
    static GearPair restore(records::View);
};
} // namespace spatial::mechanics
