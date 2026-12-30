#pragma once
#include "spatial.hpp"
#include <array>

namespace formations {
// Survey tool widths in metres. The chart, the address lattice and the
// physical solvers each retain their own representation and resolution.
struct TerrainScales {
    static constexpr double microvoxel=8*spatial::pitch;
    static constexpr double fineDetail=2*microvoxel;
    static constexpr double detail=4*microvoxel;
    static constexpr double fine=8*microvoxel;
    static constexpr double small=16*microvoxel;
    static constexpr double standard=32*microvoxel;
    static constexpr double half=64*microvoxel;
    static constexpr double large=128*microvoxel;
    static constexpr std::array ordinary{standard,small,fine};
};

// These values are exact in binary. Earlier outcrop saves encode stroke
// coordinates and lengths in microvoxels, including for larger tools.
static_assert(TerrainScales::microvoxel==1./128 && TerrainScales::large==1.);
static_assert(TerrainScales::ordinary==std::array{.25,.125,.0625});
static_assert(TerrainScales::standard*TerrainScales::standard*TerrainScales::standard==.015625);
} // namespace formations
