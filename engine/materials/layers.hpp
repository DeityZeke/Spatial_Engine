#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace spatial {
struct AirLayer {
    double volume, degrees, smoke; // m³, °C, tracer amount
    static constexpr double ambientOxygen = .209;
    double oxygenFraction = ambientOxygen;
    double density() const { return smoke / volume; }
    double oxygen() const { return volume * oxygenFraction; }
};
struct LayerFlow {
    double in{}, out{}; // m³/s, both nonnegative
    void add(double signedRate) {
        in += std::max(0., signedRate);
        out += std::max(0., -signedRate);
    }
};
// Portion of total incoming flow supplied by adjacent layers. The rest
// carries the prescribed exterior temperature and oxygen fraction.
struct AirFeed {
    double volume = 0, temperatureFlux = 0, oxygen = 0, smoke = 0;
    void add(const AirLayer &donor, double rate) {
        volume += rate;
        temperatureFlux += rate * donor.degrees;
        oxygen += rate * donor.oxygenFraction;
        smoke += rate * donor.density();
    }
    bool valid(double incoming) const {
        return volume >= 0 && volume <= incoming && oxygen >= 0 && oxygen <= volume && smoke >= 0 &&
               std::isfinite(volume + oxygen + smoke + std::abs(temperatureFlux)) &&
               (volume > 0 || (temperatureFlux == 0 && smoke == 0));
    }
};
struct AirForcing {
    LayerFlow low, high;
    double outside{}, rise{}, sink{}, mixing{}; // °C and m³/s
    double lowWatts{}, highWatts{}, smokePerSecond{};
    // Constant density. Consumed oxygen is replaced by untracked products.
    double outsideOxygen = AirLayer::ambientOxygen;
    double lowOxygenUse{}, highOxygenUse{}; // equivalent m³/s
    AirFeed lowFeed{}, highFeed{};
    double wallWatts{};
};
struct ThermalShell {
    double capacity, film, exterior; // J/K, W/K, W/K
};
struct AirLoss {
    double smoke, joules;
    double oxygenIn, oxygenOut, oxygenUsed;
    double ventilation;
};
// Two well-mixed layers sharing a movable interface. Density is constant for
// volume transport. All transfers use the old state, including the lining.
struct LayeredAir {
    AirLayer low, high;
    double wall;
    static constexpr double airCapacity = 1200; // J/(m³ K)
    double volume() const { return low.volume + high.volume; }
    double smoke() const { return low.smoke + high.smoke; }
    double oxygen() const { return low.oxygen() + high.oxygen(); }
    double mean() const { return (low.volume * low.degrees + high.volume * high.degrees) / volume(); }
    double energy(const ThermalShell &shell) const {
        return mean() * volume() * airCapacity + wall * shell.capacity;
    }

    AirLoss advance(const AirForcing &f, const ThermalShell &shell, double minimum, double dt) {
        auto fraction = [](double x) { return x >= 0 && x <= 1; };
        if (!(dt > 0 && minimum > 0 && low.volume >= minimum && high.volume >= minimum && low.smoke >= 0 &&
              fraction(low.oxygenFraction) && fraction(high.oxygenFraction) && fraction(f.outsideOxygen) &&
              f.lowOxygenUse >= 0 && f.highOxygenUse >= 0 && high.smoke >= 0 && shell.capacity > 0 &&
              shell.film >= 0 && shell.exterior >= 0 && f.low.in >= 0 && f.low.out >= 0 && f.high.in >= 0 &&
              f.high.out >= 0 && f.rise >= 0 && f.sink >= 0 && f.mixing >= 0 && f.smokePerSecond >= 0 &&
              f.lowFeed.valid(f.low.in) && f.highFeed.valid(f.high.in) &&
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
            (f.low.out * (low.degrees - f.outside) + f.high.out * (high.degrees - f.outside) -
             (f.lowFeed.temperatureFlux - f.lowFeed.volume * f.outside) -
             (f.highFeed.temperatureFlux - f.highFeed.volume * f.outside));
        // Write the upwind heat balance relative to each recipient temperature
        // to keep a uniform ambient state exactly stationary.
        auto update = [&](AirLayer layer, double v, double incoming, AirLayer other, double transfer,
                          double heat, double deltaSmoke, double oxygenUse, const AirFeed &feed) {
            double fresh = incoming - feed.volume;
            double change = fresh * dt * (f.outside - layer.degrees) +
                            transfer * (other.degrees - layer.degrees) +
                            dt * (feed.temperatureFlux - feed.volume * layer.degrees);
            // Same volume fluxes as heat. Outflow carries the old fraction, so
            // only inflows with a different fraction and local use change it.
            double oxygenChange = fresh * dt * (f.outsideOxygen - layer.oxygenFraction) +
                                  dt * (feed.oxygen - feed.volume * layer.oxygenFraction) +
                                  transfer * (other.oxygenFraction - layer.oxygenFraction) - dt * oxygenUse;
            double oxygen = layer.oxygenFraction + oxygenChange / v;
            if (!fraction(oxygen))
                throw std::invalid_argument("oxygen demand exceeds available inventory");
            return AirLayer{v, layer.degrees + (change + heat / airCapacity) / v,
                            layer.smoke + deltaSmoke + dt * feed.smoke, oxygen};
        };
        auto lower = update(low, nextLow, f.low.in, high, down, toLow + dt * f.lowWatts, -tracer - lowOut,
                            f.lowOxygenUse, f.lowFeed);
        auto upper = update(high, total - nextLow, f.high.in, low, up, toHigh + dt * f.highWatts,
                            tracer - highOut + dt * f.smokePerSecond, f.highOxygenUse, f.highFeed);
        double lining = wall + (dt * f.wallWatts - toLow - toHigh - exterior) / shell.capacity;
        if (lining < -273.15)
            throw std::invalid_argument("invalid lining temperature");
        if (!std::isfinite(lower.degrees + upper.degrees + lining + lower.smoke + upper.smoke + ventilation))
            throw std::invalid_argument("nonfinite layer result");
        const double oxygenOut = dt * (f.low.out * low.oxygenFraction + f.high.out * high.oxygenFraction);
        low = lower;
        high = upper;
        wall = lining;
        double fresh = (f.low.in - f.lowFeed.volume) + (f.high.in - f.highFeed.volume);
        return {lowOut + highOut,
                exterior + ventilation,
                dt * fresh * f.outsideOxygen + dt * (f.lowFeed.oxygen + f.highFeed.oxygen),
                oxygenOut,
                dt * (f.lowOxygenUse + f.highOxygenUse),
                ventilation};
    }
};
} // namespace spatial
