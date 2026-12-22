# Source code

The C++20 spatial target has no host, GPU or simulation dependency. [spatial.hpp](spatial.hpp) exposes metre coordinates, signed cell indexing, half-open grid regions, box subtraction and a linear reference ray query over boxes, grid boxes and triangle surfaces. [exchange.hpp](exchange.hpp) provides independent lumped heat, ventilation and collector calculations. The optional [Vulkan preview](preview.hpp) consumes scene geometry. The [games](../games/README.md) own their interaction and presentation rules.

The [experiment](../docs/decisions/Foundation_Experiment.md) uses value copies for retained scenes. Ray directions are normalized. A query can report a known hit beyond an unavailable box with incomplete nearest evidence. Inside starts return the outgoing surface, zero-distance crossings count and equal distances choose the lowest ID. Parallel box faces follow half-open ownership, isolated grazing contacts are excluded, and noncoplanar triangles include their edges. This is per-primitive surface traversal. It does not merge touching solids into one shell. Geometry inputs are expected to be finite and well formed.

See [tests](../tests/README.md) and [query contracts](../docs/Spatial_Addressing_and_Query_Contracts.md) for current coverage and longer-term obligations.
