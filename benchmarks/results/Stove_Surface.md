# Cutting the cast-iron flue

31 December 2026 · GEO-06, GEO-07, VIEW-04 · [Replay and Vulkan comparison](../../tests/stove_surface.cpp) · [Source stove](../../examples/Cast_iron_stove.mvx) · [Yard publication](../../games/clearing/yard.cpp)

**The patched and completely rebuilt surfaces produced identical 1920 × 1080 depth images at 2.25 and 12 m.** Comparing patched raster coverage with native traversal found zero differing pixels nearby and eight at 12 m. Both paths returned all four named palette colours exactly at both distances.

## Source and edit

The fresh seed 3701 control and both saved [Crown](Crown_Water.md) surveys supplied terrain anchors at columns (0, 136) and (−16, 120). The replay checks solid below and air at each anchor. CPU rays use both sites. Vulkan uses the first. Each stove is an isolated inspection instance at a sampled elevation, without terrain occlusion or a permanent world placement.

The test reads the MVX header and scans decompressed blocks for the first occupied cell along each negative-Z column. These four source hits are whole cubes. Near and far CPU distances agree with the analytical front face to 10⁻¹⁰ m. The Vulkan check aims one pixel through each witness in material mode after the cut.

| Source palette name | Local cell (x, y, z) | Expected RGB |
|---|---|---|
| Cast iron 0 | 65, 14, 43 | #2c2e31 |
| Iron raised 2 | 26, 19, 46 | #4d5055 |
| Brass 2 | 22, 25, 51 | #a98838 |
| Ember 4 | −37, 45, 33 | #ff8a1e |

The authored flue uses wedges and corners. The yard's round scoop requires fitted-cell storage. A private working image adds one unreferenced slope to enable that storage and checks every decoded block word against the original packed stove. The 17-cell radius scoop at the visible flue edge near local X=20.75, Y=219.375 cells removes 7,020 cells and leaves 1,782 tangent-clipped cells. It touches 396 existing shaped cells. The resulting boundary approximates a sphere with per-cell supporting planes. Both the damage record and the survey survive separate round trips.

## Publication

Fourteen of 497 source blocks changed. The affected set also contained 14 blocks. The yard assembled 23 indexed draws from retained source runs and private replacements. The CPU test compares every addressed vertex, normal and colour word with a full greedy rebuild after resolving stream addresses. Reapplying identical damage publishes nothing. Eviction releases all private page storage.

| Payload | Bytes |
|---|---:|
| Original packed stove | 4,094,360 |
| Editable source shared by both paths | 8,165,804 |
| Uncut shared raster stream | 2,693,504 |
| Native private overlay | 271,968 |
| Patched raster publication including overlay | 1,179,416 |
| Complete edited stream excluding overlay | 3,454,296 |
| Complete edited CPU indexed mesh | 5,025,144 |

Live page payload after the cut totals 8,437,772 bytes for native and 12,038,724 bytes for greedy including the editable source. These counts exclude staging, reserved capacity, driver allocations and simultaneous comparison buffers. Raster submission rose from 61,848 to 71,996 triangles. Native traversal submits no stove triangles.

| Distance | Raster covered | Native silhouette changed by cut | Raster vs native coverage differences | Patch vs rebuilt depth differences |
|---|---:|---:|---:|---:|
| 2.25 m | 343,965 | 712 | 0 | 0 |
| 12 m | 9,820 | 36 | 8 | 0 |

The far-view discrepancy remains unresolved. The native comparison allows fewer than 1% differing coverage pixels. The dirty and full raster paths require exact depth-buffer agreement. The native and raster GPU paths use the same yard shader family. The independent source checks cover selected straight rays.

On grid / mesh captures, native CPU publication took 0.259 / 0.242 ms, dirty publication 9.624 / 9.342 ms and full extraction 25.716 / 25.782 ms. Full extraction excludes stream encoding. Native overlay writes took 0.024 / 0.024 ms and patched uploads 0.178 / 0.106 ms. GPU timestamps reported about 0.048 ms near and 0.011 ms far for raster alone. Native compute measured 0.924–0.927 ms near and 0.872–0.874 ms far. Raster still requires the subsequent compute pass. These single observations are diagnostic. They do not establish end-to-end speedups.

## VIEW-03 · Matched shading inputs

The extended GPU comparison reads back the direct and derived views in depth, normal and albedo modes. Both input surveys agreed on the counts. Patched and fully rebuilt raster views matched exactly across all three outputs.

| Camera | Coverage mismatches | Normal differences over one byte level | Any RGB albedo difference |
|---|---:|---:|---:|
| 2.25 m | 0 | 7 | 12 |
| 12 m | 8 | 3 | 14 |

Normal and colour counts include only common foreground. A component difference of one level is allowed for encoded normals. The direct and derived comparisons bound each count below 1% of raster coverage in these two views. The small disagreements remain open. Colour does not identify different materials with the same palette value. The four named cell witnesses also check expected colours independently. [Unavailable support](Stove_Replay.md) is exercised separately on the CPU. Neither GPU path here accepts a partially missing asset.

## Reproduction

Windows x64 Release, LLVM MinGW Clang 23.1.8, GeForce RTX 4070 Ti SUPER. CPU CTest passed in 0.52 s. The optional GPU target uses the existing yard shaders, with depth readback and no window.

```powershell
cmake --build build-sp-replay --target stove_surface_tests stove_surface_gpu
ctest --test-dir build-sp-replay -R '^stove_surface$' --output-on-failure
.\build-sp-replay\stove_surface_gpu.exe
.\build-sp-replay\stove_surface_gpu.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
