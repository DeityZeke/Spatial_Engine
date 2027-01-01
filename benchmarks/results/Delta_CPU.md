# Dry Fork · A connected side channel and an editable spill crest

30 December 2026 · WQ4 · [Generated bed](../../examples/landscape.cpp) · [Reach](../../examples/dry_fork.cpp) · [Junction and basins](../../examples/delta.cpp) · [Independent checks](../../tests/delta.cpp) · [Workloads](../delta.cpp) · [WQ3 control](Fork_CPU.md)

**With the main gate closed, a pulse reached the receiving bowl after 40.20 seconds.** A cubic metre crossed the natural bank at 176.08 s. Lowering the bank 0.5 m at 120 s brought that crossing forward to 126.00 s. At 180 s the plain held **19.584 m³ with the cut and 1.237 m³ without it**. These are cumulative one-cubic-metre arrivals. Small diffuse fronts can arrive sooner.

## What owns the water

[Recorded histories](delta/flow.csv) · Windows Release · 60 Hz · 1,200 m³ finite supply at 12 °C · 24 m³/s maximum upper or lower feed.

The eastern recipe adds a graded side wash through an elbow of Dry Fork. The upper end of the 128 m main reach, its downstream outlet, the main gate and the reverse feed retain their earlier functions. The new version reshapes the side bank and moves the diversion intake from a strip of the downstream gate to a separate face along the bank. The change in geometry means that comparison with the earlier side collector also changes inlet resistance.

| Owner | Ground and interface |
|---|---|
| Main reach | 32 four-metre sections. Two adjoining sections end at X = 876 m along the branch entrance. Each contributes one four-metre face. |
| East branch | 16 four-metre sections over X [876, 940) m and Z [984, 992) m. The low stations descend from 96.375 to 95.375 m. Both side banks stay above the 98.75 m storage ceiling. |
| Receiving bowl | X [940, 968) m and Z [968, 1008) m. Bottom at 94.875 m. Water can flow back through the channel mouth, subject to the 95.375 m threshold. |
| Floodplain pocket | X [968, 1000) m over the same Z interval. Low shelf at 95.125 m. The divide between pools has a single low station at X = 968 m, Z = 988 m. |
| External accounts | Water starts in the finite supply. The existing main outlet collects water in an external inventory. Recovery gathers all water and removes its motion, retaining the switch and bank settings. |

The scenario selects a candidate corridor. Its [measuring code](../../examples/wash_detail.hpp) clips free prisms over the actual pair of station triangles per ground cell. [CapacityCurve](../../engine/geometry/reachable.cpp) checks connectivity throughout filling. A descending low line, dry outer banks, joint endpoints and the single usable pass are required. Changed support or a different base recipe invalidates the record. There is no general river-network discovery yet. Pressure is equal above all free surfaces.

Each channel retains a longitudinal momentum per section. [Shallow face flux](../../engine/simulation/water/channel_flux.hpp) is integrated along wet spans. Main-to-branch water turns through 90 degrees. Mixing dissipates the incoming transverse component. At a split, compute the demands from one set of pre-transfer levels and speeds. Each proposal receives its proportional share of the donor's available water and the receiver's free capacity, taking the lesser admissible transfer. Received water cannot leave until the next sweep. The two settled pools use [SpaceFlow](../../engine/simulation/water/space_flow.cpp) over the wet part of the saddle. Direction follows their heads.

The exposed side total in the older client interface sums the 18 new parcels. The checkpoint stores each of those parcels once. The audit reads all 50 actual parcels and both external inventories. The balance includes mass and sensible heat. Dissipative mixing, bed drag, reflected wall forces, flow limiting, feed and recovery preclude a mechanical energy or vector momentum conservation claim.

## Travel, backpressure and recession

| Scenario | First m³ enters arm, s | First m³ into bowl, s | First m³ onto plain, s | Plain at 600 s, m³ |
|---|---:|---:|---:|---:|
| Both outlets open | 27.52 | 55.27 | — | 0 |
| Gate closed, branch open | 20.95 | 40.20 | 176.08 | 195.642 |
| Same, two 120 Hz sweeps per 60 Hz step | 20.93 | 40.17 | 176.08 | 195.644 |
| Same, discard axial momentum each tick | 73.47 | 179.80 | — | 0 |
| Lower bank at 120 s, restore at 180 s | 20.95 | 40.20 | 126.00 | 203.404 |

- **Split.** With both paths open, 13.187 m³ reached the bowl and 1,186.813 m³ reached the external outlet by 600 s. Forcing the branch closed delivered all 1,200 m³ downstream. Closing both paths held the full supply in the main reach.
- **Diversion.** After an hour with the main gate closed, 14.619 m³ remained in the main reach, 14.644 m³ in the arm, 636.073 m³ in the bowl and 534.664 m³ in the floodplain. The bowl and plain differed in level by less than 0.005 mm. A small forward flux remained.
- **Bank.** The low station drops from 95.6875 to 95.1875 m. Six incident triangles each lose 8 m² × 0.5 m / 3 of soil, 8 m³ in total. The two affected capacities, aperture and finite material receipt are staged together. Reject a wrong base, duplicate cut or insufficient replacement space. Recompute each stage at its existing mass on repair. The spill rate was +0.508 m³/s just before repair and +0.053 m³/s one second later. The 19.584 m³ already across the bank stayed on that side at the instant of repair.
- **Backwater.** Start empty with both paths open and the crest lowered. Transfer the entire reserve directly into the bowl with two **U** strokes. After 40 s water flowed from the arm into the main channel at 0.294 m³/s and into the plain at 2.816 m³/s. Eventually 17.100 m³ reached the main outlet.
- **Recession.** In a separate headless trial, withdraw 600 m³ from the bowl into the finite reserve at 240 s. The floodplain returned 170.531 m³ across the same saddle by 600 s. This intervention tests return pressure independently of the client's **Y** control, which pumps directly from the floodplain.

## Accuracy and failure checks

The [test](../../tests/delta.cpp) independently integrates the wet part of each ground triangle using sorted heights. It checks 73 levels for each of 50 sections and pools in both bank states. The largest measured disagreement in 7,300 comparisons was 1.82 × 10⁻¹² m³ rounded up. Other checks exercise signed per-owner transfer, stored mass and sensible heat, exhausted supply, conservative wet repair, restart during reverse flow, earlier-format refusal, a mismatched bed, corrupt records and the two time resolutions.

Across nine histories covering **684,000 outer steps**, peak absolute errors stayed below **1.40 × 10⁻⁷ kg** and **0.00254 J**. The largest recorded channel speed was under 3.48 m/s. In the CSV, zero in an arrival field means the threshold has yet to be reached. A dry level reads −1000. The primed bowl control can show forward receipts later even though it started full of supplied water.

A development pass left about 14 mL in the main reach after ten minutes. A donor had retained 1.47 × 10⁻³⁹ kg at zero resolvable depth after multiplying an outgoing demand by a rounded limiting factor. That trace held back the following rows. A lone exhausted outlet now takes the precise remaining mass, and a thin front only waits for a wet upstream section with positive depth. The open-channel test requires complete drainage within five minutes. No end-of-test transfer clears the error.

## Costs and population

[Operation samples](delta/profile.csv) · [Replica samples](delta/scale.csv) · Ryzen 7 7800X3D · single thread. Seven measured batches per operation after warm-up. Samples include a small result check. The live case advances from 90 to 100 s with the side route flowing. The local participant record occupies 1,288 bytes. The instrumented fixture reported 26,824 B for the profiled owner including retained curve capacity. This excludes the landscape, temporary graph work, renderer, allocator overhead and surrounding application.

| Operation | Median µs | Maximum batch mean µs |
|---|---:|---:|
| Measure main, arm and pools | 4,246.25 | 4,426.15 |
| Restore including support checks | 4,181.80 | 4,248.50 |
| Toggle bank and qualify both pools | 2,189.88 | 2,462.88 |
| Checkpoint | 2.876 | 3.167 |
| Dry tick | 0.018 | 0.0183 |
| Live tick | 22.474 | 22.750 |

| Independent copies | Dry µs/tick | 10% active µs/tick | All active µs/tick |
|---|---:|---:|---:|
| 1 | — | — | 22.19 |
| 10 | 0.178 | 22.36 | 155.85 |
| 100 | 1.89 | 157.83 | 1,486.80 |
| 1,000 | 23.97 | 1,536.78 | 15,089.68 |

Replica medians cover five batches. Copy construction trims spare curve capacity to 25,536 B per copy. The snapshots share a starting phase. They advance in isolation and the measured tick count varies with the number active. The tenfold active-density contrast motivates measuring mixed starts and sparse scheduling before scaling to an interconnected catchment. Qualifying and allocating a participant for every potential stream would cost considerably more than this trial establishes.

## Reproduce

Run in a configured Release build.

```powershell
cmake --build build-engine --target delta_tests dry_fork_tests delta_bench
.\build-engine\dry_fork_tests.exe
.\build-engine\delta_tests.exe
.\build-engine\delta_bench.exe
.\build-engine\delta_bench.exe --profile
.\build-engine\delta_bench.exe --scale
```
