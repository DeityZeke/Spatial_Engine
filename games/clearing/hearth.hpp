#pragma once
#include "checkpoint.hpp"
#include "layers.hpp"

namespace clearing {
class Hearth {
    std::array<spatial::SolidOwner, 4> pieces;
    static spatial::Rigid pose(int column, double y);
    static spatial::ThermalMaterial recipe(int i);
    double height(int column) const;

  public:
    static constexpr unsigned first = 900;
    static constexpr int plate = 3;
    static constexpr double power = 6000;
    static constexpr unsigned colors[]{0x0d988777, 0x0db7a693, 0x0d867567, 0x0efa822e};
    Hearth();
    const spatial::SolidPart &piece(int i) const { return pieces.at(i)->solid(); }
    spatial::Box bounds(int i) const;
    double temperature(int i) const;
    int column(int i) const;
    int top(int column) const;
    int receiver() const;
    void move(int from, int to);
    spatial::ContactStep step(double intensity, double dt, const spatial::LayeredAir &, double boundary,
                              double &highJ);
    spatial::save::Bytes encode() const;
    static Hearth decode(std::span<const std::uint8_t>);
};
} // namespace clearing
