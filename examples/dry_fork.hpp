#pragma once
#include "delta.hpp"

namespace formations {
// One laterally mixed cross section per four metres of the accepted
// sloping wash. Both end feeds and both collectors belong to this site.
class DryFork {
public:
    static constexpr int x0=820,x1=904,z0=928,z1=1056,pitch=Landscape::pitch;
    static constexpr unsigned rows=(z1-z0)/pitch,gate=16;
    static constexpr double supplyKg=1'200'000.,initialJ=supplyKg*spatial::WaterPool::specificHeat*12.;
    static constexpr double rate=24.,dt=1./60.;
    struct State {
        uint64_t ticks{};
        bool closed{},branch{};
        int feed{}; // +1 top, -1 bottom, 0 off
        double flux{},outflow{},diversion{}; // m3/s during the last step
        // In the connected trial side summarizes all 18 parcels.
        // Only the earlier control stores liquid in this field.
        spatial::Liquid supply{supplyKg,initialJ},exit,side;
    };
    explicit DryFork(const Landscape &,bool connected=false);
    const Delta *delta() const {return route?&*route:nullptr;}
    bool bank(const Landscape &,bool undo);
    bool backfill();
    bool withdraw() {return withdrawFrom(Delta::plain);}
    bool drainBowl() {return withdrawFrom(Delta::bowl);}
    const State &state() const {return s;}
    void advance();
    bool release(bool reverse=false);
    void stop() {s.feed=0;}
    void recover();
    void toggleGate() {s.closed=!s.closed;}
    void toggleBranch() {s.branch=!s.branch;}
    double stored() const; // kg in the reach
    double level(unsigned i) const {return water.at(i).kg?stage.at(i):-1000.;}
    double velocity(unsigned i) const {return water.at(i).kg?momentum.at(i)/water.at(i).kg:0.;}
    double centerX(unsigned i) const {return mid.at(i);}
    double inletBottom() const {return upstream;}
    double bottom(unsigned i) const {return volumes.at(i).bottom();}
    double ceiling(unsigned i) const {return volumes.at(i).top();}
    double capacity(unsigned i,double y) const {return volumes.at(i).capacity(y);}
    spatial::Liquid contents(unsigned i) const {return water.at(i);}
    double area(unsigned i,double y) const; // downstream face, m2
    size_t storageBytes() const;
    spatial::save::Bytes checkpoint() const;
    static DryFork restore(const Landscape &,spatial::records::View,bool connected=false);

    // Comparative control. Same open faces, forcing and inventory.
    void advanceWithoutMomentum();
    // Same 60 Hz forcing and observations with two internal sweeps.
    void advanceRefined();
private:
    static constexpr unsigned width=(x1-x0)/pitch;
    std::array<spatial::CapacityCurve,rows> volumes;
    std::array<double,rows> mid{},stage{},momentum{};
    std::array<spatial::Liquid,rows> water{};
    std::array<std::array<double,width+1>,rows+1> faces{};
    State s;
    double upstream{};
    uint32_t stamp{};
    std::optional<Delta> route;
    bool withdrawFrom(unsigned);
    void connectedStep(bool moving,double seconds);
    void step(bool moving);
};
} // namespace formations
