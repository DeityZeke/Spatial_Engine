#pragma once
#include "spatial.hpp"

namespace spatial {
struct AirPanels;
// Read-only view of the half-metre interfaces compiled by IndependentAir.
// Ordered by normal, plane, then the two in-plane tile coordinates.
struct AirTile {Vec low,high;int axis;double open;};
std::span<const AirTile> panelTiles(const AirPanels &,Vec dimensions);
} // namespace spatial
