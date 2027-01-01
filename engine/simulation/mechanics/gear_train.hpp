#pragma once
#include "tooth_contact.hpp"
#include "rotor_contact.hpp"

namespace spatial::mechanics {
struct TrainRig {
    std::array<Gear,3> gears;
    std::array<uint32_t,3> cut{};
    double stroke{};
};
struct TrainInputs {
    double drive{},load{},brake{}; // input A, productive load and brake C
    bool operator==(const TrainInputs &) const = default;
};
struct TrainState {
    Vec angle,speed;
    bool seated=true;
    double time{},supplied{},returned{},useful{},brakeHeat{},normalLoss{},stepLoss{};
    double kinetic(Vec inertia) const;
    double residual(Vec inertia) const;
};
struct TrainStats {
    std::array<ContactStats,2> mesh{};
    unsigned steps{},coupled{};
    std::array<unsigned,2> held{};
    double middleA{},middleC{}; // signed angular impulses applied to B
};
class GearTrain {
    TrainRig rig;
    std::array<GearShape,3> shape;
    Vec inertia;
    TrainState state;
    TrainStats stats;
    bool adaptive{};
    TrainInputs prior{};
    std::array<double,2> margin{};
    double flankMargin(int) const;
    struct Witness {
        uint32_t teeth{};
        double angle{};
        bool ready{};
    };
    std::array<Witness,2> evidence{};
    bool clearOutput(double) const;
public:
    explicit GearTrain(TrainRig);
    const TrainRig &recipe() const {return rig;}
    const GearShape &profile(int i) const {return shape.at(i);}
    Vec inertias() const {return inertia;}
    TrainState accepted() const {return state;}
    TrainStats last() const {return stats;}
    bool adaptiveEnabled() const {return adaptive;}
    void setAdaptive(bool);
    bool insert(bool seated);
    // Stationary service edit. The caller owns the removed material.
    // Save the updated recipe alongside subsequent checkpoints.
    bool removeDriverTooth(unsigned index);
    void stop();
    void advance(TrainInputs,double seconds,bool reverseSearch=false);
    save::Bytes checkpoint() const;
    static GearTrain restore(TrainRig,records::View);
};
}
