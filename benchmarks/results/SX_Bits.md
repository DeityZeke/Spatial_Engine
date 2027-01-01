# SX1 · Discrete coverage, material queries and Vulkan

30 December 2026 · [Trial](../sx_bits.cpp) · [Planes and shifts](../sx_bits.hpp) · [Compute shader](../sx_bits.comp) · [Unit checks](../../tests/sx_bits.cpp) · [Measurements](sx1/bits.csv) · [Repeat](sx1/bits_repeat.csv)

**Use the cheapest retained evidence that answers the question.** The fixed material mask won repeated limestone queries. Nibbles won a single query starting from bytes when packing was included. An extra directory helped list sparsely scattered candidates and slowed listing on the real geology fixture. Synchronous Vulkan readback cost more than the CPU mask query. These are benchmark implementations. No game saves, material ownership or renderer paths changed here.

## Scope and verification

These checks support F-03, F-06 and F-17 within the [query contract](../../docs/Spatial_Addressing_and_Query_Contracts.md). The experiment samples [Geology](../../game/generation/geology.hpp) once at signed metre positions from (−64, −16, −64) inclusive to (64, 112, 64) exclusive. Each 4³ page contains 64 positions in X, Y, Z order with X fastest. The uninterrupted run uses the generated discrete metre materials. The interrupted control replaces approximately 1/16 of samples with unavailable coverage and marks some occupied cells partial. Two additional batches contain 37 and 262,144 sampled pages in shuffled order, including a SIMD tail and a 16 MiB projection. Queries process that order sequentially.

The local byte codec reserves zero for empty, IDs 1–14 for a single material, 15 for unknown and bit 4 for partial occupation. Providers with more kinds or mixed materials inside one cell need a different projection or an unresolved result. The material query returns all selected limestone and unavailable candidates in a seeded footprint. It retains partial limestone. Shape contact and volume still require exact evidence.

- Coverage stores known, possible among known, and full. Full implies possible and possible implies known. For footprint Q, clear is `Q & known & ~possible`. Candidates are `Q & (possible | ~known)`. A parent with any unavailable child declines a complete classification. A full parent requires all children full.
- The standalone test exercises 64 individual positions and every incoming face across a page just below zero, aggregates changed children in 16³ parents, rejects malformed encodings, and checks 2,048 seeded mixed cases against coordinate gathers. It also compares restricted flood fill, discrete change enumeration and every material ID. No physical path through a partial support is inferred from connectivity of bits.
- Release benchmarks compare every result word or ordered index list against the direct predicate after each timed operation. A stale GPU revision is required to return the entire current footprint, even at empty locations. The patch run alternates a page between unavailable and known empty. Retiring previous submissions before writes serializes updates for this trial. Concurrent reader safety needs its own publication check.

## R-C1 replay

The [existing benchmark](../terrain_storage.cpp) replays 32 identical 8³ pages over 24 repetitions. Below are overlap p50 times in µs from the [new run](sx1/bits_rc1.csv). See [earlier measurements](Terrain_Storage.md) for edits, extraction and retention costs.

| Window | Bytes | Nibbles | Palette planes | Nibbles plus occupancy |
|---|---:|---:|---:|---:|
| Sky | 13.3 | 1.2 | 0.4 | 0.2 |
| Deep | 7.7 | 1.3 | 0.4 | 0.1 |
| Cave | 7.7 | 1.3 | 0.2 | 0.1 |
| Rubble | 13.1 | 1.8 | 0.2 | 0.2 |

Retaining occupancy took the nibble batch from 8,192 to 10,240 B. The sky ratio here was 6×. At 0.1 µs timer granularity those short times establish direction more clearly than precise ratios. Occupancy alone cannot answer the next query.

## Material candidates

The geology batch returns 262,144 bytes of candidate bits covering 2,097,152 positions. The source contains 454,961 limestone positions and 586,522 air positions before applying the footprint. CPU input includes the footprint. Nibbles preserve material selection and unknowns while discarding partial versus full detail. The fixed mask retains the answer for one material, including unresolved candidates. The seven general planes retain all four material bits and the three coverage predicates. The latter are shared for each SIMD width.

| Layout | Input KiB | Build µs | Query p50 µs | Repeat p50 µs |
|---|---:|---:|---:|---:|
| Direct cells | 2,304 | 0 | 1,036.0 | 1,029.7 |
| Nibbles | 1,280 | 342.9 | 133.4 | 131.6 |
| Fixed mask | 512 | 711.5 | 12.9 | 13.0 |
| Scalar planes | 2,048 | 3,491.9 | 33.9 | 29.3 |
| Compiler vectorization | 2,048 | same | 21.6 | 17.6 |
| SSE2 | 2,048 | same | 21.7 | 18.6 |
| AVX2 | 2,048 | same | 20.9 | 19.1 |
| AVX-512 | 2,048 | same | 26.8 | 17.6 |

Adding independent build and query medians estimates a crossover at four reads for the fixed mask versus freshly packed nibbles. The interrupted fixture shifts that estimate to sixteen reads. Actual retention depends on edits and material reuse. A single-purpose mask cannot answer another material. General planes offer several predicates but cost enough to prepare that a hot use case needs demonstrating before adoption. The compiler loop stayed competitive across runs, including 155.4 µs on the larger batch versus 153.1 µs for AVX2. Keep the portable path. The optional x86 builds check instruction support at runtime. Compiler output included YMM logical operations and ZMM ternary operations.

## Faces and sparse enumeration

The six-face trial finds known empty cells with at least one known full neighbour inside the window. Neighbours outside the window contribute no witness. It includes cross-page carries with no wraparound. The 4³ layout used 45.4 µs and the 8³ layout of stacked 8 × 8 words used 61.8 µs against 2,814.2 µs for direct byte gathers. Add 1,772.4 and 1,765.7 µs respectively to project three planes from bytes already in each layout. The repeat gave 44.9 and 60.9 µs. These timings exclude retiling and geometry generation. Use this operation for aligned frontier candidates. It cannot prove openings, hydraulic connectivity or gas flux.

Enumeration builds a list of 32-bit Morton positions from a preordered 128³ fixture. The extra summary retains one bit per aligned cube above the 256 KiB finest occupancy. Entries below give p50 µs before building the directory.

| Input | Byte scan | Set bits | Summary 4³ | 8³ | 16³ | 32³ |
|---|---:|---:|---:|---:|---:|---:|
| Geology | 1075.4 | 755.9 | 836.3 | 783.8 | 780.9 | 814.2 |
| Random 1% | 977.2 | 56.7 | 22.4 | 49.9 | 45.3 | 25.8 |
| Random 50% | 6320.3 | 623.4 | 784.6 | 766.6 | 751.7 | 751.2 |
| All full | 886.5 | 1072.2 | 1413.2 | 1078.8 | 1077.3 | 1072.7 |

Geology directory builds cost 22.9, 5.2, 3.1 and 2.9 µs respectively and used 4,096, 512, 64 and 8 bytes. At 1% random occupancy nearly every large cube is nonempty. Speed differences there also reflect loop structure. The fully dense byte scan shows why sparse enumeration should remain optional. A known uniform region could avoid this entire output when its consumer accepts a descriptor.

## GPU publication

The [existing headless Vulkan path](../../client/renderer/vulkan/preview.cpp) launches the fixed 1920 × 1080 compute grid. Two 32-bit lanes process one 4³ mask. Excess lanes return immediately. For 32,768 pages only 65,536 invocations have useful work. Each row below reports 24 draws after initialization. Total includes host-coherent upload when required, dispatch, queue wait and copying useful output to a CPU array. GPU timestamps and queue wait overlap. The full run starts with the general CPU projection prepared and packed for the shader. Add the 3,491.9 µs CPU projection and a one-time 535.6 µs staging copy when starting from bytes. Device creation, shader setup and reference comparisons are excluded.

| Geology publication | Written B | Upload µs | GPU µs | Wait µs | Total p50 µs | Total p95 µs |
|---|---:|---:|---:|---:|---:|---:|
| Whole | 2,097,164 | 183.2 | 27.0 | 87.7 | 302.5 | 411.5 |
| Seven words and revision header | 68 | 0.2 | 27.2 | 88.0 | 119.4 | 227.7 |
| Retained | 0 | 0 | 26.9 | 87.4 | 119.1 | 122.8 |

GPU rows use all preview buffer allocation bytes in the CSV input column, including its full-size output. At 262,144 pages, full publication cost 1,851.1 µs and retained cost 366.9 µs with 232.1 µs on the device. Incremental writes substantially reduced publication cost. For CPU callers keep the query on the CPU. A right-sized dispatch or downstream use entirely on device would require another comparison. These data do not resolve the cave frame-time issue.

## Reproduction and limits

Windows x64, Ryzen 7 7800X3D, GeForce RTX 4070 Ti SUPER, LLVM MinGW Clang 23.1.8, C++20 Release `-O3 -DNDEBUG`. Build `sx_bits_tests`, `sx_bits_bench` and `terrain_storage_bench`. Run the first and third without arguments. Run the second without arguments for CPU only or pass its generated `sx_bits.spv` path in a Vulkan build. Device identification goes to stderr. Timings use the steady clock in µs and report median and nearest-rank p95. Zero-valued sub-tick measurements on the smallest inputs are unresolved. Both repeated runs reused arrays between passes. There was no cold-cache flush, hardware counter collection, arbitrary rotation, general multi-material intersection, shader subgroup comparison or renderer change. The [SpatialLab inventory](../../docs/research/SpatialLab.md) was consulted read-only for the occupancy versus activity distinction. All measurements here are local and the implementation is independent.
