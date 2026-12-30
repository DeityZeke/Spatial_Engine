# Eastern Ranges and High Tarns

29 December 2026 · WQ2 · [Play](../../games/clearing/README.md#terrain) · [Formation audit](../../docs/research/Formation_Coverage.md) · [Landscape measurements](Landscape_CPU.md) · [Water measurements](Lakes_CPU.md) · [Joint replay](Eastern_Replay.md)

To repeat the six-district survey on a newer build, set `SPATIAL_WQ2_TERRAIN=1` before starting a fresh client. The [current survey](Dry_Fork.md) uses SRV8.

![The Eastern Ranges from the starting viewpoint. Sandstone bluffs and a granite ridge enclose a grassy valley, three lakes and a gravel wash.](east/grid-east0.jpg)

**One continuous 1,536 × 1,536 m region** now occupies 2.359296 km² of the existing 4 × 4 km Terrain survey. Fly to the lakes, lower the divide and change the direction of flow by filling the lower lake. Both games use the same ground for material queries, picking, movement, edits and hydraulic measurements.

## Try the experiment

Launch [Microvoxel Terrain](../../games/microvoxel/Terrain.cmd) or [Traditional 3D Terrain](../../games/traditional_3d/Terrain.cmd). A fresh survey starts at the overview. **Page Up** brings you back. Press **Tab** within the region. Facing toward decreasing Z, the larger western tarn is on the right. A positive rate on the display means water moves east.

1. Press **P** to pause. Note the 96 m pass and the two different lake levels. **X** twice lowers the pass one metre. **N** steps the water once. **C** shows how much of the opening is below the water. Press **C** again to return.
2. Press **X** twice more. The reported flow rises to about 18 m³/s. Press **P** to run, then **.** to get close. **,** returns to the lake view. Use **I** for net transfer.
3. Press **U** twice to add 2,000 m³ east from a finite reserve. Watch the sign change. **R** four times puts the soil back. It leaves the water where it went. The nearby pond keeps its level throughout.
4. In a separate fresh run press **Tab**, then **F** once. The untouched pass also carries water when the western lake rises high enough. Compare with the much larger discharge after digging.

| Two settled lakes | Four cuts |
|---|---|
| ![Traditional 3D, with the intact divide and no flow](east/mesh-tarn0.jpg) | ![The connected lakes after removing 518.4 tonnes of soil](east/mesh-passLow.jpg) |
| **One metre down in section** | **Two metres down, looking at the opening** |
| ![Cross-section of the surface layer, granite and unequal water stages](east/mesh-xsect.jpg) | ![Water falling across the surveyed boundary of the two bodies](east/mesh-stream2.jpg) |
| **After adding water east** | **First repair** |
| ![Flow reverses as the eastern stage rises](east/mesh-backR.jpg) | ![The restored ground displaces liquid and narrows the opening](east/mesh-fillR.jpg) |

### What changes the flow

The [terrain recipe](../../examples/lake_beds.hpp) places three curved depressions. The [water code](../../examples/lakes.cpp) receives terrain heights and materials in a selected **192 × 192 m** window. It discovers the three sinks and shared openings there. Its working ceiling is 99 m. An independent four-region graph agrees on the initial pass at (1088, 96, 1144) m, all four cut depths and the isolation of the small pond. Blocking the cheapest route in the control raises the pass to 96.1875 m. Escape to the outside perimeter requires 106.25 m.

| Body | Initial stage m | Initial m³ | Capacity at 99 m, m³ | Triangles contributing storage |
|---|---:|---:|---:|---:|
| West | 95.80 | 4,522.264 | 12,574.976 | 435 |
| East | 94.75 | 3,285.154 | 12,017.600 | 373 |
| Pond | 95.50 | 205.793 | 3,082.334 | 205 |

Together with the reserve the site owns 64,000 m³. A cut moves 96 m³ of soil into stock, changing 21 stations across a tile boundary. The liquid owner measures both sides again. It refuses a wet repair if the remaining space cannot hold the water. The [one-hour trials](Lakes_CPU.md) found 903.459 m³ moving east with four cuts and a net 132.294 m³ moving west with four cuts plus 2,000 m³ added east at the start. The largest total residuals across ten histories were 4.03 × 10⁻⁷ kg and 0.00733 J. In the [client replay](Eastern_Replay.md) water runs before the reversal and between repairs, producing a different final distribution.

## Touring the landscape

Use **,** and **.** or fly between views. **G** follows the surface. **H** hides the overlay. All pictures are reduced captures of the running clients. The two clients share the same Terrain presentation. The tour below uses Microvoxel, and the water sequence above uses Traditional 3D.

| Grassland and foothills | Crown Range |
|---|---|
| ![Broad quiet terrain with spurs behind it](east/grid-east5.jpg) | ![Granite peaks, intervening saddles and spurs](east/grid-east6.jpg) |
| **Dry Fork from the ridge** | **Inside the wash** |
| ![The valley floor follows a descending gravel bed](east/grid-east7.jpg) | ![Benches above the empty gravel route](east/grid-east8.jpg) |
| **High Tarns** | **The separate pond** |
| ![All three bodies in their original hollows](east/grid-twinStart.jpg) | ![Grass slopes surrounding the pond](east/grid-east4.jpg) |
| **Near water level** | **Ochre Bluffs** |
| ![Shore and grass behind the far shore, then mesas](east/grid-east3.jpg) | ![Fins below capped mesas](east/grid-east9.jpg) |
| **Weathered rock** | **Sandstone skyline** |
| ![Carved profiles and shoulders at close range](east/grid-east10.jpg) | ![The plateau from above](east/grid-east11.jpg) |
| **Walking on the downs** | **Ground section** |
| ![Eye follows rolling ground](east/grid-ground.jpg) | ![Four metres of cover over a granite base](east/grid-drySlice.jpg) |
| **Ordinary grade** | **Returned material** |
| ![The soil receipt after grading one station](east/mesh-graded.jpg) | ![Original grade and empty stock](east/mesh-restored.jpg) |

## Population and storage decisions

- **Coverage.** The [132-ID audit](../../docs/research/Formation_Coverage.md) covers 37 regional associations. It distinguishes 23 trial variants, 13 variants with scoped verification, eight related controls and 88 proposals. Of the 36 variants exercised headlessly, 35 appear in Terrain and eight in Geography, with overlap. The east includes 22 IDs, 12 unique to it. Two IDs have active water evidence and one has active air evidence across the survey. A verified shape alone supplies no hydraulic or atmospheric guarantee.
- **Composition.** Six geographical areas meet across 144 reconstruction tiles of 128 m. The generator places 12 peaks, 12 spurs and nine mesas along regional trends. It adds 268 gullies, 118 fins, 93 tors, 76 knolls and 35 hollows. These eight profiles are reusable. The broad fields, wash and three lake beds are separate. Removing each placement in turn changes real relief for 622 of 623 addresses. Of those, 448 affect multiple tiles. One gully disappears under other contributions. The previous gorge, Red Basin, caves and wet chamber remain available outside the new region.
- **Extent.** The new surface owns X in [320, 1856) and Z in [384, 1920) m, **14.7456% of the survey**. The rest keeps earlier terrain providers. The 4 m station lattice has 62.5 mm height increments and continuous triangular interpolation. Its six cover materials occupy 9,437,184 m³ before edits. Ordinary grading lowers one knot 250 mm. The [tool scale policy](../../docs/Terrain_Scales.md) keeps detailed sculpting independent. The eastern provider replaces the entire local column. It has no overhangs, caves, erosion simulation or live vegetation. Internal edges match exactly. Rim stations blend to rounded prior relief. Between them a discrepancy with earlier irregular or stepped terrain remains possible.
- **Selection.** Keep the gentler profile. It reduces the fraction of faces at 45° or steeper from 43.78% to 36.56% at comparable cost. The shortlists reproduce the full placement list in **40.119 ms versus 155.728 ms** for 144 tiles. [Plan and density controls](Landscape_CPU.md) show that removing all 590 local candidates still leaves about 36 ms of generation. The array occupies 592,900 bytes. Current admission loads all stations together. [Retirement and restart](Eastern_Replay.md) report the additional projection and retained water costs.
- **Liquid population.** Keep measured volumes and openings across ticks. Preparing the three pools costs about 9.8 ms. A cut costs 7.9 ms. One flowing catchment costs about 3.5 µs per tick. The [replica study](Lakes_CPU.md) found 4.014 ms per tick for 1,000 flowing copies and 0.388 ms for 100 active copies spread over 1,000. Only one three-pool owner exists in play. Dry hollows elsewhere have no allocated water or ongoing hydraulic work.

## Presentation measurements

Windows Release, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, 1920 × 1080, FIFO. [Microvoxel trace](east/east-basin-pace-grid-fifo-60.csv) and [Traditional 3D trace](east/east-basin-pace-mesh-fifo-120.csv). Each value averages two runs of 75 simulation ticks after restoring the same starting state per view. The p95 columns average the two loop percentiles. GPU times cover the terrain compute pipeline. The loop includes pacing. The two caps exercise observation independence and make these unsuitable as a ranking of the games.

| View | Grid 60 fps | p95 ms | GPU ms | Mesh 120 fps | p95 ms | GPU ms |
|---|---:|---:|---:|---:|---:|---:|
| Overview | 58.59 | 17.23 | 6.79 | 110.33 | 9.04 | 6.79 |
| Crown | 58.60 | 17.10 | 5.55 | 112.21 | 9.04 | 5.35 |
| Bluffs | 58.61 | 17.10 | 5.31 | 112.23 | 9.04 | 4.15 |
| Tarns | 58.58 | 17.08 | 5.63 | 112.94 | 9.04 | 4.86 |
| Same camera after four cuts | 58.58 | 17.25 | 5.31 | 112.03 | 9.04 | 4.97 |
| Close divide and HUD | 58.50 | 17.38 | 6.75 | 112.07 | 9.04 | 6.83 |
| Section and HUD | 58.90 | 17.42 | 0.30 | 113.97 | 9.04 | 0.26 |

The driver reported 37,619,648 bytes through the renderer allocation counter throughout. Each pair matched full eastern records within a client and every corresponding final checksum matched across caps. These short stationary trials exclude admission, edits, saves and startup. They do not measure the monitor's actual presentation cadence. The first interactive launches after shader changes took **38.38 s and 39.40 s**, with 37.40 s and 38.49 s spent creating the compute pipeline. These first samples overlapped regression work. The subsequent study launches took 0.725 s and 0.730 s with under 5 ms in pipeline creation. Cache state and first-launch cost remain important. Camera changes can also trigger a [40 ms terrain rebuild](Eastern_Replay.md).

```powershell
$env:SPATIAL_RANGE_STUDY='1'
$env:SPATIAL_STARTUP='1'
$env:SPATIAL_FPS='60'
.\build\microvoxel.exe --basin-study
$env:SPATIAL_FPS='120'
.\build\traditional_3d.exe --basin-study
```

## Verification

Release passed **126 tests with Vulkan, 126 with the CPU client build and 99 engine-only**. New checks cover [population and seams](../../tests/landscape.cpp), [storage, spill and conservation](../../tests/lakes.cpp), and [mixed worlds and live saves](../../tests/range_replay.cpp). The [documentation check](../../scripts/check_docs.ps1) includes the formation audit alongside the 64 acceptance criteria, 182 capability rows and 96 research entries. These totals count test executions across overlapping configurations.

Both windowed clients were played and inspected at 1080p. Checks included the twelve views, following the ground, cutting the pass, stepping, reversing, restoring, saving and returning from the earlier chamber. A close view prompted a visible water face between unequal levels. A separate Microvoxel section save confirmed that leaving a reloaded section now returns to the flight camera. The [paired record](Eastern_Replay.md) documents that comparison separately from the ordinary flight saves.

## What the experiment supports

Keep this as a playable regional trial. The single-valued landscape works for large sloping surfaces. The liquid model can use measured beds and follow the actual opening through supported edits. Both still need broader tests before a map-wide migration. Pool ownership stays fixed. Exchange assumes equal air pressure and immediate transfer. The visible step and froth follow level and flow measurements. No liquid travels as a jet or accumulates on a downstream slope. The dry wash demonstrates drainage geometry only.

For additional terrain families, start with tributary gullies, joined channels, alluvial fans and floodplains along the valley. Those forms would exercise both terrain continuity and routing. The [retained lighting proposal](../../docs/todo/Renderer_Development_and_Optimization_Plan.md#retaining-sky-exposure-across-terrain-edits) stays a separate research candidate.

The next useful comparison is **one short descending reach on shaped ground** with storage and travel time. Use the existing momentum-bearing reach and the immediate spill as controls. Require a conservative account of water on the slope, plus blockage, reversal and repair, before linking longer rivers. Dry atmospheric qualification can proceed separately. Wind and water coupling remains deferred.
