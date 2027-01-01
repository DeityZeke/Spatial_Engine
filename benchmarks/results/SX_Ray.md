# SX1 · Which ray queries benefit from shared traversal?

30 December 2026 · [Raw runs](sx1/rays.csv) · [Benchmark](../sx_ray.cpp) · [Trial code](../sx_ray.hpp) · [Correctness checks](../../tests/sx_ray.cpp)

The [code review rerun](Review_SX1.md) checks rounded packet offsets and measures seven fresh constructions in alternating grid order. The original tables below use the earlier single-construction protocol.

**Repeated probes of an immutable sculpted asset benefited from compact, ranked masks.** On the stove their extra build time took roughly 199,000 oblique rays to recover against a direct directory of 16³ blocks. For an occasional pick the simpler directory remains attractive. A much larger gain occurred when sixteen parallel rays shared exactly one aligned column of blocks. That result applies to orthographic probes with a specific layout.

## Reproduction and scope

Build `sx_ray_tests` and `sx_ray_bench` in Release. Run the test, then redirect the benchmark's standard output to CSV. Both link only to `spatial`. The benchmark reads the pinned [stove](../../examples/Cast_iron_stove.mvx) with the [bounded fixture reader](../../game/content/mvx_fixture.hpp). It requires the original source tree at run time. The tests require no asset file.

- AMD Ryzen 7 7800X3D, Windows x64, LLVM-MinGW Clang 23.1.8, C++20 Release. Single CPU thread. One warm batch followed by seven timed batches for each method, in fixed order, with the identical input rays. Report the median batch duration divided by the number of rays. The workload seed is 1234. Scheduling and cache-temperature effects remain possible.
- Each build time is a single sample repeated on that method's CSV rows. It covers construction from decoded cells, independent of file I/O, common shape tables, fixture generation and result buffers. For boxes the input scene already exists. The measured bounds build includes its local index and placement. The packet and scalar ranked paths share one build per workload.
- Timings include coordinate conversion for the moving case, query checks, traversal, shape clipping and writing hits. All answers are compared outside timing on every run. These are CPU queries. Production Vulkan dispatch, frame times, damage overlays, live editing and GPU-oriented plane rounding have different costs.
- `counted_B` sums owned object sizes, vector capacities, hash values and bucket pointer estimates. Node bookkeeping, allocator overhead, stack and external inputs are excluded. `pre_release_B` includes staging structures just before an immutable ranked result releases them. This is a storage estimate, not peak process memory. Zero means uninstrumented on the existing Scene and bounds controls. Their step and candidate counters are also uninstrumented.

## Controls and workloads

The [query contract](../../docs/Spatial_Addressing_and_Query_Contracts.md#4-contact-intersection-and-traversal-semantics) distinguishes point ownership, contact and positive overlap. These trials seek the first **positive-length occupied interval** within the local box and ray segment. Inside starts return zero. Touching only at an endpoint, edge or corner has zero length. A ray parallel to a grid plane belongs to the positive side. Along a cut plane the closed shape inequality applies. A nearer unavailable cell returns unresolved at its entry. A later unavailable cell cannot invalidate a proved earlier interval. Missing cells are empty only for these complete input snapshots. There is no conclusion outside the declared support.

The scene and bounds controls use [existing engine query code](../../engine/spatial/spatial.cpp). Its surface-crossing convention agrees with positive overlap for the supplied box probes starting outside. The other cases use the engine's [native shape planes](../../engine/geometry/cell_shapes.hpp) and the orientation order in [inspection](../../game/presentation/inspection.cpp). The benchmark uses doubles throughout. It retains material, orientation and shape in the hit word. A mask includes the entire possible cell until the exact planes qualify its interval.

| Workload | Input | Rays | Hits |
|---|---|---:|---:|
| Span | 256 isolated unit boxes at the end of a 4,096-cell span | 512 | 138 |
| Placed | Same layout over 128 cells, 16 rays per continuously rotated pose, one unchanged local index | 4,096 | 1,726 |
| Tunnel | Dense 64³ synthetic rock pierced by a cylindrical void with shaped inner cells | 8,192 | 7,762 |
| Stove | 843,241 occupied cells in 497 original chunks, oblique ±Z probes | 8,192 | 3,890 |
| Axis | Same stove, randomly positioned ±Z probes | 8,192 | 3,709 |
| Tile | Same stove, 220 × 240 samples from both directions at local fractions .375 and .625 | 105,600 | 47,078 |

The tile spans the full 256-cell Z range. The placement benchmark precomputes poses and transforms rays into local coordinates during timing. It does not measure refitting many moving bounds. The span keeps its empty middle implicit. Allocating 4,096³ direct cells would obscure this comparison.

## Median nanoseconds per ray

A dash means outside the method's tested scope. The placement and span probes use the existing exhaustive `Scene::first` and `ObstacleField` over `Obstacles`. The MVX-style control reproduces its direct directory of 16³ arrays and skips absent chunks with a hierarchical DDA. The viewer's [interactive pick](../../game/gameplay/yard.cpp) also handles damage and uses different stepping. The ratio here compares the data layout under the common trial semantics.

| Method | Span | Placed | Tunnel | Stove | Axis | Tile |
|---|---:|---:|---:|---:|---:|---:|
| Scene, exhaustive | 1,557 | 1,547 | — | — | — | — |
| Existing bounds hierarchy | 128 | 179 | — | — | — | — |
| Direct array DDA | — | 1,735 | 358 | 827 | 612 | 956 |
| DDA with hashed 4³ leaves | 29,506 | 2,445 | 416 | 1,232 | 1,110 | 1,237 |
| HDDA over hashed 4³ leaves | 17,531 | 1,199 | 319 | 996 | 941 | 922 |
| HDDA over direct 4³ directory | — | 788 | 278 | 454 | 449 | 645 |
| HDDA over direct 16³ directory | — | 463 | 379 | 190 | 137 | 129 |
| Aligned prefix sets | 298 | 446 | 353 | 260 | 220 | 154 |
| Prefix plus local DDA footprint | 290 | 443 | 426 | 267 | 226 | 161 |
| Prefix plus axial stencil | — | — | — | — | 215 | 151 |
| Direct 4³ directory plus axial stencil | — | — | — | — | 437 | 640 |
| Ranked hierarchy | 205 | 314 | 283 | 163 | 130 | 112 |
| Ranked with occupied bounds | 153 | 149 | 292 | 167 | 133 | 107 |
| Ranked, direction-ordered axial stencil | — | — | — | — | 117 | 99 |
| Ranked, 4 × 4 parallel traversal | — | — | — | — | — | 6.21 |

### What the combinations changed

- The prefix sets use aligned 4, 16, 64, 256 and 1,024-cell supports where applicable. Traversal descends only into represented prefixes. The ranked version stores a 64-bit mask and a base index per parent. Counting occupied bits below the selected bit yields its offset among the contiguous children. Only represented children consume records. These immutable nodes are built from the same sparse page inputs.
- The general footprint builds an exact local path by DDA, masks out empty cells and clips the survivors in bit order. Comparing entry parameters preserves the nearest answer in reverse directions. The extra work rarely paid. On the tunnel this tested 19,171 possible cells against 10,267 for ordered traversal. Repeated axial lines can skip footprint construction. Visiting surviving bits in sign order improved the ranked axis trial.
- A separate packet probe follows one aligned 4 × 4 column in ±Z. Each visited leaf supplies four 16-bit slices. Each slice intersects the still-active lanes. A shaped miss leaves the lane live. The packet made 58,354 coarse visits versus 878,053 for the independent ranked queries, and both performed 49,223 candidate tests including 2,145 shape rejections. Every packet is checked for the required origin, offset, alignment, interval and direction. Divergent inputs are rejected. The caller would need independent traversal for other probes. This is scalar word parallelism.
- The [companion comparison guide](../../docs/research/SpatialLab.md) pointed to the read-only sibling's `src/Spatial.Core.Next/Traversal.cs`. Its coarse skip and missing-coverage cases informed the 16³ control and tests. Implementation and measurements are local. No source or dependency was imported.

### End-to-end tradeoffs

| Stove workload | Method | Build ms | Median batch ms | Build plus one batch ms | Counted bytes |
|---|---|---:|---:|---:|---:|
| Oblique | 16³ HDDA | 4.832 | 1.555 | 6.387 | 8,405,336 |
| Oblique | Ranked | 10.197 | 1.334 | 11.531 | 3,645,820 |
| Tile | 16³ HDDA | 4.690 | 13.584 | 18.274 | 8,405,336 |
| Tile | Ranked | 10.397 | 11.786 | 22.183 | 3,645,820 |
| Tile | Packet | 10.397 | 0.656 | 11.053 | 3,645,820 |

For oblique rays the estimated break-even is (10.1973 − 4.8322) ms divided by (189.771 − 162.842) ns/ray. The ranked build held 8,354,588 counted bytes before releasing the staging index. The seven packet batches ranged from 0.646 to 0.694 ms. The direct 16³ tile batches ranged from 13.549 to 13.622 ms. If a client already has a directory, building a second representation has to repay its entire additional cost.

## Verification and decision

The [headless test](../../tests/sx_ray.cpp) uses an independent exhaustive long-double half-space interval clip over every supplied cell. It shares the plane definitions and rotation convention, without using traversal or masks. It checks cell, full material/shape word, missing evidence and entry parameter within 10⁻⁹. The cases include 2,800 seeded rays on 2,501 cells, 8,925 boundary probes, all 360 native shape/orientation pairs, 2,048 aligned packet lanes, rejection of divergent packets, composed moving frames, 4,096-cell spans, negative starts, unknown-before and unknown-behind, invalid inputs, short ranges and simultaneous crossings. No mismatches occurred. Timed runs separately agree with the unit DDA on every query. The two box workloads also agree with direct scene intersection. This supplies bounded F-03 and F-15 evidence, without claiming any-hit or every contact policy.

The DDA recomputes absolute crossing times from integer faces and steps all tied axes together. A rounded entry estimate is corrected by comparing adjacent crossing times. No epsilon is added to the ray. This is a local double-precision trial with origins within 2²⁰ cell units, widths 4 to 4,096 by powers of two and finite parameters. It does not certify arbitrarily ill-conditioned intersections, normals, all-hit lists, nested instance discovery, damaged shape clips, geological charts or shader parity.

**Decision.** Keep bounds queries for sparse extended placements. Retain provider-specific direct directories where build cost and editing matter. A 4³ leaf directory was competitive with ranked traversal in the dense tunnel and cheaper to construct. Reject general footprint construction as the default for individual rays. Keep ranked immutable masks and the parallel column query as trials for repeated sculpted surveys. Before adoption, compare local rebuilds, retained readers and coverage invalidation against the existing editable provider under a concrete client workload. No game, save, collision or GPU path changed in this trial.
