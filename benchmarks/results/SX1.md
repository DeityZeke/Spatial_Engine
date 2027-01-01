# SX1 · What spatial work pays for itself?

30 December 2026 · Base `fdee2ad` · [Addressing and indexes](SX_Address.md) · [Material masks and Vulkan](SX_Bits.md) · [Shaped rays](SX_Ray.md) · [Cave traces](SX_Pacing.md) · [Previous watershed](Regions.md)

**Two changes reached both Terrain clients.** A survey pick can reuse an exact material word already prepared for rendering. Reed Hollow now constructs its transfer schedule directly from pairs of wet rows. Both keep their original authority, fallback or control, physical cadence and save representation.

## Decisions by workload

| Question | Measurement on this machine | Decision |
|---|---|---|
| How should the 65,536 incised terrain positions be encoded? | Explicit triples used 1,572,888 bytes. Inherited per-axis prefixes used 371,000. Implicit X/Z with 16-bit heights used 131,096. | Keep station addresses implicit. Retain signed axes for independent cells. |
| Should a sign be stored separately? | Sign 1 with magnitude M means −1−M. The sign planes took 3.91 ns per shuffled access against 1.64 ns for biased columns. | Keep the checked conversion for interfaces and research. Every code has a unique cell. Full-width magnitude plus sign extends arithmetic to 65 bits. No change to coordinate admission. |
| Does a prefix directory always save space? | R11j replay with 8-bit offsets reduced a dense 14 MiB table to 3.50 MiB and grew a scattered one to 28.64 MiB. | Trial for clustered cold data. Avoid as the default for scattered edits. Keep sparse branching selectable. |
| Should moving geometry be indexed again? | 4,096 boxes with 512 rays per pose took 89.45 µs for retained local geometry versus 1,061.76 µs rebuilding world boxes. | Keep the local tree and update world bounds. Centre addresses cannot qualify extent or motion. |
| What can coverage prove? | 4³ masks gathered face neighbours in 45.4 µs versus 61.8 µs for 8³ and 2,814.2 µs from bytes. Packing 4³ cost another 1,772.4 µs. | Trial for repeated aligned probes. Unknown remains a candidate. Partial cells still need the accepted shape. Use exact aperture and connectivity checks for gas and water. |
| Should queries move to SIMD or GPU? | Repeated limestone checks took 12.9 µs with a prepared dedicated plane. Retained Vulkan dispatch with synchronous readback took 119.1 µs. | Keep the CPU path for host reads. No forced instruction set. Retry GPU when results stay on device. |
| Which traversal? | The existing bounds hierarchy won the sparse 4,096-cell span. Oblique stove rays took 163 ns with ranked masks against 190 ns with 16³ blocks. Ranked preparation cost 10.20 vs 4.83 ms. | Keep existing bounds and provider-specific paths. Ranked immutable directories warrant reuse trials above roughly 199,000 probes. |
| Can footprints be shared? | A 16-ray aligned stove scan including build took 11.05 vs 18.27 ms. Per-ray footprints slowed the tunnel from 353 to 426 ns. | Retain aligned packets for orthographic research. Reject generic footprint preparation for individual game rays. |
| What should be retained for picking? | A copper pick fell from 1.43 to 0.13 µs with clean resident data. Cold queries stayed near 1.43 µs. | Adopt reuse after provider selection. No extra warming or retained terrain allocation. |
| When should water edges be stored? | Row masks beat scattering in 12 of 12 active phases. Retaining all incident links used additional space and often required reconstruction. | Adopt row masks. Keep scattering and retained lists as comparison options. |

These comparisons have different scopes. A ray timing cannot predict a displayed frame. The linked reports describe construction, excluded costs, crossover assumptions, correctness controls and raw data.

## Survey picking

[Implementation](../../game/terrain/terrain.cpp) · [Regression](../../tests/sx_pick.cpp) · [Driver](../sx_pick.cpp) · [Raw runs](sx1/pick.csv)

The CPU window already contains exact geology material codes, eight cells per word. After excluding eastern station terrain and shaped regions, the crosshair checks the page coordinates, vertical range and slab dirty bit. Any miss or unknown code goes directly to the provider. An edit invalidates the affected band before the next query. Changing the generator on a prepared survey now retires all old page identities. No pick loads a page or queries a GPU buffer. The exact shaped intersection, 14 m limit and simultaneous axis crossings remain intact.

Each row gives the median of seven alternating pairs of 4,096 rays. Timings include the complete pick. CPU preparation is shown separately because the display already does that work. The cold runs issue no preparation. The original driver printed a hit count and checked a rotating digest. Two wrong hits could cancel. The [review rerun](Review_SX1.md) compares every result in order, including shaped faces.

| Pose | Hits | Provider ns/ray | Reuse ns/ray | Page work before batch |
|---|---:|---:|---:|---|
| Copper, cold | 4,096 | 1,429 | 1,427 | None |
| Copper, resident | 4,096 | 1,434 | 131 | 9.38 ms |
| Copper, freshly dug | 4,096 | 1,442 | 1,170 | Dirty slab bypassed |
| Copper, after refresh | 4,096 | 1,445 | 132 | 23 µs |
| Shaped terrain | 3,180 | 7,193 | 7,177 | 8.37 ms |
| Western gallery, cold | 0 | 11,642 | 11,595 | None |
| Western gallery, resident | 0 | 11,629 | 313 | 14.25 ms |
| Same gallery looking down | 3,669 | 10,208 | 275 | Reused |
| Ice Gate | 0 | 10,923 | 345 | 11.39 ms |

The independent direct path stays selectable through `Terrain::Picking::provider`. Tests compare each result, including owner cell, material, distance and shaped metadata through digs, replacement, reload, vertical and horizontal ring aliases, boundary views and all nine western poses. The comparison isolates reuse within the same DDA. [Separate exhaustive ray controls](SX_Ray.md) exercise a different native-shape fixture. Preparing a full window solely for a single pick would lose by several orders of magnitude.

## When to rebuild

[Optional engine slot](../../engine/spatial/evidence.hpp) · [Provider contract](../../docs/Spatial_Information_and_Representation.md#reusing-evidence-in-sx1) · [Geology adapter](../sx_evidence.hpp) · [Benchmark](../sx_evidence.cpp) · [Raw cache runs](sx1/cache.csv)

Each round edits a copper parcel or a remote underground parcel, then reads exact known, solid and copper masks for 4³ cells. Sixteen supports are eight metres apart. Direct fills on every request. Eager checks the slots on every edit and rebuilds invalid entries immediately. Dirty checks each edit and rebuilds on demand. Journal validates the source cut when read. Hot prepares support zero once after each edit burst, even if the next query is elsewhere. Read hits include ticket validation and shared ownership. The four-slot test starts each read burst at the next of sixteen supports.

Medians in µs per round, five rotating runs of 512 rounds each. Includes edits and journal updates, validation, preparation, replacement and result collection. The first requested read is timed after any advance preparation. All three proof words match the direct sequence for every observation. Slot allocation, fixture creation, final comparison and destruction are outside the loop.

| Edits | Reads | Slots | Direct | Eager | Dirty | Journal | Hot |
|---|---:|---:|---:|---:|---:|---:|---:|
| 0 | 32 | 16 | 104.99 | 0.47 | 0.48 | 0.47 | 0.48 |
| 1 | 1 | 16 | 5.13 | 5.39 | 5.32 | 5.27 | 5.26 |
| 1 | 32 | 16 | 107.31 | 6.11 | 6.11 | 6.04 | 6.08 |
| 8 | 1 | 16 | 18.86 | 42.10 | 19.19 | 19.05 | 19.00 |
| 40 | 1 | 16 | 81.57 | 209.38 | 82.50 | 81.73 | 81.76 |
| 8 remote | 4 | 16 | 29.12 | 17.01 | 17.00 | 16.01 | 16.07 |
| 40 remote | 4 | 16 | 92.02 | 84.43 | 84.50 | 92.21 | 92.23 |
| 1 | 8 | 4 | 28.43 | 26.74 | 26.15 | 26.00 | 29.17 |
| 0 | 8 | 4 | 26.32 | 23.73 | 23.79 | 23.76 | 26.25 |

**History depth changes the recommendation.** With 40 remote edits between reads, the 32-commit history expired. Journal rebuilt 2,048 masks. Dirty advanced stamps on every edit and built four. With eight local edits and one read, coalescing brought first-read p95 from 3.3 to 0.1 µs in pass zero by moving preparation earlier. Total cost remained near 19 µs. Short intervals approach timer granularity. The four-slot static run evicted 3,581 entries and had 511 hits. A poor prediction also displaced useful observations.

The 16-slot array occupied 2,176 B. The CSV reports this harness reservation even for direct. It excludes separate ticket and result allocations, allocator metadata, source cuts and held readers. Each result carries 24 bytes of masks. [Tests](../../tests/sx_evidence.cpp) exercise immutable worker reads, out-of-order completion, eviction, a fresh lineage at identical revision, history expiry, local versus world movement, availability and unrelated channels. The owner serializes publication. Concurrent mutation of a slot, automatic lineage discovery, long-running memory pressure and multi-provider transactions remain outside the trial.

## Regional water

[Triangle masks](../../engine/spatial/activity_mask.hpp) · [Reed Hollow](../../examples/watershed.cpp) · [Checks](../../tests/sx_evidence.cpp) · [Water history](sx1/water.csv)

Pack the two triangular owners per square into alternating bits. Diagonal candidates use either half. North candidates combine this row's first half and the preceding row's second half. East candidates combine the first half and the next square's second half, masking the end of the row. Visit squares in ascending order and emit diagonal, north, east. The wet side can be either participant. A stale retained stencil rebuilds on demand after a membership change. All paths read current suspension, elevations, capacity and inventories and compute flux afresh.

The [WQ6 phases](Regions.md#paired-experiment) run from identical beds. Three rotating passes per seed, 480 simulated seconds per phase. Each mean includes 60 Hz ticks, 10 Hz water sweeps, crossing accounting and membership comparison. The table gives the median of the phase means at 24 minutes. Preparation, edit commands, recovery and checkpoint encoding happen outside the timed loop.

| Seed | Scatter µs/tick | Rows µs/tick | Retained µs/tick | Sweeps changing wet membership out of 4,800 |
|---|---:|---:|---:|---:|
| 3701 | 5.363 | 5.272 | 5.306 | 4,682 |
| 7793 | 7.275 | 7.088 | 7.124 | 2,782 |
| 9187 | 9.012 | 8.836 | 9.045 | 3,788 |

The twelve phase medians favored rows by about 1.7–3.2%. Rows won 34 of 36 individual pairs. The effect is small. Rows also remove the 384-byte temporary edge set and its second scan. The comparison policy and empty vector add 32 bytes to this fixture versus WQ6. The active default retains no link allocation. Physical save records matched across all strategies and repeats at each phase boundary. The tests also cover every 3 × 2 wet pattern, 2,048 randomized 32 × 32 patterns, half steps, edits, reload, suspension, recovery and restart. Existing whole-domain comparisons still apply.

A missing external sheet carries no implied water or dry status. The ordered helper assumes complete coverage of a bounded rectangle. Keep independently admitted seams explicit in WQ7.

## Client checks

Both clients visited Crown Massif, walked or flew forward, dug and returned copper, viewed an underground passage and the western skylight, inspected airflow, then exercised Reed Hollow. On the copper view press **4**, **L** twice, **X**, **R**. The next hit moves from 3.5 to 4.5 m and back. The stock changes by one cubic metre.

| Client | Before | Excavated | Returned | Wet pass |
|---|---|---|---|---|
| Microvoxel | ![Ore](sx1/microvoxel-lit.jpg) | ![Cut](sx1/microvoxel-exposed.jpg) | ![Returned](sx1/microvoxel-replaced.jpg) | ![Hollow](sx1/microvoxel-water.jpg) |
| Traditional 3D | ![Ore](sx1/traditional_3d-lit.jpg) | ![Cut](sx1/traditional_3d-exposed.jpg) | ![Returned](sx1/traditional_3d-replaced.jpg) | ![Hollow](sx1/traditional_3d-water.jpg) |

Both runs followed the [WQ6 save procedure](Regions_Replay.md#client-saves). At the wet cut both showed 209 wet triangles, six regions and 936 m³ delivered. F9 restored 140 wet triangles and 624 m³. The restart executable passed with the two new 4,516-byte saves and the retained WQ6 pair, plus internal SRVA and SRVB fixtures. No save migration. These checks cover specific formats and sites.

## Reproduction and remaining questions

Release on Windows x64, Ryzen 7 7800X3D and RTX 4070 Ti SUPER. Use the [project toolchain](../../README.md#build-and-play). Build the explicit benchmark targets. The [address](SX_Address.md), [mask](SX_Bits.md), [ray](SX_Ray.md) and [timing](SX_Pacing.md) reports give additional protocols, raw runs, limits and decisions. Run `sx_evidence_bench`, `sx_evidence_bench water` and `sx_pick_bench` for the tables above. The previous Release trees passed 103 + 136 + 136 checks before development. Final engine-only, CPU and Vulkan trees passed 107 + 141 + 141. The same tests run in multiple configurations.

The existing [reference comparison](../../docs/research/SpatialLab.md) informed local addressing, activity and traversal. All new work is independent. No borrowed code or new external dependency. The research stays bounded to these workloads. Untried combinations include GPU packet traversal of editable shapes, arbitrary moving assemblies with active contacts, end-to-end atmospheric graph caching, general cache scheduling under contention and a GPU distant-terrain window. The [previous window](Regions_Replay.md#regional-replay-coarse-fallback-and-arch-wind) remains a CPU experiment.

**Next WQ7 experiment.** Use two independently admitted terrain sheets with a shared outlet, current bed revisions and one ordered transfer per seam. Load and retire the views in opposite orders. Compare water, energy, first spill, edits and recovery against the joined control. Validate upstream reach before reusing a path or depression summary. Continue tracking the presentation issue independently.
