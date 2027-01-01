#pragma once
#include "spatial.hpp"

namespace spatial {
// A planar rectangle in world metres. The normal points out of the first box.
struct SurfacePatch {
    Box bounds;
    int axis;
    bool positive;
    double area() const;
    double above(double y) const;
};
// Requires finite, positive, non-interpenetrating boxes. Edge/point contacts
// and nonzero gaps have no patch. No tolerance or inferred interior.
std::optional<SurfacePatch> faceContact(Box a, Box b);
struct BoxSurface {
    double total{}, exposed{};         // m²
    std::vector<SurfacePatch> patches; // uncovered, disjoint within each face
    double above(double y) const;
};
// Neighbour descriptions may overlap one another. Their union covers the
// target once. Reject penetration into the target. No visibility or flow test.
BoxSurface surfaceExposure(Box target, std::span<const Box> neighbours);
// Midpoint estimate in steradians. Include intervening opaque geometry,
// exclude the receiver itself. Unknown paths make the result incomplete.
std::optional<double> visibleSolidAngle(Vec source, const SurfacePatch &receiver, const Scene &blockers,
                                        unsigned samplesPerAxis);
// Double midpoint estimate of the reciprocal diffuse exchange area (m²).
// Both endpoint solids must be excluded from blockers. Budget across patches separately.
std::optional<double> exchangeArea(const SurfacePatch &, const SurfacePatch &, const Scene &blockers,
                                   unsigned samplesPerAxis);
} // namespace spatial
