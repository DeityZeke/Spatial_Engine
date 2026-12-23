#include "surfaces.hpp"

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
} // namespace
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
