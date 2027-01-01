# Dry Fork · Water travelling over sloping ground

30 December 2026 · WQ3 · [Model](../../examples/dry_fork.cpp) · [Tests](../../tests/dry_fork.cpp) · [Measurements](../dry_fork.cpp) · [Terrain controls](../../games/clearing/README.md#terrain)

**At the end of a 50 s release, 947.917 m³ of the original 1,200 m³ still occupy the wash.** The first cumulative cubic metre crosses the gate after 12.67 s and reaches the outlet after 28.32 s. Closing the gate retains the full charge above it. Reopening the gate at 60 s sends 63.98 m³ downstream during the first second. The collector at the foot of the wash takes until 68.82 s to receive its first cubic metre.

## Support and ownership

[Surveyed sections](fork/geometry.csv) · [Terrain source](../../examples/landscape.cpp)

A 128 m test reach occupies X [820, 904) and Z [928, 1056) m on the existing Dry Fork gravel bed. It crosses the regional tile edge at Z = 1024 m. The trial selects this corridor. Its 32 storage sections use four metres of ground each and extend to the dry banks. They measure the full width using the two accepted triangles per cell. Actual wetted width depends on stage. Exit floor elevations fall from 97.75 to 94.5 m. The gate lies halfway down at Z = 992 m, over a 96.1875 m sill.

- Cut a prism at the common terrain diagonal and clip each half by its own ground plane. [CapacityCurve](../../engine/geometry/reachable.cpp) measures connected storage and inverts the current quantity to a single local water level. Require dry outer edges, a descending bed and a connected pool at all positive sublevels within each section. The trial limits each section to 2.25 m above its downstream minimum. An admission exceeding capacity stays with its source.
- The upstream row beside the gate contains **43.607 m³** and has **11.351 m²** of open exit at one metre over its low point. The adjacent downstream row contains 41.792 m³ when filled to the same *relative* depth. The two levels in this comparison differ by 125 mm. A launch supplies a maximum of 24 m³/s from a finite store at 12 °C. The supply, reach, normal outlet and diversion tank together own 1,200,000 kg and 60,192,000,000 J of sensible heat.
- A closed gate blocks the ordinary section. Opening the branch dedicates X [860, 864) m of that same wet face to a side collector. The remaining width still obeys the gate. The side route has an external receiver and no modeled return pressure or second river bed. Reverse feed supplies the bottom row while closing the outlet there. Stopping the feed or exhausting the supply allows normal discharge again. The upper end reflects motion. Recovery gathers all inventories into the supply, discards axial motion and keeps the control settings.
- Retain the measured curves and face heights. The [host](../../game/terrain/uplands.cpp) protects this hydraulic footprint from ordinary edits. The checkpoint retains controls, clock, accepted rates, the three external balances, every row's liquid and axial momentum and a check over the sampled support. Reconstruction requires the matching terrain. The projection and cumulative measurements own no additional water.

## Transport comparison

This trial reuses the [normal shallow-water flux](../../engine/simulation/water/channel_flux.hpp) from the [earlier moving reach](../../game/terrain/terrain_current.cpp). A row is laterally mixed. Split each inclined face segment at both shorelines. Evaluate the interface flux at two Gauss points per wet span, or once for a flat segment. Accumulate discharge and both axial impulses. The same accepted transfer debits the donor and credits the receiver, including its share of sensible heat. All rates use the state after the inlet and before any inter-row exchange. Arrivals wait until the next tick to travel onward.

At 60 Hz a thin wedge at the downstream lip could otherwise relay a very small arrival too quickly. An early control passed about **0.066 L to the exit after just one second**. The selected rule bounds each row's outgoing mass by the fraction of its four metres traversable in a step at a local wave speed, including velocity, water depth and bed drop. A sub-millilitre precursor stays in its row while backed by upstream liquid. After that backing dries the open face may pass its last parcel. These parcels keep their mass and heat. The model drops their momentum below 1 g. The final trial had zero exit delivery at 1, 5 and 10 s. Arrival figures below use measurable cumulative volumes because a diffusive front still precedes the main wave.

[Eight histories](fork/flow.csv) · In each trial the model advances for 3,600 s. Times are relative to the beginning of the run. Gate arrival counts the first cubic metre crossing in either direction. Exit arrival counts only the normal collector. A zero arrival field in the CSV means the threshold was never reached. Dry level is encoded as −1,000 m.

| Trial | Gate 1 m³, s | Exit 1 m³, s | Final exit m³ | Final diversion m³ | Final reach m³ |
|---|---:|---:|---:|---:|---:|
| Open | 12.67 | 28.32 | 1,200 | 0 | 0 |
| Gate closed | — | — | 0 | 0 | 1,200 |
| Open at 60 s | 60.02 | 68.82 | 1,200 | 0 | 0 |
| Gate closed, branch open | — | — | 0 | 1,200 | 0 |
| Both open | 14.17 | 30.32 | 633.339 | 566.661 | 0 |
| Feed from below | 33.32 | 53.93 | 1,200 | 0 | 0 |
| Stop at 10 s | 12.67 | 28.43 | 240 | 0 | 0 |
| Stop at 10 s, discard momentum each tick | 33.85 | 77.12 | 240 | 0 | 0 |

The short pulses each leave 960 m³ in the supply. At 60 s the pulse retaining velocity had delivered **175.439 m³**, versus **0.144 m³** for the same face and volume calculations starting each tick at zero speed. In the reverse-feed trial 101.389 m³ crossed the gate uphill and returned after the lower outlet reopened. At 60 s the levels were 96.8433 m above and 96.8405 m below the gate. Despite the slightly higher upstream level the rate still pointed uphill at 3.54 m³/s. Retain momentum for this reach. The [immediate two-pool exchange](Lakes_CPU.md) remains useful where adjoining reservoirs have no separate transit storage.

## Verification and limits

The [independent check](../../tests/dry_fork.cpp) integrates each triangle analytically by the wet or dry corner area and mean depth. It also integrates the bank section as wet triangles and trapezoids. Across **4,640** paired levels, the largest absolute volume difference was **2.985 × 10⁻¹³ m³** rounded up. The face areas agreed within 10⁻¹¹ m². A synthetic hydrostatic pool holds its common stage behind the gate for 30 s. The first step after opening reaches the next row while the distant collector stays dry. Further checks exercise closure, diversion, recovery, reverse flow, repeated save and load under switching, changed support signatures and invalid liquid totals.

Across 1,728,000 ticks the largest measured errors in the total account were **1.141 × 10⁻⁸ kg** and **0.000573 J**, rounded up. The open reach drained completely after 241.48 s. The closed pool approached 98.427315 m after one hour. There is no residual redistribution to make the totals agree.

These results exercise scoped inventory, authority and activity checks under F-17, F-18 and F-37 and shaped storage and isolation under S-07 and S-08. They do not establish real river travel times. The model uses a fixed axial projection, one stage per row, a 60 Hz step, hydrostatic pressure and approximate quadratic bed drag. The drag coefficient is 0.024 with a minimum depth of 2 mm. Bed, gate and reservoir reactions can remove momentum. Mechanical work, erosion, heating by dissipation, atmospheric pressure differences, bank overtopping and free channel edits are outside this account. [SpatialLab](../../docs/research/SpatialLab.md) and its read-only water volume note motivated the comparison of stored levels with moving reaches. Only local C++ code and measurements are used.

## Time and memory

[Operation samples](fork/profile.csv) · Windows Release, Ryzen 7 7800X3D. Median and highest per-operation batch means across nine measured samples after a warm-up. The benchmark counts ordinary C++ allocations including vector slack. Memory and calls below are for an entire batch. Timings exclude terrain creation, disk, graphics and game integration. Each prepared reach tracks **19,944 bytes** including the object and reserved curve storage. A checkpoint is **864 bytes**.

| Operation | Batch | Median µs | Max µs | Calls | Peak added bytes |
|---|---:|---:|---:|---:|---:|
| Prepare and destroy | 2 | 1,692.40 | 2,001.00 | 34,988 | 50,112 |
| Save | 256 | 2.077 | 4.652 | 2,816 | 1,536 |
| Restore and destroy | 2 | 1,665.90 | 6,166.80 | 34,988 | 50,112 |
| Dry step | 100,000 | 0.0094 | 0.0153 | 0 | 0 |
| Flowing step | 600 | 22.295 | 24.225 | 0 | 0 |
| Discard momentum | 600 | 22.699 | 23.763 | 0 | 0 |
| Close gate | 600 | 22.453 | 22.715 | 0 | 0 |
| Close gate and divert | 600 | 22.247 | 22.999 | 0 | 0 |

The active timing batches each start from the same state after 30 s of normal feeding. The differences with momentum discarded are small relative to the variation across samples. Even the closed gate run starts with fluid still moving along the downstream reach. Dry owners retain storage and check the rows, with no general sleep scheme here.

[Population samples](fork/scale.csv) · Median microseconds per tick for 60 steps on one thread. Seven measured repetitions after warm-up. The active copies start with 30 s of release. Copies are independent and adjacent, with the active group first. No heap calls during any measured steps.

| Copies | Dry | 10% active | All active | Tracked bytes |
|---:|---:|---:|---:|---:|
| 1 | — | — | 22.78 | 19,944 |
| 10 | 0.093 | 22.76 | 158.29 | 199,440 |
| 100 | 0.967 | 158.33 | 1,593.21 | 1,994,400 |
| 1,000 | 14.79 | 1,704.27 | 15,666.44 | 19,944,000 |

A thousand synchronized moving copies consumed nearly a full 60 Hz frame before rendering or any other simulation. The slowest sample averaged 16.640 ms per tick. These replicas follow identical branches. The study excludes spatial discovery, mixed forcing, distinct geography and interconnection. Measure active row selection and inversion costs before deploying many reaches.

## Reproduce

From a configured Release build. Each benchmark invocation emits CSV on standard output.

```powershell
cmake --build build-engine --target dry_fork_tests dry_fork_bench
.\build-engine\dry_fork_tests.exe
.\build-engine\dry_fork_bench.exe
.\build-engine\dry_fork_bench.exe --geometry
.\build-engine\dry_fork_bench.exe --profile
.\build-engine\dry_fork_bench.exe --scale
```
