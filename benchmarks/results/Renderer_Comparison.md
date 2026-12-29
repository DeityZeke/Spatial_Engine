# Compact Vulkan draws and bounded terrain residency

28 December 2026 · REN after `1fdb5b5` · [Vulkan samples](2026-12-28-ren-raster.csv) · [CPU traces](2026-12-28-ren-residency.csv) · [Source register](../../docs/research/Comparative_Research_Register.md)

**Retain compact rectangles with an indexed list for further tests.** On the aligned stove subset this saved 64% of the device geometry allocation and matched the expanded draw's median GPU time. Removing indices entirely saved 91% of the allocation, but added 17% to the median draw cost. The separate residency study saved preparation work on repeated visits. Errors above 52 m at some sparse terrain probes rule out using this trial as evidence of physical support.

These are optional benchmark targets. Both games keep their existing [compute terrain](Terrain_Refinement.md), mixed shapes, local edits and village visibility paths. No gameplay authority moves into the camera cache.

## Reproduction

Windows x64, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, C++20 Release, NVIDIA GeForce RTX 4070 Ti SUPER. From the project root with the [Vulkan build](../../README.md#build-and-play) configured, run

```powershell
cmake --build build --config Release --target ren_comparison_bench ren_residency_bench
.\build\ren_comparison_bench.exe build | Set-Content -Encoding ascii build\raster.csv
.\build\ren_residency_bench.exe | Set-Content -Encoding ascii build\residency.csv
```

The first driver expects both `ren.*.spv` files in the directory supplied as its argument and writes five PPM files there. Use the appropriate executable subdirectory for a multi-configuration build. The second driver also builds engine-only. Both exit unsuccessfully on a failed check. No benchmark is part of the default build.

- [Raster driver](../ren_comparison.cpp), [vertex](../ren.vert), [fragment](../ren.frag) and [target](../../cmake/ren_comparison.cmake). Two process runs with an added `run` column. Rotate the starting mode through five rounds per object and three per terrain patch. Each round measures one full setup per mode, draws the checks, warms eight times and records 48 moving poses. Setup values repeat on those 48 rows. The 7,392 GPU observations include both runs. All 13 non-timing fields per input row matched across runs.
- Offscreen 768² orthographic, opaque two-sided, RGBA8 with D32 depth, one sample, fixed light, no presentation. Each draw retires before the next. GPU timestamps cover the raster pass including clear, reconstruction, shading and depth. They cannot isolate vertex execution. The separate first copy includes synchronization to the graphics stages. Copy and first-draw timestamps are diagnostic and can overlap other pipeline stages. CPU recording, queue submission and waiting with query retrieval are separate. Additional readbacks and file writes are outside the timing samples.
- Tables use nearest ranks. Both runs share uncontrolled desktop and GPU clocks. The shorter cases are sensitive to clock changes. No comparison to the frame rate of either client follows from these timings.

## Directed rectangles

**Question.** Does the compact [R-C3](Terrain_Storage.md) output still help after supplying origins, indexing, actual draw work and exact coverage? Decode the pinned [stove](../../examples/Cast_iron_stove.mvx), split 497 source chunks into 3,976 tiles and extract equal-material greedy rectangles. Apply a second full build with the lower front octant clipped from the source. This changes the surface from 24,272 to 19,994 rectangles. The cut measures complete replacement. Local slice repair remains a separate CPU measurement in R-C3.

| Aligned subset | Clipped subset |
|---|---|
| ![Stove flat faces](ren-stove.png) | ![Clipped stove flat faces](ren-cut.png) |

The masks omit shaped cells and faces abutting them. The interrupted stovepipe and missing bevels show that limitation. Colours encode material identity for comparison. Inspect the complete stove through the existing native asset viewer.

[CPU coverage](../../examples/terrain_faces.hpp) checks every directed unit face against direct neighbour reads, including tiles after the cut. Three additional views compare GPU colour and three compare exact material and orientation bytes against the expanded reference. Both runs matched with **zero differing pixels**. This checks visible fragments in those poses, with the CPU check covering hidden faces. No general guarantee for shaped surfaces follows.

| Stove path | Device geometry B | Build / stage µs | Copy GPU µs | CPU encode / submit / wait µs | GPU mean / p50 / p95 / p99 / max µs |
|---|---:|---:|---:|---:|---:|
| Expanded indexed | 2,135,936 | 541 / 74 | 163.2 | 13.4 / 11.7 / 76.5 | 19.44 / 19.42 / 20.06 / 20.29 / 20.54 |
| Compact list | 776,704 | 236 / 27 | 61.5 | 13.5 / 11.7 / 76.8 | 19.44 / 19.42 / 20.13 / 20.45 / 20.74 |
| Compact index-free | 194,176 | 22 / 6 | 17.5 | 13.2 / 11.6 / 79.9 | 22.78 / 22.78 / 23.33 / 23.49 / 23.65 |
| Shared strip, one draw | 194,192 | 22 / 7 | 17.8 | 13.4 / 11.6 / 84.8 | 28.00 / 28.00 / 28.58 / 28.83 / 29.31 |
| Shared strip, 380 draws | 194,192 | 22 / 7 | 19.1 | 20.9 / 11.7 / 90.1 | 29.85 / 29.86 / 30.46 / 30.69 / 30.91 |

- Expanded uses four 16-byte positions with labels and six 32-bit indices per rectangle. Compact modes send a 32-bit rectangle and a 32-bit signed tile triple per rectangle. Each signed axis gets 10 bits for eight-cell tile units. This bound applies only to the local fixture. The extra word removes the need to locate the owner from a per-tile offset table during a single draw. R-C3 measured a different staging stream with offsets.
- The compact list keeps the same indices as expanded. The index-free shader emits six vertices per face from vertex ID. Instancing uses the same four indices for every face, either one call or groups of 64. A single call lowered CPU encoding time. These paths always draw all faces. The existing village indirect culling, shared placements and private edits answer different visibility and lifetime questions.
- The clipped case gave median GPU times of 16.83, 16.90, 19.42, 23.49 and 25.12 µs in table order. Its timing tails varied considerably, including a 50.4 µs maximum for split draws. Retain the compact list as a balanced candidate. Retain index-free reconstruction for transfer-limited rebuilds. Reject splitting identical visible work merely to group 64 instances at a time. Keep expanded indexed as the oracle.

**Accounting.** Before timing each variant, the stove pass spent 63.3–63.6 ms on the shared source including decode, tile sampling and correctness checks. Within that, greedy extraction plus appending records took 4.37–4.38 ms. The clipped version took 58.2–59.1 ms overall. The retained source vector used 196,608 B in both cases. GPU allocations include both data and indices. Host-visible staging was allocated separately with the same size. The CPU submission arrays also held the logical data and indices. The study used 7,077,888 B in common Vulkan colour, depth and readback allocations. Median allocation and rebinding, including releasing the previous buffers, took 378–536 µs for the five stove variants. These are whole-replacement costs. The harness also holds image references on the host and temporarily decodes blocks and checks tiles. It does not measure total process peak, driver metadata, shader code, command storage, asynchronous reuse or the lifetime of an editable retained mesh.

## Implicit grid

**Question.** Can a shared regular topology and reconstructed X/Z replace explicit positions when a surface really is a height field? The trial evaluates 129² unrounded GEO1 centre samples per patch, with signed 8-bit normal components and a material byte. The expanded path fetches XYZ and that packed word. Implicit fetches height and the packed word, deriving X/Z from the vertex index. All use the same centred differences across neighbouring samples for shading. Lists and restart-separated row strips share the same diagonal and winding. No UV data or texture fetch is required in this comparison.

| Hillside | Fault | Dry lake bed |
|---|---|---|
| ![Hillside](ren-grass.png) | ![Scarp](ren-scarp.png) | ![Bed](ren-bed.png) |

| Path | Device geometry B | Hillside build / stage / copy µs | GPU p50 µs hillside / scarp / bed | GPU p95 µs hillside / scarp / bed |
|---|---:|---:|---:|---:|
| Explicit list | 659,472 | 152 / 21 / 63 | 19.26 / 21.95 / 23.07 | 20.93 / 22.82 / 24.38 |
| Implicit list | 526,352 | 149 / 18 / 44 | 18.88 / 21.86 / 22.72 | 20.70 / 22.82 / 24.06 |
| Implicit strip | 265,744 | 54 / 9 / 25 | 19.10 / 22.05 / 22.91 | 20.74 / 22.91 / 24.29 |

The three patch inputs took 12.8–16.2 ms each to generate, retaining 133,128 B per source. CPU recording for grass was 17.7 µs and submission 11.7–11.8 µs across the methods. Three reference poses matched byte for byte on each patch. Keep strips as a payload candidate. The time differences do not support a draw-speed winner. A real immutable grid could share its indices between submissions. Here each replacement charges their full construction and transfer.

This is an exterior-only diagnostic. The fault patch spans the cave location but has no opening. The method cannot model overhangs or a cut beneath a roof. No shader or cost equivalence to the volumetric survey, its materials or a water shoreline is claimed.

## Nested working set

**Question.** Does retaining overlapping world-aligned pages help repeated queries independently of logical world size? The [CPU driver](../ren_residency.cpp) rebuilds the exact same sample set from scratch at every pose as a matched control. Both paths are sparse relative to the logical domain. The trial keeps 64² samples at each of seven pitches from 1 to 64 m, then multiplies pitches by four during a high-altitude probe. Each page covers 8² samples. Tracked cache bytes are **234,784** including the 229,376 B sample capacity, absolute coordinates, pitch, vector header and journal cursor. The two-method test harness holds two such caches. Fixed 4 m atlas figures below are analytical payloads for the earlier representation, which also carries a gap. The working-set trial holds a single exposed elevation and material.

Start at the dry rim. Cut one cell, move 24 times by (+10,+6) m, return in reverse, climb, teleport to a signed edge, revisit, replace the material and force history retirement. Repeat three times per extent. Alternate method order. Time only selection, invalidation, generation and reuse, excluding editing, comparisons and diagnostics. Travel statistics pool 144 outbound and returning visits per extent.

| Extent | Fixed atlas payload B | Fresh mean µs | Retained mean / p50 / p95 / p99 / worst µs | Cold retained p50 µs |
|---|---:|---:|---:|---:|
| 1 km | 504,008 | 6,287 | 489 / 452 / 1,004 / 1,066 / 1,131 | 5,936 |
| 4 km | 8,016,008 | 9,317 | 528 / 443 / 1,177 / 1,465 / 1,472 | 9,031 |
| 16 km | 128,064,008 | 9,552 | 540 / 449 / 1,181 / 1,569 / 1,587 | 9,548 |
| 64 km | 2,048,256,008 | 9,519 | 544 / 441 / 1,192 / 1,600 / 1,666 | 9,549 |

Travel admitted 32 of 448 pages on average. At 4 km the cut and return each invalidated seven pages conservatively through the existing journal, taking 159 and 157 µs. Stationary reuse needed zero pages and 0.9 µs. Revisit after teleport and history retirement each regenerated all 448. Unavailable samples were explicit. The smaller world has more outside samples, which are cheaper. No GPU transfer or triangle stitching is part of these numbers.

Every visit compares every cached record with fresh generation, then checks shared child and parent positions. The near sample remains cut after eviction. All 17 non-timing fields matched a second compilation across 684 observations. Equal samples across levels do not ensure seamless transitions. At 288 signed probes per visit we compared the finest complete bilinear patch with a direct generated column, recording unavailable probes separately. The 4 km route averaged 0.99 m absolute height difference during travel and reached 52.16 m. Narrow openings can fall between coarse samples. Keep the bounded reuse technique for another trial. Reject treating this single-layer approximation as support or a complete replacement for the current atlas. Test stitched edges, screen error, skylines, open caves and flooded shores before deployment.

## Provenance

The owner supplied a summary of [Vercidium's terrain demonstration](https://www.youtube.com/watch?v=5zlfJW2VGLM). The [glvertexid README at 25f1d1d](https://github.com/vercidium-patreon/glvertexid/blob/25f1d1d292eeb9cd50984d933890b1ec00d4c97c/README.md) links this exact video. The pinned [shader](https://github.com/vercidium-patreon/glvertexid/blob/25f1d1d292eeb9cd50984d933890b1ec00d4c97c/HeightmapShader.cs), [buffer](https://github.com/vercidium-patreon/glvertexid/blob/25f1d1d292eeb9cd50984d933890b1ec00d4c97c/HeightmapVertexBuffer.cs) and [client](https://github.com/vercidium-patreon/glvertexid/blob/25f1d1d292eeb9cd50984d933890b1ec00d4c97c/Client.cs) demonstrate a standalone OpenGL height map, one float per emitted vertex, ID-derived coordinates and strips joined with degenerate triangles. The [license](https://github.com/vercidium-patreon/glvertexid/blob/25f1d1d292eeb9cd50984d933890b1ec00d4c97c/LICENSE) states MIT, © 2024 Vercidium. The sample alone does not verify the external batching, memory, frame rate or nested LOD claims. The video was not independently transcribed. This is a distinct source from the earlier meshing reference.

The [SpatialLab index](../../docs/research/SpatialLab.md), read-only Sandbox.1B-M report and terrain viewer guided separate reporting of resident storage, edits and presentation. Both studies here were written independently in C++20 and GLSL. No external source, library or measurement was incorporated into the implementations.
