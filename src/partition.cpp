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
} // namespace spatial
