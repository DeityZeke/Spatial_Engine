#pragma once
#include "cap_water.hpp"

// An authored limestone slot and rock arch in its own local metre frame.
// The fixed surface is immutable. The one removable notch uses the same
// TerrainCaps for occupancy, stock, rendering and vented water exchange.
namespace spatial::examples {
class RockSite {
public:
    struct Facet { Triangle triangle; unsigned rgb; }; // outward winding, 0xRRGGBB
    static constexpr unsigned maxStone=768,maxWater=24;
    static constexpr Rock material=Rock::limestone;
    static constexpr double dt=sculpt::CapWater::dt;
    explicit RockSite(bool highTail=false);
    bool primed() const { return high; }
    Revision revision() const { return pool.generation(); }
    bool cut() const { return pool.bed().cut; }
    // Cut the V-shaped lip or return this placement's complete receipt.
    bool edit(Revision expected,bool remove);
    void advance();
    double level() const { return pool.level(); }
    double tailLevel() const { return pool.tailLevel(); }
    double sill() const { return pool.sill(); }
    double discharge() const { return rate; } // m³/s, positive to receiver
    Liquid water() const { return pool.stock(); }
    Liquid tail() const { return pool.tail(); }
    Inventory stock() const { return receipt; }
    Inventory retained() const;
    const std::vector<Facet> &surface() const;
    std::vector<Facet> waterSurface() const;
    const Scene &scene() const;
    Rock sample(Vec point) const;
    double depth(Vec point) const;
    save::Bytes checkpoint() const;
    static RockSite restore(records::View);
private:
    bool high;
    sculpt::CapWater pool;
    Inventory receipt{};
    double rate{};
};
} // namespace spatial::examples
