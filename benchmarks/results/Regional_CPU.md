# Eastern terrain · Regional variety and readmission

30 December 2026 · WQ3 · [Formation coverage](../../docs/research/Formation_Coverage.md) · [Regional associations](../../docs/research/Regional_Associations.md#regional-trials) · [Controls](../../tests/landscape.cpp) · [Benchmark](../landscape.cpp)

**Three additional districts occupy 206,096 m² within the existing Eastern Ranges.** Their shapes change 16,512 station heights including the transitions. Cover materials change at 6,183 stations. These counts overlap. The Eastern Ranges retain their 2.359296 km² of the 16 km² world. [The earlier landscape](Landscape_CPU.md) remains accessible through its original saves.

In a fresh [Terrain](../../games/clearing/README.md#terrain) survey, press **Page Up** and use **,** to cycle backwards through Amber Sands, Reed Hollow and Kettle Vale. The districts share their accepted surfaces with movement, material queries and ordinary grading. Dry Fork has its own flow controls on an unchanged section of the wash.

## Regional profiles

[Station changes](regional/regions.csv) · [Area and cover](regional/area.csv) · [Four transects](regional/profiles.csv)

| District | Horizontal area m² | Elevation range m | New placements | Surface evidence |
|---|---:|---:|---:|---|
| Amber Sands | 63,584 | 95.875–185.5 | 7 dune crests | 60,944 m² of sand and 2,640 m² of exposed gravel |
| Reed Hollow | 61,008 | 87.8125–106.6875 | 28 low hummocks | 25,408 m² of clay between soil banks and rises |
| Kettle Vale | 81,504 | 107.25–143.75 | 12 streamlined hills, 5 hollows | A winding gravel ridge broadens into a sand and gravel fan |

Count each 4 m square by its lower X and Z corner. Elevation ranges include all four corners. The same 4 m cover thickness, granitic substrate, shared diagonals and 62.5 mm vertical increments apply across all nine districts. The boundaries label results after blending. Relief passes through those lines. The largest change below the older bluffs is about 134 m in the fresh recipe.

The [generator](../../examples/landscape.cpp) prescribes the broad former ice path, low basin and sand apron. Seeded variation influences placements, the bend and spread of the gravel ridge, the relative height of the hummocks and dune faces. A smooth elevation-based warmth tendency and a moisture tendency varying across X and two scales of local noise influence the southern cover and relief. These are initial conditions for shaping terrain. They supply no simulated climate, moisture inventory or growth. In particular, Reed Hollow is a dry geometry trial. The [SpatialLab guide](../../docs/research/SpatialLab.md) and the sibling's read-only `docs/ED.0.md` informed the distinction between prescribed ground and simulated weather. No implementation or numerical data was imported.

### Independent checks on the default seed

- **Dune faces.** A transect at Z = 1640 m measures crests rising at least a metre on both sides over 12 m. Six satisfy that condition. All six have sand at the crest and a steeper east face. Seven dune inputs contribute to the wider field.
- **Hummocks and kettle hollows.** At 89 m the Reed Hollow probe has one enclosed lower component and thirteen enclosed upper components. At 114 m the outwash probe has two isolated lower components. These tests traverse the six edges incident to each vertex of the accepted triangular sheet. They omit components intersecting the probe boundary and groups smaller than three vertices. The measurements use strict elevation comparisons. Different thresholds can split or join groups.
- **Shallow shelf.** The [horizontal projection](regional/shelves.csv) below a plane rises from 1,502.28 m² at 88 m to 11,537.05 m² at 88.25 m. Each partly crossed triangle contributes its clipped area by similar triangles. An independent bound counts every face touched at the lower plane as full and only wholly submerged faces at the upper plane. Even then the upper area is 8,136 m² compared with at most 1,840 m² below. This says nothing about which low places could fill from one inlet.
- **Preserved support.** Both tested seeds, 3701 and 9201, retain every original station of the Crown Range, Foothills, Dry Fork and High Tarns. The test compares the full 128 m reach and its 4 m margin. It changes reconstruction order, compares shared boundaries and checks material volume for every cell. The earlier recipe reproduces the [archived WQ2 tile digest](landscape/perf.csv) on this build.

### Placements and competing shapes

All 623 previous addresses remain. The 52 additions use independent address ranges. [Reconstructing without one placement](regional/placements.csv) changes actual elevation for 664 of 675 inputs. Each new input has measurable effect. Of the 464 inputs affecting multiple tiles, 26 belong to the additions. Eleven previous inputs have no surviving height difference after blending, including the one already masked in WQ2. The continuous esker, shelf, margins and outwash apron have no individual placement counts.

## Retaining the base stations

The [survey](../../games/clearing/uplands.cpp) already retains a CPU buffer with each unedited height and cover plus a mutable edit overlay. That copy can also hold the province used for the local name. Bits 20–23 store that label except in the 49 × 49 High Tarns window, where the province is constant and the two triangle owners need those four bits. The high byte stores the current local lowering. On re-entry, decode only the base height, cover and province. Apply edits from the owner's existing records. No device readback, extra retained array or save payload is needed.

Until the chart returns, direct material reads stay unavailable. Both water experiments can advance with retained hydraulic geometry. The [client checks](../../tests/fork_replay.cpp) compare each station after retirement with a fresh recipe under both survey formats. [Headless checks](../../tests/landscape.cpp) also insert artificial edit counts and triangle labels, reject malformed sizes and invalid cover or province codes, and compare all reconstructed stations. The cache belongs to the same immutable recipe instance. A fresh load regenerates from the seed and replays grades. No interchange format or integrity promise exists for arbitrary external cache words.

### Generation and return cost

[All samples](regional/perf.csv) · Windows Release, Ryzen 7 7800X3D. Single thread, seven samples per operation after warm-up. Heap accounting instruments ordinary new and new[] calls including vector slack. Figures exclude prepared inputs, stack, allocator metadata, renderer and water systems. Times include a small result check. The two traversals generate one tile at a time with a prepared plan. The resident construction includes the plan.

| Operation | Median ms | Max ms | New calls | Peak extra heap B |
|---|---:|---:|---:|---:|
| Place 675 inputs | 0.062 | 0.069 | 11 | 98,304 |
| Evaluate every input per station across 144 tiles | 191.957 | 247.868 | 0 | 0 |
| Select relevant inputs per tile | 41.491 | 43.788 | 702 | 6,144 |
| Build prior 623-input surface | 41.468 | 41.759 | 696 | 661,508 |
| Build new 675-input surface | 42.144 | 47.109 | 714 | 664,580 |
| Encode base stations into an existing buffer | 0.296 | 0.313 | 0 | 0 |
| Readmit the full array from that CPU buffer | 0.110 | 0.138 | 1 | 592,900 |

The shortlist and complete traversal produce identical station values. The new recipe costs about 0.68 ms more than the old recipe at the median here. Given the sample ranges, the difference is only indicative. Both arrays retain 592,900 bytes. With all local candidates removed, the broad fields and 33 large placements still cost 37.03 ms.

**Decision.** Retain tile selection and use the existing CPU cache on readmission. The 0.110 ms result covers reconstituting the station array. It excludes application publication and whole-save reconstruction. Initial generation still exceeds one 60 Hz frame. Larger regions, domains with no host cache and cold loading still merit separate admission trials.

## Reproduction

Run with a configured Release build. The benchmark writes CSV to standard output.

```powershell
cmake --build build-engine --target landscape_tests landscape_bench
.\build-engine\landscape_tests.exe
.\build-engine\landscape_bench.exe
.\build-engine\landscape_bench.exe --profiles
.\build-engine\landscape_bench.exe --shelves
.\build-engine\landscape_bench.exe --regions
.\build-engine\landscape_bench.exe --area
.\build-engine\landscape_bench.exe --placements
```
