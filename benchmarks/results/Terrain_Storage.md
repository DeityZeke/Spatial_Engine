# R-C1 through R-C3 and I1h · Local terrain comparisons

28 December 2026 · After `0bc24fe` · [520 rows](2026-12-28-terrain-storage.csv) · [Driver](../terrain_storage.cpp) · [Independent checks](../../tests/terrain_storage.cpp) · [Earlier geology controls](Geology.md) · [Research register](../../docs/research/Comparative_Research_Register.md)

**The largest saving came from keeping an intact parcel's identity and material without constructing an assembly until needed.** At 8,192 cuts the signed receipt owner tracked 206,976 B and the prefix variant 142,720 B. The [existing owner](../../game/generation/geology.cpp) tracked 8,266,344 B. All three saved the same 196,644 bytes. Prefixes lost to signed keys on scattered edits. A four-bit page with a separate occupancy mask was competitive for repeated local queries and edits.

These are isolated C++20 experiments. The games, GEO1 generator, save limit, material definitions and engine addresses do not depend on these examples. The questions come from the [comparison register](../../docs/research/Comparative_Research_Register.md) and [address study](../../docs/research/Hexadecimal_Spatial_Addressing.md). The implementations are independent. No external source, measurement or dependency was imported.

## Reproduction and accounting

From the project root in a configured Release tree, with the pinned [stove](../../examples/Cast_iron_stove.mvx) and [wall archive](../../docs/research/Microvoxel_Field_Lab_v0.13.html) available locally, run

```powershell
cmake --build build --config Release --target terrain_storage_tests terrain_storage_bench
ctest --test-dir build -C Release -R "^terrain_storage$" --output-on-failure
.\build\terrain_storage_bench.exe | Set-Content -Encoding Ascii .\build\terrain-storage.csv
```

Windows x64, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, single thread, C++20, `-O3 -DNDEBUG -static`. Recorded by direct compilation with the current geology translation unit and Release environment and spatial libraries. Two direct runs and a CMake Release run matched the first twelve fields of every row. A separate focused test also passed at `-O2 -fsanitize=undefined -fsanitize-trap=undefined` on the test and geology translation units with the remaining libraries uninstrumented. No cross-toolchain claim.

Timings include allocation instrumentation. Nearest-rank median, p95 and maximum are per batch in microseconds. For small samples the p95 equals the maximum. Short reads approach timer resolution. There was no cache flush or isolation from host activity.

- `units` counts pages, tiles, affected tiles, or receipts in the operation. `samples` counts timed batches. Checks, seed-3701 terrain generation for input windows and fixture decoding are outside timing. Stock operations include generation, material discovery and the actual bounded journal where needed.
- `tracked_B` gives the original prepared batch, mesh or excavated owner, including inline storage and vector capacity. The control uses its existing `Geology::storageBytes()` estimate. `directory_B` isolates the prefix page directory or mesh slice headers where present. A zero means no separate directory was itemized. In particular the control's estimate omits map node overhead.
- The driver meters ordinary C++ heap requests in the executable. `allocations`, net live change `delta_B` and incremental high water `peak_B` describe the final timed sample of each phase. They include growth slack, structural padding, transient arrays, journal staging and additional snapshots allocated in that interval. The meter excludes stack, its own header, allocator internals, over-aligned requests and other allocators. Keep this measure separate from the overlapping tracked estimate. The heap total with an older snapshot held is the original live allocation plus the snapshot's incremental heap. A negative return delta reflects retired buffers. A live reader can still own old assemblies.
- `wire_B` records the original batch's native page bytes or checked plane image, the staged geometry stream including offsets, or the actual stock checkpoint size. The page controls have no common persistence framing. `result` gives occupied or overlapping cells, summed row offsets, writes, quads, covered faces, affected tiles, stock mass in kg, ID sums or the residual tracked owner bytes after return, according to phase.

## R-C1 · Occupancy and material access

**Question.** Can word operations justify packed storage when random material extraction is slow? The [8³ windows](../../examples/terrain_storage.hpp) use zero for air. A missing cell rejects the whole input. The controls use direct 16-, 8- and native four-bit IDs. The last processes sixteen cells per word, spreading the cut bits across nibbles. A second narrow control also retains eight independent 64-bit occupancy words. The mixed candidate stores a constant, or occupancy with a counted palette and the required number of index planes, falling back to direct 16-bit values past sixteen non-air kinds. It edits existing codes in place, repacks on entry or extinction of a kind, and condenses on becoming uniform.

Each batch prepares 32 copies of the same window from 16-bit input, then measures matched operations separately over 24 trials. The carve selects half the x range and scattered extra cells. Each row query finds the first solid along +x in each of 64 rows, scoring a miss as 8. A separate copy receives 16 substitutions per page followed by 64 writes from shifted input. Both results are checked in full. The [prior seam](Geology.md#mixed-material-comparison) starts at (−4, 50, 50). Median times below cover **32 pages**.

| Seam method | B per page | Prepare µs | Overlap µs | Row hits µs | Carve µs | 512 substitutions µs |
|---|---:|---:|---:|---:|---:|---:|
| Direct 16 | 1,024 | 0.8 | 6.1 | 1.3 | 5.5 | 0.4 |
| Direct 8 | 512 | 6.8 | 7.6 | 1.3 | 7.6 | 0.2 |
| Native 4 | 256 | 20.9 | 1.3 | 1.9 | 2.1 | 0.3 |
| Native 4 with mask | 320 | 32.3 | 0.1 | 0.5 | 1.5 | 0.3 |
| Counted planes | 280 | 46.0 | 0.2 | 0.5 | 48.0 | 78.9 |

The 280 B includes 72 B of vector headers, 16 B of palette capacity and 192 B of masks. The earlier 200 B figure counted a different payload only. A retained copy of the new seam batch requested 8,960 B across 65 allocations. The four-bit masked copy used 10,240 B in one allocation. The planes saved space for uniform sky and granite (76 B per page), granite with five holes (140 B) and the cave (208 B). Rubble took 456 B. Even with zero allocations in the rubble rewrite, planes took 24.5 µs. The 17-kind fallback consumed 1,096 B and repeatedly rebuilt on substitution. The raw data also covers layers.

The checks enumerate every cell after repeated transitions through 1, 2, 4, 5, 16 and 17 kinds, whole erasure, refill, random edits, retention and checked restart. The flood oracle is a scalar six-neighbour worklist. A word flood must agree on the reached cells within the window. Neither mask overlap nor a row hit supplies a contact witness for shaped or rotated geometry. Plane image reconstruction validates sizes, codes and checksum. Page counts and codes represent full cells only.

**Disposition.** Keep direct four-bit storage as a control for small material ranges. Retain its independent mask for repeated aligned queries. Retain counted planes for lightly edited low-entropy windows and reject this repacking policy for high churn. Existing uniform procedural descriptions remain preferable to materializing whole interiors. There is no pressure measurement for a world page directory here. General rays, incremental mass moments, partial shapes and GPU execution remain outside the comparison.

## R-C2 · Address locality under excavation

**Question.** Does one shared prefix per populated 16³ group earn back its directory? The [receipt indexes](../../examples/terrain_receipts.hpp) compare sorted signed metre triples with a sorted directory of aligned signed bases and sorted 12-bit local offsets. Negative bases round down. Both carry the same rock and full 64-bit identity. The compiler stores each direct record in 24 B, a local record in 16 B and each page header in 40 B. Neither creates records for uncut positions. Dense slabs at y = −256 span signed z and multiple boundaries. Copper follows the actual generated vein and coal follows the first folded seam in a 48 m vertical interval. Dispersed granite uses the [earlier 1,024-cut sequence](../geology.cpp).

| Deposit | Cuts | Signed tracked B | Prefix tracked B | Prefix directory B | Signed dig ms | Prefix dig ms |
|---|---:|---:|---:|---:|---:|---:|
| Dispersed | 1,024 | 34,944 | 67,712 | 40,960 | 2.28 | 2.59 |
| Slab | 1,024 | 34,944 | 27,392 | 640 | 1.85 | 1.93 |
| Coal | 1,344 | 59,520 | 40,832 | 640 | 2.60 | 2.33 |
| Copper | 2,508 | 108,672 | 78,928 | 640 | 4.95 | 4.48 |
| Slab | 8,192 | 206,976 | 142,720 | 1,280 | 14.42 | 15.15 |
| Slab | 32,768 | 796,800 | 539,776 | 5,120 | 59.32 | 62.01 |

The 8,192 slab's first and repeated lookups took 213 and 207 µs signed, 233 and 244 µs prefixed. These are successive traversals after population, with no guarantee of cold CPU caches. Dispersed repeated lookups took 31.7 and 47.6 µs. Saving the 8,192 prefixed records required reordering by support, 633 µs and a 589,824 B incremental heap peak, compared with 375 µs and 393,216 B signed. Reversing all cuts left 11,648 B tracked in the prefix owner and 206,976 B in the signed owner because its vector retained capacity. Sorted vectors have linear insertion and erase shifts. The slab order favours appending and reverse removal.

**Disposition.** Keep signed coordinates as the straightforward control. Retain prefix storage for clustered, retained edits. Reject a universal prefix switch. The earlier [standalone addressing controls](../spatial_prefix.cpp) still cover larger ranges and independent frames. This trial proves no engine-wide encoding choice.

## R-C3 · Derived aligned surfaces

**Question.** Do directed runs or greedy rectangles reduce preparation and staging enough to justify local mesh upkeep? The [extractor](../../examples/terrain_faces.hpp) compares scalar neighbour tests, shifted word masks, equal-material runs and equal-material greedy rectangles. All use the same six sides of neighbouring data, outward orientation, flat shading and 8³ merge limit. Unknown neighbours reject a tile. Each result expands to oriented material-labelled unit faces. Duplicate, missing and extra coverage fail the comparison. Separate point reads check seams before and after a cut crossing signed boundaries. The [shared fixture reader](../../game/content/mvx_fixture.hpp) decodes all 497 stove and 1,256 wall chunks. Only cube faces adjacent to air qualify. Shaped cells and adjoining interfaces require other geometry. Their silhouettes, normals and inventory are outside the result.

| Input | Tiles | Unit faces | Runs | Greedy quads | Build µs, scalar / mask / runs / greedy | Greedy compact / indexed B |
|---|---:|---:|---:|---:|---|---:|
| Fault | 32 | 1,385 | 1,085 | 942 | 152 / 59 / 58 / 59 | 3,900 / 83,028 |
| Mouth | 32 | 1,717 | 1,052 | 830 | 147 / 63 / 58 / 54 | 3,452 / 73,172 |
| Stove | 3,976 | 166,968 | 43,543 | 24,272 | 11,702 / 4,651 / 4,378 / 4,335 | 112,996 / 2,151,844 |
| Wall | 10,048 | 296,662 | 146,866 | 100,316 | 40,648 / 12,396 / 12,522 / 12,559 | 441,460 / 8,868,004 |

Each staged record uses 32 bits for two coordinates, two lengths, slice, direction and 14-bit material. The alternative explicitly constructs four 16-byte vertices and six 32-bit indices per quad, checking winding and area. Both include tile offsets. The greedy stove produces 97,088 vertices and 145,632 indices on expansion. Packing its stream took 165 µs and expansion 841 µs. Its editable CPU mesh occupied 4,708,736 B including 4,580,352 B of slice vector headers. Do not budget only the compact stream.

One interior cut per eligible tile dirtied owner and opposite neighbour slices. Both repair and rebuild start with identical copied capacities. On 30 fault edits, greedy repair took 28.5 µs against 30.1 µs rebuilding those tiles. On 8,164 wall edits medians were 8.26 and 9.05 ms, but the worst repair reached 17.17 ms against 11.32 ms rebuilding. The assets have only five samples each. Terrain has 24. The mask is regenerated for each touched tile in both paths.

**Disposition.** Retain mask discovery and greedy streams as CPU candidates for opaque aligned geometry. Keep runs as a simpler merge control. Defer a retained per-slice mesh to workloads that can justify the directory cost and rebuild tails. These CPU staging measurements cover neither GPU transfer nor drawing, ambient occlusion, shaped surfaces, modular scene placement or motion. The [native terrain renderer](Terrain.md) remains a separate control. No continuous slope is inferred from merged rectangles.

## I1h · Intact inventory and restart

**Question.** Can stock remain compact while preserving the same unit identities, material, volume, mass, heat capacity and energy? A receipt is also the only negative exception to the unchanged procedural owner. The first cut per rock obtains the immutable unit definition from a temporary GEO1 excavation. Each outstanding support keeps its own ID. The stock pools quantities and can reconstruct a read-only assembly on demand. A separate operation can split up to 64 immutable units out of the pooled balance and merge those exact units back. Neither operation changes the total. Individual pieces must rejoin before replacement. They have no live pose, heating, damage, transformation or consumption semantics.

| 8,192 granite units | Dig ms | Additional live heap B | Additional reader heap B | Restart ms | Reverse return ms |
|---|---:|---:|---:|---:|---:|
| Intact GEO1 | 25.09 | 17,506,816 | 598,528 | 15.64 | 12.60 |
| Signed receipts | 14.42 | 205,312 | 205,312 | 2.63 | 11.68 |
| Prefix receipts | 15.15 | 141,056 | 141,056 | 2.95 | 12.17 |

All three held 22,200,320 kg. The intact owner shared assemblies across snapshots. Reading an existing assembly took about 0.2 µs while reconstructing one cost 1.9 µs and 16 allocations. A single copper cut favoured the intact owner, 1.1 µs against 1.9 µs for either alternative. The 32,768-cut extension held 88,801,280 kg and restarted from 786,476 B. No intact control supports that size. Even compact owners made over a million allocation requests there, including repeated journal staging.

Successful digs and returns publish the exact old or new geometry support. Split and merge publish only a representation change at the receipt. A retained reader keeps its old geometry and exact ID. Tests compare inventory and canonical GEO1 bytes after each matched operation, including mixed rocks, failures, replacement and redigging. They check affected and unaffected supports, retired history, fresh evidence after restart, object and receipt exhaustion, duplicate IDs, duplicate supports, wrong material and truncated payloads. The tests exercise journal invalidation directly. The [sleeping support bridge](Activation.md) still uses the original owner.

Up to 8,192 outstanding cuts with no split history, both candidates read and emit the original GEO1 image. Beyond that bound or after a split, the experiment uses **RCT1** with a transfer counter and individual-state flag. The production loader rejects it. No client save changes. Checks cover representative terrain subsets of F-03, F-08, F-10, F-32, F-37 and S-24. These are bounded experimental results, with no new formal acceptance claim.

**Disposition.** Retain compact receipts for the next large dry-excavation trial. Keep the intact owner as the production and correctness control. Before integrating, compare actual coupled withdrawal and return failures, concurrent old readers, batch publication costs, save migration and identity transitions for independently changing stock.
