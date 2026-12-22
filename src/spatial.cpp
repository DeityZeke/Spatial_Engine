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
    if (!std::isfinite(norm) || norm == 0 || !std::isfinite(length(o)) || !std::isfinite(reach) || reach < 0)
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
std::optional<Aperture> Scene::opening(Box channel, int axis) const {
    if (axis < 0 || axis > 2 || !std::isfinite(length(channel.hi - channel.lo)))
        throw std::invalid_argument("invalid channel");
    for (int i = 0; i < 3; ++i)
        if (channel.lo[i] >= channel.hi[i])
            throw std::invalid_argument("empty channel");
    auto overlaps = [&](Box b) {
        for (int i = 0; i < 3; ++i)
            if (b.hi[i] <= channel.lo[i] || b.lo[i] >= channel.hi[i])
                return false;
        return true;
    };
    for (Box missing : unavailable)
        if (overlaps(missing))
            return std::nullopt;

    // Partition at projected edges, so even a very narrow unobstructed strip gets a ray.
    // Each rectangular tile contributes once regardless of overlapping blockers.
    const int u = (axis + 1) % 3, v = (axis + 2) % 3;
    std::vector<double> xs{channel.lo[u], channel.hi[u]}, ys{channel.lo[v], channel.hi[v]};
    Scene local;
    for (auto &item : items) {
        Box bounds;
        if (auto t = std::get_if<Triangle>(&item.shape)) {
            auto range = [&](int i) { return std::array{t->a[i], t->b[i], t->c[i]}; };
            auto low = [&](int i) { return std::ranges::min(range(i)); };
            auto high = [&](int i) { return std::ranges::max(range(i)); };
            bounds = {{low(0), low(1), low(2)}, {high(0), high(1), high(2)}};
        } else if (auto grid = std::get_if<GridBox>(&item.shape))
            bounds = grid->bounds();
        else
            bounds = std::get<Box>(item.shape);
        if (!overlaps(bounds))
            continue;
        local.items.push_back(item);
        xs.push_back(std::max(bounds.lo[u], channel.lo[u]));
        xs.push_back(std::min(bounds.hi[u], channel.hi[u]));
        ys.push_back(std::max(bounds.lo[v], channel.lo[v]));
        ys.push_back(std::min(bounds.hi[v], channel.hi[v]));
    }
    for (auto cuts : {&xs, &ys}) {
        std::sort(cuts->begin(), cuts->end());
        cuts->erase(std::unique(cuts->begin(), cuts->end()), cuts->end());
    }
    constexpr Vec axes[] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    double depth = channel.hi[axis] - channel.lo[axis];
    Aperture result;
    for (size_t i = 1; i < xs.size(); ++i)
        for (size_t j = 1; j < ys.size(); ++j) {
            Vec start = axes[axis] * channel.lo[axis] + axes[u] * ((xs[i] + xs[i - 1]) * .5) +
                        axes[v] * ((ys[j] + ys[j - 1]) * .5);
            if (local.first(start, axes[axis], depth).closestKnown)
                continue;
            double area = (xs[i] - xs[i - 1]) * (ys[j] - ys[j - 1]);
            double bottom = u == 1 ? xs[i - 1] : v == 1 ? ys[j - 1] : channel.lo.y;
            double top = u == 1 ? xs[i] : v == 1 ? ys[j] : channel.hi.y;
            result.bottom = result.area ? std::min(result.bottom, bottom) : bottom;
            result.top = result.area ? std::max(result.top, top) : top;
            result.area += area;
            result.centre = result.centre + (start + axes[axis] * (depth * .5)) * area;
        }
    if (result.area > 0)
        result.centre = result.centre * (1 / result.area);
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
