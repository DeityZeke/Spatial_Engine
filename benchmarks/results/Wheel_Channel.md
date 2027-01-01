# W5e · Water in transit and delayed gate feedback

27 December 2026 · following c4bb0dc · [Play](../../games/clearing/README.md#waterwheel-lab) · [Histories](2026-12-27-w5e-race.csv) · [Population](2026-12-27-w5e-population.csv) · [Harness](../waterwheel.cpp)

**With a 0.75 s channel the loaded wheel gained another 35.19 J from the jet after the gate shut.** In the linked trial a delay alone turned a steady partial opening into repeated closures. There is no scripted cycle.

![Closed gate with 21.04 L still travelling and 41.7 L/s at the wheel](../../games/clearing/wheel-channel.png)

## Cutting the supply

Use the [W5c fixture](Waterwheel.md#setup) with a 9 Nm load. Command closure at 2 s. At 240 Hz, the first sample fully closed was 2.271 s. Count only arrivals in intervals that **began and ended** closed. The last sample containing any arrival includes the final partial pulse.

| Transit | Peak in flight | Last arrival | Arrived after closure | Jet work after closure |
|---:|---:|---:|---:|---:|
| 0 s | 0 L | 2.271 s | 0 L | 0 J |
| 0.25 s | 11.10 L | 2.521 s | 6.31 L | 8.27 J |
| 0.75 s | 32.88 L | 3.021 s | 26.68 L | 35.19 J |
| 1.50 s | 64.51 L | 3.771 s | 58.28 L | 81.67 J |

All four released 92.058 kg and delivered 128.956 J to the load by 24 s. Delaying the independent wheel shifted its input in time. The shaft can also deliver rotational energy after the jet ends. At 960 Hz the 0.75 s result was 26.77 L and 35.30 J. The closed sample moved earlier to 2.269 s.

## Feedback

Start with the gate closed and a 32 kg weight pulling it open in trial 6. Compare motion from 2 to 6 s at 240 Hz. Travel sums unsigned blade movement. The closure count includes the full first six seconds.

| Transit | Lift range | Travel | Closures | Water received by 6 s |
|---:|---:|---:|---:|---:|
| 0 s | 56.33–56.33 mm | 0 mm | 0 | 94.62 L |
| 0.25 s | 0–140 mm | 549.40 mm | 3 | 108.00 L |
| 0.75 s | 0–140 mm | 341.99 mm | 2 | 106.33 L |
| 1.50 s | 0–140 mm | 280.00 mm | 1 | 84.87 L |

With delay the weight lifts the gate before the first strong closing torque arrives. The gate can hit its lower stop while the stream is still pushing. The subsequent gap in the stream lets the weight lift it again. The head falls as the finite tanks equalize. With a balanced 20 kg weight in trial 8 the gate stayed shut after one closure. Total eventual transfer rose from 13.84 L without delay to 45.41 L at 0.75 s.

The alternate 960 Hz run matched all four six-second closure counts. **Late contacts are sensitive to the time step.** By 24 s, trial 6 at 0.75 s had four closures at 240 Hz and five at 960 Hz. The two received totals were 418.767 and 418.769 kg. For 0.25 s both linked 32 kg starts showed three versus four closures. Do not infer an exact period or a permanent equilibrium.

## Inventory and verification

[Waterwheel](../../engine/simulation/water/waterwheel.cpp) reserves the final liquid volume in the downstream column on departure. This keeps the gate's pressure law identical to the immediate control. The physical tank excludes all pending liquid. Each transport interval records the admitted mass, sensible energy and available gravitational drop. Arrival consumes the oldest interval once, even when the gate is shut. Empty intervals preserve gaps. A batch admitted during interval k acts on the wheel during k + N at fixed transit N / Hz. The receiving tank gains its liquid in that interval. No overtaking, mixing along the channel or return flow through a live stream is modeled.

For a pending mass M, projected receiving level h and area A, the reserved gravitational potential is g M (h − M / (2 ρ A)). Add pending jet energy to obtain total channel energy. Count that once alongside the two physical columns. The projected gate already includes the reserved potential. Remaining dissipation equals gross drop less pending jet energy and signed shaft work. The [W5c work bound](Waterwheel.md#work-limit) applies to arriving energy. The rack is internal. Even in independent mode the hand actuator moves the winch inertia as well as the blade.

- The [headless test](../../tests/waterwheel.cpp) compares the donor and receiver against a submerged falling-head integral at different times. It mirrors flow, varies temperature, checks a braked wheel, rejects a forged energy entry with repaired checksum, resumes a full queue and checks that draining releases its storage. [Game tests](../../tests/wheel_lab.cpp) exercise both styles, replays and repeated closures.
- The 48 runs span trials 2, 3, 4, 6, 7 and 8, four delays and two rates over 24 s. Maximum mass error was below 1.5 × 10⁻¹¹ kg, sensible energy error below 5.7 × 10⁻⁷ J and mechanical or hydraulic residual below 1.2 × 10⁻¹⁰ J. No measured interval exceeded the jet work bound. These checks concern the chosen model. There is no measured real-world wheel reference.
- The CSV samples every quarter second through 6 s, then at 12 and 24 s. Event times are sample ends, with zero for an event yet to occur. Read the 2–6 s extrema and travel from rows at or beyond 6 s. Delivered work is signed rack work on linked trials. The stored head is a reservation model. Transit is prescribed independently of jet speed. There is no hydraulic wave, overflow, wheel backpressure or fully resolved stream.

## Cost

Windows x64, Ryzen 7 7800X3D, LLVM MinGW Release. One thread, 180 host ticks at 60 Hz, one warmup and three repeats of 100 and 1,000 owners. Medians per statistic for 1,000 owners below in ms per population tick. Includes staging, packet movement, torque iteration and validation. Excludes creation, save encoding, rendering and spatial discovery.

| Transit | Shut mean | Loaded mean | Loaded p95 | Linked 6 mean | Linked 6 p95 | Active bytes per owner |
|---:|---:|---:|---:|---:|---:|---:|
| 0 s | 0.045 | 1.845 | 1.968 | 1.484 | 2.124 | 464 |
| 0.25 s | 0.054 | 1.891 | 2.099 | 2.001 | 2.678 | 1,904 |
| 0.75 s | 0.054 | 1.807 | 2.233 | 1.490 | 2.792 | 4,784 |
| 1.50 s | 0.054 | 1.691 | 2.274 | 1.605 | 3.009 | 9,104 |

The longer delays leave more of this short window without wheel torque. Lower means do not establish a sustained speedup. Payload counts owner storage and packet capacity at the final tick, excluding allocator overhead and temporary staging. Dry owners need 464 bytes for all delays. A wet channel uses 24 bytes per slot. A future comparison could stage only touched entries and integrate the speed-dependent torque directly. Keep the present conservation and event controls.

```powershell
cmake --build build --target waterwheel_tests wheel_lab_tests waterwheel_bench
ctest --test-dir build -R wheel --output-on-failure
& build/waterwheel_bench.exe --race
& build/waterwheel_bench.exe --race-population
```
