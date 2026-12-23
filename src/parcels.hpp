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
    double density(Vec point, const ObstacleField &field, Vec translation = {}) const {
        double raw = density(point);
        return raw > 0 && field.clear(centre, point, translation) ? raw : 0.;
    }
};
struct Inlet {
    Vec point;
    double flow;
    unsigned destination;
    double received = 0;
};
template <class T>
void validateCollection(std::span<T> pool, std::span<Inlet> samples, double dt, Vec translation) {
    if (!(dt > 0 && std::isfinite(dt) && std::isfinite(length(translation))))
        throw std::invalid_argument("invalid sampling step");
    for (auto &s : samples)
        if (!(s.flow >= 0 && std::isfinite(s.flow * dt) && std::isfinite(length(s.point))))
            throw std::invalid_argument("invalid inlet");
    for (const Parcel &p : pool)
        if (!(p.radius > 0 && p.amount >= 0 && std::isfinite(p.radius + p.amount) &&
              std::isfinite(p.peak()) && std::isfinite(length(p.centre))))
            throw std::invalid_argument("invalid parcel");
}
// Submit all competing inlets together. Receipts accumulate across source
// pools. The translation maps the source's local coordinates to sample space.
template <class T>
void collect(std::span<T> pool, std::span<Inlet> samples, double dt, Vec translation = {},
             const ObstacleField &field = {}) {
    validateCollection(pool, samples, dt, translation);
    if (pool.empty() || samples.empty())
        return;
    // Retain each unobstructed request for proportional sharing. A second
    // traversal for the same source and sample can be quite expensive.
    std::vector<double> requests(samples.size());
    for (Parcel &p : pool) {
        double demand = 0;
        for (size_t i = 0; i < samples.size(); ++i) {
            auto &s = samples[i];
            requests[i] =
                s.flow > 0 ? p.density(s.point - translation, field, translation) * (s.flow * dt) : 0.;
            demand += requests[i];
        }
        if (demand <= 0)
            continue;
        if (!std::isfinite(demand))
            throw std::overflow_error("parcel demand");
        double taken = std::min(demand, p.amount);
        for (size_t i = 0; i < samples.size(); ++i)
            samples[i].received += requests[i] * (taken / demand);
        p.amount -= taken;
    }
}
// Experimental broad phase. Adjacent positions usually sample the same band.
// Keep source and recipient ordering, even across groups with competing demand.
struct CollectionCounts {
    size_t pairs{}, candidates{}, visibility{};
};
template <class T>
CollectionCounts collectFiltered(std::span<T> pool, std::span<Inlet> samples, double dt, Vec translation = {},
                                 const ObstacleField &field = {}) {
    validateCollection(pool, samples, dt, translation);
    CollectionCounts counts{pool.size() * samples.size()};
    if (pool.empty() || samples.empty())
        return counts;
    constexpr size_t group = 6;
    std::vector<Vec> points;
    std::vector<Box> bounds;
    points.reserve(samples.size());
    for (auto &s : samples) {
        auto v = s.point - translation;
        if (points.size() % group == 0)
            bounds.push_back({v, v});
        else {
            auto &[lo, hi] = bounds.back();
            lo = {std::min(lo.x, v.x), std::min(lo.y, v.y), std::min(lo.z, v.z)};
            hi = {std::max(hi.x, v.x), std::max(hi.y, v.y), std::max(hi.z, v.z)};
        }
        points.push_back(v);
    }
    std::vector<std::pair<size_t, double>> requests;
    for (Parcel &p : pool) {
        requests.clear();
        double demand = 0;
        for (size_t j = 0; j < bounds.size(); j++) {
            auto &[lo, hi] = bounds[j];
            Vec c = p.centre;
            Vec nearest{std::clamp(c.x, lo.x, hi.x), std::clamp(c.y, lo.y, hi.y),
                        std::clamp(c.z, lo.z, hi.z)};
            if (dot(nearest - c, nearest - c) > p.radius * p.radius)
                continue;
            size_t end = std::min(samples.size(), (j + 1) * group);
            counts.candidates += end - j * group;
            for (size_t i = j * group; i < end; i++) {
                if (samples[i].flow == 0)
                    continue;
                auto raw = p.density(points[i]);
                if (!(raw > 0))
                    continue;
                ++counts.visibility;
                if (!field.clear(c, points[i], translation))
                    continue;
                double amount = raw * (samples[i].flow * dt);
                demand += amount;
                requests.emplace_back(i, amount);
            }
        }
        if (demand <= 0)
            continue;
        if (!std::isfinite(demand))
            throw std::overflow_error("parcel demand");
        double taken = std::min(demand, p.amount);
        for (auto [i, amount] : requests)
            samples[i].received += amount * (taken / demand);
        p.amount -= taken;
    }
    return counts;
}
} // namespace spatial
