#pragma once
#include "spatial.hpp"
#include <numbers>
#include <span>

namespace spatial {
// Compact spherical concentration with volume integral equal to amount.
struct Parcel {
    Vec centre;
    double amount, radius;
    double peak() const { return 105 * amount / (32 * std::numbers::pi * radius * radius * radius); }
    double density(Vec point) const {
        Vec offset = point - centre;
        double k = 1 - dot(offset, offset) / (radius * radius);
        return k > 0 ? peak() * k * k : 0;
    }
};
struct Inlet {
    Vec point;
    double flow;
    unsigned destination;
    double received = 0;
};
// Submit all competing inlets together. Receipts accumulate across source
// pools. The translation maps the source's local coordinates to sample space.
template <class T>
void collect(std::span<T> pool, std::span<Inlet> samples, double dt, Vec translation = {}) {
    if (!(dt > 0 && std::isfinite(dt) && std::isfinite(length(translation))))
        throw std::invalid_argument("invalid sampling step");
    for (auto &s : samples)
        if (!(s.flow >= 0 && std::isfinite(s.flow * dt) && std::isfinite(length(s.point))))
            throw std::invalid_argument("invalid inlet");
    for (const Parcel &p : pool)
        if (!(p.radius > 0 && p.amount >= 0 && std::isfinite(p.radius + p.amount) &&
              std::isfinite(p.peak()) && std::isfinite(length(p.centre))))
            throw std::invalid_argument("invalid parcel");
    for (Parcel &p : pool) {
        auto request = [&](const Inlet &s) { return p.density(s.point - translation) * (s.flow * dt); };
        double demand = 0;
        for (auto &s : samples)
            demand += request(s);
        if (demand <= 0)
            continue;
        if (!std::isfinite(demand))
            throw std::overflow_error("parcel demand");
        double taken = std::min(demand, p.amount);
        for (auto &s : samples)
            s.received += request(s) * (taken / demand);
        p.amount -= taken;
    }
}
} // namespace spatial
