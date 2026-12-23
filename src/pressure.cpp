#include "pressure.hpp"
#include "exchange.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace spatial {
namespace {
struct Step {
    size_t edge;
    int sign;
};
using Path = std::vector<Step>;
} // namespace
// Solve for circulation in the independent loops of a small orifice network.
// A change around one loop preserves the signed balance at every junction,
// including dead ends and components with no connection to exterior air.
PressureSolution balanceNetwork(size_t rooms, std::span<const PressureEdge> edges) {
    if (rooms == size_t(-1))
        throw std::invalid_argument("invalid pressure node count");
    PressureSolution out;
    out.pressure.resize(rooms + 1);
    out.rate.resize(edges.size());
    std::vector<Path> tree(rooms + 1), loops;
    std::vector<double> resistance(edges.size());
    std::vector<size_t> order;
    for (size_t i = 0; i < edges.size(); i++) {
        auto [a, b, area, head] = edges[i];
        if (a > rooms || b > rooms || a == b || !(area >= 0 && std::isfinite(area) && std::isfinite(head)))
            throw std::invalid_argument("invalid pressure edge");
        if (area == 0)
            continue;
        double k = airDischarge * area;
        resistance[i] = .5 / (k * k);
        if (!(resistance[i] > 0 && std::isfinite(resistance[i])))
            throw std::invalid_argument("unsupported opening area");
        order.push_back(i);
    }
    // Prefer large openings as tree edges. Highly restrictive branches
    // then appear in fewer loops.
    std::stable_sort(order.begin(), order.end(),
                     [&](size_t a, size_t b) { return edges[a].area > edges[b].area; });
    auto target = [&](Step s) { return s.sign > 0 ? edges[s.edge].to : edges[s.edge].from; };
    for (size_t i : order) {
        auto [a, b, area, head] = edges[i];
        std::vector<Step> parent(rooms + 1);
        std::vector<size_t> queue{b};
        for (size_t j = 0; j < queue.size() && !parent[a].sign; j++)
            for (auto s : tree[queue[j]]) {
                auto n = target(s);
                if (n == b || parent[n].sign)
                    continue;
                parent[n] = s;
                queue.push_back(n);
            }
        if (!parent[a].sign) {
            tree[a].push_back({i, 1});
            tree[b].push_back({i, -1});
        } else {
            Path loop{{i, 1}};
            for (auto n = a; n != b;) {
                Step s = parent[n];
                loop.push_back(s);
                n = target({s.edge, -s.sign});
            }
            loops.push_back(std::move(loop));
        }
    }
    auto gain = [&](Step s, double delta) {
        double q = out.rate[s.edge] * s.sign + delta;
        return s.sign * edges[s.edge].head - resistance[s.edge] * q * std::abs(q);
    };
    auto residual = [&](const Path &loop, double delta) {
        double error = 0;
        for (auto s : loop)
            error += gain(s, delta);
        if (!std::isfinite(error))
            throw std::invalid_argument("pressure range");
        return error;
    };
    constexpr double tolerance = 1e-10;
    for (int sweep = 0; !loops.empty(); sweep++) {
        if (sweep == 512)
            throw std::runtime_error("pressure network did not converge");
        bool balanced = true;
        for (const auto &loop : loops) {
            if (std::abs(residual(loop, 0)) <= tolerance)
                continue;
            balanced = false;
            // Each edge gain decreases monotonically. The roots of the
            // individual gains bracket the root of their sum.
            double lo = 0, hi = 0;
            for (auto s : loop) {
                double h = s.sign * edges[s.edge].head;
                double root =
                    std::copysign(std::sqrt(std::abs(h) / resistance[s.edge]), h) - s.sign * out.rate[s.edge];
                lo = std::min(lo, root);
                hi = std::max(hi, root);
            }
            for (int k = 0; k < 60; k++) {
                double mid = std::midpoint(lo, hi);
                if (residual(loop, mid) > 0)
                    lo = mid;
                else
                    hi = mid;
            }
            for (auto s : loop)
                out.rate[s.edge] += s.sign * std::midpoint(lo, hi);
        }
        if (balanced)
            break;
    }
    // Recover pressures, fixing one arbitrary zero per sealed component.
    std::vector<bool> visited(rooms + 1);
    for (size_t root = 0; root <= rooms; root++) {
        if (visited[root])
            continue;
        visited[root] = true;
        std::vector<size_t> queue{root};
        for (size_t j = 0; j < queue.size(); j++) {
            size_t n = queue[j];
            for (auto s : tree[n]) {
                size_t dest = target(s);
                if (visited[dest])
                    continue;
                visited[dest] = true;
                out.pressure[dest] = out.pressure[n] + gain(s, 0);
                if (!std::isfinite(out.pressure[dest]))
                    throw std::invalid_argument("pressure range");
                queue.push_back(dest);
            }
        }
    }
    return out;
}
} // namespace spatial
