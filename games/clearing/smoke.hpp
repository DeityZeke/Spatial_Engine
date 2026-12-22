#pragma once
#include "spatial.hpp"

namespace clearing {
// Rates and concentrations use the same tracer units as the indoor layers.
enum class Outlet : unsigned { doorLow, doorHigh, windowLow, windowHigh, chimney, intake, count };
struct Emission {
    spatial::Vec origin{};
    double rate{};
};
using Exhaust = std::array<Emission, static_cast<unsigned>(Outlet::count)>;
struct Puff {
    spatial::Vec centre;
    Outlet source;
    double amount, phase;
    double age = 0, radius = .37;
    bool underEave = false, clear = false;
    double peak() const;
};
struct Plumes {
    std::vector<Puff> clouds;
    double dispersed = 0;
    void tick(const Exhaust &release, double wind, double dt);
    double density(spatial::Vec p) const;
    double retained() const;

  private:
    struct Pending {
        spatial::Vec moment{};
        double amount{};
    };
    std::array<Pending, static_cast<unsigned>(Outlet::count)> pending{};
    double elapsed = 0;
    unsigned sequence = 0;
};
struct Breathing {
    double exposure = 0, strain = 0, cough = 0, cooldown = 0;
    void tick(double concentration, double dt);
    double pace() const { return 1. - .32 * strain; }
};
} // namespace clearing
