# GPU rendering and grid encoding

The renderer consumes published descriptions. Keep simulation support, ownership, placement, activation and persistence independent of camera visibility and GPU residency. The current Windows Vulkan compute preview remains the default. The following references and the [local comparison](#local-vulkan-comparison) inform experiments. No external implementation or dependency was imported.

## Reference index

| Reference | Question to investigate |
|---|---|
| [PlanetSmith](https://www.youtube.com/watch?v=LzivS_KzffY) and [Vercidium](https://www.youtube.com/watch?v=40JzyaOYJeY) | User-supplied video leads for editable GPU pools, culling, packed attributes and draw submission. Video contents and external FPS claims were not independently verified. |
| [Vercidium write-up](https://vercidium.com/blog/voxel-world-optimisations/) and [binary greedy meshing](https://github.com/cgerikj/binary-greedy-meshing) | Compare directed runs and occupancy-mask face merging with direct grid traversal. Keep material, shading, damage and seam constraints in the merge rule. |
| [Lithium](Lithium.md) | Compare cached lighting and direct voxel traversal with compact surface descriptions under localized edits. |
| [meshoptimizer](https://github.com/zeux/meshoptimizer) and [Niagara](https://github.com/zeux/niagara) | Test indexed meshes, simplification, meshlets, cluster culling and GPU submission for conventional assets. |
| [Vulkan multi-draw indirect](https://docs.vulkan.org/samples/latest/samples/performance/multi_draw_indirect/README.html) and [mesh shader culling](https://docs.vulkan.org/samples/latest/samples/extensions/mesh_shader_culling/README.html) | Compare conventional indirect submission with optional device-specific mesh shader paths, including visibility preparation and synchronization. |
| [Vulkan Memory Allocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator) | Evaluate allocation budgets, staging, fragmentation and retirement against the existing fixed buffers. |

Use the [reuse and provenance rules](../../AGENTS.md#external-implementation-reuse) before adapting any code. A reference is not a dependency or a measured result.

## Exact local boundaries

Regular grid allocations can use an integer origin in units of 2⁻¹⁰ m. For N cells an axis contains N+1 possible boundaries. Offset codes need enough range to include N. For power-of-two extents the extra far endpoint costs one more bit than a cell index.

| Extent in m | Cells | Cell bits | Boundary bits |
|---:|---:|---:|---:|
| 0.25 | 256 | 8 | 9 |
| 1 | 1,024 | 10 | 11 |
| 4 | 4,096 | 12 | 13 |
| 8 | 8,192 | 13 | 14 |
| 16 | 16,384 | 14 | 15 |
| 32 | 32,768 | 15 | 16 |
| 64 | 65,536 | 16 | 17 |

A 32 m local vertex therefore fits three unsigned 16-bit components, six payload bytes before layout padding. The [prototype](../../src/grid_encoding.hpp) encodes two bounds per tree node. It chooses a shared binary stride from the trailing zero bits common to **all** endpoint offsets, capped at 1 m. Pitches of 1, 2, 4, 8, 16, 32 and 64 minimum steps yield 1,024 through 16 positions per metre. Use 8-bit codes when every offset fits through 255, otherwise 16 through 65,535. The benchmark rejects unrepresentable offsets and any bound that would change during local float reconstruction. A larger allocator could split the allocation or use a wider representation. Keep translations and rotations separate and continuous.

Grid pitch does not constrain triangle vertices, shaped boundaries, orientation descriptors, analytical and procedural surfaces, particle motion or environmental fields. Future tests should compare subcell shape reconstruction, camera-relative origins, indexed surfaces, procedural faces and provider-specific traversal. Preserve physical edits and collision when presentation changes.

## Local Vulkan comparison

Run `build\microvoxel.exe --grid-bench`. The [host](../../games/clearing/windows.cpp) compares the existing 80-byte mixed primitive node with 16-bit and adaptive grid-only nodes on the same preorder tree. [Upload](../../src/preview.cpp) retains the baseline CPU bake and adds range checks and conversion. Both packed layouts include a 16-byte origin and pitch header per allocation, an escape index and colour per node. A 16-bit node takes 20 bytes. The 8-bit node uses 16 bytes including padding. [Shader traversal](../../games/clearing/woodland.comp) decodes endpoints during intersection. The fixed 65,536-node buffer remains allocated at 5 MiB. Savings below are published bytes only.

Three [local Windows Release runs](../../benchmarks/results/2026-12-22-checkpoint-grid.txt) on an RTX 4070 Ti SUPER. Each row gives medians of run means in standard / minimum-pitch / adaptive order. All three fixtures fit 8-bit codes after exact coarsening. Each packed frame was compared to the original at all 1024 × 576 pixels with zero differences for these views.

| Fixture | Boxes / nodes | Uploaded bytes | CPU preparation and upload µs | Frame ms |
|---|---:|---:|---:|---:|
| Turned 16 m solid | 1 / 1 | 80 / 36 / 32 | 0.20 / 0.49 / 0.38 | 0.588 / 0.573 / 0.572 |
| Cut solid and rotated piece | 4 / 6 | 480 / 136 / 112 | 0.66 / 1.23 / 1.23 | 0.584 / 0.593 / 0.584 |
| 64 × 64 varied-height columns | 4,096 / 8,191 | 655,280 / 163,836 / 131,072 | 716 / 1,361 / 1,371 | 1.798 / 1.777 / 1.881 |

The solid and its cut represent 2⁴² logical sites. The column fixture substitutes synthetic display geometry under the same diagnostic shader. Each publication builds and copies the entire hierarchy 2,000 times for the small cases and 30 for columns. Each frame mean uses 60 resident draws after four warmups, including GPU decode, traversal, field shading, queue wait and CPU image copy. The HUD, OS presentation, initial device creation, simulation, field publication, streaming and incremental edits are excluded. No isolated GPU timer or visible primitive counter was used. Column frame ranges overlap. Packing saved about 80% of the column upload but nearly doubled CPU publication time. Keep this path opt-in pending a direct packed builder and larger workloads.

## Next comparisons

- Use equivalent grid, conventional mesh and hybrid scenes with thin foliage, repeated assets and unique edits, large sight lines, moving domains, smoke, localized cuts and mass destruction. Compare surfaces, direct analytical or voxel traversal and meshlets under the same image and interaction checks.
- Share visibility, material, lighting, placement and budget services. Compare instance reuse and independently edited pages. Invalidate by channel and spatial support. Moving a domain should update a transform. Updating temperature should update its field. Rebuild only affected allocation ranges where supported.
- Evaluate paged pools, GPU-generated particle descriptions, hierarchical frustum and occlusion tests, LOD selection and indirect draws. Retain old page references until uploads and all consuming frames complete. Stress repeated replacement, unavailable detail, budget pressure and prolonged fragmentation.
- Record logical, represented, resident, submitted and visible populations separately. Include CPU preparation, staging, actual bytes, GPU decode, lighting and drawing, synchronization, frame tails, streaming, allocation maintenance and retired memory. Compare single-provider and mixed cases against the same baseline.
