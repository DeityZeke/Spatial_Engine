# Code review after SX1

30 December 2026 · Baseline `ff0d109` · [Original SX1 measurements](SX1.md)

An independent review examined survey generation and targeting, regional water, address and ray trials, and shared geometry queries. We reproduced the findings locally. This is a focused review. Other systems such as combustion and mechanics received regression coverage through CTest.

## A sealed panel admitted air

The old triangle test rejected the same point on both sides of a common diagonal. With front corners at (−1, −1, 0) and (−0.1, −0.3, 0), a +Z ray from (−0.55, −0.65, −1) missed the front at 1 m. The isolated panel reported **0.63 m² clear** instead of zero. With the full slab the back face at 1.1 m could hide the error. All 630,000 isolated panel opening calls failed before the fix and all passed afterwards.

[Intersection](../../engine/spatial/spatial.cpp) now computes sides from the shared projected endpoints. It checks plane distance first. No gap tolerance was added. [Foundation](../../tests/foundation.cpp) covers all axes, reversed winding, both directions, adjacent floating-point coordinates, oblique hits, reach and a real 2⁻⁴⁰ m gap. Results apply to these bounded floating-point cases. Degenerate inputs and other compiler contraction modes have no exactness guarantee.

[Panel measurements](review/panel.csv) · [Driver](../panel.cpp). Median ns/call across three runs of seven rotating passes. Each pass times 200,000 queries per ray case and 30,000 complete opening calls, including answer checks. Each entry gives old → new. The diagonal and indexed columns use a short 1.05 m segment. Original times there include missed hits on both triangulated fixtures.

| Geometry | Regular | Oblique | Diagonal | Indexed diagonal | Opening |
|---|---:|---:|---:|---:|---:|
| Box | 28.4 → 27.9 | 31.0 → 31.8 | 28.1 → 27.6 | 35.7 → 35.4 | 214.3 → 222.3 |
| Two triangles | 39.1 → 43.3 | 38.9 → 43.2 | 37.3 → 42.4 | 43.9 → 51.3 | 364.4 → 336.2 |
| Twelve triangles | 86.3 → 82.6 | 100.5 → 91.6 | 85.6 → 82.4 | 96.6 → 98.9 | 496.4 → 498.3 |

The extra cost on an isolated triangle pair is real. An early version without segment rejection took 119 ns on the oblique twelve-triangle case. Rejecting unreachable planes recovered that cost. The box path exits as soon as any axis excludes a crossing.

[256-box controls](review/boxes.csv) use the span and placed workloads from [sx_ray](../sx_ray.cpp). Seven runs of seven fresh builds per method, rotating the original (`spatial`), end-of-loop rejection (`current`) and early exit (`short`). Median ns/ray for span went 1,541 → 1,592 → 1,173 direct and 177 → 185 → 182 indexed. Placed went 1,539 → 1,575 → 1,179 direct and 189 → 191 → 193 indexed. Retain early exit with the small measured indexed cost visible. These are CPU queries. No claim about frame time follows.

## Preserve state across rejection and allocation failure

[Operations](review/lifecycle.csv) · [Driver](../sx_lifecycle.cpp). Medians over seven passes. The driver prints correctness separately from cost. Survey prepares a copper page before each attempt and round-trips the resulting save outside timing. Recovery runs 512 recover/load pairs per pass after 960 simulated seconds. Advancement uses 28,800 caller ticks per pass with a whole-sheet checkpoint oracle. Seed 3701, incised relief.

| Operation | Before | After | Correctness |
|---|---:|---:|---|
| Populate survey | 66.13 ms | 66.16 ms | New pages replace old identities on success |
| Reject incompatible recipe | 40.38 ms | 12.2 µs | 0/7 → 7/7 retained original save and resident copper |
| Recover all water | 2.97 µs | 2.97 µs | Empty pages and full reserve |
| Recover during suspension | 2.96 µs | 0.024 µs | 0/7 → 7/7 preserved checkpoint, refusal close to timer overhead |
| Reload ordinary / held | 33.02 / 32.90 µs | 31.74 / 31.78 µs | Exact round trip |
| Regional tick | 2.026 µs | 1.943 µs | Whole-sheet bytes matched |
| Two half steps per due tick | 3.982 µs | 3.964 µs | Whole-sheet bytes matched |

- [Survey](../../game/terrain/terrain.cpp) checks recipe compatibility before expensive work. It constructs the new landscape against temporary geology before a nonthrowing provider move and page invalidation. [Regression](../../tests/sx_pick.cpp).
- [Recovery](../../examples/watershed.cpp) refuses the whole action while any region is suspended. Explicit load clears a temporary copy independently of that command. Invalid region numbers cannot reach a shift. [Regression](../../tests/watershed.cpp).
- [Injected failures](review/fault.csv) in [advance](../../tests/watershed_allocation.cpp) cover first water and the first new page across a seam. One failure lost 0.0000621 kg and 3.116 J. All four original retries diverged. After admission moved ahead of debits, all seven injected positions retained exact state and retried successfully. Only the optional regional two-step control copies live pages to roll back its intermediate step. Derived scratch capacity can change. The test covers the row frontier and ordinary C++ allocations on this path.

[Three seeds and three water frontiers](review/water.csv) repeated the [water schedule](SX1.md). Mean active row time across 36 phase samples went 5.665 → 5.665 → 5.611 → 5.606 µs/tick for baseline, recovery fix, allocation fix and rerun. All 135 rows retained identical non-timing fields including crossing totals and storage. Within each run the three strategies compare checkpoint bytes. The original SX1 advantage over scatter held in 34 of 36 individual timings and all 12 phase medians.

## Benchmark integrity

- [Picking](review/pick.csv) now compares ordered logical hits, including owner, passage and shaped surface, after timing. Two errors 64 rays apart could cancel under the old rotating XOR. [Tests](../../tests/sx_pick.cpp) cover that pair, owner and plane changes. The harness now writes results into a preallocated buffer. Across three runs per side the mean of all nine views went 6.496 → 6.460 µs direct and 2.582 → 2.542 µs with reuse. The resident copper median rose 132 → 143 ns including storage. The gameplay picker itself is unchanged.
- [Ray packets](review/ray.csv) reject a start just below 1 when adding lane offsets rounds into a different owner. Given equal integer offsets and aligned positive bases, floating-point spacing below the far boundary is at least that below each earlier integer. Checking the furthest sum on each axis suffices. Checking both owners on every lane cost 6.59 ns/ray versus the initial 6.26. With seven fresh builds on both sides, the original traversal measured 6.32 and the final check 6.29. [Boundary tests](../../tests/sx_ray.cpp) exercise both axes.
- [Ray driver](../sx_ray.cpp) rebuilds each grid every pass and reverses grid order on odd passes. Each construction gets a warm batch and a measured batch. Packed scalar and packet still share a build. The full driver took about 12.8 s versus 6.5 s. All 434 non-timing rows matched. The archived rows isolate affected methods. The final seven oblique stove pairs imply break-even estimates of 199k–271k rays, median 234k. In a separate run the ranked method lost two query batches outright. **Keep this a workload experiment.** The historical 199k estimate is unsuitable as a switching rule.
- [Sorted address trial](review/address.csv) now forms inclusive high corners in unsigned rank space. The old signed addition trapped on width 64 in an isolated Clang signed-overflow trap check. The new full-root count covers both signed extremes and width 65 throws. Mean ns/query including both initial and updated queries was 82.79 → 84.79 for 192-bit Morton and 90.56 → 89.01 for bounded 63-bit Morton. Six alternating runs, samples 1, 4 and 6 baseline. All 54 non-timing rows matched, including unchanged radix controls. The archive retains the affected Morton rows.

## Reproduction and limits

Windows x64 Release, LLVM-MinGW Clang 23.1.8, Ryzen 7 7800X3D. Timings are local, with scheduling noise. Use the [project toolchain](../../README.md#build-and-play). Build `panel_bench`, `sx_lifecycle_bench`, `sx_pick_bench`, `sx_address_bench`, `sx_ray_bench` and `sx_evidence_bench` explicitly. Run the lifecycle driver with `survey`, `water` and `advance`, address with `index`, evidence with `water`, the other three without arguments. Run [regression tests](../../tests/README.md#post-sx1-regression-checks) and the complete suite. No save version or default provider changed.

Baseline executables were retained before edits. New drivers and injected-failure tests can be compiled against the baseline. The advancement comparison starts immediately before the sweep fix, after the independent recovery check. Driver failures on the broken cases are expected. In the CSVs, `initial` and `before` mark old runs, `step1` and `step2` intermediate builds, `after`, `end` and `closed` reruns. For rays, `matched` uses the old spatial and packet code with the revised sampling protocol, `matchedafter` and `end` precede the box early exit and `closed` is final. Original SX1 records remain intact.

Played both Vulkan clients at 1920 × 1080. Opened and closed the cabin door and window, blocked the flue, moved, lit and dug the copper vein, replaced it, visited the mountain and cave, filled Reed Hollow, saved, cut and repaired the pass, recovered all water and reloaded. Both clients showed 936 m³ before recovery, zero afterwards and 624 m³ after load. Fresh saves and earlier WQ6 saves passed independent replay. Suspension and allocation faults were exercised in headless tests.
