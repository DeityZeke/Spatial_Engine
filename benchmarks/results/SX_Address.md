# SX1 · Addresses, inherited positions and moving support

30 December 2026 · [Arithmetic](../../engine/spatial/address_prefix.hpp) · [Tests](../../tests/sx_address.cpp) · [Trials](../sx_address.cpp) · [R11j control](../spatial_prefix.cpp)

**Retain signed cell indices and the existing terrain station layout.** Dense local records can profit from inherited prefixes. A scattered coordinate can cost more to look up and store after packing. A rotating beam can change its coverage while its centre address remains constant. Keep the provider, object identity, frame and support beside the address.

## Scope and reproduction

Windows x64, C++20 Release, LLVM MinGW, `-O3 -DNDEBUG`. Build targets `sx_address_tests`, `sx_address_bench` and `spatial_prefix`. Run the test executable and these benchmark commands, each from the binary directory.

```powershell
.\spatial_prefix.exe 262144 3
.\spatial_prefix.exe --hierarchy 262144 3
.\sx_address_bench.exe storage
.\sx_address_bench.exe index
.\sx_address_bench.exe frames
```

Times are medians of three passes on this machine during development. The new benchmark uses fixed trial order, allowing warm-cache and clock effects. The control rotates variants. Use large differences for direction. Individual nanosecond differences and the short movement batches need isolated repeats before tuning. All five CSVs retain each pass. No new serialization format, graphics backend or game dependency. See [address contracts](../../docs/Spatial_Addressing_and_Query_Contracts.md), [original question](../../docs/research/Hexadecimal_Spatial_Addressing.md) and [SpatialLab guide](../../docs/research/SpatialLab.md). A read-only look at the sibling's `experiments/Spatial.Activity/Inventory.cs` reinforced separating local slot arithmetic from coverage. No implementation imported.

## Cell mathematics

An aligned increment equals 2⁻¹⁰ m. A hexadecimal digit groups four binary levels. Thus 0x400 increments give 1 m, 0x10000 give 64 m, and all intermediate binary levels remain usable. Each aligned axis uses half-open intervals. The unsigned ordering key for a signed axis flips the high bit. Clearing the low k bits then restoring signed order gives the lower cell of its containing span. At k = 64, the root covers the entire signed range. Its exclusive endpoint lies outside the type. The minimum common support level per axis is the bit width of the XOR of the two compatible keys. Identical axes need zero bits and crossing the origin needs all 64. For a cube take the largest axis level. Disparate frames need transforms first.

**A separate direction bit on a cell has no duplicate zero.** Sign 0 decodes to M. Sign 1 decodes to −M−1. The owner of the boundary point zero is cell 0 even for floating-point −0.

| Sign | Unsigned M | Cell index | Interval in address increments |
|---|---:|---:|---|
| 1 | 1 | −2 | [−2, −1) |
| 1 | 0 | −1 | [−1, 0) |
| 0 | 0 | 0 | [0, 1) |
| 0 | 1 | 1 | [1, 2) |

With 63 magnitude bits these cells cover exactly the existing signed 64-bit range. With 64 magnitude bits plus sign, indices span −2⁶⁴ through 2⁶⁴−1. Crossing zero adds one step to the two magnitudes. The greatest separation is 2⁶⁵−1. The experiment computes this as one high bit and a low unsigned word without intermediate overflow or compiler extensions. Conversion to signed Cell rejects M ≥ 2⁶³. A signed displacement uses ordinary ±magnitude, with zero displacement unchanged.

The new test and all three SX1 address benchmark modes also passed a separate Clang -O2 undefined-behaviour trap build of their translation units. The linked engine libraries remained Release binaries.

The [test](../../tests/sx_address.cpp) checks 7,865 edge combinations and 100,000 seeded pairs across 0–64 bits, floor division, byte order, reconstruction, common levels, neighbour transitions, reversed differences, extreme distances, rejected offsets and overflow. Integer rebasing preserves a single increment even between the last two signed indices. This does not expand the existing `spatial::index` conversion range of [−2⁴⁰, 2⁴⁰) increments or the supported physics extent. This is scoped evidence for F-03, F-04 and F-36.

## Repeating the existing hashed storage and sparse branching controls

[Keys, construction, moves, removal and byte round trips](sx1/address_keys.csv) · [Static compressed paths](sx1/address_hierarchy.csv)

262,144 positions each. Tracked requests reproduced the earlier memory pattern. The lookup rows include directory, IDs, capacity, table entries and allocator requests. They exclude the allocator's private metadata and enclosing object, listed separately. The full-width and 8-bit rows below use the hash control. The CSV also tests 16, 32 and 48 bits and an ordered 16-bit directory.

| Workload | 8-bit parents | Full → local MiB | Random ns | Neighbour ns | Move ns |
|---|---:|---:|---:|---:|---:|
| Dense | 8 | 14.00 → 3.50 | 23.43 → 28.03 | 25.02 → 18.92 | 76.67 → 70.92 |
| Clusters | 553 | 14.00 → 3.52 | 20.60 → 30.58 | 22.64 → 19.87 | 71.72 → 88.50 |
| Scattered | 262,144 | 14.00 → 28.64 | 19.68 → 57.07 | 31.80 → 36.71 | 62.38 → 429.71 |

Static aligned count time for potential branching of 8 / 64 / 4,096 was 33.82 / 32.86 / 33.59 ns dense, 58.90 / 49.64 / 47.20 ns clustered and 118.90 / 105.63 / 106.79 ns scattered. The control stores populated child lists with compressed paths. No single branching factor led across all workloads.

## Stable slots and inherited coordinates

[Storage, scan, movement and retention](sx1/address_storage.csv)

65,536 positions per fixture. The real fixture samples stations 0–255 in each direction from WQ6's incised Landscape, seed 3701. The synthetic sets contain 4³ clusters separated by 1 m along X, uniformly distributed full-width coordinates or a mixture with one dispersed block in four. All candidates use the same stable array slot as identity. The timing covers coordinate operations alone. Material and station metadata are common exclusions. Storage includes container objects, vector capacities and block headers. It excludes the input, allocator bookkeeping, transient repack buffers and query vectors. These figures cannot be compared directly with the hash tables above.

| Incised coordinate format | Bytes | Build ns/slot | Scan ns/slot | Shuffled ns/slot |
|---|---:|---:|---:|---:|
| Explicit signed triples | 1,572,888 | 2.91 | 0.56 | 1.65 |
| Three biased columns | 1,572,960 | 6.37 | 0.31 | 1.64 |
| Three magnitudes + direction byte | 1,638,496 | 7.50 | 1.25 | 2.99 |
| Three magnitudes + three sign planes | 1,597,536 | 8.18 | 2.37 | 3.91 |
| Per-axis inherited prefixes | 371,000 | 5.93 | 3.86 | 8.52 |
| Implicit X/Z + 16-bit elevation | 131,096 | 7.04 | 0.63 | 1.23 |

The scan reconstructs XYZ and folds all three axes into a checksum. Column scans were fast, while building those columns from triples took longer. Signed columns and direction candidates encode the same input range in this comparison. Separate signs offer additional theoretical range when using all 64 magnitude bits. No observed workload warrants that cost.

The adaptive trial keeps three aligned parent prefixes per 64 slots. A b-bit column occupies b words, including zero words for a constant axis. The CSV tests minimum widths of 0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 48 and 64. Each column widens as necessary. On terrain the 12-bit minimum used 469,304 bytes and 10.80 ns per shuffled read against 503,728 bytes and 9.97 ns for 16 bits. A fixed nibble grouping can waste both space and work.

One slot per eight blocks changes its Y bit 16, then returns. Every slot is checked against the input after each transition. This synthetic mutation exercises crossings without altering any physical state. Repack rebuilds the whole affected block each time. Retain updates only that slot when the new coordinates fit, rebuilding otherwise. It defers compaction on return.

| Fixture | Packed bytes | Retained after return | Outward ns/change, repack → retain | Return ns/change, repack → retain |
|---|---:|---:|---:|---:|
| Cluster | 114,720 | 130,080 | 757 → 798 | 724 → 13 |
| Incised | 371,000 | 371,512 | 720 → 232 | 701 → 20 |
| Mixed | 495,648 | 507,168 | 814 → 635 | 735 → 14 |
| Scatter | 1,638,432 | 1,638,432 | 741 → 13 | 729 → 13 |

A retained width helps repeated in-range writes. It leaves excess capacity, so this experiment does not establish a compaction interval. Flat updates took under 3 ns per slot in these short batches. Keep implicit placement for station grids, full coordinates for scattered mutable records, and packed columns as candidates for clustered cold data.

## Prefix counts and movement

[Prefix indexes](sx1/address_index.csv)

The same 65,536 positions form a complete point set in one frame. The query counts points inside aligned cubes at levels 8, 12, 16 and 20. A seeded permutation probes original, moved and Z-perturbed positions. One eighth of records flip bit 16 of Y. Every count before and after movement is compared with a separate ordered tuple map using floor division. These counts cannot certify emptiness of extended geometry or unloaded regions.

Morton variants sort full 192-bit interleavings or locally bounded 63-bit keys and binary-search both ends. The local variant checks that each coordinate fits 21 unsigned bits. Movement rebuilds the sorted array. The sparse alternatives maintain counts for populated prefixes only, one hash directory per supported level. Steps of 1, 2 and 4 bits correspond to 8, 64 and 4,096 potential children. The implementation updates prefixes below the changed common ancestor. It scans old/new arrays to discover movement. These directories provide direct lookups instead of walking child nodes. The four-bit case stores only the four requested levels, so its advantage includes the narrower query contract.

| Incised index | Resident bytes | Build ns/point | Count ns | Update ns/moved point | New count ns |
|---|---:|---:|---:|---:|---:|
| Morton 192 | 1,572,888 | 34.90 | 82.86 | 275 | 89.41 |
| Morton 63 | 524,312 | 21.81 | 100.88 | 153 | 103.04 |
| Step 1 | 22,150,696 | 594.79 | 51.23 | 2,976 | 56.58 |
| Step 2 | 12,414,680 | 359.38 | 52.58 | 1,247 | 42.99 |
| Step 4 | 7,967,976 | 226.61 | 37.02 | 488 | 26.84 |

A build, one query per point, the move batch and another query per point together cost approximately 245 ns per point for local Morton and 351 ns for step 4. This estimate sums separate component medians. Step 4 starts cheaper on clusters at just 78,672 bytes with an 11.12 ns count, but costs 15,875,240 bytes for scattered points. Reserve direct count directories for frequently queried levels with enough sharing. Retain compact sorted keys as a trial for bounded batches. Neither earns a general engine-wide role.

## Coverage beyond the centre

[Quarter-turn benchmark](sx1/address_frames.csv) · [Existing domains](../../engine/spatial/domains.cpp)

The nested beam test turns an 18 m beam in place. Its old tip leaves a query and the new tip enters another without a changed centre. A 7.125 m slide keeps the same 8 m centre prefix while changing coverage on both ends. Detaching the beam preserves its world pose and local geometry, including the hit distance of a non-unit ray. New and old support both matter.

The timed comparison moves 4,096 boxes through 48 translated quarter turns. Exact axis permutations keep the world control representable as boxes. Each ray checks independent expected item ID and distance. The retained path places a single local Obstacles tree and calls `relocate`. Its one-time build is included in amortized figures.

| Rays per pose | Rebuild world µs/pose | Retain local µs/pose |
|---|---:|---:|
| 16 | 1,125.87 | 21.64 |
| 512 | 1,061.76 | 89.45 |

Keep local geometry attached to the moving frame and update external bounds. This comparison uses a single moving domain with unchanged internals. Arbitrary rotations, swept volumes, topology edits and competing moving domains need their own controls. No motion cache may substitute centre-prefix equality for world coverage.
