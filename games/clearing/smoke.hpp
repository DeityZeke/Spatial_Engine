#pragma once
#include "exposure.hpp"

namespace clearing {
// Rates and concentrations use the same tracer units as the indoor layers.
enum Outlet : unsigned { doorLow, doorHigh, windowLow, windowHigh, chimney, intake, additional };
constexpr unsigned firstExtra = static_cast<unsigned>(Outlet::additional);
constexpr unsigned maxGaps = 4;
constexpr unsigned portCount = firstExtra + 2 * maxGaps;
struct Breathing {
    spatial::Exposure smoke, shortage;
    double cough = 0, cooldown = 0;
    static constexpr double lowOxygen = .18;
    void tick(double concentration, double oxygen, double dt);
    double effort() const { return std::max(smoke.strain, shortage.strain); }
    double pace() const { return 1. - .32 * effort(); }
};
} // namespace clearing
