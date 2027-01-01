# P2d · Moving Riverlands

31 December 2026 · [Route](../../client/diagnostics/riverlands_study.inl) · [Per-phase data](p2d/phases.csv) · [CPU arrivals](p2d/stream.csv) · [Visibility study](P2_Visibility.md) · [Primary references](../../docs/research/GPU_Rendering.md#p2-source-review)

Terrain, embedded and network clients predict the next strip and share the long sun and vegetation shadow calculation between visible receivers. Both are enabled by default. Distant sunlight bounds are opt-in. Simulation, save formats, the detail radius, vegetation density and output resolution are unchanged.

## What a player sees

The original [816 frames](P2_Riverlands.md) remain the first part of the test. The longer route adds 48 frames with three cuts and repairs at a fixed camera, 384 frames with two out-and-back diagonal flights and abrupt about-faces, then 60 stationary frames while distant water continues moving. Seed 3701, Release clang++, Windows, RTX 4070 Ti SUPER, Vulkan immediate, uncapped 1920 × 1080. Each row compares one control and one default run. Times are milliseconds, nearest rank after omitting frames 0–3 within each phase. First frames, hits, predictions and upload totals are recorded separately in the phase data. Small changes can be run variation.

| View | Median GPU, before → after | Median wall, before → after | p95 wall, before → after |
|---|---:|---:|---:|
| Microvoxel flight | 9.62 → 9.55 | 10.56 → 10.28 | 14.06 → 13.16 |
| Microvoxel reversals | 9.63 → 9.21 | 10.76 → 10.22 | 13.55 → 12.63 |
| Traditional 3D flight | 10.02 → 9.35 | 11.12 → 10.07 | 14.52 → 12.70 |
| Traditional 3D reversals | 9.72 → 9.09 | 10.93 → 10.05 | 13.53 → 12.39 |

Jumps still take longer than steady movement. The Microvoxel flight starts after a jump and takes 23.08 ms on the new path. Sustained flight still exceeds an 8.33 ms budget. Wall time includes the game step, publication, submission, presentation and fence retirement. Uploads match at 17,874,848 bytes across the flight including its cold start, and 57,933,536 across the reversal phase. Neither moving phase reused the scene image.

The [grid control](p2d/d-sync.csv) and [mesh control](p2d/d-msync.csv) use the original P2 shader and blocking preparation with the added route. The [grid default](p2d/d-final.csv) and [mesh default](p2d/d-mesh.csv) use the final predictor and shared shader. All 24 full-size captures per client matched their controls byte for byte, including the changed site, inbound and outbound forest views, falling oak and spill. The 20 original shots also matched the earlier P2 captures. Checkpoints agreed at 13,904 bytes with checksum 2933454798 and 34,052 bytes with checksum 2342353703. This samples particular frames, without establishing equality for every pixel over the entire journey.

To separate page work from shader changes, the [same-shader blocking run](p2d/d-nowarm.csv) took 12.31 ms median wall time on the 23 steady flight frames with uploads. The default took 11.19 ms. On the 99 corresponding reversal frames, 11.78 ms became 10.56 ms. Across *all* flight frames after warmup, the blocking run was slightly faster at 9.94 ms versus 10.28 ms. The measured benefit is concentrated at page boundaries.

The [forced redraw](p2d/d-replay.csv) matched all 24 default Microvoxel pictures. The stationary watch reused 59 of 60 frames, dropping median wall time from 8.71 to 0.53 ms. The fixed edit view reused 33 of 48. All six edit frames were redrawn. These stills are separate from the moving view timings.

## Terrain admission

[Terrain::Stream](../../game/terrain/terrain.hpp) belongs to the observer. One background job constructs up to 31 immutable pages from the recipe, at most 199,144 bytes of page payload plus task and temporary storage. There are no worker writes to the terrain, live cuts, GPU slots or save. [Admission](../../game/terrain/terrain.cpp) checks recipe, absolute coordinates, vertical range and intersecting edits. A wrapped slot alone proves nothing. A ready page can be copied into the normal publication batch. A reversal or load can abandon work without waiting on it. Destruction joins the job.

The [isolated CPU test](../terrain_view.cpp) compares every changed page and mask to blocking execution. It targets an 8 ms cadence except in the burst. Times below cover caller preparation on rows with page changes. They exclude worker CPU, later stencil updates, GPU uploads and drawing.

| Movement | Admitted predictions / pages | Blocking p50 / p95 µs | Predicting p50 / p95 µs |
|---|---:|---:|---:|
| Straight | 384 / 384 | 1349.7 / 1739.7 | 40.4 / 65.6 |
| Reverse | 176 / 192 | 1135.5 / 1451.6 | 41.0 / 1222.9 |
| Diagonal | 512 / 512 | 1156.9 / 1646.0 | 37.9 / 52.3 |
| Unpaced | 0 / 512 | 864.0 / 1146.0 | 867.8 / 1158.5 |

The first live predictor (`d-stream`) prepared both axes on diagonal movement. It discarded 1,709 pages on the reversal route. Predicting the earliest boundary crossing, including simultaneous edges, brought that down to 64. Both default clients used 384 of 400 queued flight pages and 1,600 of 1,664 reversal pages. The 256 misses at the start of each phase are the jump to a different site. Counts can cross phase boundaries.

The 4 m atlas remains visible beyond the detail range while strips prepare. There is no new coarse substitute inside the near window. Teleports, late arrivals and affected edits still use blocking preparation so a stale page cannot cover a cut or cave. The unpaced run illustrates the cost of missing the prediction window.

## GPU cost and lighting

The following diagnostic builds were temporary substitutions in the P2 shader. They change the rendering workload and compiler behaviour. The timings overlap and cannot be added together. None of these omissions ships.

| Flight experiment | Median GPU ms |
|---|---:|
| P2 control (`d-before`) | 9.77 |
| Skip terrain sky, sun and local shading (`noLights`) | 7.99 |
| Skip the primary grove and its ground shadows (`noGrove`) | 5.08 |
| Force a terrain trace miss (`noTrace`) | 4.69 |
| Remove grove shadow rays (`noLeafSun`) | 6.11 |
| Skip distant sun taps (`noHorizon`) | 9.75 |
| Omit shader size optimization (`plain`) | 29.99 |

The new [shader](../../client/renderer/shaders/terrain.comp) issues the long shadow traversal from a common loop. It shades the tree and, only where needed, its background, preserving separate offsets and fade. The isolated `merged` run took 9.26 ms on the flight. `d-combo` combined that shader and streaming before adding the optional lighting branch. The [screen-tile experiment](P2_Visibility.md) measured 70.2% fewer standing tree bound tests on the flight. It is a CPU candidate comparison. A GPU hybrid still has to pay for construction, depth, actual intersections, shadows, logs and recovery after abrupt turns.

The PlanetSmith transcript motivated separating persistent lighting data from final pixels. [SunBounds](../../game/presentation/sun_bounds.hpp) records one sufficient receiver height per 8 m square for the current fixed sun. At each far tap it takes the maximum of all possible bilinear contributors across the square, subtracts the vertical rise needed for full light and pads for floating point error. Above the combined threshold all distant taps would return full light. The shader still evaluates nearby occupancy and vegetation. It keeps the full march when a ray could cross the changing hydraulic bed, when the step schedule differs or outside the atlas. A recipe change republishes the bounds with the atlas. Changing the sun, filter, tap schedule or atlas mapping would require rebuilding or bypassing the table. [CPU checks](../../tests/terrain_view.cpp) sample the proof including receiver edges.

The table adds 1,000,000 GPU bytes and took 4.52–5.41 ms to build and publish on the standalone runs. In two grid passes the flight took 8.91 and 8.73 ms GPU with bounds, versus 9.29 and 9.55 ms without. Both grid fall sequences slowed from 8.05–8.23 ms to 8.68–8.83 ms. On Traditional 3D the canopy turn improved from 8.44 to 8.30 ms but flight cost increased from 9.35 to 9.74 ms. All 24 shots in the [grid](p2d/d-sun2.csv) and [mesh](p2d/d-msun.csv) trials matched their default views. Leave this optional until it shows a more consistent benefit.

## Live checks

Both games connected to one separate loopback server, with sunlight bounds on the Traditional 3D client only. Inspected the shared cut, denied guest pause, restore, save and reload, stripping and felling the oak, a paused return to water, opening the basin, leaving, returning and recovering the water. The server reported 26 of 27 accepted commands, one expected denial and zero invalid messages. Both embedded games also opened a basin, minimized for 3.2 seconds, restored with the spill advanced and recovered the water. These were interaction checks during other tests. Timing comparisons above use separate standalone runs.

All 229 Release checks passed. The CPU-only build passed `terrain_view`, `shared_session` and `pacing`.

## Repeat

Start in a fresh Release build folder with both games enabled. The study writes `route-grid` or `route-mesh` beside the executable. Use distinct unused destinations for each run. The blocking control here isolates the predictor with the current shader. The pre-change shader used in the table is from `319583f`.

```powershell
cmake --build . --target microvoxel traditional_3d terrain_view_bench
.\terrain_view_bench.exe --stream
$env:SPATIAL_REGION_SEED='3701'
$env:SPATIAL_PRESENT='immediate'
$env:SPATIAL_FPS='0'
$env:SPATIAL_ROUTE_PHOTOS='1'
$env:SPATIAL_ROUTE_MOTION='1'
$env:SPATIAL_RETAIN=$null
$env:SPATIAL_SUN=$null
$env:SPATIAL_STREAM='0'
.\microvoxel.exe --riverlands-study
Rename-Item -LiteralPath route-grid -NewName blocking-grid
$env:SPATIAL_STREAM=$null
.\microvoxel.exe --riverlands-study
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File ..\scripts\compare_riverlands.ps1 blocking-grid route-grid -Photos
```

Repeat with `traditional_3d.exe` and mesh folders. Set `SPATIAL_SUN=1` to test retained bounds or `SPATIAL_RETAIN=0` to force redrawing. The comparison script checks frame count, camera columns, presentation mode and capture hashes. Compare the two checkpoint lines in stdout as well.
