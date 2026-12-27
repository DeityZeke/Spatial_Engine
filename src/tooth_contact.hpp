#pragma once
#include "gears.hpp"

namespace spatial::mechanics {
// Controlled comparison with GearPair. Both axes remain supported and
// parallel. The gears may slide apart or move farther apart radially.
struct ContactSetup {
    double clearance{}; // additional centre spacing, metres
    uint32_t missingA{}; // one bit per removed tooth, local index zero at +X
    unsigned substeps=1,detail=1; // sensitivity controls, each 1, 2 or 4
};
struct ContactStats {
    bool retained{}; // no measured normal or tooth IDs in an analytical tick
    unsigned steps{}, candidates{}, tested{}, impulses{}, simultaneous{};
    double normalImpulse{}, impulseB{}, workB{}, maxDepth{};
    int toothA=-1,toothB=-1;
    Vec point{},normal{}; // A-frame, normal points from A toward B
    double armA{},armB{};
};
struct ContactState {
    PairState motion; // engaged means axially inserted, independent of actual contact
    double stepLoss{}; // implicit integration loss, separate from normal work
    double projectionLoss{}; // matching velocities on entry to a retained arc
    double residual(double ia,double ib) const {
        auto &p=motion;
        return p.a.residual(ia)-.5*ib*p.speedB*p.speedB-p.engagementHeat-stepLoss-projectionLoss;
    }
};

class ToothContact {
    Gear a,b;
    GearShape left,right;
    double spacing,stroke;
    ContactSetup setup;
    ContactState state;
    ContactStats stats;
    struct Evidence {
        PairInputs inputs{};
        uint32_t teeth{};
        double lastAngle{};
        bool ready{};
    } evidence;
    bool adaptive{};
    bool safeArc(double from,double to) const;
    bool eligible(PairInputs,const PairState &) const;
    bool retain(PairInputs,double,ContactState &,ContactStats &) const;
    bool clear(const PairState &) const;
public:
    explicit ToothContact(const GearPair &,ContactSetup={});
    const GearShape &shapeA() const {return left;}
    const GearShape &shapeB() const {return right;}
    const Gear &driven() const {return b;}
    ContactSetup config() const {return setup;}
    ContactState accepted() const {return state;}
    ContactStats last() const {return stats;}
    void setAdaptive(bool enabled);
    bool adaptiveEnabled() const {return adaptive;}
    // Fixed logical appointment. The mask-free path is a comparison control.
    void advance(PairInputs,double dt,bool masks=true);
    bool insert(bool seated);
    save::Bytes checkpoint() const;
    static ToothContact restore(const GearPair &,records::View);
};
} // namespace spatial::mechanics
