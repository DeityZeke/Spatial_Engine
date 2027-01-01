# GEO2g · Red Basin tower contacts and inventories

29 December 2026 · [Benchmark](../tower.cpp) · [Errors](tower/cpu-profiles.csv) · [Material audit](tower/cpu-ledger.csv) · [Costs](tower/cpu.csv) · [Earlier isolated mesa](Joint_CPU.md)

Keeping the wall and skirt separate until they intersect reduces RMS height error at the tower foot by **80% on the west and 79% on the east**. The improvement across the surrounding 72 m² is smaller at **17%**. A few individual misses grow substantially. Direct rays near the intersection also cost more.

## Accuracy and limits

Compare [Red Basin](../../examples/red_basin.hpp) recipe 3 (fitted eastern mesa) with recipe 4 (same stations plus a local tower intersection). Positions below are metres relative to (−96, 0, 672), on owner A. The authoring curves provide a reconstruction target. The two fitted surfaces each govern their own physical contacts.

| Measurement | Samples | RMS 3 → 4, m | Max absolute 3 → 4, m | Better / worse by over 1 mm |
| --- | ---: | ---: | ---: | ---: |
| West foot height | 256 | 0.765 → 0.154 | 1.313 → 0.344 | 226 / 29 |
| West first contact along +Z | 256 | 0.182 → 0.033 | 0.336 → 0.099 | 228 / 27 |
| East foot height | 256 | 0.410 → 0.084 | 0.541 → 0.196 | 225 / 31 |
| East first contact along +Z | 256 | 0.194 → 0.049 | 0.223 → 0.145 | 222 / 34 |
| Whole footprint height | 73,728 | 0.264 → 0.219 | 1.736 → 1.538 | 5,739 / 2,731 |
| Front subset height | 12,288 | 0.289 → 0.235 | 1.567 → 1.538 | 1,938 / 687 |

**Where it gets worse.** At (12.734375, −22.265625), on the wall facing the divide, the authored height is 3.453125 m. Recipe 3 gives 3.439728 m. Recipe 4 gives 2.568604 m, increasing absolute error by **0.871 m**. The largest increase on the front is 0.826 m at (15.734375, −25.203125). Mean signed error across the footprint changes from +10 to −31 mm. The intersection follows two planes through existing knots. Curvature within either component and nearby changes of slope can still be poorly sampled. These points are useful checks for any further refinement.

- **Contour probes** use 512 X bin centres from 12.5 to 15 m, split at 13.75 m. Bisect the continuous wall minus skirt for the knob centred at (13, −24), starting at Z −28 and −25 m, for 48 iterations. Check that the original relief matches the intersection to half a height increment (1/2048 m) and that 128 samples along the approach stay below the probe. Cast down from Y 30 m and horizontally from Z −29 m at the crossing height. Check both hits against the column at the contact to 10⁻⁹ m. The CSV includes signed bias and the sum of absolute changes of the signed error along each ordered track.
- **Area probes** compare column heights with the original relief rounded to 1/1024 m at the centres of a 1/32 m grid. The footprint covers X [9, 17] and Z [−29, −20]. The front covers X [12, 16] and Z [−28, −25]. Cast vertically at every sample. The variation field is unused for these grids. All counts compare absolute errors at paired positions. The maxima are sampled values.
- **Outside controls** require exact agreement between recipes. All 12,288 heights on the eastern mesa (X [28, 31], Z [−26, −22]) and 6,144 cave soffit heights (X [−1, 1], Z [−8, −5]) agree. Upward rays from Y −8 m check the ceiling. RMS discrepancy against the author remains 3.2 mm on the mesa and 8.5 mm under the roof.

## Material audit

The two [site recipes](../../examples/basin_site.hpp) begin with different volumes. Keeping the intersection removes 2.945339 m³ from owner A's initial shape, including 2.430437 m³ of sandstone, 0.443187 m³ of shale and 0.071715 m³ of limestone. The procedural difference creates no excavation stock.

| Owner A | Fitted, 3 | Joined, 4 |
| --- | ---: | ---: |
| Initial chart, m³ | 130,087.808832 | 130,084.863494 |
| Site after original passage voids, m³ | 129,538.632376 | 129,535.687038 |
| Chart after one 0.625 m dig, m³ | 130,087.652582 | 130,084.707244 |
| Shale removed, litres | 33.811 | 25.098 |
| Sandstone removed, litres | 122.439 | 131.152 |
| Total removed, litres | 156.250 | 156.250 |
| Total removed, kg | 368.586 | 367.018 |

Pick the station at (13.5, −27) from above. The same displacement crosses different material fractions. For each emitted triangle before and after the cut, clip against each horizontal bed base and integrate height above it over the signed projected area. Downward ceiling faces subtract the space below the roof. Check a total signed area of 8,192 m². Difference successive integrals, group by rock, then compare with [Strata](../../game/terrain/strata.cpp) retained quantities and extraction stock. Undo must recover the initial integrated volumes exactly.

This independent integration of chart surfaces agrees with retained volume within 2.3 × 10⁻¹⁰ m³ per rock. The largest absolute residual between volume change and stock is below 2.4 × 10⁻¹² m³. Both checks use 10⁻⁷ m³ tolerances. The post-bore site row uses the site's own separate passage subtraction. The independent check covers the chart before this subtraction.

## Storage and CPU cost

Windows x86-64 Release, LLVM MinGW Clang 23.1.8, Ryzen 7 7800X3D. The [CSV](tower/cpu.csv) gives each process separately. Ranges bound the two medians, with recipe order reversed in the second process.

| Operation | Fitted, 3 | Joined, 4 |
| --- | ---: | ---: |
| Signed difference records | 0 | 68 |
| Owner A surface triangles | 34,190 | 34,326 |
| Both providers, bytes | 1,204,844 | 1,206,892 |
| One-edit site save, bytes | 100 | 100 |
| Foot column, µs | 0.0147–0.0149 | 0.0270–0.0279 |
| Downward ray at foot, µs | 0.141 | 0.320–0.327 |
| Horizontal ray at foot, µs | 1.171–1.188 | 1.835–1.860 |
| Upward ray under cave roof, µs | 0.297–0.298 | 0.296–0.297 |
| Dig and replace, µs | 3.69–3.83 | 5.37–5.38 |
| Owner A surface, ms | 1.54–1.58 | 1.58–1.66 |
| Owner A retained inventory with passage, ms | 3.77–3.80 | 3.96–4.09 |
| Construct site, ms | 19.64–19.73 | 19.81–19.85 |
| Reload and compare save, ms | 23.02–23.30 | 23.11–23.27 |

Each timing warms once and takes nine batches. Query batches repeat the 512-point contour or a 32 × 16 grid below the cave roof four times. Edit batches use 32 dig/replace pairs at the same knot, excluding the initial pick. Other batches perform one operation, including temporary destruction. Reload restores both charts in reverse order and requires byte-identical reserialization. Provider bytes count fresh chart objects and tracked capacities, including unused fold capacity. These CPU measurements exclude application staging, rendering, allocator overhead in the byte count and peak scratch space. There is no cold-cache or allocator isolation.

## Reproduce

From the project root with a configured Release build, run the following in PowerShell.

```powershell
cmake --build build --target tower_bench
.\build\tower_bench.exe | Set-Content -Encoding ascii build/cpu-profiles.csv
.\build\tower_bench.exe --ledger | Set-Content -Encoding ascii build/cpu-ledger.csv
.\build\tower_bench.exe --cost | Set-Content -Encoding ascii build/cpu.csv
.\build\tower_bench.exe --reverse | Select-Object -Skip 1 | Add-Content -Encoding ascii build/cpu.csv
```
