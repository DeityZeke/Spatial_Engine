#pragma once
#include "clearing.hpp"
#include "thermal.hpp"

namespace clearing {
struct HeatLab {
    Scene scene;
    ThermalBody body;
    Walker orbit{{}, -.74, -.52};
    int pulse = 80, ticks = 0, mode = 0;
    bool paused = false, cooling = false, shifted = false, turned = false;
    double mergedSpread = 0;
    explicit HeatLab(Style);
    void move(bool shift, bool turn);
    void tick();
};
} // namespace clearing
