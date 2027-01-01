# I1 · Procedural rock, caves and excavation

28 December 2026, following `d036351`. [Provider](../../game/generation/geology.hpp) · [Generation and edits](../../game/generation/geology.cpp) · [Checks](../../tests/geology.cpp) · [Driver](../geology.cpp) · [129 measured rows](2026-12-28-geology.csv)

**A mined seam stays mined after unloading.** With seed 3701, a winding passage leads from the surface into a chamber with copper ore exposed at (0.5, 53.5, 54.5) m. A second passage descends another 19 m. An eastern pocket stays disconnected until a tunnel crosses the intervening rock. Filling that tunnel closes the path again.

## What owns the terrain

- GEO1 generator version 1 uses a metre grid in a local rigid frame. The default bounds are −2,000 m inclusive to +2,000 m exclusive in x and z, with a floor at −384 m. Queries outside the horizontal boundary or below the floor return unknown. Above the terrain, air is known. The formation grid is an application resolution within the existing dyadic grid. Fine engine addressing remains available.
- Relief combines a winding descending bed, a scarp, a lake depression, foothills and rugged ridges. The surface answer is the top of the highest remaining solid. The continuous relief function omits voids and edits so distant silhouettes can be cheaper. Use occupancy for excavation and physical queries.
- World-coordinate noise perturbs soil thickness, weathering, folded strata, the granite boundary and ore within a mineralized fracture zone. The material names cover soil, sand, gravel, clay, shale, limestone, sandstone, granite, coal and copper ore. A bounded cave system combines curved passages, enlarged chambers, shafts, a pocket and a deeper fracture. The origin has a fixed entrance bench. Distant networks can repeat motifs or lack a route to the surface. The dry bed geometry gives no proof of successful drainage.
- A column precomputes the procedural intervals at one x,z position. It contains no ownership or edits. Each point read applies current exceptions. A bulk read computes its baseline and traverses the sparse edit map once over the x range. Deep uniform granite and high air have conservative bounds. [Support recovery](../../engine/geometry/partition.cpp) produces exact local boxes from vertical runs. The derived boxes, [placement index](../../engine/spatial/spatial.hpp), dense windows and render caches are disposable.
- Each excavation moves one complete cubic metre to a separate immutable [MaterialAssembly](../../engine/materials/transfer.hpp) in its own stockpile frame. Its receipt keyed by original support is also the terrain exception. The assembly supplies the parcel ID, geometry, mass, heat capacity and energy. The illustrative SI material table starts every parcel at 12 °C above the 0 °C reference. A replacement returns the same parcel to its original address. Changes publish through the [journal](../../engine/spatial/changes.hpp). This trial has no heating, support failure, scattering or crafting of the removed material.
- Save the seed, generator version, extent, depth, revision and each outstanding address, material and stable ID. Immutable definitions and geometry are reconstructed from the versioned rules. Restore rejects unknown versions, malformed data and incompatible material provenance before returning a replacement owner. It discards derived history, forcing older subscribers to reacquire evidence. The supported limit is 8,192 outstanding parcels. An empty edit directory needs 36 serialized bytes, then 24 bytes per parcel.

## Verification

F-03, F-08, F-10 and the terrain subsets of F-18, F-31, F-32, F-36, F-37 and S-24 are relevant. The [headless test](../../tests/geology.cpp) compares reverse 16³ page traversal with a single cross-boundary query and point samples, including negative coordinates, shared veins, multiple seeds, unknown coverage and edited granite. It rasterizes recovered boxes back into cells and rechecks the face of the ore seam before and after mining through a placement translated by up to 2³⁹ m.

A separate six-neighbour flood over 96 × 96 × 128 cells checks access to both cave levels, the shaft and the sealed pocket. The test removes surface stock, a coal seam, the ore, a cross-page tunnel and distant rock. It retains an earlier owner, destroys and rebuilds derived windows, restores and reverses edits. Checks cover a full directory, replacement and re-excavation, identity, mass, heat, checksum failure and a resealed incompatible version. Determinism here covers the same build, generation rules and seed. Cross-toolchain floating-point identity has not been established.

## Matched workloads

Windows x64, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, C++20 Release. The raw file gives samples, operations per timed batch, means and nearest-rank p95, p99 and worst in microseconds. With fewer than 100 samples the upper percentile can be the maximum. Very short operations approach timer resolution. Two builds reproduced all 129 rows' first 11 fields.

```powershell
cmake --build build --config Release --target geology_tests geology_bench
ctest --test-dir build -R "^geology$" --output-on-failure
.\build\geology_bench.exe
```

| Width, km | Build 256 columns, µs | Read 256 retained, µs | Read 256 direct, µs | Surface journey per 250 positions, µs |
|---:|---:|---:|---:|---:|
| 1 | 50.91 | 1.10 | 54.34 | 66.98 |
| 4 | 49.64 | 1.02 | 51.35 | 69.64 |
| 16 | 49.32 | 1.03 | 51.76 | 72.76 |
| 64 | 49.13 | 1.01 | 51.19 | 72.62 |

The same 256 local columns cost 24,576 bytes if retained. The unedited provider occupies 104 tracked bytes in each configuration. The surface and underground journeys traverse the diagonal at one-metre increments on each axis, in batches of 250. Scanning a retained column through depths of 128, 384 and 1,536 m cost 0.46, 1.25 and 4.23 µs respectively at 4 km. This separates logical extent from work on actual samples.

| 16³ fault window | No edits | 1,024 distant edits |
|---|---:|---:|
| Per-cell reads after computing local columns, µs | 66.75 | 103.28 |
| Bulk fill including column preparation, µs | 58.86 | 59.28 |
| Materialized cells | 4,096 | 4,096 |
| Occupied cells | 2,887 | 2,887 |
| Exact boxes | 245 | 245 |

The box payload for this fault was 13,720 bytes versus 4,096 bytes for the dense byte window. Deep granite needed just one 56-byte box. The two representations serve different queries. The benchmark constructs a local obstacle index and checks point candidates against the dense window. The 256-page resident workload held 4,956,984 tracked bytes of local indices. Admitting each page, including exact box preparation, averaged 354.02 µs with p99 726.8 µs and worst 868.3 µs. Retiring all 256 averaged 340.46 µs. These are independent headless indices, with no GPU transfer.

For 1,024 dispersed removals, the complete sequence of individual edits including journal publication took 3.138 ms on average and 3.580 ms at worst. The resulting 24,612-byte capture cost 69.05 µs to encode and 1.969 ms to restore. Reverse replacement took 1.936 ms. Tracked ownership occupied 1,041,000 bytes. This overhead makes per-cell assemblies unsuitable for unrestricted bulk mining. Tracked storage excludes allocator overhead, map links, shared control blocks, temporary scratch, full placement structures and separate retained snapshots. Peak process memory and allocation counts remain unmeasured.

## Mixed-material comparison

The [research register](../../docs/research/Comparative_Research_Register.md) identifies the pinned [Svet format](https://github.com/IgorKonovalov/Svet/blob/006f64759b67692658a34a44125a19621168f2f9/crates/svet-world/src/packed/format.rs) and [edit kernel](https://github.com/IgorKonovalov/Svet/blob/006f64759b67692658a34a44125a19621168f2f9/crates/svet-world/src/packed/kernel.rs). The local benchmark independently implements a small CPU comparison with a uniform value, occupancy bits plus 0/1/2/4 index planes, a first-occurrence palette and a 16-bit fallback. No source was imported. Sizes count vector payload capacity, excluding page tags and directories. Every insertion uses a full decode and repack. The test validates every cell before and after, including transitions at 1, 2, 4 and 16 materials.

| 8³ workload | Packed bytes | Bytes after one new ID | Read 512 packed, µs | Read 512 direct 16-bit, µs | Repack edit, µs |
|---|---:|---:|---:|---:|---:|
| Stone with a hole | 66 | 132 | 0.476 | 0.131 | 1.489 |
| Generated ore seam | 200 | 330 | 0.884 | 0.131 | 2.043 |
| Sixteen materials | 352 | 1,024 | 1.727 | 0.134 | 3.116 |

The seam saves bytes relative to either the 1,024-byte direct control or the 512-byte native Rock window. Its permuted reads cost about 6.7 times the direct 16-bit loop in this test. Keep this candidate experimental. Measure in-place edits, traversal that can skip empty cells, shared prefixes, churn, upload and a complete residency lifecycle before changing any persistent layout.
