#pragma once
#include "landscape.hpp"
#include "space_flow.hpp"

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
        spatial::Liquid supply{supplyKg,initialJ},exit,side;
    };
    explicit DryFork(const Landscape &);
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
    static DryFork restore(const Landscape &,spatial::records::View);

    // Comparative control. Same open faces, forcing and inventory.
    void advanceWithoutMomentum();
private:
    static constexpr unsigned width=(x1-x0)/pitch;
    std::array<spatial::CapacityCurve,rows> volumes;
    std::array<double,rows> mid{},stage{},momentum{};
    std::array<spatial::Liquid,rows> water{};
    std::array<std::array<double,width+1>,rows+1> faces{};
    State s;
    double upstream{};
    uint32_t stamp{};
    void step(bool moving);
};
} // namespace formations
