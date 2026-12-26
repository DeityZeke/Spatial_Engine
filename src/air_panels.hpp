#pragma once
#include "spatial.hpp"
#include <memory>

namespace spatial {
struct AirPanels;
// Read-only view of the half-metre interfaces compiled by IndependentAir.
// Ordered by normal, plane, then the two in-plane tile coordinates.
struct AirTile {Vec low,high;int axis;double open;bool operator==(const AirTile &) const=default;};
std::span<const AirTile> panelTiles(const AirPanels &,Vec dimensions);
// Pressure only. Slab ownership and material films stay on the full snapshot.
std::shared_ptr<const AirPanels> pressurePanels(const AirPanels &,Box,
                                               const std::shared_ptr<const AirPanels> &previous);
} // namespace spatial
