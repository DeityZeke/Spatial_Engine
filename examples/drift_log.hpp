#pragma once
#include "moving_material.hpp"
#include "tailwater.hpp"

namespace spatial::examples {
// A guided upright prism in one 36 m reach. The guide carries side,
// pitch and roll reactions. LOG1 is a bounded deterministic replay.
class DriftLog {
    BasinChannel flow;
    mechanics::MovingMaterial body;
    std::shared_ptr<const Domains> bed;
    Journal changes;
    unsigned kind{},removed{};
    bool feedback;
    double obstruction{},lift{},drag{},reaction{},skidLoss{},groundLoss{},work{};
    void step();
public:
    static constexpr DomainId id=50;
    static constexpr unsigned face=27,duration=900;
    static constexpr Box stock{{-.75,0,-.1875},{.75,.375,.1875}};
    static constexpr double densities[]={600,920,1400};
    explicit DriftLog(unsigned preset=0,bool feedback=true);
    const BasinChannel &water() const {return flow;}
    const mechanics::MovingMaterial &motion() const {return body;}
    bool boom() const {return !removed;}
    unsigned preset() const {return kind;}
    double density() const {return densities[kind];}
    double blocked() const {return obstruction;}
    double liftN() const {return lift;}
    double dragN() const {return drag;}
    double pushN() const {return reaction;}
    double draft() const {return lift/(9810.*1.5*.375);}
    double yaw() const;
    double gap() const;
    double impactJ() const {return skidLoss;}
    double groundJ() const {return groundLoss;}
    double workJ() const {return work;}
    bool finished() const {return body.ticks()==duration;}
    const char *key(int);
    void advance();
    save::Bytes checkpoint() const;
    static DriftLog restore(records::View);
};
} // namespace spatial::examples
