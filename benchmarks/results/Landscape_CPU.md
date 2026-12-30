# Eastern landscape · Population and reconstruction

29 December 2026 · WQ2 · [Recipe](../../examples/landscape.cpp) · [Tests](../../tests/landscape.cpp) · [Benchmark](../landscape.cpp) · [Catalogue](../../docs/research/Formation_Coverage.md) · [Terrain survey](../../games/clearing/README.md#terrain)

**622 of 623 placed features change at least one final elevation.** A wider footprint alone gives little indication of how much relief a feature actually adds. Removing each contribution in turn revealed one gully masked by its surroundings. The same omission test finds 448 placements changing elevations in more than one tile.

## What the survey contains

The shared [Landscape](../../examples/landscape.hpp) covers X in [320, 1856) and Z in [384, 1920) metres. It supplies **2,359,296 m²**, or **14.7456%** of the 4 × 4 km map. This is a single continuous region. A 12 × 12 set of reconstruction tiles shares edges on a 4 m station lattice. Both triangles of a cell use the diagonal between its lesser and greater coordinate corners. Surface heights are signed multiples of 62.5 mm. A cell's cover fills the top four vertical metres with the same slope at its lower boundary. Granite continues below. The [terrain scale policy](../../docs/Terrain_Scales.md) keeps these choices separate from tool widths and the finest engine addresses.

The eastern region uses one surface without subsurface openings. It replaces the prior local geological recipe where active. Existing GEO1 caves are outside this representation. The 148 m perimeter blend ends on the GEO1 continuous relief rounded to the nearest 62.5 mm at each boundary station. Intermediate points can differ from the original procedural relief or from GEO1's integer columns. Internal tile seams have the stronger guarantee of identical station values, cover labels and shape on both copies of a shared edge. Cells and material have a single owner. The [host](../../games/clearing/uplands.cpp) applies accepted cuts separately.

[Projected coverage](landscape/area.csv) uses each cell's lower X/Z corner to count exactly one province. Height ranges include all corners in the selected cells, including margins that meet the old relief.

| Landscape | Plan area m² | Mean elevation m | Main relationships |
|---|---:|---:|---|
| Crown Range | 363,600 | 243.00 | A winding divide links high peaks, lower passes and eastern spurs. Exposed granite dominates. |
| Foothills | 264,896 | 148.27 | Relief falls towards gravel and soil, interrupted by inclined gullies and tors. |
| Dry Fork | 142,528 | 104.53 | The low gravel bed descends along a wandering axis, with sand at its sides and gravel benches above it. |
| High Tarns | 65,536 | 106.01 | Two large hollows and a third small pocket lie in soil. [Wet geometry](../../examples/lakes.cpp) qualifies only the inner 192 × 192 m. |
| Rolling Downs | 894,208 | 115.84 | Low swells interleave with quiet terrain, knolls, exposed rock and shallow hollows. |
| Ochre Bluffs | 628,528 | 183.54 | Incised softer beds meet sandstone ridges and high remnants with stepped sides and resistant caps. |

These recipes draw on [regional associations](../../docs/research/Regional_Associations.md) RA-05, RA-14, RA-20, RA-25 and RA-30. They prescribe the starting relief. The generator does not simulate erosion, seasonal water, rock formation or vegetation. Soil, gravel, sand, clay, sandstone and granite occupy respectively 1,035,120, 280,208, 267,184, 165,040, 238,336 and 373,408 m² of horizontal cover. Each area contributes four times its value in cubic metres to the initial 9,437,184 m³ cover volume. This initial material never enters the excavation stock automatically.

## Stable placement and measured effect

The version, seed and source address identify a recipe placement. Addresses 0–11 identify peaks, 32–43 spurs, 64–72 mesas and 128 onward candidates on a jittered 33 × 33 field. Each decision has an independent hash channel. Removing a candidate leaves the other inputs in place. Orientation, extent, slope, relief and suitability depend on the regional trend and ground around the candidate. The highest applicable profile within a family often wins. Shallow hollows add their own rims. Composition, the outer blend, the wash bed and final quantization can suppress a candidate.

[Omission measurements](landscape/placements.csv) regenerate all potentially affected tiles with one address removed. The comparison counts each shared station once. A placement earns evidence only when the stored elevation differs. Affected counts overlap and do not represent unique peaks found by a topographic classifier. Broad continuous masks and the [three tarn hollows](../../examples/lake_beds.hpp) are separate from these 623 occurrences.

| Placement | Planned | Changes relief | Changes multiple tiles |
|---|---:|---:|---:|
| Peak | 12 | 12 | 12 |
| Spur | 12 | 12 | 12 |
| Mesa | 9 | 9 | 9 |
| Gully | 268 | 267 | 213 |
| Fin | 118 | 118 | 71 |
| Knoll | 76 | 76 | 62 |
| Hollow | 35 | 35 | 21 |
| Tor | 93 | 93 | 48 |

The suppressed address is 979, near (1519.44, 1537.79) m. A mapped hollow is not guaranteed to retain water. Test for an enclosed spill path and available capacity before assigning liquid.

## Two surface profiles

The [rough control](landscape/rough.csv) leaves more high-frequency incision across the crests and mesa tops. The accepted **tempered** profile reduces small-scale relief, recesses the sandstone faces, flattens the upper bed where it dominates the gullies and rounds the transition outside the tarn survey. Both use the same placement addresses. The following fractions count the 294,912 equal projected-area triangles. Their grade is the magnitude of the planar elevation gradient.

| Measurement | Rough | Tempered |
|---|---:|---:|
| Highest station | 479.375 m | 445.5625 m |
| Grade at most 20% | 52,750 (17.89%) | 62,396 (21.16%) |
| Grade at least 100% or 45° | 129,122 (43.78%) | 107,823 (36.56%) |
| Ochre Bluffs at least 45° | 67.71% | 48.53% |
| Median resident construction | 39.24 ms | 40.03 ms |

Select the tempered terrain for broader accessible surfaces and clearer mesa tops. The timings overlap. The grade comparison gives a terrain statistic, with no guarantee that a given player controller can walk a particular route. Tests require identical heights and cover throughout the 49 × 49 stations used by the hydraulic owner in both profiles.

## Population cost

[Seven measured trials per path](landscape/perf.csv) followed one warm-up. Windows x64, Ryzen 7 7800X3D, LLVM MinGW C++20 Release, one thread. Timing includes an ordinary C++ heap counter on this executable. Peak bytes count live requested payload above the initial level, including vector slack. The figures exclude stack, alignment overhead, direct malloc, allocator caches, file operations, display, hydraulic work and operating-system overhead. Maxima report the slowest of seven runs.

The simple control evaluates the full feature list at each station. The candidate first intersects oriented feature bounds with a tile and evaluates the resulting list at each station. Both traverse the same sequence of tile IDs, starting at 67 and stepping by 37 modulo 144. The plan is already prepared. Each path emits and checks one 4,356-byte tile at a time, including shared edges. The 144-tile streams perform 156,816 evaluations. Both paths agree by digest and by the separate field-by-field test.

| Tiles | Full list median ms | Local list median ms | Local max ms | Peak added heap B for local list |
|---:|---:|---:|---:|---:|
| 1 | 1.006 | 0.119 | 0.143 | 768 |
| 4 | 4.230 | 0.969 | 0.998 | 3,072 |
| 16 | 17.428 | 4.476 | 4.514 | 3,072 |
| 64 | 69.166 | 17.532 | 18.197 | 3,072 |
| 144 | 155.728 | 40.119 | 40.865 | 3,072 |

The complete stream was **3.88× faster** using per-tile selection. The full list requires no extra heap during traversal. The local path issues 684 requests for its scratch vectors across all tiles. Plan construction separately took a median 66.3 µs, retained 65,536 bytes and peaked at 98,304 bytes. The normal client build assembles one resident 385 × 385 array of four-byte stations, discards the plan and shares its 148,225 entries across tiles. This costs 592,900 retained bytes, 661,508 peak added bytes and a median 40.028 ms including plan generation. Its slowest run took 40.665 ms. The isolated one-tile control shows potential for smaller admissions. The current host admits the entire array at once.

A separate fixed-area trial thins the 590 local candidates using independent hashes. It retains all peaks, spurs and mesas. Each pass includes plan creation and resident assembly, and writes the actual number of accepted placements in the CSV check column.

| Local admission probability | Placements | Median ms | Max ms | Peak added heap B |
|---:|---:|---:|---:|---:|
| 0% | 33 | 36.283 | 36.506 | 597,764 |
| 25% | 205 | 39.352 | 42.543 | 610,820 |
| 50% | 353 | 38.388 | 38.772 | 628,740 |
| 100% | 623 | 40.114 | 43.250 | 661,508 |

The 25% and 50% times overlap. Most of this cost remains even with every local placement removed. All variants still sample the same regional fields and reconstruct every output station. Rebuilding this entire surface synchronously on every view change would exceed a 60 Hz frame budget. Keep the retained array, measure admission stalls and evaluate smaller publications separately before broadening coverage.

## Checks and limits

[Generation tests](../../tests/landscape.cpp) cover the regional part of F-10, F-17 and F-37 under the [verification catalogue](../../docs/Verification_and_Benchmarking.md). They compare shuffled reconstruction with ordered assembly for seeds 3701 and 9201, check every border against the original relief, compare every default tile with the full population, integrate the two cover prisms of each cell and reject invalid tile or seed combinations. They check the dry gravel route independently using its grade and material across 311 sampled rows. From Z = 532 to 1772 m the bed drops from 108.125 to 75.875 m. The dry route has no active momentum or liquid simulation. No cross-platform or parallel scheduling equivalence is claimed. Layered caves, arches and undercuts remain with the existing providers.

## Reproduce

From the repository root with a configured Release engine build, each benchmark command writes CSV to standard output.

```powershell
cmake --build build-engine --target landscape_tests landscape_bench
.\build-engine\landscape_tests.exe
.\build-engine\landscape_bench.exe
.\build-engine\landscape_bench.exe --area
.\build-engine\landscape_bench.exe --rough
.\build-engine\landscape_bench.exe --placements
```
