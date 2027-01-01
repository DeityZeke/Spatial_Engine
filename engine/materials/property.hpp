#pragma once
#include "changes.hpp"

namespace spatial {
// A snapshot of a piecewise constant property on disjoint local boxes.
// The provider supplies the partition, units, default and overlap semantics.
template <class T> struct RegionValue {
    Box support;
    T value;
    bool active{};
};
template <class T> struct PropertyView {
    DomainId domain;
    Revision revision;
    std::span<const RegionValue<T>> regions;
    const RegionValue<T> *sample(Vec local) const {
        for (auto &r : regions)
            if (r.support.contains(local))
                return &r;
        return nullptr;
    }
    size_t active() const {
        return std::count_if(regions.begin(), regions.end(), [](auto &r) { return r.active; });
    }
};
inline double volume(Box b) {
    auto d = b.hi - b.lo;
    return d.x > 0 && d.y > 0 && d.z > 0 ? d.x * d.y * d.z : 0;
}
inline Box intersection(Box a, Box b) {
    return {{std::max(a.lo.x, b.lo.x), std::max(a.lo.y, b.lo.y), std::max(a.lo.z, b.lo.z)},
            {std::min(a.hi.x, b.hi.x), std::min(a.hi.y, b.hi.y), std::min(a.hi.z, b.hi.z)}};
}
inline double spanOf(Box b) {
    auto d = b.hi - b.lo;
    return std::max({d.x, d.y, d.z});
}
// Grow only records intersecting the requested volume. The provider owns
// prolongation, including partitioning any extensive quantities.
template <class T, class Split>
void refineRegions(std::vector<RegionValue<T>> &records, Box focus, double spacing, size_t budget,
                   Split split) {
    if (!(volume(focus) > 0 && spacing > 0 && std::isfinite(volume(focus) + spacing)))
        throw std::invalid_argument("invalid property refinement");
    for (size_t i = 0; i < records.size(); i++) {
        while (volume(intersection(records[i].support, focus)) > 0 && spanOf(records[i].support) > spacing) {
            if (records.size() >= budget)
                throw std::length_error("property refinement budget");
            Box a = records[i].support, b = a;
            Vec d = a.hi - a.lo;
            int axis = d.x >= d.y && d.x >= d.z ? 0 : d.y >= d.z ? 1 : 2;
            double mid = a.lo[axis] + d[axis] * .5;
            if (!(mid > a.lo[axis] && mid < a.hi[axis]))
                throw std::range_error("property precision");
            if (axis == 0)
                a.hi.x = b.lo.x = mid;
            else if (axis == 1)
                a.hi.y = b.lo.y = mid;
            else
                a.hi.z = b.lo.z = mid;
            auto [left, right] = split(records[i].value, a, b);
            auto active = records[i].active;
            records[i] = {a, left, active};
            records.push_back({b, right, active});
        }
    }
}
} // namespace spatial
