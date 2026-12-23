#pragma once
#include "property.hpp"
#include <functional>
#include <type_traits>

namespace spatial::detail {
// Positive-volume overlap only. Callers validate finite, nonempty supports
// before sorting. Touching faces are legal. Keep caller and file order intact.
template <class Records, class Bounds> bool disjoint(const Records &records, Bounds project) {
    auto bounds = [&](auto &item) -> const Box & { return std::invoke(project, item); };
    static_assert(std::is_lvalue_reference_v<decltype(std::invoke(project, records.front()))>);
    auto overlap = [](Box a, Box b) {
        return a.lo.x < b.hi.x && b.lo.x < a.hi.x && a.lo.y < b.hi.y && b.lo.y < a.hi.y && a.lo.z < b.hi.z &&
               b.lo.z < a.hi.z;
    };
    if (records.size() <= 16) {
        for (size_t i = 0; i < records.size(); i++)
            for (size_t j = 0; j < i; j++)
                if (overlap(bounds(records[i]), bounds(records[j])))
                    return false;
        return true;
    }
    // Sweep along the axis with the lowest mean relative interval length.
    std::vector<const Box *> sorted;
    sorted.reserve(records.size());
    Box extent = bounds(records.front());
    Vec sum{};
    for (auto &item : records) {
        const Box &b = bounds(item);
        sorted.push_back(&b);
        sum = sum + (b.hi - b.lo);
        extent.lo = {std::min(extent.lo.x, b.lo.x), std::min(extent.lo.y, b.lo.y),
                     std::min(extent.lo.z, b.lo.z)};
        extent.hi = {std::max(extent.hi.x, b.hi.x), std::max(extent.hi.y, b.hi.y),
                     std::max(extent.hi.z, b.hi.z)};
    }
    Vec span = extent.hi - extent.lo;
    int axis = 0;
    for (int d = 1; d < 3; d++)
        if (sum[d] / span[d] < sum[axis] / span[axis])
            axis = d;
    auto earlier = [axis](auto a, auto b) { return a->lo[axis] < b->lo[axis]; };
    if (!std::is_sorted(sorted.begin(), sorted.end(), earlier))
        std::sort(sorted.begin(), sorted.end(), earlier);
    for (size_t i = 0; i < sorted.size(); i++) {
        auto a = sorted[i];
        for (size_t j = i + 1; j < sorted.size() && sorted[j]->lo[axis] < a->hi[axis]; j++)
            if (overlap(*a, *sorted[j]))
                return false;
    }
    return true;
}
} // namespace spatial::detail
