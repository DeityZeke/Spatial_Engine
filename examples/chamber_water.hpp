#pragma once
#include "chamber.hpp"
#include "space_flow.hpp"
#include "basin.hpp"

namespace formations {
// Application policy for a vented pair with prescribed positions. The
// control surface bisects the wall. Each side owns its reachable half
// of every channel even while the two surfaces have different heads.
class ChamberWater {
public:
    static constexpr double supplyKg=9000.,density=spatial::SettledBasin::density;
    static constexpr double energy=supplyKg*spatial::WaterPool::specificHeat*18.;
    static constexpr double divider=-106.25;
    static constexpr spatial::Box lower{{-106.5,-9.3125,630.5},{-106,-8.8125,631}};
    static constexpr spatial::Box receiver{{-107,-9.5625,630.5},{-106.5,-7.3125,631}};
    static constexpr spatial::Box guard{{-107.0625,-9.625,629.9375},{-103.9375,-7.3125,632.0625}};
    static bool pinned(spatial::Box b) {return b==Chamber::tool || b==lower;}
    struct State {
        spatial::Liquid pools[2]{},reserve{supplyKg,energy};
        double forward{},reverse{},displaced{}; // kg, gross crossing totals and last edit
        uint64_t ticks{};
    };
    static std::optional<ChamberWater> create(const BasinSite &);
    // An accepted owner is never shared between independently edited sites.
    // The publishing host stages both the site and this owner on a wet edit.
    bool edit(BasinSite &,spatial::Box,bool wedge,bool undo);
    bool current(const BasinSite &s) const;
    // Only the host holding the site may reissue the certificate after
    // restoring the identical archive or changing a protected-outside area.
    bool requalify(const BasinSite &);
    bool pump(unsigned side,double kg);
    void advance();
    bool asleep() const {return resting;}
    auto &state() const {return inventory;}
    double limitKg(unsigned side) const {return curves.at(side).capacity()*density;}
    double level(unsigned side) const {return curves.at(side).level(inventory.pools[side].kg/density);}
    auto &opening() const {return port;}
    // Instantaneous discharge in m³/s, including finite receiving space.
    double discharge() const {
        if(resting)return 0.;
        double q=port.rate(level(0),level(1));
        unsigned to=q>0?1:0;
        return inventory.pools[to].kg<limitKg(to)?q:0.;
    }
    size_t storageBytes() const;
    spatial::save::Bytes checkpoint() const;
    static ChamberWater restore(const BasinSite &,spatial::records::View);
private:
    State inventory{};
    std::array<spatial::CapacityCurve,2> curves;
    spatial::SpaceFlow port;
    spatial::Revision edits{},chart{};
    uint64_t publication{};
    bool resting{};
    bool bind(const BasinSite &,bool wallOnly);
};
} // namespace formations
