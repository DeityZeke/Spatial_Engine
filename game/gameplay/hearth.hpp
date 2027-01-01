#pragma once
#include "checkpoint.hpp"
#include "layers.hpp"
#include "surfaces.hpp"
#include "water.hpp"

namespace clearing {
class Hearth {
    std::array<spatial::SolidOwner, 4> pieces;
    struct Surfaces {
        spatial::RadiantExchange exchange;
        std::array<double, 4> absorbed{};
    };
    std::shared_ptr<const Surfaces> skin;
    void refreshSurfaces(double *preparationMs = nullptr);
    spatial::Rigid pose(int column, double y) const;
    spatial::ThermalMaterial recipe(int i) const;
    bool forgeKit{};
    bool rangeKit{};
    spatial::WaterPool pool;
    spatial::Liquid decanted;
    unsigned pours{};
    double boiled{}, evaporated{};
    double waterOffer(double dt) const;
    double height(int column) const;

  public:
    static constexpr unsigned first = 900;
    static constexpr int plate = 3;
    static constexpr double power = 6000;
    static constexpr int shelf = 3;
    static constexpr double radiantBudget = 9000;
    bool radiant = true;
    bool secondary = true;
    double radiantWatts(int i) const { return radiant ? skin->absorbed.at(i) : 0; }
    double solidWatts() const;
    static constexpr unsigned colors[]{0x0d988777, 0x0db7a693, 0x0d867567, 0x0efa822e};
    explicit Hearth(bool forge = false, bool range = false);
    bool forge() const { return forgeKit; }
    bool range() const { return rangeKit; }
    static constexpr double doseKg = .25, doseC = 20, wetArea = .28125 * .28125;
    static constexpr unsigned doses = 4;
    bool idealContact{};
    double resistance() const { return rangeKit && !idealContact ? .00062 : 0; }
    const spatial::WaterPool &water() const { return pool; }
    unsigned remaining() const { return doses - pours; }
    double boilingRate() const { return boiled; } // kg/s in last step
    double vapourRate() const { return boiled + evaporated; }
    bool pour();
    static constexpr double panCapacity = wetArea * .015625 * 1000;
    double pourFrom(spatial::WaterPool &);
    spatial::Liquid fromVessels() const { return decanted; }
    spatial::Vec waterSurface() const;
    double wallCoupling(int i, double wall) const;
    double wallWatts(double wall) const;
    unsigned color(int i) const;
    spatial::ThermalState state(int i) const;
    spatial::Vec emission(int i) const;
    const spatial::SolidPart &piece(int i) const { return pieces.at(i)->solid(); }
    spatial::Box bounds(int i) const;
    double temperature(int i) const;
    int column(int i) const;
    int top(int column) const;
    int receiver() const;
    void move(int from, int to, double *preparationMs = nullptr);
    const spatial::BoxSurface &surface(int i) const { return skin->exchange.surface(i); }
    struct Exchange {
        double coupling, ambient, upperWatts, airWatts;
    };
    Exchange exchange(int i, const spatial::LayeredAir &, double boundary, bool fixed) const;
    struct Reading {
        double fraction{}, airWatts{}, contactWatts{}, rate{}, radiantWatts{};
        double allToAir{}, throughput{};
        double secondaryWatts{}, pairThroughput{};
    };
    Reading plateReading(const spatial::LayeredAir &, double boundary, bool fixed, double intensity) const;
    spatial::ContactStep step(double intensity, double dt, const spatial::LayeredAir &, double boundary,
                              double &highJ, bool fixed = false, double airSpeed = 0,
                              double vapourDensity = 0);
    spatial::save::Bytes encode() const;
    static Hearth decode(std::span<const std::uint8_t>);
};
} // namespace clearing
