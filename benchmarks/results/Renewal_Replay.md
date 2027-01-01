# Atmospheric work along the Crown route

31 December 2026 · STEP-01 through STEP-07 · [Replay](../../tests/renewal_replay.cpp) · [Survey](Crown_Water.md)

**At minute 60, local execution processed 672 gas donors per tick against 1,852 in the full scan. It retained 153,624 more bytes and still published all 1,852 gas records.** Fewer simultaneous renewals also left the worst measured tick slightly slower in both archived runs.

The [air service](../../engine/simulation/heat/combustion_air.cpp) ran headlessly on a fresh seed 3701 through both geometry providers and on both captured terrain archives. Each terrain checkpoint round-tripped unchanged. The route used the horizontal distance from the Crown pass to the first Dry Fork bed, 406.886 m. The village used the gate row as its origin. The other trials used prescribed local layouts, inputs and air volumes alongside those surveys. Terrain relief, live weather and client saves of these atmospheric experiments are outside the comparison.

Windows LLVM MinGW Release, one timed run per archive, grid then mesh. Times include the solver call and any cabin rebinding in that tick. Separate controls ran serially with alternating order where noted in the code. Audits, setup and output are outside the timers. Costs vary with host load. The checks use physical observations and work counters without any time threshold.

## STEP-01 · Long history

At 20 Hz a weak burner visited 20 stations, moving every three seconds. Each minute translated the route by one metre in a 59-row cycle. Minute 60 revisited the original row. A fixed second fire burned for the first and last three seconds of every minute. Each 1,200-tick block reconciled energy, soot and oxygen debits against combustion and exports. Final inventories and gas record counts matched exactly across execution modes.

| Minute | Hot / cold gas records | Outside pressure regions | Oxygen records | Record bytes | Live bytes scan / local | Mean gas donors scan / local |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 8 / 396 | 20 | 404 | 19,392 | 214,592 / 243,160 | 304.50 / 294.02 |
| 60 | 53 / 1,799 | 1,180 | 1,852 | 88,896 | 794,624 / 948,248 | 1,852 / 672 |

Hot means an absolute departure above 0.05 K. The [allocation meter](../allocation_meter.hpp) counts ordinary live C++ allocation requests above the starting level, including indexes and scratch capacity. The record column counts occupied entry payload. Grid mean tick costs went from 30.12 / 25.25 µs to 110.64 / 85.48 µs. Mesh costs went from 29.65 / 24.76 to 112.92 / 85.01 µs. Both published an average of 304.84 gas and as many oxygen records per tick in minute one, then 1,852 each in minute 60.

## STEP-02 · Growth and selective publication

A vented chamber and 256 weak deposits filled 1,208 gas records. Each method ran 160 growth ticks and 160 steady ticks. Burner fuel, gas and oxygen inventories, record counts and stored lining heat matched every tick. The table gives grid / mesh means in µs. Bind combines gas and oxygen routing. Copy measures the lining film copy. Publication combines gas and oxygen.

| Phase and method | Gas writes per tick | Bind | Copy | Publication | Whole tick |
|---|---:|---:|---:|---:|---:|
| Growth, scan | 929.81 | 0 / 0 | 14.73 / 12.64 | 8.36 / 7.38 | 243.61 / 222.69 |
| Growth, selective | 729.81 | 4.90 / 4.92 | 14.64 / 12.75 | 6.19 / 5.82 | 234.20 / 216.44 |
| Growth, shared fractions | 729.81 | 4.84 / 4.77 | 14.62 / 12.75 | 6.50 / 5.73 | 230.77 / 211.76 |
| Steady, scan | 1,208 | 0 / 0 | 14.94 / 17.14 | 6.75 / 7.72 | 204.13 / 232.69 |
| Steady, selective | 952 | 0.05 / 0.05 | 15.00 / 17.18 | 3.04 / 3.71 | 172.65 / 198.42 |
| Steady, shared fractions | 952 | 0.05 / 0.04 | 14.89 / 17.03 | 2.99 / 3.61 | 173.35 / 198.25 |

Shared transport replayed 285,986 face fractions during growth and 405,120 while steady. Its steady cost was close to selective alone.

## STEP-03 · Renewal after a local edit

Twenty-four separated sites cooled together for 100 ticks with a fresh burner added before tick 43. The first two ticks are excluded from peak statistics. Every step checked the independent combustion and export totals. The maximum sampled temperature error after the edit used three heights per site against indexed execution.

| Schedule | Peak concurrent renewals | Holds | Invalidations | Worst tick grid / mesh, µs | Maximum error K |
|---|---:|---:|---:|---:|---:|
| Together | 24 | 2,013 | 1 | 1,119 / 1,144 | 0.00001974 |
| Distributed | 3 | 2,007 | 1 | 1,134 / 1,151 | 0.00002146 |
| Indexed | 0 | 0 | 0 | 1,349 / 1,442 | baseline |

## STEP-04 and STEP-05 · Route repair and interrupted holds

The [village](../../game/gameplay/village.cpp) supplied 20 lot positions. A nearby extra deposit and a bridge added after 24 ticks joined the first pair. Incremental repair retained 19 boxes and probed 336 route tiles against 3,072 for the rebuild. It built one new oxygen adjacency row with reciprocal updates against 3,025 rebuilt rows. Gas and oxygen probes around the bridge, total inventories, exports and fuel matched over 64 ticks including wind reversal. The local box used lot positions only.

On tick 19 the named experimental profile held 144 deferred tiles. Adding a burner and immediately saving pressure history produced 6,772 bytes. The live and restored histories matched eager settlement at all 2,048 cell centres for gas and oxygen, before and after the next tick. The live tick invalidated one hold, settled 144 tiles and burned fresh fuel. Repeated observation preserved checkpoint bytes. The explicit sparse experiment settled two tiles after its own edit and matched the sparse eager control. Only named profiles support checkpointing, so the sparse trial covers live settlement only.

## STEP-06 · One hundred forty-four burners

The same burners occupied a 12 by 12 array at 7 m spacing for six ticks and then moved to 2 m spacing for six ticks. Each phase disabled one burner before tick three. Inventory, fuel, pressure work accounting, gas, oxygen and three face fluxes at each current burner agreed with independent projections.

| Phase | Solves shared / independent, tick 2 | Tick 4 | Peak grid, ms | Peak mesh, ms |
|---|---:|---:|---:|---:|
| Separated | 1 / 144 | 2 / 144 | 4.77 / 7.61 | 3.20 / 6.28 |
| Clustered | 1 / 1 | 1 / 1 | 8.11 / 14.67 | 5.97 / 14.06 |

The cluster used one connected direct solve. The old 144 regions retained cooling histories, giving 145 total regions. Whole-phase peaks include relocation effects on the following solver steps. The comparison uses the expanded region budget and two modes of the same pressure solver.

## STEP-07 · A cabin and six remote sites

The [640-tick script](../../tests/shelter_fixture.hpp) built, opened, capped, breached, repaired and removed the chamber and reversed the wind. Mixed probes matched the isolated cabin and the isolated six-site group every tick, including gas, oxygen, three face fluxes and cabin lining heat. The six cabin temperature probes also matched the named reference. The local profile preserved the remote group's 2,060 holds and 629 shared projections. Global invalidation retained 324 and 34.

| Profile | Mean grid / mesh, µs | Worst structure edit grid / mesh, µs |
|---|---:|---:|
| Local mixed | 522.91 / 488.94 | 1,935 / 1,296 |
| Cabin alone | 211.62 / 197.12 | 861 / 868 |
| Remote group | 290.05 / 272.40 | — |
| Named reference | 820.60 / 772.84 | 4,112 / 4,183 |
| Global invalidation control | 663.63 / 617.05 | 3,569 / 3,423 |

The global control measures the cost of losing local reuse when geometry changes. No direct pressure correction failed, leaving the cost of a numerical fallback unmeasured. Measurements cover one bounded script and sampled fields.

## Reproduction

The ordinary test runs one minute of STEP-01 and all other controls. The optional hour mode runs STEP-01 alone. Both modes passed on both generated providers and archived files.

```powershell
cmake --build build-sp-replay --target renewal_replay_tests
ctest --test-dir build-sp-replay -R '^renewal_replay$' --output-on-failure
& .\build-sp-replay\renewal_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
& .\build-sp-replay\renewal_replay_tests.exe --hour
& .\build-sp-replay\renewal_replay_tests.exe --hour build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
