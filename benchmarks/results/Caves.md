# Underground rendering at the two reported locations

30 December 2026 · WQ3 · VIEW-16 · [Terrain](../../games/clearing/README.md#terrain) · [Projection](../../game/terrain/terrain_corners.cpp) · [Shader](../../client/renderer/shaders/terrain.comp) · [Controls](../cave_controls.ps1)

**The slowest of the eight tested views fell from 178.22 to 11.23 ms on the GPU.** All eight 1920 × 1080 Microvoxel captures matched WQ2 exactly in RGB, including the dim tunnel. [Pixel comparisons](caves/pixels.csv) cover 16,588,800 pixels before JPEG conversion. The timings apply to this RTX 4070 Ti SUPER on Windows. The original headings were unknown, so the test uses four directions at each supplied position.

| Underground looking along +Z | Looking back toward daylight |
|---|---|
| ![Underground wall and floor](caves/mesh-cave0.jpg) | ![Opening and sandstone](caves/mesh-cave3.jpg) |
| **Entrance looking along +Z** | **Entrance looking along +X** |
| ![Entrance and shaded floor](caves/mesh-cave4.jpg) | ![Dim tunnel](caves/mesh-cave5.jpg) |

## What was slow

The old [terrain shader](../../client/renderer/shaders/terrain.comp) interpolated a field at each underground ray step and again during lighting. For each sample it had to look up four column heights and evaluate eight clamped material samples, with chart and cache checks. Empty space in the field could cost more to traverse than a nearby wall.

The [actual WQ1 shader](caves/measure-wq1.csv) already exceeded the 16.67 ms budget. Switching off the east with the [WQ2 shader](caves/measure-prior.csv) saved just 0.67 ms in the worst view. Replacing that shader with the older one saved another 25.35 ms. Terrain complexity in the active view and the cost of the compiled shader both matter. Neither a launch switch nor a count of landscape features isolates both.

The [diagnostic shader](caves/measure-breakdown.csv) forces the same +X camera and uses the heading index to select work. Each row below is a new run through an instrumented pipeline. The savings overlap.

| WQ2 diagnostic, ms | Underground | Entrance |
|---|---:|---:|
| Full | 156.60 | 126.51 |
| Return a distance tint immediately after the hit | 91.67 | 75.86 |
| Skip sky, ambient occlusion and shadow probes | 96.26 | 80.82 |
| Skip shaped chart intersection alone | 157.19 | 125.80 |

Lighting was expensive, but even the distance pass was far over budget. The [first change](caves/measure-masks.csv) replaced repeated corner lookups with a single word containing the same eight bits. The [second](caves/measure-horizon.csv) samples the 8 m horizon first. Once the angle term reaches 1.05, the old smoothstep gives zero light along that direction regardless of later samples. All remaining directions still test local obstructions. No separate light field or lower resolution was needed for this comparison. Retained light propagation remains a [separate question](../../docs/todo/Renderer_Development_and_Optimization_Plan.md#retaining-sky-exposure-across-terrain-edits).

## Paired views

Release, FIFO, application cap off, bright handheld light, pitch −0.10 radians. Three warmup frames, one prime before each of two passes, ten timed frames per pass. Each number averages the two primary GPU pipeline means in milliseconds. The first five columns of measurements use a common diagnostic client with the historical or intermediate shaders. The final two columns use the complete WQ3 clients including the revised water surface. Intermediate and final variants can differ in compilation and clock behaviour.

| Site and heading | WQ1 | WQ2 east off | [WQ2](caves/measure-wq2.csv) | Corners | + Horizon | [Grid](caves/measure-final.csv) | [Mesh](caves/measure-mesh.csv) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Underground +Z | 132.53 | 146.36 | 147.27 | 14.51 | 10.49 | 10.49 | 10.06 |
| +X | 152.19 | 177.55 | 178.22 | 17.12 | 12.33 | 11.23 | 11.18 |
| −Z | 92.89 | 102.30 | 102.88 | 8.15 | 7.39 | 6.65 | 6.65 |
| −X | 69.90 | 77.37 | 78.37 | 7.43 | 6.91 | 5.99 | 5.99 |
| Entrance +Z | 91.56 | 100.91 | 102.18 | 7.69 | 5.81 | 5.16 | 5.47 |
| +X | 126.64 | 140.86 | 141.88 | 13.74 | 11.13 | 10.16 | 10.29 |
| −Z | 101.84 | 112.84 | 113.11 | 7.59 | 5.81 | 5.16 | 5.22 |
| −X | 21.33 | 23.08 | 24.11 | 3.13 | 2.57 | 2.56 | 2.57 |

In the extended runs each pass used 120 frames, totalling 3,840 across both clients. The slowest mean pipeline was 11.04 ms. The highest per-pass **p95 complete loop** was 11.91 ms in [Microvoxel](caves/measure-long-grid.csv) and 11.98 ms in [Traditional 3D](caves/measure-long-mesh.csv). A single 118.96 ms loop occurred in the first underground pass in Microvoxel. The mesh maximum was 31.12 ms. Per-pass averages cannot identify the cause of a single spike. These are stationary rendering checks. Timed passes advance at most 75 simulation ticks. They do not benchmark extended simulation throughput, flight across page boundaries or display latency.

[Startup](caves/startup.csv) took 5.94 and 6.07 seconds on the first interactive runs with the changed shader, including 5.03 and 5.16 seconds for pipeline creation. The [WQ2 log](Landscape.md) recorded 38–39 seconds on first use. Warm WQ3 launches took about 0.73 s. Driver caches were left in place and background load varied. Repeat controlled cold launches before claiming a startup speedup.

## Storage and invalidation

The derived view covers only the existing 128 × 128 × 192 m local window. Each four-level group packs a 2 × 2 horizontal mask per level and overlaps the next group by one level. The shader shifts by the local Y index. The CPU projects the old upper-cell extension, including carved air and the chart cutoffs, directly from the existing material pages. A change invalidates its own tile and the three neighbours whose positive X or Z corners may read it. A static frame skips projection entirely.

The host retains up to 3 MiB of extra corner words and the renderer reserves 3 MiB for them. Reported device allocations rose from 37,619,648 to 40,765,904 B including the new channel. [One host sample](caves/projection.csv) measures derivation and a CPU copy to a mirror, excluding generation and Vulkan transfer.

| Action | Source tiles | Projected tiles | Sent bytes | Host µs |
|---|---:|---:|---:|---:|
| First local window | 256 | 256 | 3,145,728 | 2,155 |
| Stationary | 0 | 0 | 0 | 0.1 |
| One excavation or replacement | 1 | 4 | 49,152 | 27 |
| Cross one X seam | 16 | 32 | 393,216 | 223 |
| Shift the vertical window | 256 | 256 | 3,145,728 | 1,969 |

[The scalar check](../../tests/terrain_corners.cpp) reads source materials and heights independently at sampled anchors, including page and vertical wrap, and compares replayed updates with fresh windows. It checks the usable interior. The outermost wrap has no valid neighbouring tile beyond the window. No projection enters a save, a collision query or a water capacity.

## Edit and return

In a separate walkthrough, pause, press **Backslash** four times for the first position facing −X, hide the HUD with **H** and capture before and after **X**, then again after **R**. [The edit check](caves/edits.csv) found 164,982 changed pixels in Microvoxel and 165,068 in Traditional 3D. Replacing the sandstone restored the entire frame exactly in each game. Running the same sequence in Microvoxel with the historical WQ2 shader and terrain gave identical pixels to WQ3 in all three states.

| Before and after repair | After one excavation |
|---|---|
| ![Sandstone wall](caves/grid-wallBase.jpg) | ![Cut in the lit wall](caves/grid-wallCut.jpg) |

## Repeat

In either Terrain client press **Backslash** to cycle four headings at (22.5, −8.1, 761.7) m and four at (−284.9, 3.6, 444.3) m. Use **F12** to capture each. Compare PPM bodies in order, skipping the 17-byte header, one unsigned byte per RGB channel. In a fresh PowerShell session use `1` for ten frames or `long` for 120.

```powershell
$env:SPATIAL_CAVE_STUDY='long'
$env:SPATIAL_RANGE_STUDY='1'
$env:SPATIAL_FPS='0'
.\build\microvoxel.exe --basin-study
.\build\traditional_3d.exe --basin-study
.\build\terrain_corners_tests.exe
```

For historical shaders use a built Release client with the two revisions in local Git. The [preparation script](../cave_controls.ps1) isolates each executable and shader in the build directory. WQ1 uses 23d0d91 and WQ2 uses 32c646e. The east-off control masks the address bits in WQ3's final push word to reproduce WQ2's zero flag. This repeat uses current host allocations and includes extra host projection work. Compare only the GPU pipeline against the archived historical controls.

```powershell
.\benchmarks\cave_controls.ps1
$env:SPATIAL_CAVE_STUDY='1'
$env:SPATIAL_WQ2_TERRAIN='1'
$env:SPATIAL_RANGE_STUDY=$null
.\build\cave-controls\wq1\microvoxel.exe --basin-study
.\build\cave-controls\prior\microvoxel.exe --basin-study
$env:SPATIAL_RANGE_STUDY='1'
.\build\cave-controls\wq2\microvoxel.exe --basin-study
.\build\cave-controls\breakdown\microvoxel.exe --basin-study
```
