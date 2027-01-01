#pragma once
#include <array>
#include <cstdint>

namespace clearing::flora {
enum Kind : unsigned { shortgrass, tallgrass, tussock, sedge, reed, cattail, fern, clover, daisy, lupine, scrub, litter, lily, count };
enum Pigment : unsigned { shade, leaf, tip, straw, wood, petal, pollen, pale };
using Cell=std::uint16_t;
constexpr int width=32,height=64;
using Model=std::array<Cell,width*width*height>;
Model sculpt(Kind kind, unsigned variant);
} // namespace clearing::flora
