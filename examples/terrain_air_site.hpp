#pragma once
#include "terrain_air.hpp"

// At the head of a natural gully the roof is only one metre thick.
namespace terrain_air_site {
using spatial::Vec;
inline constexpr spatial::Box bounds{{-264,36,1258},{-241,58,1279}};
inline constexpr Vec wind{0,0,4};
inline constexpr std::array<int,3> cut{-256,47,1269};
inline constexpr Vec aim{-255.5,47.5,1269.5};
inline constexpr Vec eye{-255.5,52.3,1267.1};
inline constexpr Vec outside{-255.5,55.5,1262.5};
inline constexpr Vec inside{-255.5,43.5,1267.5};
inline constexpr Vec vent{-256,48,1269}; // axis 1, positive up
}
