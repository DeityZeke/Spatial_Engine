# I1d · Surveying the first reference terrain

28 December 2026, after `d036351`. [Play and captures](../../games/clearing/README.md#terrain) · [Owner and generation controls](Geology.md) · [Page cache](../../game/terrain/terrain.cpp) · [Vulkan shader](../../client/renderer/shaders/terrain.comp) · [Tests](../../tests/terrain_view.cpp)

**One 8 m horizontal move refreshes 16 of 256 material pages at a constant elevation. A vertical band crossing refreshes all of them.** The measured 3.8 km ground-following traverse needed 43 full refreshes among 475 moves. This explains the difference between its mean and p95. The workload makes vertical reuse a concrete candidate for a later comparison.

## Representation and ownership

Seed 3701, 4,000 m square, bottom at −384 m. Both games ask the same [Geology](../../game/generation/geology.hpp) for flight clearance, ground following, cell selection, occupancy, material transfer and restart. Flight checks a point in steps of at most 0.23 m. The survey has no contact solver. The site uses a fixed 1 m geology pitch. This makes a narrow vein or tunnel a useful visibility test without changing engine precision.

The renderer consumes a disposable 128 × 192 × 128 sample window. Each of 256 slots holds 8 × 192 × 8 material codes at four bits per cell. Absolute tile coordinates and base height prevent reuse of aliased slots. Admission replaces only stale or newly addressed slots. An edit invalidates the matching slot. The full 1,572,864-byte device window is reserved even when the camera sees only sky. Each page takes 6,144 bytes to transfer. The generator owns all state outside this window as well.

At up to 48 m, use **M** to compare interpolated occupancy and a cell-boundary ray walk. **C** shows a vertical slice. The smooth representation can round off narrow cuts. Distant silhouettes use a 1,001 × 1,001 float atlas of unedited 4 m relief with approximate surface colour and shadows. Material changes, cave views and exact cell boundaries end at the near limit. Deep tunnels fade to darkness and transitions can be visible. Far rays stop by 1,950 m. A fixed atlas works here, but its cost grows with area. The 16 and 64 km controls in the [provider study](Geology.md) do not allocate such an atlas. Terrain shading in the two games shares a compute pass with a grain variation. Conventional asset rendering remains a separate control.

## CPU preparation

Build `terrain_view_bench` in Release with clearing enabled and run the [driver](../terrain_view.cpp). [CSV](2026-12-28-terrain-view.csv). Windows x64, Ryzen 7 7800X3D. Durations in microseconds include sampling and packing. The driver counts bytes due for upload separately and excludes the actual graphics calls, I/O and rendering. Percentiles use nearest rank.

| Query | Samples | Mean µs | p95 | p99 | Worst | Total pages |
|---|---:|---:|---:|---:|---:|---:|
| Unchanged window | 1,000 | 0.32 | 0.4 | 0.5 | 1.6 | 0 |
| Level, 8 m per observation | 475 | 618 | 855 | 951 | 1,152 | 7,600 |
| Return along surface | 475 | 1,160 | 7,855 | 8,799 | 9,335 | 17,920 |
| Disjoint level windows | 48 | 9,372 | 10,466 | 10,594 | 10,594 | 12,288 |
| Alternating cut and return | 100 | 36 | 39 | 40 | 104 | 100 |
| Restore one cut and refill | 32 | 8,471 | 8,656 | 9,947 | 9,947 | 8,192 |

The level route samples x from −1,900 to +1,900 at z = 0, y = 71, including positions in rock. The cold control alternates 80 m subsamples across disjoint locations. These are cache probes. Only the return leg follows the ground. The initial atlas took 186.27 ms and 4,008,004 bytes. The initial window took 10.35 ms. The empty owner, undo capacity and page records tracked 1,675,368 bytes excluding the atlas, allocator and scratch. One restored parcel raised this to 1,676,376 bytes. History can retain additional memory after an undo. Each fill uses a temporary 12 KiB material page. A second run matched page totals, sizes and sample checksums. [Tests](../../tests/terrain_view.cpp) compare signed window probes, world edges and edits directly with the owner.

## Both playable runs

Open each [Terrain launcher](../../games/clearing/README.md#terrain), follow the surface, visit the entrance and fly into it, inspect the chamber with and without the lamp, then press **4 X X F5**. Visit **6**, return with **4**, press **R F9**, inspect with **M** and replace twice. Visit **5**, move across the slice, exit with **C** and return home. Both clients showed 3.5 m to copper initially, then 5.5 m and 6.60 t in stock after the two cuts. Both restored the hole and two intact pieces after paging and a return operation. Their 164-byte SRV1 slots were byte-identical. SRV1 wraps GEO1 with the camera, section flag, ordered returns and checksum. The tests also reject corruption and inconsistent return records before replacing the live session.

For the [selected profiler columns](2026-12-28-terrain-frames.csv), start F3 in the cell view at home, wait about 1.5 s, jump to **3**, wait 1.4 s, jump to **4**, wait 1 s, dig and export with **F4** about a second later. FIFO presentation, 1920 × 1080, RTX 4070 Ti SUPER. These are short runs in sequence with host and GPU clock variation. They establish observability and the cost of these visits. Do not infer a client ranking or an uncapped frame rate.

| Client | Frames | Mean interval ms | p95 / p99 / worst ms | Mean GPU compute ms | GPU compute p95 / p99 / worst ms |
|---|---:|---:|---|---:|---|
| Microvoxel | 295 | 17.10 | 17.83 / 19.29 / 26.18 | 1.76 | 3.45 / 5.27 / 6.64 |
| Traditional 3D | 300 | 16.81 | 17.75 / 18.35 / 24.10 | 0.66 | 0.90 / 0.94 / 0.94 |

Each reported 31,311,296 Vulkan allocation bytes. Peak working sets were 198,737,920 and 198,533,120 bytes respectively for the entire client. These include other host resources. The export follows the route in **cell mode**. Smooth terrain cost under continuous flight remains to be profiled separately.

A [second pass](2026-12-28-terrain-relief.csv) reopened both executables, restored the same two-piece saves with F9, and repeated the three views with default smoothing, returning a piece with **R** instead of cutting. The cut and 6.60 t were present after process restart in both games. After export, fast surface travel for about four seconds crossed more than 220 m in each. These profiles stop before that traverse.

| Smooth view | Frames | Mean interval ms | p95 / p99 / worst ms | Mean GPU compute ms | GPU compute p95 / p99 / worst ms |
|---|---:|---:|---|---:|---|
| Microvoxel | 297 | 16.97 | 17.85 / 18.16 / 25.20 | 2.86 | 4.70 / 4.74 / 4.74 |
| Traditional 3D | 296 | 16.99 | 17.98 / 18.28 / 25.73 | 3.00 | 4.86 / 4.86 / 4.87 |
