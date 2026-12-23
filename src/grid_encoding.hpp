#pragma once
#include "spatial.hpp"
#include <bit>

namespace preview {
// A candidate for a bounded allocation of regular grid geometry. Endpoints
// include the far boundary. Never silently round a coordinate to fit.
struct GridEncoding {
    std::array<spatial::Cell, 3> origin;
    spatial::Cell stride;
    unsigned bits;
    static std::optional<GridEncoding> choose(std::span<const spatial::GridBox> boxes, bool coarsen) {
        if (boxes.empty())
            return {};
        auto origin = boxes.front().lo;
        for (auto &g : boxes) {
            g.bounds();
            for (int i = 0; i < 3; i++)
                origin[i] = std::min(origin[i], g.lo[i]);
        }
        std::uint64_t combined = 0;
        for (auto &g : boxes)
            for (int i = 0; i < 3; i++)
                combined |= (g.lo[i] - origin[i]) | (g.hi[i] - origin[i]);
        int shift = coarsen ? std::min(10, std::countr_zero(combined)) : 0;
        unsigned width = std::bit_width(combined >> shift);
        if (width > 16)
            return {};
        return GridEncoding{origin, spatial::Cell(1) << shift, width <= 8 ? 8u : 16u};
    }
    std::array<unsigned, 3> encode(spatial::Vec p) const {
        std::array<unsigned, 3> result{};
        for (int i = 0; i < 3; i++) {
            double units = (p[i] / spatial::pitch - origin[i]) / stride;
            if (!(units >= 0 && units < (1u << bits)) || units != std::floor(units))
                throw std::range_error("grid boundary outside allocation");
            result[i] = unsigned(units);
        }
        return result;
    }
};
} // namespace preview
