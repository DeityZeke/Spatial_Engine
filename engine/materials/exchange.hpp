#pragma once
#include <algorithm>
#include <array>
#include <span>
#include <cmath>
#include <stdexcept>

namespace spatial {
// External pressure relative to the room reference, divided by air density (m²/s²).
struct AirPort {
    double area, head;
};
inline constexpr double airDischarge = .62;
// A single well-mixed room. Solve for the common internal pressure at which
// incoming and outgoing volumes balance. Positive rates enter the room (m³/s).
inline double balanceAir(std::span<const AirPort> ports, std::span<double> rates) {
    if (rates.size() != ports.size())
        throw std::invalid_argument("port and rate counts differ");
    double lo = 0, hi = 0;
    bool first = true;
    for (auto [area, head] : ports) {
        if (area < 0 || !std::isfinite(area) || !std::isfinite(head))
            throw std::invalid_argument("invalid air port");
        if (area == 0)
            continue;
        lo = first ? head : std::min(lo, head);
        hi = first ? head : std::max(hi, head);
        first = false;
    }
    for (int step = 0; step < 60; ++step) {
        double pressure = .5 * lo + .5 * hi, net = 0;
        for (std::size_t i = 0; i < ports.size(); ++i) {
            auto [area, head] = ports[i];
            double delta = head - pressure;
            rates[i] = airDischarge * area * std::copysign(std::sqrt(2 * std::abs(delta)), delta);
            net += rates[i];
        }
        if (net == 0 || pressure == lo || pressure == hi)
            return pressure;
        if (net > 0)
            lo = pressure;
        else
            hi = pressure;
    }
    return .5 * lo + .5 * hi;
}
template <std::size_t N> std::array<double, N> balanceAir(const std::array<AirPort, N> &ports) {
    std::array<double, N> rates{};
    balanceAir(ports, rates);
    return rates;
}
// SI inputs. Integrated energy for two lumped thermal bodies in isolation.
inline double heatTransfer(double t1, double t2, double c1, double c2, double conductance, double dt) {
    if (!(c1 > 0 && c2 > 0 && conductance >= 0 && dt >= 0))
        throw std::invalid_argument("thermal parameters");
    double inverse = 1 / c1 + 1 / c2;
    return (t1 - t2) * (-std::expm1(-dt * conductance * inverse)) / inverse;
}
struct Capture {
    double stored, overflow;
};
inline Capture rain(double stored, double capacity, double area, double metresPerSecond, double dt) {
    if (!(stored >= 0 && capacity >= stored && area >= 0 && metresPerSecond >= 0 && dt >= 0))
        throw std::invalid_argument("collector parameters");
    double total = stored + area * metresPerSecond * dt;
    return {std::min(capacity, total), std::max(0., total - capacity)};
}
// Well-mixed zone with balanced replacement air, constant sources and zero outside tracer.
inline double ventilate(double amount, double source, double volume, double flow, double dt) {
    if (!(volume > 0 && flow >= 0 && dt >= 0))
        throw std::invalid_argument("exchange parameters");
    if (flow == 0)
        return amount + source * dt;
    double k = flow / volume;
    return amount * std::exp(-k * dt) + source * (-std::expm1(-k * dt)) / k;
}
} // namespace spatial
