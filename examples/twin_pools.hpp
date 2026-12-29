#pragma once
#include "terrain_water.hpp"

// Survey landmarks, not plumbing. The first two picks are crest cells
// shared by two closed terraces in the unmodified seed 3701 landscape.
namespace twins {
using namespace spatial;
using Port=TerrainWater::Port;
inline constexpr TerrainWater::Site site{280,258,22,16,292,266,TerrainWater::Receiver{291,267,267}};
inline constexpr TerrainWater::Cell mainCut{291,50,266},bypass{292,50,267},landing{291,49,267};
constexpr unsigned index(int x,int z){return (z-site.z)*site.width+(x-site.x);}
}
