#include "surfaces.hpp"
#include <numbers>

namespace spatial {
namespace {
void validate(Box b) {
    for (int i = 0; i < 3; i++)
        if (!(b.lo[i] < b.hi[i]) || !std::isfinite(b.hi[i] - b.lo[i]))
            throw std::invalid_argument("invalid surface support");
}
void set(Vec &p, int i, double x) {
    (i == 0 ? p.x : i == 1 ? p.y : p.z) = x;
}
SurfacePatch face(Box b, int axis, bool positive) {
    if (positive)
        set(b.lo, axis, b.hi[axis]);
    else
        set(b.hi, axis, b.lo[axis]);
    return {b, axis, positive};
}
// Trim one uncovered rectangle to the common centre and retain only the
// surrounding strips. Further neighbours can only remove remaining area.
void subtract(SurfacePatch patch, Box cut, std::vector<SurfacePatch> &out) {
    auto &b = patch.bounds;
    for (int i = 0; i < 3; i++) {
        if (i != patch.axis && (cut.lo[i] >= b.hi[i] || b.lo[i] >= cut.hi[i])) {
            out.push_back(patch);
            return;
        }
    }
    for (int i = 0; i < 3; i++) {
        if (i == patch.axis)
            continue;
        if (b.lo[i] < cut.lo[i]) {
            auto strip = patch;
            set(strip.bounds.hi, i, cut.lo[i]);
            out.push_back(strip);
            set(b.lo, i, cut.lo[i]);
        }
        if (b.hi[i] > cut.hi[i]) {
            auto strip = patch;
            set(strip.bounds.lo, i, cut.hi[i]);
            out.push_back(strip);
            set(b.hi, i, cut.hi[i]);
        }
    }
}
void validatePatch(const SurfacePatch &p) {
    auto [lo, hi] = p.bounds;
    int a = p.axis;
    if (a < 0 || a > 2)
        throw std::invalid_argument("invalid patch axis");
    int u = (a + 1) % 3, v = (a + 2) % 3;
    if (!std::isfinite(length(lo)) || !std::isfinite(length(hi)) || lo[a] != hi[a] ||
        !(lo[u] < hi[u] && lo[v] < hi[v]) || !std::isfinite(p.area()) || p.area() <= 0)
        throw std::invalid_argument("invalid projection");
}
Vec sample(const SurfacePatch &p, unsigned i, unsigned j, unsigned n) {
    auto [lo, hi] = p.bounds;
    int u = (p.axis + 1) % 3, v = (p.axis + 2) % 3;
    Vec point = lo;
    set(point, u, std::lerp(lo[u], hi[u], (i + .5) / n));
    set(point, v, std::lerp(lo[v], hi[v], (j + .5) / n));
    return point;
}
double facing(const SurfacePatch &p, Vec direction) {
    return p.positive ? direction[p.axis] : -direction[p.axis];
}
} // namespace
std::optional<double> exchangeArea(const SurfacePatch &a, const SurfacePatch &b, const Scene &blockers,
                                   unsigned n) {
    validatePatch(a);
    validatePatch(b);
    if (!n || n > 32)
        throw std::invalid_argument("invalid area sample count");
    auto faces = [](const SurfacePatch &p, const SurfacePatch &q) {
        return facing(p, (p.positive ? q.bounds.hi : q.bounds.lo) - p.bounds.lo) > 0;
    };
    if (!faces(a, b) || !faces(b, a))
        return 0;
    double sum = 0;
    for (unsigned i = 0; i < n * n; i++) {
        Vec start = sample(a, i / n, i % n, n);
        for (unsigned j = 0; j < n * n; j++) {
            Vec ray = sample(b, j / n, j % n, n) - start;
            double x = facing(a, ray), y = -facing(b, ray);
            if (x <= 0 || y <= 0)
                continue;
            double r2 = dot(ray, ray);
            auto hit = blockers.first(start, ray, std::sqrt(r2));
            if (!hit.complete)
                return {};
            if (!hit.closestKnown)
                sum += (x / r2) * (y / r2);
        }
    }
    double area = sum * (a.area() / (n * n)) * (b.area() / (n * n)) / std::numbers::pi;
    if (!std::isfinite(area))
        throw std::invalid_argument("exchange area out of range");
    return area;
}
std::optional<double> visibleSolidAngle(Vec source, const SurfacePatch &p, const Scene &blockers,
                                        unsigned n) {
    validatePatch(p);
    if (!n || n > 1024 || !std::isfinite(length(source)))
        throw std::invalid_argument("invalid projection");
    auto lo = p.bounds.lo;
    int a = p.axis;
    double height = (source[a] - lo[a]) * (p.positive ? 1 : -1);
    if (height <= 0)
        return 0;
    double sum = 0;
    for (unsigned i = 0; i < n; ++i)
        for (unsigned j = 0; j < n; ++j) {
            Vec point = sample(p, i, j, n);
            auto ray = point - source;
            double r = length(ray);
            auto hit = blockers.first(source, ray, r);
            if (!hit.complete)
                return {};
            if (!hit.closestKnown)
                sum += (height / r) / r / r;
        }
    double angle = sum * (p.area() / (n * n));
    if (!std::isfinite(angle))
        throw std::invalid_argument("projection out of range");
    return angle;
}
double SurfacePatch::area() const {
    Vec d = bounds.hi - bounds.lo;
    return d[(axis + 1) % 3] * d[(axis + 2) % 3];
}
double SurfacePatch::above(double y) const {
    // On the dividing plane, the outward side selects the adjacent medium.
    if (axis == 1)
        return (bounds.lo.y > y || (bounds.lo.y == y && positive)) ? area() : 0;
    return (bounds.hi.y - std::clamp(y, bounds.lo.y, bounds.hi.y)) *
           (bounds.hi[2 - axis] - bounds.lo[2 - axis]);
}
double BoxSurface::above(double y) const {
    if (!std::isfinite(y))
        throw std::invalid_argument("invalid surface level");
    double sum = 0;
    for (auto &p : patches)
        sum += p.above(y);
    return std::min(sum, exposed);
}
std::optional<SurfacePatch> faceContact(Box a, Box b) {
    for (int axis = 0; axis < 3; axis++) {
        bool positive = a.hi[axis] == b.lo[axis];
        if (!positive && a.lo[axis] != b.hi[axis])
            continue;
        auto p = face(a, axis, positive);
        for (int i = 0; i < 3; i++)
            if (i != axis) {
                double lo = std::max(a.lo[i], b.lo[i]), hi = std::min(a.hi[i], b.hi[i]);
                if (lo >= hi)
                    return {};
                set(p.bounds.lo, i, lo);
                set(p.bounds.hi, i, hi);
            }
        return p;
    }
    return {};
}
BoxSurface surfaceExposure(Box target, std::span<const Box> neighbours) {
    validate(target);
    BoxSurface result;
    result.patches.reserve(6);
    for (int axis = 0; axis < 3; axis++)
        for (bool positive : {false, true}) {
            auto p = face(target, axis, positive);
            result.total += p.area();
            if (!(p.area() > 0) || !std::isfinite(result.total))
                throw std::invalid_argument("surface area out of range");
            result.patches.push_back(p);
        }
    std::vector<SurfacePatch> next;
    for (auto b : neighbours) {
        validate(b);
        bool penetrates = true;
        for (int i = 0; i < 3; i++)
            penetrates &= b.lo[i] < target.hi[i] && b.hi[i] > target.lo[i];
        if (penetrates)
            throw std::invalid_argument("interpenetrating surface supports");
        auto cut = faceContact(target, b);
        if (!cut)
            continue;
        next.clear();
        for (auto &p : result.patches) {
            if (p.axis == cut->axis && p.positive == cut->positive)
                subtract(p, cut->bounds, next);
            else
                next.push_back(p);
        }
        next.swap(result.patches);
    }
    for (auto &p : result.patches)
        result.exposed += p.area();
    return result;
}
} // namespace spatial
