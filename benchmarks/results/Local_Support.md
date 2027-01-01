# M3s · Local support, wake propagation and settling error

27 December 2026, following afc51f4. [Spatial ownership](../../docs/Physics_and_Spatial_Services.md) · [Implementation](../../engine/simulation/motion/local_support.cpp) · [Tests](../../tests/local_support.cpp) · [Harness](../local_support.cpp) · [Original bin](Impact.md#gravity-cost) · [Earlier moving-pair comparisons](Spatial_Discovery.md).

**Removing a base sphere in a packed bin woke nine of 999 remaining spheres.** The median first tick fell from 11.25 ms with eager computation to 0.113 ms with retained dependencies. All sampled positions and velocities matched the eager control. A synchronized disturbance to 10,000 spheres still produced a 59.42 ms worst tick.

## What can sleep

[LocalSupport](../../engine/simulation/motion/local_support.hpp) keeps one pose per moving sphere in a paged [Domains](../../engine/spatial/domains.cpp) snapshot. Its query geometry is a conservative bound. The mechanical state includes radius, density, material, velocity, angular momentum and a common time. The fixed geometry owner supplies the accepted snapshot and its [change journal](../../engine/spatial/changes.hpp). Positive contact impulses identify current load paths. The solver keeps those neighbours and fixed reactions while the solution remains valid. Rebuilding from the physical records must recover the same motion.

1. Look up old and new changed supports against the motion placements. Include moving bodies and the loaded neighbours of removed bodies. Recheck everything on lost history or a change of step or gravity.
2. Follow retained load paths. Qualify fixed planes through the geometry provider. Apply the same frictionless inelastic solve as the [standalone control](../../engine/simulation/motion/rigid_body.cpp).
3. Check trial motion against sleeping neighbours over the full drift. A possible new load can require a larger solve at the same starting time. Do this before publishing any motion.
4. Update the changed placement leaves and the reactions. Advance the common time. A stopping impulse includes deceleration and can exceed the next static reaction. The initial implementation reused this impulse for rest. The eager comparison exposed the mistake. Requalifying after the stop restores the correct resting load.

In [Impact Lab](../../games/clearing/README.md#impact-lab), select **7**. Use **Tab** to pick a column, **K** to release the upper sphere or **X** to withdraw the base, **P** to run and **R** to reset. This demonstration uses two 1/120 s substeps per host tick. The host stages the small rig and reads the poses for display. The benchmark below times the headless module separately.

## One base removed

[Support CSV](2026-12-27-local-support.csv). Begin at the exact settled positions of the 10 × 10 × 10 bin, using one kilogram and one metre diameter per sphere. Qualify once and take ten unchanged steps. Remove the sphere at grid coordinates (5, 0, 5) and advance for 60 steps at 60 Hz. The two packet controls receive the original five planes. The local solver queries five corresponding placed slabs. The controls erase slot 55 and the local solver removes ID 56 inside the first timed step. The separate floor-edit trial below discovers which bodies a change affects.

| Method | Initial setup ms | Idle µs | First µs | Mean µs | P95 µs | Peak µs | First active |
|---|---:|---:|---:|---:|---:|---:|---:|
| Eager | 11.32 | 10903.04 | 11253.4 | 10674.68 | 11248.5 | 12499.1 | 999 |
| Whole packet retained | 10.85 | 117.55 | 11275.1 | 5236.40 | 10991.8 | 11800.7 | 999 |
| Local support | 12.21 | 0.08 | 113.3 | 29.59 | 64.3 | 113.3 | 9 |

The bin starts with 900 loaded sphere pairs. The sides of adjacent columns touch without transmitting weight. Removing one base seeds one neighbour. The remaining eight above it follow through the load path. The other 891 loaded pairs stay valid. The first step has no active impulse island in the local solve because the nine spheres fall together. The eager control groups all 999 on geometric contact and still moves only nine.

Every step compares the body IDs, times, positions, velocities and total fixed reaction against eager recomputation. The maximum aggregate reaction discrepancy was 1.73 × 10⁻¹¹ N·s or less. Nine spheres descend one metre each. All methods account for 88.29 J as 42.38 J of endpoint contact loss and 45.91 J of implicit integration loss.

## Geometry changes and activation bursts

For each independent ten-sphere stack, one placed 3 × 3 m tile supports it. Stack centres are 4 m apart. Lower the selected tiles one metre in a single edit. The host receives the updated placement snapshot and journal. No sphere IDs or stack memberships are supplied to the wake query. Every displaced stack falls and settles within one second.

| Bodies | Tiles lowered | Active on first tick | Edit µs | First µs | Mean µs | P95 µs | Peak µs |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 100 | 1 | 10 | 2.3 | 18.8 | 8.24 | 18.8 | 60.3 |
| 1,000 | 1 | 10 | 1.8 | 20.3 | 8.42 | 22.2 | 62.0 |
| 10,000 | 1 | 10 | 2.9 | 23.8 | 9.29 | 29.2 | 66.6 |
| 10,000 | 10 | 100 | 15.5 | 180.7 | 81.72 | 192.8 | 614.9 |
| 10,000 | 100 | 1,000 | 80.7 | 1589.2 | 913.51 | 1627.8 | 6209.6 |
| 10,000 | 1,000 | 10,000 | 384.3 | 10276.5 | 6812.35 | 11725.9 | 58096.5 |

One edit wakes ten bodies across all three population sizes. The first step inspects 29 returned spatial candidates, including repeat visits. A thousand simultaneous edits wake every body in the same step. The mean across the whole second includes idle ticks. The peak column better describes the cost of synchronized collapse. These are separate stacks. Dense interactions can create different costs.

The eager check exploits translation symmetry. It solves one falling and one stationary column on each tick, then weights their reactions by population. The check compares every body and each base reaction at ticks 1, 30 and 60 and compares total reactions every tick. The position and velocity errors at those samples were zero. The maximum aggregate reaction error was below 3.6 × 10⁻¹⁰ N·s. The code checks the number of changed bases, return to rest and the full energy release of 98.1 J per lowered stack. The check provides an outcome reference only. It supplies no timing for eager computation of 10,000 bodies.

### Other correctness controls

- A three-ball arch transfers load to both footings. Removing its left restraint accelerates the left and upper spheres and changes the right support reaction even though the right sphere remains still. The test checks initial force balance analytically and verifies subsequent motion and aggregate impulse against a full solve.
- A horizontal strike reaches a touching pair on tick 23. The moving sphere starts 3.25 m from the first centre at 6 m/s. A fourth sphere stays at rest. An RBD1 reload on tick 19 discards retained state and reproduces the trajectory.
- A [material assembly](../../engine/materials/transfer.hpp) supplies translated grid and box geometry. Splitting and restoring an intact plate preserves support. Moving the cut plate away drops the stack. Returning it one metre lower before impact catches it again. The test also checks an unrelated placement, retired history, an unavailable page and retry without consuming a step.

## Persistent discovery

[Query CSV](2026-12-27-local-query.csv). A moving swept box crosses a line of unit boxes on 4 m centres. Every 24th query beginning with the first, the next target rises 4 m before the query. The expected result is the specific placement ID at each of 92 positions and an empty result at the other four. All methods passed for 100, 1,000 and 10,000 placements with nearby or permuted IDs. Permutation uses multiplication by 271 modulo the population.

| Search at 10,000 placements | ID order | Mean read µs | Mean edit µs | Mean tick µs | Peak tick µs |
|---|---|---:|---:|---:|---:|
| Complete scan | nearby | 6.493 | 0.05 | 6.541 | 9.5 |
| RegionIndex | nearby | 1.947 | 2987.13 | 126.222 | 3275.0 |
| Median placement tree | nearby | 0.370 | 5325.25 | 222.328 | 5968.0 |
| Paged placements | nearby | 0.301 | 1.95 | 0.433 | 3.7 |
| Complete scan | permuted | 6.529 | 0.05 | 6.586 | 7.5 |
| RegionIndex | permuted | 1.933 | 3168.45 | 134.009 | 3431.1 |
| Median placement tree | permuted | 0.325 | 5968.98 | 249.090 | 6133.9 |
| Paged placements | permuted | 2.817 | 2.15 | 2.969 | 5.3 |

The scan tests exact box supports. [RegionIndex](../../engine/spatial/regions.hpp) uses 8 m leaves followed by item tests. Both it and the median hierarchy are retained between edits and rebuilt on each edit. Paged placements use `Domains::updated` on the changed ID. They reused 39,937 records across four edits in either 10,000-placement case. The ID-based hierarchy took substantially longer to search with spatially scattered IDs. At 100 placements the scan won on total cost. This experiment does not pick a universal index. The [earlier sweep comparison](Spatial_Discovery.md) exercised a different workload where all the participants move.

`query_us` includes the result list, excluding the independent expected-ID check. `edit_us` includes applying the fixture change and index maintenance. `tick_us` averages the combined loop over all 96 probes, including the four edits. This is a spatial trace without a physical clock. At sub-microsecond scales timer overhead and granularity matter.

## Settling and numerical loss

[Drop CSV](2026-12-27-local-drop.csv). Rerun the original 1,000-body synchronized drop with the existing whole-packet rest cache at three physical rates for one simulated second. Gravity is 9.81 m/s². Level k starts at 0.625 + 1.08k metres. The exact perfectly inelastic trajectory follows free fall until its centre reaches 0.5 + k metres. Each lower level has already stopped at that instant. The last analytical contact occurs at 0.41506 s. Recorded rest is the end of the first stationary step qualified for reuse.

| Hz | Wall ms per simulated s | P95 step ms | Peak step ms | Rest s | Max vertical error mm | Endpoint J | Implicit J |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 60 | 106.12 | 11.06 | 18.84 | 0.4500 | 32.70 | 1539.55 | 3218.30 |
| 120 | 155.20 | 7.98 | 18.22 | 0.4333 | 16.69 | 1794.73 | 2963.12 |
| 240 | 256.48 | 5.61 | 18.47 | 0.4250 | 8.43 | 1325.54 | 3432.31 |

The fourfold increase in rate reduced the sampled vertical error from 32.70 to 8.43 mm. Peak tick cost stayed above 18 ms. Maximum sampled floor or vertical neighbour penetration was below 6.3 × 10⁻¹⁴ m. The energy ledger closed within 9 × 10⁻⁹ J and vertical impulse within 5.1 × 10⁻⁷ N·s.

**Smaller steps did not consistently reduce the implicit term.** The formula accumulates half the mass times the squared velocity change on every step, including large velocity corrections at impact. Which part of the drop lands inside a discrete step affects this partition. The perfectly inelastic control also loses the full 4,757.85 J of potential energy. A closed ledger alone cannot establish the physical share of either term. Keep both diagnostics separate from material heating or damage. A useful follow-up is to split the step at analytically known impact times and compare the loss allocation against this same trajectory.

## Protocol and limits

Windows x64, Ryzen 7 7800X3D, LLVM MinGW C++20, CMake Release, one CPU thread. Each mode runs an excluded warm-up then three recorded repetitions in fixed order. Tables show separate medians for each metric. Percentiles use nearest rank within a repetition. Peaks are medians of the per-run maxima unless explicitly labelled worst. No target frame pacing or rendering.

- The support timer includes change discovery, requalification, neighbour checks, constraints, staging and publication. The tile edit timer separately includes the changed floor records, snapshot update and journal append. The packed removal is already inside its tick. Setup includes fixture construction and first qualification. Idle is the mean of ten unchanged calls before intervention. Timing an empty wake set approaches timer resolution.
- Physical readback, check calculations and disk I/O are outside the step. `reads_us` sums all 60 full local reads for the bin and three for each tile trial. In the one-edit 10,000-body trial, three reads cost 2.20 ms together. Consumers requesting every pose every frame can erase much of the local saving.
- The estimated local payload was 362,040 bytes at 1,000 bodies and 3,614,792 bytes at 10,000. It includes the host object, site values, link and motion capacities, moving placement tree and one shared shape per radius. It excludes fixed stock, map node overhead, allocator metadata, staged updates and other temporary storage. The two plane controls report only body vector capacity, excluding the cache. Query `index_B` counts scan or region record storage and any region nodes, or the obstacle field's placement arrays/tree for the two domain methods. It excludes the domain lookup map and shared geometry.
- `first_*` counters describe the first changed solve. `first_active` counts bodies checked, including stationary transmitters. Impulse islands can be zero during free fall. `refitted` counts rebuilt motion placement leaves, `reused` counts records in shared subtrees, both summed over the 60 steps. `changed_bases` applies to the tile trial. A zero in a field unavailable on a control has no measurement meaning.
- This covers bounded, frictionless spheres and fixed rectangular faces. Floor edits occur between accepted steps. Edge contacts, arbitrary meshes, moving fixed supports during a step, rolling friction, composite moving stock and a general world scheduler remain outside the trial.

```powershell
cmake --build build --config Release --target local_support_tests local_support_bench
ctest --test-dir build -R "^local_support$" --output-on-failure
.\build\local_support_bench.exe
.\build\local_support_bench.exe --drop
.\build\local_support_bench.exe --query
```
