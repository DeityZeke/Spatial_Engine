# P2e · GPU tree visibility in Riverlands

31 December 2026 · [Phase data](p2e/phases.csv) · [Image checks](p2e/frame_hashes.csv) · [Motion control](P2_Motion.md) · [CPU pilot](P2_Visibility.md) · [Reference decisions](../../docs/research/GPU_Rendering.md#p2-source-review)

**Keep the existing renderer as the default.** On the Microvoxel flight the screen masks avoided 42–46% of the standing tree tests and the directional masks avoided 53% of the standing shadow tests. Neither produced a repeatable improvement in complete frame time. Both are independent opt-in experiments in Terrain and shared Riverlands. They leave geometry, coverage, lighting, simulation, server traffic and saves alone.

## Moving frame cost

Windows, RTX 4070 Ti SUPER, Release clang++ C++20, seed 3701, 1920 × 1080 Vulkan immediate, uncapped. The [route](../../client/diagnostics/riverlands_study.inl) draws 1,308 frames with a fixed camera path and physical steps. We ran three Microvoxel timing passes per option, varying order. Each number below is the median of three per-run statistics in milliseconds. Per phase, discard frames 0–3 for quantiles and use nearest rank. Wall time includes step, preparation, submission, presentation and fence retirement. The separate GPU bin measurement includes clearing and projecting the screen masks and is already in GPU time.

| Variant | Flight bin p50 | Flight GPU p50 | Flight wall p50 | Flight wall p95 | Range of wall medians | Reversal GPU p50 | Reversal wall p95 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Control | — | 8.81 | 9.58 | 12.45 | 9.41–9.86 | 8.62 | 11.20 |
| 8 px | 0.275 | 9.14 | 9.91 | 12.47 | 9.85–10.42 | 8.90 | 11.83 |
| 16 px | 0.074 | 8.91 | 9.65 | 12.09 | 9.47–10.19 | 8.73 | 11.42 |
| 32 px | 0.025 | 9.00 | 9.85 | 12.67 | 9.64–10.11 | 8.74 | 11.39 |
| Canopy | — | 8.83 | 9.67 | 12.07 | 9.51–10.19 | 8.72 | 11.50 |

The control and the 16 px flight ranges overlap. The 16 px and canopy flight p95 gains also failed to hold on reversals. Even the fastest median misses the 8.33 ms budget. A single Traditional 3D pass per setting provides a second client check. Flight GPU / wall medians were 9.36 / 10.09 for control, 9.24 / 10.06 for 32 px and 9.15 / 10.05 for canopy. On reversals they were 9.12 / 10.17, 9.21 / 10.09 and 9.17 / 10.13 respectively.

### Microvoxel wall medians in ms

| Phase | Control | 8 px | 16 px | 32 px | Canopy |
|---|---:|---:|---:|---:|---:|
| lake_turn | 7.36 | 7.55 | 7.41 | 7.58 | 7.73 |
| alpine_turn | 6.06 | 6.17 | 6.19 | 6.20 | 6.03 |
| canopy_turn | 8.42 | 8.85 | 8.52 | 8.76 | 8.44 |
| roots_turn | 7.13 | 7.59 | 7.22 | 7.46 | 6.90 |
| leaves_turn | 8.38 | 8.93 | 8.35 | 8.63 | 8.27 |
| flight | 9.58 | 9.91 | 9.65 | 9.85 | 9.67 |
| reverse | 9.36 | 9.64 | 9.43 | 9.55 | 9.47 |
| fall | 8.46 | 8.39 | 8.43 | 8.50 | 8.29 |
| spill | 2.43 | 2.48 | 2.44 | 2.45 | 2.45 |

All variants redrew every frame of flight and reversal. The fixed watch view reused 59 of 60 draws while the simulation continued. The control's first flight frame in [b0](p2e/b0.csv) took 22.59 ms. Upload totals across flight and reversal were 17,874,848 and 57,933,536 bytes respectively. Jump costs and the first scene draw are retained in the phase data. The existing atlas provides distant coverage. A missed close page still waits for exact preparation.

## What the GPU skipped

Counts come from separate instrumented Microvoxel passes on the same path, after the initial four frames, excluding retained draws. The flight had 124 such frames. The counter measures how many standing references reach the inner loop after directory and height rejection with the existing depth limits, then how many can bypass the instance test. Repeated references count each time. Shadow and primary rays have different denominators.

| Candidate filter | Considered | Skipped | Share | Reported allocation, bytes |
|---|---:|---:|---:|---:|
| Control | — | — | — | 99,400,432 |
| 8 px primary | 4,416,894,703 | 2,049,144,504 | 46.39% | 107,563,744 |
| 16 px primary | 4,416,894,703 | 1,982,852,563 | 44.89% | 101,358,304 |
| 32 px primary | 4,416,894,703 | 1,849,647,369 | 41.88% | 99,791,584 |
| Fixed sun | 1,697,388,279 | 900,070,843 | 53.03% | 103,400,432 |

The CPU pilot's 70.2% reduction was a different sampled discovery experiment. A tree rejected here may already have been cheap to reject by its bounds. Each pixel still walks the world directory, observes current terrain and earlier hits, and evaluates shaped surfaces for surviving candidates. The extra reads and branches also cost time. The trials do not assign individual costs to divergence, traversal or memory traffic.

### Screen experiment · VIEW-23

[Projection shader](../../client/renderer/shaders/grove_bins.comp) · [Bucket layout](../../client/renderer/shaders/grove_bins.glsl) · [Ray consumer](../../client/renderer/shaders/forest.glsl)

A fresh view clears the scratch buffer, runs a 32-lane group per world column in a 75 × 75 window, then makes those writes visible to the scene pass. The first prototype wrote projected rectangles serially. It cost 0.977 ms for preparation alone on the 32 px flight with 10.43 ms total GPU time. Sharing each rectangle across lanes and rejecting off-screen boxes early reduced the preparation median to 0.025 ms. Retained scenes skip this work.

Each screen tile has 64 buckets of 32 bits. Each bit identifies a possible entry within the 16 m world column being visited. Collisions add candidates. Columns with more than 32 entries always use the full loop. The producer clips the rotated envelope to the occurrence, pads for overlap and local grade changes and conservatively covers the screen for surviving boxes across the eye plane. The consumer preserves the original directory order, depth limits and tie handling. No previous visibility is required on a turn. Moving logs always use live records. The 8, 16 and 32 px scratch buffers use 8,294,400, 2,088,960 and 522,240 bytes, replacing a 131,088 byte minimum buffer. No screen lists cross the CPU to GPU boundary.

### Directional experiment · VIEW-24

[Stand projection](../../game/vegetation/canopy.hpp) · [Coverage tests](../../tests/forest.cpp)

For the current parallel sun, z + (0.317/0.80)x and y + (0.51/0.80)x stay constant along a ray. Each of 62,500 columns stores two sets of eight masks. A shadow query intersects the two masks before testing exact geometry. The projection describes possible blockers. It stores no light values. Mutable eastern ground keeps all vertical slices available. Leaf loss and cutting only shrink standing support. Logs stay separate and dense columns bypass filtering. Changing the sun, stand ordering or growing past a published envelope would require rebuilding.

This adds 4,000,000 bytes per stand and roughly 5 ms of CPU construction before transfer on this machine. The route rebinds the stand during felling, so the extra upload shows up both at the lake and at the fall. The resulting fall upload was 10,392,176 bytes versus 6,392,176 for control. Camera turns alone cost no further uploads. The P2d distant terrain option `SPATIAL_SUN` is a separate experiment and was off for timings.

## Checks and scope

- The 24 full resolution captures matched the respective controls byte for byte for all four Microvoxel variants and for Traditional 3D with 32 px and canopy. Separate readbacks matched [all 1,308 frame hashes](p2e/frame_hashes.csv) in every Microvoxel variant, including disocclusion, tree cuts, falling timber, water and terrain edits. The rolling 64-bit hash operates on pixel words. This is a regression check for one seed, camera path and adapter.
- The [forest test](../../tests/forest.cpp) checked 1,161,303 directional samples with 1,137 dense fallback samples tracked separately. Both save checkpoints matched across runs, 13,904 bytes with checksum 2933454798 and 34,052 bytes with checksum 2342353703.
- Played and inspected both clients. The external server hosted Microvoxel with 32 px and Traditional 3D with canopy and the P2d sun option. Save, guest denial, reload, leaf loss, axe, watch, pause, spill, separation and return produced 26 accepted commands of 27 and zero invalid packets. Both embedded games continued a 12,000 L spill across minimize and restore and recovered to 0 L. Release passed 229 tests and the CPU-only build passed forest, pacing, shared session and terrain view.
- Further rendering work should isolate empty directory traversal and terrain intersections before testing a hybrid depth pass. Coarse close coverage, retained illumination and rasterized depth remain open. Continue with C3 consolidation of structural publication, idle water capture and asset preparation.

## Reproduce

Start in a fresh Release build with both games enabled. Build the optional count shaders separately. Keep each output folder under a unique name before the next run.

```powershell
cmake --build build --target microvoxel traditional_3d grove_counts
Set-Location build
$env:SPATIAL_REGION_SEED='3701'
$env:SPATIAL_PRESENT='immediate'
$env:SPATIAL_FPS='0'
$env:SPATIAL_ROUTE_MOTION='1'
$env:SPATIAL_ROUTE_PHOTOS='1'
$env:SPATIAL_ROUTE_VERIFY=$null
$env:SPATIAL_ROUTE_COUNTS=$null
$env:SPATIAL_STREAM=$null
$env:SPATIAL_RETAIN=$null
$env:SPATIAL_SUN=$null
$env:SPATIAL_SCREEN=$null
.\microvoxel.exe --riverlands-study
Rename-Item -LiteralPath route-grid -NewName control
$env:SPATIAL_SCREEN='32'
.\microvoxel.exe --riverlands-study
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File ..\scripts\compare_riverlands.ps1 control route-grid -Photos
```

Repeat with `8`, `16` or `canopy`, or use `traditional_3d.exe` and `route-mesh`. For full verification set `SPATIAL_ROUTE_VERIFY=1` for both runs and compare with `-AllFrames`. For counts also set `SPATIAL_ROUTE_COUNTS=1` with a filter selected. It replaces colour output with two 16-bit counters, rejects saturation and suppresses photos. Exclude both diagnostic modes from timings. Unset the variables after use.

[Phase rows](p2e/phases.csv) include the early serial trial a32, Microvoxel repetitions b, r and t, the mesh runs and four work counter runs. The first canopy run is labelled sun. Each phase records the first wall time separately, hits and uploads across all frames, and allocations at frame zero. Blank work totals indicate no measurement. First timing pass frame files are [control](p2e/b0.csv), [8](p2e/b8.csv), [16](p2e/b16.csv), [32](p2e/b32.csv), [canopy](p2e/sun.csv), [mesh control](p2e/mesh0.csv), [mesh 32](p2e/mesh32.csv) and [mesh canopy](p2e/meshsun.csv).
