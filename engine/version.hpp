#pragma once

// Feature releases increment the third component and reset the tuning counter.
#define SPATIAL_ENGINE_VERSION "0.1.12:0"
namespace spatial {
inline constexpr char version[] = SPATIAL_ENGINE_VERSION;
}
