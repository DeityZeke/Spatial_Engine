#include "property.hpp"

namespace spatial {
Partition partition(std::span<const Box> filled, Box cut) {
    auto require = [](bool ok) {
        if (!ok)
            throw std::invalid_argument("cut requires disjoint, fully covered material and a remainder");
    };
    auto tool = alignedBox(cut);
    auto missing = tool.count();
    Partition result;
    for (size_t i = 0; i < filled.size(); i++) {
        auto box = alignedBox(filled[i]);
        for (size_t j = 0; j < i; j++)
            require(volume(intersection(filled[i], filled[j])) == 0);
        for (auto slab : box.subtract(tool))
            result.remainder.push_back({slab.bounds(), i});
        auto inside = intersection(filled[i], cut);
        if (volume(inside) > 0) {
            auto count = alignedBox(inside).count();
            require(count <= missing);
            missing -= count;
            result.removed.push_back({inside, i});
        }
    }
    require(!missing && !result.remainder.empty());
    return result;
}
std::vector<Fragment> recoverSupport(std::vector<Fragment> input) {
    std::map<size_t, std::vector<GridBox>> groups;
    for (size_t i = 0; i < input.size(); i++) {
        for (size_t j = 0; j < i; j++)
            if (volume(intersection(input[i].support, input[j].support)))
                throw std::invalid_argument("overlapping ownership");
        groups[input[i].source].push_back(alignedBox(input[i].support));
    }
    std::vector<Fragment> out;
    for (auto &[source, boxes] : groups) {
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
            out.push_back({cover.bounds(), source});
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
            out.push_back({b.bounds(), source});
    }
    return out;
}
} // namespace spatial
