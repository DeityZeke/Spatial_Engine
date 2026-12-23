# Source code

The C++20 spatial target has no host, GPU or simulation dependency. [spatial.hpp](spatial.hpp) exposes metre coordinates, signed cell indexing, half-open grid regions, box subtraction and a linear reference ray query over boxes, grid boxes and triangle surfaces. [exchange.hpp](exchange.hpp) provides independent lumped heat, ventilation and collector calculations. The optional [Vulkan preview](preview.hpp) consumes scene geometry. The [games](../games/README.md) own their interaction and presentation rules.

The [experiment](../docs/decisions/Foundation_Experiment.md) uses value copies for retained scenes. Ray directions are normalized. A query can report a known hit beyond an unavailable box with incomplete nearest evidence. Inside starts return the outgoing surface, zero-distance crossings count and equal distances choose the lowest ID. Parallel box faces follow half-open ownership, isolated grazing contacts are excluded, and noncoplanar triangles include their edges. This is per-primitive surface traversal. It does not merge touching solids into one shell. Geometry inputs are expected to be finite and well formed.

## Passage measurements and air exchange

`Scene::passages` returns disjoint clear boxes across a supplied panel. It merges clear tiles into runs and joins adjacent runs with identical spans. A nonrectangular opening may yield several rectangles. An empty list means no through path. Missing coverage returns no list. The clearing scans four wall panels this way and uses `opening` for the flue.

`Scene::opening` measures projected clear area and centroid across a supplied straight channel. The caller chooses a Cartesian axis and places both ends in air. It partitions the cross section at projected blocker bounds and queries each tile centre against local geometry. This reference method targets axis-aligned boxes and complete rectangular mesh panels. A single oblique triangle, a bent duct or a highly fragmented scene exceeds its guarantees. Overlapping unavailable coverage returns no measurement. A measured area of zero means blocked. The caller ignores the centroid in that case.

`balanceAir` takes opening areas in m² and external pressure divided by density in m²/s². It solves for one room pressure by bisection with a common discharge coefficient of 0.62. Signed volume rates in m³/s sum to zero within numerical tolerance. The host supplies pressure terms, boundaries and heat sources. The solver assumes constant density for flow balance.

[LayeredAir](layers.hpp) advances two internally mixed volumes and a thermal lining with one explicit transport step. The caller supplies separate incoming and outgoing flows per layer, heat, tracer source, circulation and mixing rates. The solver moves heat and tracer at donor concentrations and redirects excess volume across the interface at either volume limit. It reports net heat lost to the environment and tracer carried out. Unbalanced inputs and unstable transport steps are rejected before publication. The caller adds any incoming tracer after this step.

Each layer stores an oxygen volume fraction. Multiply it by current layer volume to get the oxygen inventory in equivalent m³ at the model's fixed density. Inflows carry the specified exterior fraction. Outflow and internal transfers use the donor's old fraction. The caller supplies per-layer consumption rates and receives integrated oxygen input, output and use. Untracked reaction products replace consumed oxygen at equal volume. The update rejects invalid fractions, negative use or overdraft before publishing either layer. The [clearing](../games/clearing/README.md#oxygen-and-fire) owns its ignition, combustion and player response rules.

## Analytical parcels

[Parcel](parcels.hpp) represents a finite, positive-radius sphere of nonnegative tracer. Its concentration falls as the square of one minus squared relative distance and integrates to the parcel inventory. `collect` samples concentration times incoming volume for all destinations together. If demand exceeds a parcel's inventory, each request receives the same fraction of its demand. The function debits the parcel and adds to the caller's receipts. Start with zero receipts each step and accumulate across source pools in a common coordinate frame.

The clearing samples each incoming band at three positions across and two heights per occupied layer. Its [host](../games/clearing/clearing.cpp) owns the pressure terms, opening labels, layer assignments and order of updates. Roof deflection, dispersal, optics, wind trails and breathing are specific to this experiment.

See [tests](../tests/README.md) and [query contracts](../docs/Spatial_Addressing_and_Query_Contracts.md) for current coverage and longer-term obligations.
