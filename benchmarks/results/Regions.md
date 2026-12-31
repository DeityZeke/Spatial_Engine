# Crown Massif and regional water

30 December 2026 · WQ6 · [Replay, terrain window and dry wind](Regions_Replay.md) · [Controls](../../games/clearing/README.md#reed-hollow) · [Previous watershed](Watershed.md)

**Water crossed 32 m ownership boundaries without changing the saved physical result.** The paired runs matched at every checkpoint on all three seeds. At 24 minutes the default seed used 74% less counted storage and 26% less time per tick. The advantage narrowed as the wet area grew.

## Try the landscape

Start fresh Terrain in either client. Open the atlas with **Backtick**, press **M** to visit Crown Massif, and compare layers 02 and 07 with **Tab**. The relief setting belongs to each SRVB save. Load older saves to retain their original terrain. For a fresh comparison set `SPATIAL_WQ5_TERRAIN=1` or pick `SPATIAL_RELIEF=uplift`, `incised` (default) or `rugged` before launch.

| Microvoxel, seed 3701 | Traditional 3D, seed 3701 |
|---|---|
| ![Incised ridge](regions/grid-mountain6.jpg) | ![Incised ridge](regions/mesh-mountain6.jpg) |
| ![Regional relief](regions/grid-atlasFinal6.jpg) | ![Older terrain profile](regions/mesh-prior6.jpg) |

The [generator](../../examples/uplift.cpp) samples the eastern 1,536 m square sheet every 16 m. A seed offsets the central uplift, ridges and dome. Each pass drains to the steepest lower neighbour of eight, accounts for diagonal distance, accumulates upstream area in descending height order and retains internal sinks. Incision scales with the square root of contributing sample count and local slope, capped at three quarters of the drop. Smoothing uses four axial neighbours from the same pass.

Only the interpolated height difference blends back into the original 385 × 385 stations, tapering inside X 360–812 m and Z 423–1,870 m. The 97 × 97 working grid is temporary. Rendering, queries, excavation and materials share the resulting 4 m stations at 1/16 m vertical increments. Dry Fork, Reed Hollow and High Tarns retain their earlier beds. This is a generation experiment. There is no live erosion or transfer from the coarse drainage calculation into the physical water inventory.

| Profile | Rise m | Incision | Smoothing | Passes | Sample maximum m, 3701 | 7793 | 9187 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 0 WQ5 | — | — | — | 0 | 445.56 | 445.56 | 445.56 |
| 1 Uplift | 98 | — | — | 0 | 455.38 | 433.94 | 465.00 |
| 2 Incised | 98 | .090 | .072 | 14 | 394.69 | 369.38 | 390.69 |
| 3 Rugged | 132 | .062 | .042 | 12 | 442.38 | 418.69 | 443.75 |

The [first rugged trial](regions/initial.csv) used .18 incision and .052 smoothing for 22 passes. It wore down the high terrain to 246.81–256.13 m across seeds. Reducing the passes and incision retained more relief. The [final comparison](regions/relief.csv) samples local indices 12–122 by 16–367. A strict high above 260 m with four lower axial neighbours can be a small irregularity on a ridge. MT-02 remains a trial. The default changed 40,003 / 39,940 / 40,002 stations across seeds. One sheet build took 53.88–64.56 ms against 42.36–51.20 ms before shaping. Startup includes other work.

| Uplift only | Rejected rugged | Revised rugged |
|---|---|---|
| ![Raised](regions/mesh-crownNewraised.jpg) | ![Excessive incision](regions/mesh-rugged6.jpg) | ![Rugged](regions/mesh-crownNewrough.jpg) |

## Two scales of vegetation potential

The atlas samples 500 × 500 locations at 8 m spacing. The regional classifier interpolates a 32 × 32 array of mean elevations over 125 m squares and uses broad moisture, temperature, altitude and biome noise. Five major biomes coexist with the nine local habitat classes. Counting four-connected patches on the default terrain gave 709 local and 28 regional patches on 3701, 603 and 23 on 7793, and 590 and 30 on 9187. The broad map describes contiguous regions while the local map retains small habitat changes. Both predict tendencies before population or weather simulation.

| Seed | Local habitats or mountain view | Major biomes |
|---|---|---|
| 3701 | ![Local habitat](regions/grid-habitatFinal6.jpg) | ![Major biome](regions/grid-majorFinal6.jpg) |
| 7793 | ![Massif](regions/mesh-crownNewnorth.jpg) | ![Major biome](regions/mesh-biomeNewnorth.jpg) |
| 9187 | ![Massif](regions/mesh-crownNewsouth.jpg) | ![Major biome](regions/mesh-biomeNewsouth.jpg) |

## Water across regions

Pause with **P**, go to Reed Hollow with **J**, start the spring with **F** and tap **O** eight times. Save with **F5** at 960 seconds. Press **B** to lower the surveyed pass while wet, then **O** four more times. Compare the water with the dashed seams on layer 06. **U** returns the soil, **K** recovers water, **F9** resumes the save. The HUD counts wet triangles and resident water regions. Gross litres crossing seams describe the last 0.1 s sweep and resume on the first sweep after loading.

| Microvoxel | Traditional 3D |
|---|---|
| ![Spring valley](regions/grid-springValley6.jpg) | ![Water](regions/mesh-waterFinal6.jpg) |
| ![Seams](regions/grid-seamFinal6.jpg) | ![Seams](regions/mesh-seamFinal6.jpg) |
| ![Wet pass](regions/grid-waterFinal6.jpg) | [Restored wet count in Microvoxel](regions/grid-resumeFinal6.jpg) |

The [catchment](../../examples/watershed.cpp) shares 1,089 heights over 128 × 128 m. Sixteen 32 m regions each hold 128 triangular liquid owners when needed. First wetting allocates a page and complete drying releases it. Wet masks select each incident edge once, including the dry frontier. Canonical order uses three slots per square for diagonal, north and east. Both solvers limit transfers from the same pre-step state, taking water before crediting destinations. They sweep at 10 Hz on a common 60 Hz clock with no retained momentum.

Suspending a water region preserves its inventory, blocks incident transfers and prevents touching edits. The save records the suspension mask. Retiring the decoded terrain cache alone leaves physical support and the CPU packet available. Bed edits refresh six profiles per interior station and propagate local decreases in flood levels. Sink grouping still scans the bounded graph. The renderer projects the union of previous and current wet rows and uploads the bounding changed range, including gaps, into an 8,192 byte GPU array.

### Paired experiment

Build `watershed_bench` in Release. Run with `relief` for the generation table and `regions` for the [full paired history](regions/regions.csv). Each of six phases lasts 480 simulated seconds. Start dry, feed for two phases, cut at 960 s of feed and continue feeding for one phase, shut off for one phase, then recover. The 25 cm cut moves 80 m³ of soil on seed 3701 and 232 m³ on 7793. Seed 9187 has no eligible cut and serves as a control.

At the end of phase 3 each spring had delivered 936 m³ of its 2,400 m³. Arrows run from whole catchment to regional. Edge counts describe the last sweep, timings average all 60 Hz ticks in the phase, and gross crossing volume sums that phase alone. Water can cross repeatedly.

| Seed | Wet triangles | Pages | Edges | Counted bytes | µs/tick | Gross m³ |
|---|---:|---:|---:|---:|---:|---:|
| 3701 | 209 | 6 | 3,008 → 345 | 214,360 → 55,128 | 7.143 → 5.290 | 517.91 |
| 7793 | 316 | 9 | 3,008 → 518 | 214,632 → 73,832 | 8.766 → 7.130 | 750.03 |
| 9187 | 328 | 8 | 3,008 → 538 | 214,312 → 67,368 | 10.150 → 8.861 | 1,051.07 |

Maximum absolute inventory residuals across 36 records were 3.73 × 10⁻⁹ kg and 0.000107 J. Paired serialized physical records matched after each phase. [Regression tests](../../tests/watershed.cpp) also compare minute checkpoints through a wet edit at 540 s and reload at 720 s. On 3701 the first feed phase cost 4.370 → 2.020 µs/tick. Later, 7793 with the spring off cost 11.43 → 10.24 µs/tick. Recovery left zero pages and 18,264 counted bytes on 3701.

These are single timed passes. Storage includes vector capacity and excludes allocator overhead, temporary ledgers and moves, underlying landscape, host and graphics. Some scratch space remains sized for the whole patch. The tests exercise seams within one shared catchment. Independently loaded terrain sheets and separate drainage networks remain open.

## Play and frame timing

Both Vulkan clients were played with saves, edits, atlas changes and older terrain. Replay exposed a wet count of zero immediately after loading. The HUD now recounts restored owners. [Replay details](Regions_Replay.md) include a bounded CPU terrain window and an independent dry wind trial under the north arch. All 375 Release CTest runs passed across engine-only (103), CPU (136) and Vulkan (136) configurations.

Windows Vulkan, 1920 × 1080, FIFO, `--basin-study`, `SPATIAL_CAVE_STUDY=long`, `SPATIAL_RANGE_STUDY=1`, `SPATIAL_FPS=0`. Eight poses, two passes and 120 frames per pose. Each column takes its own maximum over pose passes.

| Run | Largest mean GPU ms | Largest frame p95 ms | Worst frame ms |
|---|---:|---:|---:|
| [Microvoxel](regions/measure-regional-grid.csv) | 11.99 | 14.18 | 36.45 |
| [Traditional 3D](regions/measure-regional-mesh.csv) | 11.82 | 20.19 | 42.81 |
| [Traditional repeat](regions/measure-regional-repeat.csv) | 12.52 | 20.14 | 63.03 |
| [Traditional, WQ5 profile in same binary](regions/measure-regional-control.csv) | 11.99 | 20.31 | 54.50 |

All three Traditional runs exceeded 16.67 ms p95 at `underground_3` on pass two despite roughly 6.15 ms mean GPU time there. The older terrain profile reproduces the issue. Its cause remains unresolved. Track CPU work and presentation waits separately before attributing it to geometry.
