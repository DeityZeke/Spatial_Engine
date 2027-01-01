# GPU rendering and grid encoding

The renderer consumes published descriptions. Keep simulation support, ownership, placement, activation and persistence independent of camera visibility and GPU residency. The current Windows Vulkan compute preview remains the default. The following references and the [local comparison](#local-vulkan-comparison) inform experiments. No external implementation or dependency was imported.

## P2 source review

31 December 2026 · [Route, measurements and rejected variants](../../benchmarks/results/P2_Riverlands.md). These are concept comparisons. No source was translated or added as a dependency. External performance claims are excluded.

| Primary material examined | Useful mechanism | Decision for Riverlands |
|---|---|---|
| Sprez [FarSampler](https://github.com/sprezmods/sprezs-realistic-terrain-generator/blob/efe853fe916db823ba2fdc03cff3f468ef644370/farview/src/main/java/net/sprezmods/farview/FarSampler.java) and [architecture](https://github.com/sprezmods/sprezs-realistic-terrain-generator/blob/efe853fe916db823ba2fdc03cff3f468ef644370/docs/ARCHITECTURE.md) | Each level owns a moving window. A modulo slot needs a matching tile identity. A coarser level can cover missing samples. | Keep the existing tagged ring and relief atlas. Prepare disjoint new pages together and retain the 240 common pages on a strip move. Compare delayed replacement against blocking admission before adding more levels. |
| UltraSim [GodotSlidingRenderWindow](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Godot/Adapter/GodotSlidingRenderWindow.cs) | The renderer can reject a planned transition. Commit membership only once it accepts the work. | The GPU image key is provisional during command recording. Commit after queue submission, fence before consumption. Test an abandoned recording and an intervening invalidation. |
| PlanetSmith [developer log, episodes 8 and 25](https://www.planetsmith.world/devlog) and the owner-supplied lighting transcript, chapters on sky, propagated light, loading and moving lights | Separate sky visibility and emitted light. Compact uniform channels, resolve nearby light first and revisit boundaries as neighbours arrive. Keep held lights independent of the static field. | [P2d](../../benchmarks/results/P2_Motion.md) tests a separate reusable bound for distant direct sun. It still checks near roofs, moving timber, mutable beds and tree shadows. The bound is a local design. Sky propagation, coloured light and moving sources remain separate work. |
| Svet [packed brick format](https://github.com/IgorKonovalov/Svet/blob/006f64759b67692658a34a44125a19621168f2f9/crates/svet-world/src/packed/format.rs) | Occupancy can be queried in layers independently of the material payload. | Tested finer occupancy rejection inside the tree traversal. Reject the trial on both output and cost. Our selected CPU carving batches use existing brick boundaries and preserve the packed format. |
| Vercidium [implementation](https://github.com/vercidium-patreon/meshing/blob/2c26c1bb5afa3fcb24ec72cca3d6cdb806f192a9/ChunkMeshActual.cs) and [article](https://vercidium.com/blog/voxel-world-optimisations/) | Directional runs, local scratch and packed vertices bound the work to rebuild a chunk. | Keep per-worker scratch local to bark preparation. If comparing surface extraction, only coalesce faces compatible in shape, material and damage state. Charge regeneration after a cut. |
| Niagara [draw loop](https://github.com/zeux/niagara/blob/4a6e611ffe68ecdead6ca86b665dd9cf0093b472/src/niagara.cpp) and meshoptimizer [clusterizer](https://github.com/zeux/meshoptimizer/blob/67a14bf4845963b35b67f857234ab3baf62260d9/src/clusterizer.cpp) | Early candidates can establish depth for a later visibility pass. Cluster selection trades spatial extent against normal spread. | Previous visibility can prioritize work but cannot rule out newly revealed trees. Compare a late recovery pass and small clusters on the existing indexed path. Include turns, disocclusion and two-sided leaves. |
| SX1 [evidence lifetime](../../src/evidence.hpp) and [ray trials](../../benchmarks/results/SX_Ray.md) | Reuse needs a valid history, pose and support. Divergence can erase packet savings. | Use exact camera and marker bytes plus unconditional invalidation on page publication. A whole image has nonlocal dependencies. A small edited box alone cannot prove its shadows are invisible. |
| Local R1–R7 [renderer comparison](../../benchmarks/results/Renderer_Comparison.md), [Vulkan submission](../../src/visibility.inl), [village](../../benchmarks/results/README.md#modular-village) and [grid encoding](../../src/grid_encoding.hpp) | The engine already has indexed surfaces, placement updates, group tests and compute-generated indirect draws. | Reuse this path for any hybrid trial. Keep full-quality compute as the moving reference and time the extra geometry, uploads and synchronization. The two clients currently share the terrain compute shader. |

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

## Renderer source review

Review for [R1](../../tests/README.md#renderer-foundation), 2026-12-23. The following are implementation leads. All R1 code was written locally. License labels apply to the reviewed sources. Recheck exact files, notices and dependencies before taking any code.

| Source at reviewed revision | Observation and proposed use |
|---|---|
| [UltraSim renderer](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Godot/Adapter/GodotWorldRenderer.cs) and [sliding window](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Godot/Adapter/GodotSlidingRenderWindow.cs) · owner reference, no general reuse license verified | Public handles survive changes to private render slots. The adapter separates refresh from structural change and budgets builds and retirements. Preflight the destination before moving the presentation centre. Track live bytes, reserved span and publication traffic separately now. Later bound page admission and retirement by measured costs while simulation continues independently. |
| [UltraSim vegetation stress](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/_Benchmarks/Baselines/client-f1.11-renderer-stress-vegetation-2026-09-25.md) and [earlier MultiMesh experiment](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/_Archive/_V1/Client/ECS/Systems/AdaptiveMultiMeshRenderSystem.cs) | Vary object population and viewing radius separately. Keep display budgets away from authoritative fidelity. Do not transfer Godot timings to Vulkan. |
| [Niagara](https://github.com/zeux/niagara/blob/4a6e611ffe68ecdead6ca86b665dd9cf0093b472/src/niagara.cpp) and [VMA](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator/blob/0f1a757da579831283413295cc7f3b47eb521c77/include/vk_mem_alloc.h) · MIT | Pass timestamps separate GPU execution from CPU submission. Compare allocator statistics and heap budget with explicit block sizes when introducing pools. R1 uses three timestamps and direct Vulkan allocation sizes. |
| [Vercidium](https://github.com/vercidium-patreon/meshing/blob/2c26c1bb5afa3fcb24ec72cca3d6cdb806f192a9/ChunkMeshActual.cs) and [binary greedy meshing](https://github.com/cgerikj/binary-greedy-meshing/blob/af8c688ed3af63e98f9631c05774f30e1350a021/src/mesher.h) · MIT | Compare column bounds and run scratch storage with padded occupancy masks. Test partial faces, material edges and chunk borders separately before merging. |
| [Finding Fortune](https://github.com/Finding-Fortune/Minecraft-OpenGL-Open-Fork/blob/788af66ee3d15384f772e5d8c04de1c8b4906756/Chunk.cpp) · MIT terms in [License](https://github.com/Finding-Fortune/Minecraft-OpenGL-Open-Fork/blob/788af66ee3d15384f772e5d8c04de1c8b4906756/License) | Separate first mesh upload from rebuild costs. This older OpenGL fork does not establish later procedural or cellular automaton techniques. |
| [Lithium light cache](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-render/shaders/cache.wgsl) · [Apache 2.0 and NOTICE](../../THIRD_PARTY.md) | Compare queued light-page updates with full invalidation on local edits. Measure delayed lighting and retired pages alongside actual drawing. |
| [meshoptimizer](https://github.com/zeux/meshoptimizer/blob/67a14bf4845963b35b67f857234ab3baf62260d9/src/clusterizer.cpp) · MIT | Compare spatial and normal-cone clustering for conventional and derived triangle surfaces. Include boundaries that change after edits. |

[PlanetSmith](https://www.planetsmith.world/devlog) remains a visual and design lead. No identifiable public renderer source and license could be verified for this pass. No external performance figures are used as local results.

## Renderer sequence

R1 establishes [direct presentation and timings](../../tests/README.md#renderer-foundation). R2 displays the [wall and stove](README.md#castle-wall-baseline) and compares first-hit coverage and normals with [independently constructed surfaces](../../tests/README.md#independent-surface-check). Preserve fine pixelation, organic contours and intentional creases. A smoother silhouette must leave collision, containment, edits and thermal state intact.

The [R2 tracer](../../games/clearing/inspection.comp) bounds each translation, walks cells in ray order and clips only the segment inside a non-cube against its extra planes. A miss continues into the next cell, including across a chunk border. An occupied cell alone cannot establish full face coverage. The [CPU preparation](../../games/clearing/inspection.cpp) turns centred plane normals through the 24 cube rotations. The round shapes retain the archive's faceted plane approximations. Lighting uses hard directional shadows and a local shading approximation for cube edges. Palette entries have no thermodynamic interpretation.

[R3 measurements](../../tests/README.md#surface-comparison) retain that direct control. Skip empty jumps over absent blocks. Tree adds a stackless preorder hierarchy over contiguous placement groups, with at most two placements per leaf. Neither detects uniform interiors. The [surface builder](../../games/clearing/meshing.cpp) handles full cubic faces with 16-bit rows and clips partial contacts against rotated convex neighbours, including across block boundaries. Greedy rectangles stop at changes of material, layer or block. The archive supplies an independently built wall surface. All three indexed methods use hardware primary visibility, with shared volume queries for occlusion and sun shadows.

Native stays the default in this study. At twelve pairs the extra tree improved on the skip path but direct traversal was faster in both clients. The greedy surface was faster than direct traversal for the close trim view. The size reduction from merging is more consistent than the frame timing difference. Revisit selection with randomized path order, more stable GPU clocks, sparse scenes, independent edits and actual streaming pressure.

[R4](../../tests/README.md#stove-yard) exercises 100 independently editable copies of the same stove. [Native packing and surface pages](../../games/clearing/yard.cpp) are specific to that model. The renderer reads grid positions exactly at the authored binary pitch where possible and retains float geometry elsewhere. Mesh pages refer to shared indices between private replacements. The file-backed changes can leave memory independently of the immutable source. Full source paging, independently resident physical properties and asynchronous publication are open.

[R5](../../tests/README.md#modular-village) puts the same original modular kit into both live villages. The read-only Windward example in SpatialLab (`games/Spatial.PlayableWorld/Kit.cs` and `Joinery.cs`) suggested repeating bays, distinct trim and moving leaves in local frames. No code, assets or dependencies were imported. The [local implementation](../../games/clearing/carpentry.cpp) uses ordered integer paint and clear operations at 1/128 m, with the occupied material chosen by the last covering operation. Compressed coordinate intervals let it extract exposed rectangles without expanding every cell. Placement transforms rotate whole parts. The pitch belongs to this kit and leaves game-wide resolution open.

R5 tests one level of frustum culling. The camera sees the closest surface from the indexed kit or the existing world query. Coarse geometry still supplies secondary shadows and aerosol obstruction. Overlap, tiny gaps and visual proxies make a sum of occupied part counts unsuitable for material inventory. Future work should compare clustered selection and occlusion, abrupt versus stable detail transitions, many unique sources, independent cuts and explicit missing-detail behaviour. Keep the original scenes and the editable yard as controls.

[R5b and R6](../../benchmarks/results/README.md#regional-visibility-and-lighting) separate exact field condensation, group rejection and local direct lighting. A region can retain all child detail while a camera skips it. A material channel can discard redundant children while a temperature channel retains its own partition. The rectangular field, render groups and projected light lists are independent experiments. No fixed subdivision scheme is required.

The night scene demonstrates spill across plot boundaries with coarse opaque blockers. Compare partial shadow coverage, continuous transitions between detail levels, selective updates for moving sources and atmospheric transmission before extending these results. [R7](../../tests/README.md#removable-wall) now moves one physical panel per plot and compares both geometry providers. One instance changes. The focused panel has its own shadow page while remote edits replace the affected plot page. Test finer page updates and incremental group refitting before scaling edit rates.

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
