#pragma once
#include "parcels.hpp"
#include <algorithm>

namespace spatial {
// One step's inlet geometry. Points, flow and order must stay fixed until all
// source pools have contributed. Only received amounts change during collection.
class InletIndex {
    static constexpr size_t group = 6;
    struct Leaf {
        Box bounds;
        size_t first;
    };
    struct Node {
        Box bounds;
        size_t end, first;
    };
    std::span<Inlet> samples;
    double dt;
    std::vector<Node> nodes;
    std::vector<size_t> hits;
    std::vector<std::pair<size_t, double>> requests;

    static void include(Box &b, Vec p) {
        b.lo = {std::min(b.lo.x, p.x), std::min(b.lo.y, p.y), std::min(b.lo.z, p.z)};
        b.hi = {std::max(b.hi.x, p.x), std::max(b.hi.y, p.y), std::max(b.hi.z, p.z)};
    }
    void build(std::span<Leaf> leaves) {
        auto b = leaves.front().bounds;
        for (auto &leaf : leaves.subspan(1)) {
            include(b, leaf.bounds.lo);
            include(b, leaf.bounds.hi);
        }
        size_t here = nodes.size();
        nodes.push_back({b, 0, leaves.front().first});
        if (leaves.size() > 1) {
            Vec d = b.hi - b.lo;
            int axis = d.y > d.x ? 1 : 0;
            if (d.z > d[axis])
                axis = 2;
            size_t mid = leaves.size() / 2;
            auto centre = [axis](const Leaf &l) { return l.bounds.lo[axis] + l.bounds.hi[axis]; };
            std::nth_element(leaves.begin(), leaves.begin() + mid, leaves.end(),
                             [&](const Leaf &a, const Leaf &b) { return centre(a) < centre(b); });
            build(leaves.first(mid));
            build(leaves.subspan(mid));
        }
        nodes[here].end = nodes.size();
    }
    void query(const Parcel &p, Vec origin) {
        hits.clear();
        for (size_t i = 0; i < nodes.size();) {
            const auto &node = nodes[i++];
            // Use the same subtraction order as the exact local density test.
            // Forming a world-space parcel centre can lose small displacements.
            Vec lo = node.bounds.lo - origin, hi = node.bounds.hi - origin;
            Vec c = p.centre;
            Vec nearest{std::clamp(c.x, lo.x, hi.x), std::clamp(c.y, lo.y, hi.y),
                        std::clamp(c.z, lo.z, hi.z)};
            if (dot(nearest - c, nearest - c) > p.radius * p.radius)
                i = node.end;
            else if (node.end == i)
                hits.push_back(node.first);
        }
        // Preserve the reference sum even for competing inlets in different leaves.
        std::sort(hits.begin(), hits.end());
    }

  public:
    InletIndex(std::span<Inlet> inlets, double seconds) : samples(inlets), dt(seconds) {
        validateCollection(std::span<Parcel>{}, samples, dt, {});
        std::vector<Leaf> leaves;
        leaves.reserve(samples.size() / group + 1);
        for (size_t i = 0; i < samples.size(); ++i) {
            if (samples[i].flow == 0)
                continue;
            size_t first = i - i % group;
            auto point = samples[i].point;
            if (leaves.empty() || leaves.back().first != first)
                leaves.push_back({{point, point}, first});
            else
                include(leaves.back().bounds, point);
        }
        if (!leaves.empty()) {
            nodes.reserve(2 * leaves.size() - 1);
            build(leaves);
        }
    }
    template<class T>
    CollectionCounts collect(std::span<T> pool, Vec origin, const ObstacleField &field) {
        validateCollection(pool, {}, dt, origin);
        CollectionCounts counts{pool.size() * samples.size()};
        for (Parcel &p : pool) {
            query(p, origin);
            double demand = 0;
            requests.clear();
            for (size_t first : hits) {
                auto end = std::min(first + group, samples.size());
                counts.candidates += end - first;
                for (size_t i = first; i < end; ++i) {
                    auto &s = samples[i];
                    if (s.flow == 0)
                        continue;
                    Vec point = s.point - origin;
                    double raw = p.density(point);
                    if (!(raw > 0))
                        continue;
                    ++counts.visibility;
                    if (!field.clear(p.centre, point, origin))
                        continue;
                    double amount = raw * (s.flow * dt);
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
};
} // namespace spatial
