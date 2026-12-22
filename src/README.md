# Source code

The C++20 spatial target has no host, GPU or simulation dependency. [spatial.hpp](spatial.hpp) exposes metre coordinates, signed cell indexing, half-open grid regions, box subtraction and a linear reference ray query over boxes, grid boxes and triangle surfaces. [exchange.hpp](exchange.hpp) provides independent lumped heat, ventilation and collector calculations. The optional [Vulkan preview](preview.hpp) consumes scene geometry. The [games](../games/README.md) own their interaction and presentation rules.

The [experiment](../docs/decisions/Foundation_Experiment.md) uses value copies for retained scenes. Ray directions are normalized. A query can report a known hit beyond an unavailable box with incomplete nearest evidence. Inside starts return the outgoing surface, zero-distance crossings count and equal distances choose the lowest ID. Parallel box faces follow half-open ownership, isolated grazing contacts are excluded, and noncoplanar triangles include their edges. This is per-primitive surface traversal. It does not merge touching solids into one shell. Geometry inputs are expected to be finite and well formed.

## Passage measurements and air exchange

`Scene::opening` measures projected clear area and centroid across a supplied straight channel. The caller chooses a Cartesian axis and places both ends in air. It partitions the cross section at projected blocker bounds and queries each tile centre against local geometry. This reference method targets axis-aligned boxes and complete rectangular mesh panels. A single oblique triangle, a bent duct or a highly fragmented scene exceeds its guarantees. Overlapping unavailable coverage returns no measurement. A measured area of zero means blocked. The caller ignores the centroid in that case.

`balanceAir` takes opening areas in m² and external pressure divided by density in m²/s². It solves for one room pressure by bisection with a common discharge coefficient of 0.62. Signed volume rates in m³/s sum to zero within numerical tolerance. The host supplies pressure terms, boundaries and heat sources. The solver assumes constant density for flow balance.

[LayeredAir](layers.hpp) advances two internally mixed volumes and a thermal lining with one explicit transport step. The caller supplies separate incoming and outgoing flows per layer, heat, tracer source, circulation and mixing rates. Inflow is tracer-free. The solver moves heat and tracer at donor concentrations and redirects excess volume across the interface at either volume limit. It reports net heat lost to the environment and tracer carried out. Unbalanced inputs and unstable transport steps are rejected before publication. The clearing chooses the plume, optics and elevation mapping.

See [tests](../tests/README.md) and [query contracts](../docs/Spatial_Addressing_and_Query_Contracts.md) for current coverage and longer-term obligations.
