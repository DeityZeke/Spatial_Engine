# G3 · Sculpted sources and editable populations

28 December 2026 · after `1038e82` · [Driver](../sculpt_population.cpp) · [Raw measurements](2026-12-28-sculpt-population.csv) · [Oak and geometry controls](Sculpting_G3.md) · [Material accounting](Oak_Stock.md)

**Decision.** Size the CPU [direct edit overlay](../../game/gameplay/yard.cpp) before copying its directory, private blocks and clipping planes. The same words now take one allocation. Keep packed-only residence, local block decoding and private block recipes experimental. Point queries survive the loss of the expanded source. The existing editor still needs it to pick, carve and validate saved cuts.

## Can we discard the expanded source?

The temporary provider keeps the existing four-bit palette, exact exception words, uniform and dense block options, palette and slope tables. It retains the populated block index and a 16-bit slot per block for restoring the original order. The test compares **every word** of a reconstruction with the original array, releases the raw array, runs the compact queries, reconstructs and checks the fingerprint and compact image. No plane fitting, colour loss or change in the 1/128 m pitch occurs during this round trip.

| Fixture | Expanded words, B | Expanded allocation, B | Packed with index, B | Author / pack / restore, ms |
|---|---:|---:|---:|---:|
| Stove | 8,165,784 | 8,240,000 | 1,484,294 | 5.64 / 4.34 / 5.04 |
| Arch | 15,622,832 | 25,165,824 | 2,738,784 | 20.38 / 8.10 / 9.61 |
| G2 trunk | 13,296,200 | 25,165,824 | 5,264,944 | 459.91 / 6.97 / 7.13 |
| Oak | 14,888,568 | 25,165,824 | 7,069,910 | 479.92 / 8.07 / 7.51 |

Oak authoring peaked at 55,094,652 B. Packing temporarily added 16,432,582 B to the expanded allocation. Reconstructing while retaining the compact source held 21,958,478 B. The [earlier 7,048,728 B](Sculpting_G3.md) counts only the packed words.

**Point queries.** Each batch samples 262,144 cell words, first across all directory slots including absent blocks, then within the first eight populated blocks in original order. The cache holds those eight decoded blocks and a slot index. Entries show microseconds per batch and exclude address generation. The packed path uses the existing checked decoder. The expanded path directly indexes the source.

| Fixture | Random expanded / packed | Local expanded / packed | Cache fill / local reads |
|---|---:|---:|---:|
| Stove | 690 / 1,060 | 133 / 577 | 77 / 129 |
| Arch | 869 / 1,368 | 132 / 559 | 102 / 126 |
| G2 trunk | 335 / 726 | 133 / 662 | 117 / 130 |
| Oak | 317 / 774 | 133 / 644 | 110 / 127 |

For oak, decoding eight blocks adds 149,432 B. The compact reader loses both direct comparisons. With enough local reuse the cache recovers most of the difference. This test does not measure cache misses under moving demand.

## Sharing and retirement

A stable ID, prototype index, double position and yaw use 40 B in this driver. Unedited populations of 1, 9, 10, 100, 1,000 and 10,000 all share one source. The 10,000 oak poses plus their packed source held **7,469,910 B**. Updating transforms allocated zero bytes.

At 1,000 placements the mixed catalogue held 7,110,134 B for oak alone, 12,375,302 B adding G2, and 16,598,828 B including the arch and stove. These are four distinct sources. Cold generation and admission of the four took 982 ms. A retained oak reader kept 7,110,182 B alive through catalogue eviction, including the poses. Releasing it left 40,064 B of poses and catalogue capacity.

## Independent damage

Each placement gets an individually computed 12-cell cut, with a repeatable millimetre offset from the fixture's front hit. The oak has partial cells. Other fixtures keep their whole-cell brush. The driver archives the existing per-ID in-memory geometry records. It checks re-encoding, moves the working set between disjoint groups of nine and verifies the original group's overlay hash on return. After dropping the expanded source it compares each modified block with the packed source plus sparse damage, including masks and every clipping-plane word.

| 1,000 oak placements | Cold archive, B | With decoded damage, B | All staged, original B | All staged, reserved B |
|---|---:|---:|---:|---:|
| 1 edited | 7,142,094 | 7,260,054 | 22,442,382 | 22,313,938 |
| 9 edited | 7,404,046 | 8,483,606 | 26,016,014 | 24,862,978 |
| 100 edited | 10,493,290 | 22,949,210 | 67,213,778 | 54,529,766 |
| 1,000 edited | 40,681,990 | 164,194,310 | 472,842,878 | 345,728,814 |

Cold includes poses, packed source and encoded edits. Decoded adds private masks and extra planes. All staged also holds the expanded source and the direct upload vectors. Generating and archiving the thousand cuts took 4.56 s. After cold reconstruction, validating all thousand records took **4.07 s** and 118,497,512 allocations. Admitting just nine with their overlays took 36.3 ms. Batched validation is the largest remaining cost in this trial.

The thousand direct images occupied 166,645,936 B. Pre-sizing reduced staging allocations from 5,000 to 1,000 and saved 127,114,064 B of temporary capacity. Median construction stayed close at 126.46 versus 126.30 ms. For 100 arch edits the same change reduced capacity from 1,641,600 to 1,027,200 B but took 239 µs versus 101 µs. Adopt the bounded allocation for its memory behaviour. No general speedup is established.

**Incremental alternative.** A second oak workload keeps the previous revision readable while replacing only changed blocks in a map of encoded recipes. The test reassembles both revisions and compares them with complete damage after each change. An identical scoop produced no write. The first scoop required 33,600 B and 251 µs of recipes versus 33,480 B and 28 µs for one full record. By the eighth brush, three of 34 blocks changed. The replacement records took 2,500 B and 12 µs versus 146,392 B and 93 µs for the full record. Restoring dropped all private records. Recipes still need conversion before direct rendering. The test leaves the client on complete overlay publication.

## Scope and reproduction

Run `cmake --build build-cpu --target sculpt_population_bench` and `build-cpu\sculpt_population_bench.exe .` from the project root. Release, Windows x64, LLVM MinGW Clang 23.1.8, Ryzen 7 7800X3D, single-threaded. The CSV prepends a `policy` field to the two runs. `grow` used the original range constructor in `Library::overlay` at `1038e82`. `reserve` uses the current source. Each executable ran three trials with identical inputs and seed 3701. Reported values are medians. Execution order was fixed. These short timings include allocator instrumentation and ordinary desktop noise.

The [meter](../allocation_meter.hpp) counts requested ordinary C++ heap bytes, including vector capacity and container nodes. `live_bytes` is relative to the fixture start, `net_bytes` to the operation start and `peak_extra_bytes` the highest increase during that operation. `payload_bytes` counts logical words or poses. Probe rows include the precomputed 2 MiB address list in live bytes. The expanded query control also holds the packed copy for the comparison. Times exclude CSV formatting and post-checks. Stack, allocator overhead, device allocations, driver state, file persistence, physical activity, draw submission and frame time are outside this test. The [existing client](../../client/presentation/yard_view.inl) stages edits for upload and clears the write queue afterward. The 1,000-edit case deliberately holds all staging images at once. It exceeds the playable grove and the client's ID and buffer limits.

The [SpatialLab guide](../../docs/research/SpatialLab.md) and the read-only sibling's WSVT.0 snapshot and sustained-workload trials motivated checking retained readers and temporary overlap. All code and timings here are local. This is evidence for GEO-12 and bounded F-20/F-32 checks, with no claim of persistent survey placement.
