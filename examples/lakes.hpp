#pragma once
#include "landscape.hpp"
#include "space_flow.hpp"
#include "terrain_scales.hpp"

namespace formations {
// A bounded surface catchment in the shared landscape. One physical
// support per triangle. Ownership survives a lowered divide even when
// the wet surfaces on either side of it have yet to equalize.
class Lakes {
public:
    static constexpr int i0=168,j0=168,cells=48;
    static constexpr unsigned cutLimit=4;
    static constexpr double supplyKg=64'000'000, density=1000;
    static constexpr double initialJ=supplyKg*spatial::WaterPool::specificHeat*12;
    struct State {
        spatial::Liquid pools[3]{},reserve{supplyKg,initialJ};
        double forward{},reverse{},displaced{}; // kg, last edit for displacement
        unsigned cuts{};
        uint64_t ticks{};
    };
    explicit Lakes(const Landscape &);
    const State &state() const {return s;}
    uint32_t signature() const {return stamp;}
    spatial::Vec saddle() const {return {pass.x,pass.y-TerrainScales::half*s.cuts,pass.z};}
    double sill() const {return port.sill();}
    double area() const;
    double discharge() const; // signed m³/s west to east
    double level(unsigned side) const {return stages.at(side);}
    double limitKg(unsigned side) const {return curves.at(side).capacity()*density;}
    double capacity(unsigned side,double stage) const {return curves.at(side).capacity(stage);}
    double bottom(unsigned side) const {return curves.at(side).bottom();}
    bool asleep() const {return resting;}
    double soilKg() const {return soil.mass;}
    auto stock() const {return soil;}
    int owner(int i,int j,bool lower) const; // lower = fx >= fz
    double water(int i,int j,bool lower) const;
    double height(const Landscape &,int i,int j) const;
    bool cut(const Landscape &);
    bool restoreCut(const Landscape &);
    bool pump(unsigned side,double kg);
    void advance();
    size_t storageBytes() const;
    spatial::save::Bytes checkpoint() const;
    static Lakes restore(const Landscape &,spatial::records::View);
private:
    std::array<spatial::CapacityCurve,3> curves;
    std::array<double,3> stages{};
    spatial::SpaceFlow port;
    std::vector<int8_t> owners;
    spatial::Vec pass{};
    spatial::Inventory soil{};
    State s{};
    uint32_t stamp{};
    bool resting{};
    void settle();
    bool qualify(const Landscape &,bool initial);
    bool edit(const Landscape &,unsigned cuts);
};
} // namespace formations
