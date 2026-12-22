#include "spatial.hpp"
#include <limits>

namespace spatial {
Cell index(double m) {
    double scaled = m / pitch;
    if (!std::isfinite(scaled) || scaled < -limit || scaled >= limit)
        throw std::out_of_range("grid coordinate");
    return Cell(std::floor(scaled));
}
Box GridBox::bounds() const {
    for (int i = 0; i < 3; ++i)
        if (lo[i] < -limit || hi[i] > limit || lo[i] >= hi[i])
            throw std::out_of_range("grid extent");
    return {{lo[0] * pitch, lo[1] * pitch, lo[2] * pitch}, {hi[0] * pitch, hi[1] * pitch, hi[2] * pitch}};
}
std::uint64_t GridBox::count() const {
    bounds();
    std::uint64_t n = 1;
    for (int i = 0; i < 3; i++) {
        auto side = std::uint64_t(hi[i] - lo[i]);
        if (n > std::numeric_limits<std::uint64_t>::max() / side)
            throw std::overflow_error("cell count");
        n *= side;
    }
    return n;
}
std::vector<GridBox> GridBox::subtract(const GridBox &cut) const {
    bounds();
    cut.bounds();
    for (int i = 0; i < 3; i++)
        if (lo[i] >= cut.hi[i] || hi[i] <= cut.lo[i])
            return {*this};
    auto core = *this;
    std::vector<GridBox> result;
    for (int i = 0; i < 3; i++) {
        if (core.lo[i] < cut.lo[i]) {
            auto slab = core;
            slab.hi[i] = cut.lo[i];
            result.push_back(slab);
            core.lo[i] = cut.lo[i];
        }
        if (core.hi[i] > cut.hi[i]) {
            auto slab = core;
            slab.lo[i] = cut.hi[i];
            result.push_back(slab);
            core.hi[i] = cut.hi[i];
        }
    }
    return result;
}

namespace {
constexpr double inf = std::numeric_limits<double>::infinity();
double intersect(Box b, Vec o, Vec d, bool gap = false) {
    double entry = -inf, exit = inf;
    for (int i = 0; i < 3; i++) {
        if (d[i] == 0) {
            if (o[i] < b.lo[i] || o[i] >= b.hi[i])
                return inf;
            continue;
        }
        double a = (b.lo[i] - o[i]) / d[i], z = (b.hi[i] - o[i]) / d[i];
        entry = std::max(entry, std::min(a, z));
        exit = std::min(exit, std::max(a, z));
    }
    if (exit < 0 || entry >= exit)
        return inf;
    return gap ? std::max(0., entry) : entry < 0 ? exit : entry;
}
double intersect(GridBox g, Vec o, Vec d) {
    return intersect(g.bounds(), o, d);
}
double intersect(Triangle t, Vec o, Vec d) {
    Vec u = t.b - t.a, v = t.c - t.a, p = cross(d, v), s = o - t.a, q = cross(s, u);
    double det = dot(u, p);
    if (det == 0)
        return inf;
    double a = dot(s, p) / det, b = dot(d, q) / det, r = dot(v, q) / det;
    return a >= 0 && b >= 0 && a + b <= 1 && r >= 0 ? r : inf;
}
} // namespace
Result Scene::first(Vec o, Vec d, double reach) const {
    double norm = length(d);
    if (!std::isfinite(norm) || norm == 0 || !std::isfinite(length(o)) || !std::isfinite(reach) ||
        reach < 0)
        throw std::invalid_argument("invalid ray");
    d = {d.x / norm, d.y / norm, d.z / norm};
    Result result;
    for (auto &item : items) {
        double t = std::visit([&](const auto &shape) { return intersect(shape, o, d); }, item.shape);
        if (t <= reach && (!result.closestKnown || t < reach || item.id < result.closestKnown->id)) {
            result.closestKnown = Hit{item.id, t};
            reach = t;
        }
    }
    for (auto gap : unavailable)
        if (intersect(gap, o, d, true) <= reach)
            result.complete = false;
    return result;
}
void gridBox(Scene &s, Box b, std::uint32_t id, std::uint32_t color) {
    GridBox g;
    for (int i = 0; i < 3; i++) {
        g.lo[i] = index(b.lo[i]);
        g.hi[i] = b.hi[i] == limit * pitch ? limit : index(b.hi[i]);
        if (g.lo[i] * pitch != b.lo[i] || g.hi[i] * pitch != b.hi[i])
            throw std::invalid_argument("unaligned");
    }
    g.bounds();
    s.items.push_back({id, g, color});
}
void meshBox(Scene &s, Box b, std::uint32_t id, std::uint32_t color) {
    auto p = [&](int i) {
        return Vec{i & 1 ? b.hi.x : b.lo.x, i & 2 ? b.hi.y : b.lo.y, i & 4 ? b.hi.z : b.lo.z};
    };
    auto face = [&](int a, int b, int c, int d) {
        s.items.push_back({id, Triangle{p(a), p(b), p(c)}, color});
        s.items.push_back({id, Triangle{p(c), p(d), p(a)}, color});
    };
    face(0, 1, 3, 2);
    face(4, 6, 7, 5);
    face(0, 2, 6, 4);
    face(1, 5, 7, 3);
    face(0, 4, 5, 1);
    face(2, 3, 7, 6);
}
} // namespace spatial
