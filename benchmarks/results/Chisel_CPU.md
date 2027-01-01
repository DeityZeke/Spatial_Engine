# GEO2h · Local excavation in Red Basin

29 December 2026 · [Benchmark](../chisel.cpp) · [Cell measurements](chisel/cpu-scales.csv) · [Edit history](chisel/cpu-history.csv) · [Earlier stack experiment](Stack_Fit.md)

At 7.8125 mm, deriving the one partial cell needed for a cut took **0.895 µs and 1,080 bytes**. Deriving the surrounding 3 × 3 × 3 block took **16.85 µs and 17,456 bytes** including the same cell. Only the cut persists, at **8 bytes per edit** in the site checkpoint. Undo becomes more expensive as the history grows.

## One tool contact

[Recipe 5](../../examples/outcrop.hpp) uses the existing chart on owner A. Its 8 × 10 × 8 m tool region spans 1,342,177,280 potential fine cells. The benchmark builds the chart once. It searches the front for a partially occupied 0.5 m cube spanning two beds, then follows the child closest to half full at every split. Each [cell](../../game/terrain/strata_cell.hpp) comes directly from the accepted chart. The next cut always starts with the preceding cut undone.

| Pitch, mm | Pieces | One cell, B | 27 cells, B | One cell, µs | 27 cells, µs | Cut and undo, µs |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 500 | 12 | 1,784 | 27,224 | 1.329 | 29.40 | 1.252 |
| 250 | 7 | 1,080 | 22,120 | 0.917 | 19.25 | 1.539 |
| 125 | 7 | 1,080 | 18,424 | 0.902 | 17.60 | 0.994 |
| 62.5 | 7 | 1,080 | 18,776 | 1.640 | 17.49 | 1.009 |
| 31.25 | 7 | 1,080 | 18,776 | 0.911 | 17.26 | 1.008 |
| 15.625 | 7 | 1,080 | 18,424 | 0.900 | 17.79 | 1.028 |
| 7.8125 | 6 | 1,080 | 17,456 | 0.895 | 16.85 | 1.011 |

- At (−106, −4.5625, 629) m the 125 L box removed **12.394 L sandstone and 72.741 L shale**, totalling 210.606 kg. The finest box removed 0.229 mL of shale, about 0.573 g. At every scale each material's chip volume exactly matched its clipped volume.
- For each box, integrate the occupied vertical length in every bed at 1,024 × 1,024 footprint midpoints via `Strata::column`. This bypasses polygon clipping. Maximum per-material disagreement was 9.71 × 10⁻⁹ m³. Across scales the largest discrepancy relative to box capacity was 9.57 × 10⁻⁸, below the 10⁻⁵ tolerance. This numerical check shares the accepted chart and bed elevations. Any error in fitting the original authoring curves remains.
- Sum eight separately clipped children by material. The maximum difference from the parent was 1.32 × 10⁻¹⁵ m³, at most 1.47 × 10⁻¹² of box capacity across pitches, below the 10⁻¹⁰ tolerance. The last split to 3.90625 mm serves only this check. The editing limit remains 7.8125 mm.

## Persistent cuts

Cut 128 adjacent 125 mm footprints in a 16 × 8 array over X [−106.875, −104.875) and Z [629, 630) m. Place each cube at the local surface. At every checkpoint compare points inside the cut intervals and in the uncut rock 30 mm below. The same 128 queries shifted 12 m along +X measure the cost outside the tool bounds.

| Cuts | Live box capacity, B | Site save, B | Removed, kg | Near / away, ns per point | Undo and recut, µs | Save, µs | Restore and check, ms | Readmit A, ms |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 0 | 88 | 0 | 22.5 / 19.5 | — | 0.90 | 23.11 | 10.06 |
| 1 | 48 | 96 | 1.988 | 23.7 / 20.4 | 0.76 | 0.81 | 22.91 | 10.01 |
| 8 | 384 | 152 | 16.200 | 25.6 / 19.6 | 7.06 | 0.96 | 22.89 | 9.99 |
| 32 | 1,536 | 344 | 70.850 | 29.4 / 20.2 | 23.81 | 1.43 | 22.83 | 9.97 |
| 64 | 3,072 | 600 | 146.525 | 31.5 / 20.2 | 39.83 | 1.98 | 22.40 | 9.98 |
| 128 | 6,144 | 1,112 | 288.059 | 29.4 / 20.3 | 78.24 | 3.03 | 22.37 | 9.62 |

[The site](../../examples/basin_site.hpp) rebuilds the remaining chip ledger in order on undo, explaining why undo and recut grows with history. Point sampling scans cuts inside the tool bounds and can stop on a hit. The fraction of hits changes with depth. These averages give no worst-case bound.

Both underlying chart checkpoints remained byte-identical. Restore in either owner order reproduced the site bytes. Fresh admission recovered stock from the cuts. Retiring A left its probes unknown even when B returned first. Readmission recovered all sampled cut and intact materials. Duplicate cuts, stale undo and an additional cut at capacity failed without advancing the revision. After undoing all cuts, stock was zero and every retained volume matched the starting value exactly.

At the six checkpoints, initial inventory minus retained rock and chips differed by at most **2.98 × 10⁻¹² m³ and 7.70 × 10⁻⁹ kg per material** before any correction. Bounds were 10⁻⁸ m³ and 10⁻⁴ kg. This is bounded evidence for regional accounting and restoration (F-17, F-18). The trial covers disjoint boxes on one roofless patch with horizontal beds. Overlapping cuts, detached material, arbitrary edits and long histories beyond 128 remain outside its scope.

## Measurement and reproduction

Windows, Ryzen 7 7800X3D, LLVM MinGW C++20 Release, single thread. Warm once and take the median of nine batches, including checks and temporary destruction. Per batch derive 128 single cells or eight blocks, perform 64 first-cut cycles or eight undo/recut cycles, sample 16 passes per track, serialize 64 times, or restore once with reverse owner order and byte comparison. Readmission times one decode, point check and retirement from an existing reader. Timings run independently, so differences between columns do not isolate overhead.

Cell bytes include each object and its piece vector capacity, including empty cells. Live box capacity excludes fixed site and ledger storage. Byte counts exclude allocator overhead and peak scratch space. Timings exclude picking, disk I/O, rendering and game staging.

```powershell
cmake --build build --target chisel_bench
.\build\chisel_bench.exe | Set-Content -Encoding ascii build/cpu-scales.csv
.\build\chisel_bench.exe --history | Set-Content -Encoding ascii build/cpu-history.csv
```
