# GEO2g · Stacked boundary cells on steep terrain

29 December 2026 · [Projection](../../examples/stack_fit.hpp) · [Tests](../../tests/stack_fit.cpp) · [Benchmark](../stack_fit.cpp) · [45 measurements](stack_fit/fit.csv) · [GEO2f control](Profiles.md)

**Use the accepted terrain to derive individual boundary cells where needed.** The earlier single-cube test rejected 2,488 of 36,288 tower footprints across nine grids. We reproduced every rejection. At the same snapped corner heights, the rejected footprints were exactly those that needed several partial layers. Clipping planar pieces into stacked cells worked in all nine tower trials. Storing all those pieces permanently would be expensive.

## What the experiment preserves

Strata owns the accepted surface, material, excavation and save history. The headless example asks `visitProjected` for the triangles in one unwarped square. It counts whole cubes between Y = 0 and the lowest partial layer, then splits each occupied prism at horizontal cell boundaries. Each layer records a sloping part and any horizontal cap under the next layer. Caps close the volume calculation and never become visible faces. An empty footprint needs no layer records. The exhaustive benchmark keeps a column index even for empty footprints to simplify measurement.

For example, take a ramp rising four metres across one metre of run. At X = 0.25 m the solid ends at Y = 1 m. Repeating a one-metre slope in four stacked cells leaves air at 0.875 m and adds rock at 3.125 m on that vertical line. The two errors can cancel in a volume sum. Tests check actual occupancy and height as well as volume.

The [tests](../../tests/stack_fit.cpp) stretch 16 corner masks × two diagonals × three bend strengths across four metres of rise. The accepted profiles use four linear segments, including recesses, bulges and opposite highs. An analytical integral checks the result. Each partial layer is clipped again into eight half-size children without sampling the author. Tests compare bounds, summed volume and child heights against the parent's restricted support. A separate two-plane crossing checks adjacent columns, downward hits, excavation, stock, checkpoint restore and replacement. Floating-point comparisons allow 1e−9 in the tested metre and cubic metre units.

## Author fit and projection error

Repeat the translated [dune and tower](Profiles.md#generator-fitting) at 0°, 30° and 45°, with 1, 0.5 and 0.25 m pitch over a 24 m square. The author provides these alternative **initial** fits.

- **Snapped** rounds the selected height to a whole pitch and uses the regular chart diagonal. The CSV repeats the single native template rejection count for each matching grid. The projected pieces use arbitrary triangle clips. They need no new MVX IDs and can differ from a native template even on accepted corners.
- **Fixed** uses the same diagonal and 1/1024 m height steps. Its sampled RMS and peak errors reproduce all 18 [fixed controls](profiles/fit.csv).
- **Compound** rounds the tower wall and skirt independently at 1/1024 m and retains each nonzero signed difference. Strata intersects the two planes before projection. This trial measures the geometry without optimizing fold metadata.

At 0° and 0.25 m pitch the author volume estimate was 298.505 m³. The compound fit improved typical height error while increasing absolute volume bias. Peak error also persists. At 45° and the same pitch both fixed and compound miss by up to 450 mm.

| Tower fit | Accepted m³ | RMS mm | Peak mm | Partial cells | Deepest stack | Triangles including caps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Snapped | 297.734 | 26.084 | 434.55 | 3,726 | 9 | 12,167 |
| Fixed | 298.510 | 13.533 | 342.65 | 5,744 | 11 | 24,728 |
| Compound | 298.021 | 8.422 | 342.65 | 5,744 | 11 | 26,337 |

Across all 45 trials the largest absolute difference between projection and accepted chart was 1.12e−14 m or less across 66,049 midpoint probes per trial. Adjacent stacks agreed within 8.89e−16 m at endpoints, quarter points, midpoints and all emitted edge vertices from both sides. Inventory differed by at most 1.07e−11 m³ from Strata's ledger after removing the common one-metre substrate below datum.

## Cost on the same 0° tower at 0.25 m

| Fit | Chart build µs | All stacks µs | All stacks B | One stack µs | One stack B | Chart sweep µs | Stack sweep µs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Snapped | 1,181 | 2,483 | 1,269,840 | 1.313 | 4,760 | 2,252 | 346 |
| Fixed | 1,048 | 2,660 | 2,465,872 | 1.523 | 4,760 | 2,232 | 575 |
| Compound | 1,267 | 3,021 | 2,465,872 | 1.539 | 4,760 | 3,074 | 603 |

Windows, Ryzen 7 7800X3D, LLVM MinGW C++20 with `-O3 -DNDEBUG`. Medians of seven calls. Chart build includes the author, validation and destruction. Stack build starts with an existing chart and includes allocation and teardown. One stack uses the first deepest footprint repeated 100 times per timing. Bytes include the derived object and vector capacities, excluding the chart, temporary variables, allocator overhead and graphics resources. Both sweeps visit the same probes. Stack queries exploit a regular grid and return only height. The chart query also resolves materials and supports more layouts. The earlier fixed control stored just 18,946 B of shared heights and bookkeeping. This evidence favours keeping local clips temporary.

The control requires one bed, a roofless joined chart, regular square footprints and nonnegative heights up to 65,535 pitches. It does not handle overhangs, arbitrary solids, inclined contacts between materials, independent child edits, persistent caches or GPU publication. No game or file format uses this storage.

```powershell
cmake --build build --target stack_fit_bench stack_fit_tests
.\build\stack_fit_tests.exe
.\build\stack_fit_bench.exe | Set-Content -Encoding ascii benchmarks/results/stack_fit/fit.csv
```
