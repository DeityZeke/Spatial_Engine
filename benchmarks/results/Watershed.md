# Reed Hollow and the organic terrain survey

30 December 2026 · WQ5 after `2b41aba` · [Play](../../games/clearing/README.md#reed-hollow) · [Replay](Watershed_Replay.md) · [Measurements](../../benchmarks/watershed.cpp)

**Lowering a pass by 1.0625 m changed where the spring collected.** After 24 simulated minutes, six triangles around the alternative depression held 31.30 m³. With the bed intact they were dry. In both runs the spring delivered 936 m³ from a finite 2,400 m³ supply.

| Seed 3701 | Original bed | After 20 strokes |
|---|---|---|
| Microvoxel | ![Natural spill to the right](watershed/grid-wet1440.jpg) | ![A new outlet on the left](watershed/grid-finalCut.jpg) |
| Traditional 3D | ![Original pool](watershed/mesh-wet1440.jpg) | ![Diverted pool](watershed/mesh-finalCut.jpg) |
| Field atlas | ![Dry pass and alternate cut](watershed/grid-drain.jpg) | ![Actual stages over the edited bed](watershed/grid-finalMap.jpg) |

## What directs the water

The [east generator](../../examples/landscape.cpp) places one rimmed, irregular catchment at a known location. The 128 m square has 1,089 station heights and 2,048 linear triangles. Boundary stations stand at or above the 92 m operating limit. Spring location, sinks, passes and cut positions depend on the sampled bed. The patch and its rim are authored constraints.

1. The [survey](../../examples/watershed.cpp) groups connected flats, finds local minima and floods from candidate sources in order of minimum required head. Adjacency follows the actual triangle edges. Receivers need at least 375 mm of depression below their pass. The selected spring stays put after edits.
2. A search favours low excavation cost to another depression, limited by a stroke budget and maximum depth. Trial geometry must lower the first pass without lowering the original exit. This gives a suggestion for **B**. **X** edits the same physical surface independently.
3. The water step reads no path, receiver ID or cut flag. The spring fills an incident triangle at up to 0.65 m³/s. Each triangle stores mass and thermal energy. Integrating the submerged part of the sloped triangle gives volume at a given horizontal level. The inverse recovers stage. Transfers integrate the zero-momentum shallow flux over wet shared edges. Frozen source and receiving limits bound all transfers before parcels move. At the operating ceiling a full receiver restricts inflow.
4. A 250 mm excavation at an interior station removes 4 m³ across six triangles. The existing terrain ledger credits real material, mass, heat capacity and energy. A failed batch leaves the live world unchanged. Repair moves soil back and recomputes capacity with the present liquid. A cut changes possible paths. A high enough water surface can still feed both arms.

The minimax search propagates decreases from edited neighbours. Raising the bed recomputes all heads. Every stroke rechecks sink flats across this bounded patch. Only six triangle profiles need updating. The full control recomputes all profiles and heads with the same pinned source. [Tests](../../tests/watershed.cpp) compare sink IDs, ranked levels and sampled capacities after each stroke. An independent union of submerged triangle corners verifies connectivity at a reported pass and disconnection one height unit (62.5 mm) below. Tied paths can differ.

## Finite inventory and costs

[Raw hydraulic runs](watershed/hydraulics.csv) · Release C++20, Windows, current development machine. Build `watershed_bench` and run without arguments. Values below use 10 sweeps/s and the sample at 1,440 s. A and B are local volumes in triangles touching the old and alternative sinks. They exclude the rest of the flooded terrain.

| Seed | Bed | Sinks | Pass m | Earth m³ | A m³ | B m³ | Wet triangles | Mean µs per 60 Hz tick |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 3701 | Original | 11 | 85.250 | 0 | 6.14 | 0 | 185 | 4.85 |
| 3701 | Cut | 12 | 84.1875 | 80 | 0.97 | 31.30 | 210 | 5.71 |
| 7793 | Original | 13 | 86.250 | 0 | 46.10 | 0 | 246 | 5.85 |
| 7793 | Cut | 15 | 85.250 | 232 | 34.26 | 35.27 | 280 | 8.25 |
| 9187 | Original | 12 | 86.3125 | 0 | 49.08 | — | 328 | 8.76 |

At 1,920 s seed 3701's intact B held 0.048 m³ and the excavated B held 41.54 m³. The diversion changes timing as well as distribution. Seed 9187 returned no alternate within the search constraints. Its CSV repeats A in B for the single measured receiver.

| Batch | Local profiles and decreasing heads | Full profiles and heads |
|---|---:|---:|
| 20 strokes | 0.339 ms | 1.054 ms |
| 58 strokes | 1.452 ms | 3.114 ms |

Single timings of the numerical patch exclude host transaction copying, terrain publication and rendering. Survey construction from an existing landscape took 0.50–0.81 ms. Tick cost averages the preceding 480 seconds including the five intervening ticks between sweeps. A second run with two half steps per sweep changed the 1,440 s receiver samples by less than 0.003 m³. Across the recorded samples the largest absolute discrepancies were 3.26 × 10⁻⁹ kg and 0.000168 J. The water stays at 12 °C. No heat exchange is modelled.

The patch uses up to 184,176 bytes of estimated persistent structure and vector capacity, excluding allocator overhead, scratch and the underlying sheet. Wet records took up to 7,360 bytes including the tank, clock, bed stamp and checksum. The GPU stage array adds 8,192 bytes. Changes upload the span from the first through the last changed level. The solver scans this finite patch while wet. Extrapolating it densely across the world would be expensive.

## World composition

[Three-seed sampling](watershed/area.csv) · Run `watershed_bench plan`. [WQ4](World.md) assigned sixteen distorted slots. [Recipe 3](../../game/generation/territories.cpp) blends a glacial trough, tilted beds, an alluvial corridor and limestone relief with independent weights. A protected radius of 136 m retains the earlier excavated reach. Western influence occupies about 5.94 km². The eastern sheet covers 2.36 km². Their footprints remain bounded and visible on the coverage layer. Earlier geography still occupies the remaining area.

The atlas derives temperature and moisture tendencies from elevation, broad gradients, lee exposure and smaller variation. Nine possible habitat labels include narrow river margins. These are generation hints. They allocate no trees, weather or water. Geology supplies material and voids separately. The regional template keeps familiar locations and changes relief details with the seed. The western field, Reed Hollow and climate vary, while earlier hydraulic controls stay fixed.

| Seed | Relief | Habitat |
|---|---|---|
| 3701 | ![Default relief](watershed/grid-topo.jpg) | ![Default habitat](watershed/grid-biome.jpg) |
| 7793 | ![Alternate relief](watershed/mesh-topo7793.jpg) | ![Alternate habitat](watershed/mesh-biome7793.jpg) |
| 9187 | ![Third relief](watershed/mesh-topo9187.jpg) | ![Third habitat](watershed/mesh-biome9187.jpg) |

[Climate](watershed/grid-climate.jpg) · [Surface material](watershed/grid-mineral.jpg) · [Dry hollow](watershed/grid-dryFinal.jpg) · [Seed 7793 cut](watershed/mesh-cut7793.jpg) · [Seed 9187 refusal](watershed/mesh-test9187.jpg) · [Traditional drainage view](watershed/mesh-finalMap.jpg)

The 10 m survey samples the western and central relief and the lower-index eastern station. It counts four-connected patches. For each label take the square root of the largest patch's area, then average across labels. This measures area, with no guarantee of minimum width. The overview atlas itself samples every 8 m and holds six 500² buffers (6 MB) plus a temporary 1 MB height array.

| Seed | WQ4 patches | WQ5 patches | Mean equivalent side WQ4 / WQ5 m | Largest WQ5 patch km² |
|---|---:|---:|---:|---:|
| 3701 | 16 | 619 | 1,000 / 964 | 2.84 |
| 7793 | 16 | 545 | 1,000 / 978 | 2.77 |
| 9187 | 16 | 532 | 1,000 / 947 | 2.87 |

The two maps classify different things. The new mean fits the scale guide but masks many small islands. On 3701 cold heath alone has 238 components. Measure continuous suitability and filter tiny fragments before using a categorical map for populations. No full-world erosion or arbitrary region authoring system is claimed.

## Underground and formation checks

| Cone Karst 3701 | 7793 | 9187 |
|---|---|---|
| ![Six cone candidates](watershed/grid-cones.jpg) | ![Steep cones](watershed/mesh-cones7793.jpg) | ![Seeded grouping](watershed/mesh-cones9187.jpg) |

[Gate](watershed/grid-arch.jpg) · [Inside approach](watershed/grid-portal.jpg). The western columns also gain a blind lateral passage. [Checks](../../tests/territories.cpp) exercise floor connectivity, overhead rock, the skylight, new voids and excavation on three seeds and check camera clearance on 64 more. [Coverage](../../docs/research/Formation_Coverage.md) reaches 52 of 132 forms represented, 51 in Terrain and 18 independently checked within scope. Shared triangle geometry now supplies the eastern bed, grading, water capacities and visible shore. The western voids retain column intervals. Arbitrary shaped underground water remains open.

| Eight underground and entrance poses | Largest mean GPU ms | Largest frame p95 ms | Longest interval ms |
|---|---:|---:|---:|
| [WQ4 grid](world/measure-regions-grid.csv) | 12.22 | 13.40 | 50.32 |
| [WQ5 grid](watershed/measure-hollow-grid.csv) | 12.27 | 14.95 | 52.43 |
| [WQ4 mesh](world/measure-regions-mesh.csv) | 11.89 | 13.34 | 32.95 |
| [WQ5 mesh](watershed/measure-hollow-mesh.csv) | 12.41 | 13.44 | 29.82 |

Both clients ran `--basin-study` with `SPATIAL_RANGE_STUDY=1`, `SPATIAL_CAVE_STUDY=long`, `SPATIAL_FPS=0`, two 120-frame passes per pose. The largest p95 stayed below 16.67 ms. Some individual frames exceeded it. The WQ4 comparison uses earlier captures on this machine. These are cave controls, separate from wet spring measurements.

**Next trial.** Split the catchment at an admission seam and compare against the whole patch. Preserve mass, energy, local contact geometry, delayed flow and dry restart while measuring idle work. Keep ventilation of the western shaft and side passage a separate dry qualification.
