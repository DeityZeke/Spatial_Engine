#include "property.hpp"
#include "support_validation.hpp"

namespace spatial {
Partition partition(std::span<const Box> filled, Box cut) {
    auto require = [](bool ok) {
        if (!ok)
            throw std::invalid_argument("cut requires disjoint, fully covered material and a remainder");
    };
    auto tool = alignedBox(cut);
    auto missing = tool.count();
    Partition result;
    result.remainder.reserve(filled.size());
    for (size_t i = 0; i < filled.size(); i++) {
        auto box = alignedBox(filled[i]);
        auto inside = intersection(filled[i], cut);
        if (volume(inside) > 0) {
            if (inside != filled[i])
                for (auto slab : box.subtract(tool))
                    result.remainder.push_back({slab.bounds(), i});
            auto count = alignedBox(inside).count();
            require(count <= missing);
            missing -= count;
            result.removed.push_back({inside, i});
        } else
            result.remainder.push_back({filled[i], i});
    }
    require(!missing && !result.remainder.empty() && detail::disjoint(filled, std::identity{}));
    return result;
}
std::vector<Fragment> recoverSupport(std::vector<Fragment> input) {
    auto less = [](const Fragment &a, const Fragment &b) { return a.source < b.source; };
    if (!std::is_sorted(input.begin(), input.end(), less))
        std::sort(input.begin(), input.end(), less);
    for (auto &part : input)
        alignedBox(part.support).count();
    if (!detail::disjoint(input, &Fragment::support))
        throw std::invalid_argument("overlapping ownership");
    std::vector<GridBox> boxes;
    size_t write = 0;
    for (size_t first = 0; first < input.size();) {
        auto source = input[first].source;
        auto end = first + 1;
        while (end < input.size() && input[end].source == source)
            end++;
        if (end == first + 1) {
            input[write++] = input[first++];
            continue;
        }
        boxes.clear();
        while (first < end)
            boxes.push_back(alignedBox(input[first++].support));
        GridBox cover = boxes.front();
        for (auto &b : boxes)
            for (int d = 0; d < 3; d++) {
                cover.lo[d] = std::min(cover.lo[d], b.lo[d]);
                cover.hi[d] = std::max(cover.hi[d], b.hi[d]);
            }
        // A disjoint tiling can fill the bounds without any mergeable pair.
        auto missing = cover.count();
        for (auto &b : boxes)
            missing -= b.count();
        if (!missing) {
            input[write++] = {cover.bounds(), source};
            continue;
        }
        size_t previous;
        do {
            previous = boxes.size();
            for (int axis = 0; axis < 3; axis++) {
                auto key = [&](const GridBox &b) {
                    int u = (axis + 1) % 3, v = (axis + 2) % 3;
                    return std::array{b.lo[u], b.hi[u], b.lo[v], b.hi[v]};
                };
                std::sort(boxes.begin(), boxes.end(), [&](auto &a, auto &b) {
                    return key(a) == key(b) ? a.lo[axis] < b.lo[axis] : key(a) < key(b);
                });
                size_t n = 0;
                for (auto b : boxes) {
                    if (n && key(boxes[n - 1]) == key(b) && boxes[n - 1].hi[axis] == b.lo[axis])
                        boxes[n - 1].hi[axis] = b.hi[axis];
                    else
                        boxes[n++] = b;
                }
                boxes.resize(n);
            }
        } while (previous != boxes.size());
        for (auto &b : boxes)
            input[write++] = {b.bounds(), source};
    }
    input.resize(write);
    return input;
}
} // namespace spatial
