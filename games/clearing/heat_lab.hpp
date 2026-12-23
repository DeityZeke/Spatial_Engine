#pragma once
#include "clearing.hpp"
#include "checkpoint.hpp"

namespace clearing {
struct HeatLab {
    MaterialAssembly material;
    const ThermalBody &body() const { return material.solid().body; }
    DomainId last = 641;
    bool offset = false, spin = false;
    void toggleCut();

    Walker orbit{{}, -.74, -.52};
    int pulse = 80, mode = 0;
    std::uint64_t ticks = 0;
    save::Bytes saveState() const;
    static HeatLab restore(Style, std::span<const std::uint8_t>);
    bool paused = false, cooling = false, shifted = false, turned = false;
    double mergedSpread = 0;
    explicit HeatLab(Style);
    void move(bool shift, bool turn);
    void tick();
};
} // namespace clearing
