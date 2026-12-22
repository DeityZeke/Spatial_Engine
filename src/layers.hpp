#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace spatial {
struct AirLayer {
    double volume, degrees, smoke; // m³, °C, tracer amount
    double density() const { return smoke / volume; }
};
struct LayerFlow {
    double in{}, out{}; // m³/s, both nonnegative
    void add(double signedRate) {
        in += std::max(0., signedRate);
        out += std::max(0., -signedRate);
    }
};
struct AirForcing {
    LayerFlow low, high;
    double outside{}, rise{}, sink{}, mixing{}; // °C and m³/s
    double lowWatts{}, highWatts{}, smokePerSecond{};
};
struct ThermalShell {
    double capacity, film, exterior; // J/K, W/K, W/K
};
struct AirLoss {
    double smoke, joules;
};
// Two well-mixed layers sharing a movable interface. Density is constant for
// volume transport. All transfers use the old state, including the lining.
struct LayeredAir {
    AirLayer low, high;
    double wall;
    static constexpr double airCapacity = 1200; // J/(m³ K)
    double volume() const { return low.volume + high.volume; }
    double smoke() const { return low.smoke + high.smoke; }
    double mean() const { return (low.volume * low.degrees + high.volume * high.degrees) / volume(); }
    double energy(const ThermalShell &shell) const {
        return mean() * volume() * airCapacity + wall * shell.capacity;
    }

    AirLoss advance(const AirForcing &f, const ThermalShell &shell, double minimum, double dt) {
        if (!(dt > 0 && minimum > 0 && low.volume >= minimum && high.volume >= minimum && low.smoke >= 0 &&
              high.smoke >= 0 && shell.capacity > 0 && shell.film >= 0 && shell.exterior >= 0 &&
              f.low.in >= 0 && f.low.out >= 0 && f.high.in >= 0 && f.high.out >= 0 && f.rise >= 0 &&
              f.sink >= 0 && f.mixing >= 0 && f.smokePerSecond >= 0 &&
              std::abs(f.low.in + f.high.in - f.low.out - f.high.out) < 1e-7))
            throw std::invalid_argument("invalid or unbalanced layer inputs");
        const double total = volume();
        double up = (f.rise + f.mixing) * dt, down = (f.sink + f.mixing) * dt;
        // At either limit, route excess air through the interface. Clamping
        // stored quantities here would discard tracer and sensible heat.
        const double desired = low.volume + dt * (f.low.in - f.low.out) + down - up;
        const double nextLow = std::clamp(desired, minimum, total - minimum);
        down += std::max(0., nextLow - desired);
        up += std::max(0., desired - nextLow);
        const double filmFraction = shell.film * dt / (airCapacity * total);
        if ((up + f.low.out * dt) / low.volume + filmFraction >= 1 ||
            (down + f.high.out * dt) / high.volume + filmFraction >= 1 ||
            (shell.film + shell.exterior) * dt >= shell.capacity)
            throw std::invalid_argument("layer transport needs a smaller timestep");
        const double tracer = up * low.density() - down * high.density();
        const double lowOut = dt * f.low.out * low.density(), highOut = dt * f.high.out * high.density();
        const double toLow = dt * shell.film * (low.volume / total) * (wall - low.degrees);
        const double toHigh = dt * shell.film * (high.volume / total) * (wall - high.degrees);
        const double exterior = dt * shell.exterior * (wall - f.outside);
        const double ventilation =
            airCapacity * dt *
            (f.low.out * (low.degrees - f.outside) + f.high.out * (high.degrees - f.outside));
        // Write the upwind heat balance relative to each recipient temperature
        // to keep a uniform ambient state exactly stationary.
        auto update = [&](AirLayer layer, double v, double incoming, double other, double transfer,
                          double heat, double deltaSmoke) {
            double change = incoming * dt * (f.outside - layer.degrees) + transfer * (other - layer.degrees);
            return AirLayer{v, layer.degrees + (change + heat / airCapacity) / v, layer.smoke + deltaSmoke};
        };
        auto lower =
            update(low, nextLow, f.low.in, high.degrees, down, toLow + dt * f.lowWatts, -tracer - lowOut);
        auto upper = update(high, total - nextLow, f.high.in, low.degrees, up, toHigh + dt * f.highWatts,
                            tracer - highOut + dt * f.smokePerSecond);
        double lining = wall - (toLow + toHigh + exterior) / shell.capacity;
        if (!std::isfinite(lower.degrees + upper.degrees + lining + lower.smoke + upper.smoke + ventilation))
            throw std::invalid_argument("nonfinite layer result");
        low = lower;
        high = upper;
        wall = lining;
        return {lowOut + highOut, exterior + ventilation};
    }
};
} // namespace spatial
