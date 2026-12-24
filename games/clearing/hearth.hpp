#pragma once
#include "checkpoint.hpp"
#include "layers.hpp"
#include "surfaces.hpp"

namespace clearing {
class Hearth {
    std::array<spatial::SolidOwner, 4> pieces;
    struct Surfaces {
        std::array<spatial::BoxSurface, 4> faces;
        std::array<double, 4> absorbed{};
    };
    std::shared_ptr<const Surfaces> skin;
    void refreshSurfaces();
    static spatial::Rigid pose(int column, double y);
    static spatial::ThermalMaterial recipe(int i);
    double height(int column) const;

  public:
    static constexpr unsigned first = 900;
    static constexpr int plate = 3;
    static constexpr double power = 6000;
    static constexpr int shelf = 3;
    static constexpr double radiantBudget = 9000;
    bool radiant = true;
    double radiantWatts(int i) const { return radiant ? skin->absorbed.at(i) : 0; }
    double solidWatts() const;
    static constexpr unsigned colors[]{0x0d988777, 0x0db7a693, 0x0d867567, 0x0efa822e};
    Hearth();
    const spatial::SolidPart &piece(int i) const { return pieces.at(i)->solid(); }
    spatial::Box bounds(int i) const;
    double temperature(int i) const;
    int column(int i) const;
    int top(int column) const;
    int receiver() const;
    void move(int from, int to);
    const spatial::BoxSurface &surface(int i) const { return skin->faces.at(i); }
    struct Exchange {
        double coupling, ambient, upperWatts, airWatts;
    };
    Exchange exchange(int i, const spatial::LayeredAir &, double boundary, bool fixed) const;
    struct Reading {
        double fraction{}, airWatts{}, contactWatts{}, rate{}, radiantWatts{};
        double allToAir{}, throughput{};
    };
    Reading copper(const spatial::LayeredAir &, double boundary, bool fixed, double intensity) const;
    spatial::ContactStep step(double intensity, double dt, const spatial::LayeredAir &, double boundary,
                              double &highJ, bool fixed = false);
    spatial::save::Bytes encode() const;
    static Hearth decode(std::span<const std::uint8_t>);
};
} // namespace clearing
