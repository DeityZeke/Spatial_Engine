# W6b · Dynamic open channels and backwater

27 December 2026, following 639fdb8. [Solver](../../engine/simulation/water/channel.cpp) · [API](../../engine/simulation/water/channel.hpp) · [Reach recipe](../../examples/reach.cpp) · [Tests](../../tests/channel.cpp) · [Benchmark](../channel.cpp) · [CSV](2026-12-27-channel.csv) · [W6a comparison](Natural_Water.md).

**A current can continue towards a higher surface before reversing.** In a closed 36 m flume the pulse normally reflects from the far wall. Shutting a gate at 27 m brought the return flow at the 19 m gauge forward from 11.17 to 7.37 s. The upstream crest rose from 2.17 to 2.61 m. Adding cold water downstream also sent water back upstream without touching the gate.

## Try it

Launch [Microvoxel](../../games/microvoxel/README.md) or [Traditional 3D](../../games/traditional_3d/README.md) and press **6** for the flume. It starts at 2 s, with the surge moving to the right. Press **D** immediately and **F** for diagnostics. Use **2** for a side view or **4** to watch the gate. The gate gauge reports the signed difference in hydrostatic loads between the two sides. Impact and actuator loads are outside that reading.

| Simulated time | Flow at 19 m | Observation with gate closed at 2 s |
|---:|---:|---|
| 4 s | +3.55 m³/s | Pulse moving towards the gate |
| 6 s | +1.91 m³/s | Local surface rises towards the gate, which carries +18.63 kN |
| 9 s | −2.02 m³/s | Reflected flow travels towards the inlet |

Those samples come from a repeat of the [playable recipe](../../examples/reach.cpp) using the headless solver. A later key press can change the result. **A** adds 8 m³ at 40 °C across the first 4 m. **B** adds 8 m³ at 4 °C across the last 4 m. These are external additions at rest. The lab refuses a pulse that would push any receiving depth above 2.75 m. **R** removes up to 2 m³ per section over the last 4 m, with its share of momentum and heat. **F5 / F9** save and restore in motion. **6** starts a fresh valley. The channel and valley are separate experiments.

## Motion and storage

[OpenChannel](../../engine/simulation/water/channel.hpp) queries the bed at section centres through the shared domain geometry. A horizontal rigid frame selects the axis of the reach. Section length, constant width and the one gate are inputs. The banks and two ends reflect flow. The [fixture](../../examples/reach.cpp) uses one aligned slab, 36 one-metre sections and 2 m width. The bed elevation is 1 m. Initially the first four sections have 2.25 m of water at 30 °C, the others 0.75 m at 12 °C. All start at rest.

- Each section owns one [Liquid](../../engine/simulation/water/water.hpp) and signed longitudinal momentum in kg·m/s. Velocity is momentum divided by mass. Depth follows from the section footprint and constant density of 1,000 kg/m³. Discharge is the accepted mean volume per second crossing its right face during the last step. A changed gate clears the reading at its face. Water in transit already resides in the sections.
- At an interface reconstruct both depths above the higher bed, then use a first-order local Lax–Friedrichs flux for depth and momentum. The wave bound is the larger of `|u| + sqrt(g h)` on either side. Subtract each side's reconstructed hydrostatic term to preserve a still lake over a step. Reflect at impermeable faces. A partially open gate combines the two fluxes by open width. The hydrostatic gauge alone reads `ρ g (blocked width) (hLeft² − hRight²) / 2`.
- Each 1/60 s tick substeps at a maximum Courant number of 0.45. Compute transfers from the old section state, withdraw from the old donor and pass its sensible heat to the receiver. No received stock can leave again until the next substep. Publish the full accepted tick together. A certified still state can skip further unchanged calculations. Active reaches scan every section.
- CHN1 saves the frame, layout, bed, time, gate, liquid, momentum, discharge and external inventory totals. Restore checks these against the supplied bed, valid section limits, balances and checksum. RCH1 identifies the playable layout. Resuming a moving state preserves its direction. The rest flag can be derived again.

## Controls and results

Each run uses a closed 2 m wide flume. The gauge uses the section at index `length/2`, with discharge measured at its right edge. Arrival is the first local rise above 1 cm. Reversal requires flow below −0.05 m³/s after a reading above +0.05 m³/s. Crest is the highest measured elevation just before the gate location at three quarters of the length. All times count from the initial fill. The first heat signal in the 36 m flat case exceeded 12.01 °C at 3.48 s, after the surface signal. Numerical mixing affects this threshold.

| Trial | Arrival s | Reversal s | Peak forward m³/s | Peak reverse m³/s | Crest m |
|---|---:|---:|---:|---:|---:|
| W6a flat | 0 | — | 0 | 0 | 1.917 |
| W6b flat | 2.32 | 11.17 | 3.58 | −2.09 | 2.166 |
| W6b length 72 m | 6.38 | 24.57 | 2.61 | −1.45 | 2.051 |
| W6a descending grade | 1.80 | — | 0.42 | 0 | 1.906 |
| W6b descending grade | 2.25 | 10.57 | 3.73 | −2.29 | 2.173 |
| W6b closed gate | 2.32 | 7.37 | 3.58 | −2.02 | 2.613 |
| W6b quarter open | 2.32 | 7.65 | 3.58 | −1.35 | 2.492 |
| W6b raised tailwater | 2.32 | 7.47 | 3.58 | −2.08 | 2.586 |

The grade descends 1/128 m per metre while keeping the initial surfaces unchanged. The gate changes at 2 s. The tailwater case adds 8 m³ at 4 s with the gate left open. W6a merges a flat reach into one terrace immediately, with no internal face flow to measure. On a grade W6a uses separate terraces. The two methods have different physical assumptions and neither is ground truth.

- In the small-amplitude test a 0.1 mm rise over the first 4 m of a 1 m deep lake splits into two disturbances. The closed left end reflects one. At 8 s their combined excess-volume centroid was within 2 cm of the linear prediction `8 sqrt(9.81)` m at 1, 0.5, 0.25 and 0.125 m spacing. Other tests cover isolated currents of both signs at equal head, a stepped lake at rest, a dry front, a gate, a rotated frame and rejected geometry.
- An early implementation left momentum unchanged in a single wet section between two higher dry steps. The reconstructed flow area was zero and both steps missed the incoming current. Dry crests now give a reflecting wall reaction. The [regression test](../../tests/channel.cpp) checks that the current loses momentum without moving liquid through either bank.
- Maximum absolute balance errors across the CSV were 1.02 × 10⁻¹⁰ kg, 5.73 × 10⁻⁶ J of sensible heat and 5.41 × 10⁻¹¹ N·s between each step's momentum change and summed impulses. The impulse check is internal. The numerical flux dissipates mechanical energy. Gravitational plus kinetic energy in the flat trial fell from 1,022.69 to 957.28 kJ over 20 s. This loss does not credit heat, wear or machinery. Adding water supplies gravitational energy externally.
- The tests restore moving water during the reflection, compare the continued state byte for byte, exercise 6,000 ticks with repeated fills, drains and gate edits, and reject mismatched geometry or dry stock carrying momentum. The benchmark also restores each final state.

## Cost

Windows x64, Ryzen 7 7800X3D, LLVM MinGW C++20, single-threaded Release (`-O3 -DNDEBUG`). The recorded executable used the same flags and linked the existing Release libraries directly. The CMake target reproduced all 42 recorded rows outside timing fields. Run from the project root.

```powershell
cmake --build build --config Release --target channel_tests channel_bench
ctest --test-dir build -R "^channel$" --output-on-failure
.\build\channel_bench.exe
```

One warm-up then three measured repeats in fixed order. One solver call per host step, 60 Hz, unpaced. Each run lasts 20 simulated seconds except 72 m at 40 s and 360 m at 5 s. Setup includes bed queries, layout and initial fill after constructing the terrain owner. Step timing includes scratch allocations, transport, motion and publication. Keys, diagnostics, benchmark checks, saves and rendering are excluded. Table entries use medians of per-repeat metrics except worst, which includes all repeats. Retained bytes count the owner and vector capacities, excluding transient staging, geometry and allocator overhead.

| Trial | Setup µs | Mean step µs | p95 µs | Worst µs | Retained B |
|---|---:|---:|---:|---:|---:|
| W6a flat | 10.7 | 0.025 | 0.1 | 0.2 | 496 |
| W6a grade | 12.2 | 2.305 | 2.5 | 13.3 | 4,656 |
| W6b still | 4.5 | 0.026 | 0.1 | 1.8 | 1,640 |
| W6b flat | 4.5 | 1.534 | 1.7 | 3.8 | 1,640 |
| W6b grade | 4.7 | 1.594 | 1.6 | 108.1 | 1,640 |
| W6b closed gate | 4.8 | 1.507 | 1.6 | 3.7 | 1,640 |
| W6b quarter open | 4.5 | 1.515 | 1.6 | 3.9 | 1,640 |
| W6b raised tailwater | 4.4 | 1.516 | 1.6 | 4.7 | 1,640 |
| W6b length 72 m | 9.6 | 3.124 | 3.7 | 110.8 | 3,080 |
| W6b length 360 m | 55.4 | 12.097 | 15.8 | 49.1 | 14,600 |

Timer resolution dominates idle measurements. Two workloads recorded ticks above 100 µs. Their cause was not isolated. The CSV uses −1 for unreached timing thresholds and omitted W6a heat arrival. Mechanical energy and impulse errors are unmeasured for W6a and occupy zero fields. The control uses two 1 m squares across the width. W6b uses one full section.

**Limits.** The flume assumes hydrostatic pressure, impermeable tall banks, instantaneous mixing inside each section, no explicit bed friction and a fixed bed with one sampled height per section. It cannot resolve jets, lateral flow, overtopping or displaced solids. A useful next test would let this reach exchange signed batches with a finite receiving basin and compare rising tailwater against a longer resolved channel. Keep the existing terrace and isolated channel controls.
