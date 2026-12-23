#pragma once
#include "parcels.hpp"

namespace clearing {
// Rates and concentrations use the same tracer units as the indoor layers.
enum class Outlet : unsigned { doorLow, doorHigh, windowLow, windowHigh, chimney, intake, additional };
constexpr unsigned firstExtra = static_cast<unsigned>(Outlet::additional);
constexpr unsigned maxGaps = 4;
constexpr unsigned portCount = firstExtra + 2 * maxGaps;
struct Emission {
    spatial::Vec origin{};
    double rate{};
    spatial::Vec normal{};
    double width{};
    double inflowSpeed{}, height{};
};
using Exhaust = std::array<Emission, portCount>;
struct Puff : spatial::Parcel {
    Outlet source;
    double phase;
    spatial::Vec normal;
    double age = 0;
    bool underEave = false, clear = false;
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
        spatial::Vec normal{};
        double width{};
        double amount{};
    };
    std::array<Pending, portCount> pending{};
    double elapsed = 0;
    unsigned sequence = 0;
};
struct Breathing {
    double exposure = 0, strain = 0, cough = 0, cooldown = 0;
    double oxygenStrain = 0;
    static constexpr double lowOxygen = .18;
    void tick(double concentration, double oxygen, double dt);
    double effort() const { return std::max(strain, oxygenStrain); }
    double pace() const { return 1. - .32 * effort(); }
};
} // namespace clearing
