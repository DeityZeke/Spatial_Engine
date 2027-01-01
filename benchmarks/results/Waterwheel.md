# W5c waterwheel and W5d gate feedback

27 December 2026 · following 12adab9 · [Play and controls](../../games/clearing/README.md#waterwheel-lab) · [Histories](2026-12-27-w5c-wheel.csv) · [Population](2026-12-27-w5c-population.csv) · [Harness](../waterwheel.cpp)

**The same weight can open a closed gate or allow a fully open gate to close most of the way.** With a 32 kg counterweight the two starts reached gaps of 56.33 and 55.48 mm at three seconds. The gate then moved again as the head fell. No controller specified the gap.

![Wheel, gate and opposed weight in the linked experiment](../../games/clearing/waterwheel.png)

## Setup

[Waterwheel](../../engine/simulation/water/waterwheel.cpp) connects two 1.5 m² vented columns containing 1,200 and 300 kg of water at 15 °C. The [sluice](Sluice.md) is 0.15 m wide with 0.14 m maximum lift. Its falling-head discharge uses coefficient 0.62. Both tanks are finite. Fully equalized, each holds 750 kg.

- In W5c the guided gate has its own actuator. It starts against a stop with the operator applying 200 N in the selected direction. The wheel turns an independent shaft with 1.6 kg m² inertia, 0.12 Nm dry and 0.08 Nm per rad/s viscous resistance, plus the requested load and brake. The [analytical rotor kernel](../../engine/simulation/mechanics/mechanics.cpp) resolves stopping and reversal.
- In W5d the same flow acts on a wheel rigidly linked to the [winch](Winch.md). A 1:1 transmission and a rack with 0.64 m of travel per turn make positive flow tend to **close** the gate. Rotor inertia adds to the winch input inertia. The gate and shaft have one independent coordinate. The gate has no hand drive, and the rack replaces the standalone load. An opposed weight can backdrive the wheel. The linkage limits wheel travel to about 79° across the full stroke.
- Both modes use a mean paddle radius of 0.38 m. Twelve blades illustrate a continuous intercepted mass fraction of 0.68. The coefficients and rotor inertia are fixture parameters. Port-to-port flow has negligible storage and delay. The illustrated tank widths, channel ribbon and blade count do not determine the flow. There is no individual blade impact, sloshing, hydraulic backpressure from a blocked wheel, cable slack or turbine efficiency curve.

## Work limit

Within each accepted interval use the mass m that actually crossed, the magnitude of the initial and final head differences h₀ and h₁, and the direction of transfer. The available gravitational energy is H = mg(h₀ + h₁)/2. Use equivalent jet speed u = √(2H/m) when m is positive. Resolve the mean rim speed v along that jet from the signed accepted angular travel. At intercepted fraction f, the signed tangential impulse along the jet is f m max(0, u − v). The corresponding shaft work is

**W = f m v max(0, u − v) ≤ f H / 2.**

At rest the jet still exerts torque. A rim outrunning the jet receives no push. Negative work adds to the dissipated flow energy. This model peaks at half jet speed, giving a 34% ceiling at the chosen interception. It represents a single pass over a paddle.

Advance in intervals no longer than 1/240 s during activity. Repeatedly solve torque against the same starting state until it agrees within 10⁻⁹ Nm. For a linked gate, recompute discharge and motion together during each trial. For an independent gate, reuse the accepted discharge. Subdivide when necessary or reject the staged advance. Never publish trial water movements or count rejected work. When both motion and flow are at rest, update the clocks without iteration.

The inner sluice's historical headLossJ field measures **gross** head released. The combined owner's remaining flow loss is H − W. Do not also debit H as a separate loss. Rack work is internal in linked mode. The [game test](../../tests/wheel_lab.cpp) cancels the rack transfer and checks total stored energy, external edits, useful output and all losses together.

## Observations at 60 Hz

| Trial | Result |
|---|---|
| 1 · No load | Peak speed reached 78.09 RPM. By 48 s the shaft had absorbed 63.10 J and delivered zero useful work. |
| 2 · 9 Nm load | 450 kg transferred. Of 1,324.35 J released, 951.66 J dissipated in flow, 18.76 J at the shaft and 353.92 J reached the load. |
| 3 · Brake | At 1 s, 42.45 L/s and 35.78 Nm at zero RPM. The complete 1,324.35 J dissipated in flow. |
| 4 · Reverse | Same 353.92 J of load work as trial 2, opposite travel and −450 kg signed transfer. |
| 5 · Shut | Zero water transfer and work. |
| 6 · Linked, sealed | The 32 kg weight lifts against the jet. At 3 s, 17.05 L/s passed through a stationary 56.33 mm gap. Eventually the gate fully opened. The weight returned 13.58 J through the wheel to the water. |
| 7 · Linked, open | The jet closed the gate to 4.63 mm at 1 s. It rebounded to 55.48 mm at 3 s and fully opened as the head fell. The wheel received 21.58 J and returned 14.04 J by 48 s. |
| 8 · Linked, balanced | After 13.84 kg transferred the gate was shut. It remained closed with unequal levels. |
| 9 · Linked, 25 kg | At 48 s the opening was still 17.71 mm with 4.44 L/s passing. |

Additional trials intervene at 2 s. Exchange tanks on trial 2 to reverse a moving wheel, close its supply to observe coasting, release trial 3's brake, or reduce trial 6's counterweight to 20 kg. The latter closes after 33.63 kg total transfer. Exchanging stores is an external operation and does not count toward gate transfer. During deceleration the load can receive more instantaneous power than the current supplies because the shaft releases stored energy.

The [kernel tests](../../tests/waterwheel.cpp) compare with the submerged falling-head integral and an independent stall impulse. They exercise mirror symmetry, dry operation, backdrive, rejected edits and 2,400 seeded restart steps. Across 13 histories at 60, 240 and 960 Hz, the maximum sum of absolute component energy residuals was below 5.7 × 10⁻¹¹ J. Total mass error stayed below 4 × 10⁻¹² kg and total sensible energy error below 5.7 × 10⁻⁷ J. No sampled interval exceeded the work bound. At seven recorded times through 48 s the maximum 60 versus 960 Hz differences were 0.013 mm of lift, 0.020 kg net transfer and 0.0037 J signed delivery. These are numerical controls within one simplified model.

## Cost

Single thread on the Ryzen 7 7800X3D development PC, Windows x64 LLVM MinGW Release. One excluded warmup sweep and three measured repeats. Each trial advances all independent owners for the first 180 ticks at 60 Hz. The table gives medians per statistic in **milliseconds per population tick**. The timer includes polling, trial iteration, integration and validation. It excludes setup, checkpoint encoding, final audit, rendering and spatial discovery.

| Trial | 100 mean | 1,000 mean | 1,000 p95 |
|---|---:|---:|---:|
| Shut | 0.004 | 0.039 | 0.039 |
| Braked with flow | 0.073 | 0.727 | 0.735 |
| Loaded shaft | 0.186 | 1.859 | 2.014 |
| Linked from closed | 0.152 | 1.498 | 2.151 |
| Linked from open | 0.199 | 1.994 | 2.554 |

1,000 owners occupy 400,000 contiguous bytes. Engine checkpoints total 420,000 bytes. The loaded run needed 4.32 million torque evaluations. Investigate direct integration of the speed-dependent jet term for the independent shaft and reuse during sustained static contact before scaling further.

```powershell
cmake --build build --target waterwheel_tests wheel_lab_tests waterwheel_bench
ctest --test-dir build -R wheel --output-on-failure
& build/waterwheel_bench.exe
& build/waterwheel_bench.exe --population
```
