# W5f · A centrifugal governor on a loaded waterwheel

27 December 2026 · following dced411 · [Play](../../games/clearing/README.md#governor-lab) · [Histories](2026-12-27-w5f-governor.csv) · [Timing](2026-12-27-w5f-population.csv) · [Experiment](../governor.cpp)

**The wheel made 6.56 turns under 9 Nm load.** Removing the load for two seconds let the wheel accelerate and reduced the gate opening from 82 to 16 mm. Restoring the load slowed the wheel and reopened the gate fully within a second. Replacing the guides with rough ones kept the gate wide open for the entire run, just like clamping the linkage.

![Governor, spring and gate at 54.2 RPM](../../games/clearing/governor.png)

## Mechanism

The [engine](../../engine/simulation/water/waterwheel.cpp) retains the [W5e](Wheel_Channel.md) two finite tanks, pressure-loaded sluice, 0.75 s channel and mean paddle interception. W5d directly linked angular travel to rack travel and is still available as the short-stroke control. The new wheel angle can accumulate independently of gate lift.

- The rotor carries two balanced radial sliders of combined mass M = 12 kg. A cam and guided collar expand their radius r from 105 mm by k metres per metre of gate closure x. Here k = 1. The opposing weights cancel each other's gravitational torque. An ideal 1:1 follower transfers the collar displacement to the gate. The release spring stores K x² / 2 with K = 850 N/m. Its reference is full opening.
- Gate travel is 140 mm. A 22 kg counterweight opposes the 20 kg blade. Hydrostatic load changes the guide friction with coefficients 0.032 static and 0.025 sliding. The [winch](Winch.md) accounts for gate-side transmission inertia, friction and end stops. The radial mass contributes M k² to reflected translating mass. The shaft inertia is I = 1.6 + M r² in kg m². These represent two different velocity components. No target speed enters the solver.
- First move the gate at fixed shaft angular momentum L. For a trial ending at radius r₁, use closing force M k (r₀ + r₁) L² / (2 I₀ I₁) and opening spring force K (x₀ + x₁) / 2. These are the changes of rotational and spring energy divided by travel, using forms that also work at zero travel. Retry from the original state until lift agrees within 10⁻¹² m. Set the new speed to L / I₁. The weights can take energy from or return it to rotation. Next advance shaft work at that inertia against the actual arriving jet, resisting load, bearing and brake. Failure to converge triggers subdivision or rejection of the staged tick.
- This order approximates simultaneous motion. The restoring force reacts to the previous angular momentum. The pin applies 300 Nm braking capacity at the gate-side input. The shaft brake applies 70 Nm independently. The manual closer applies 250 N downward. Its signed work is external. At rest the spring and gate reaction still have to balance before skipping a step.

## Behaviour

36 physical seconds at 240 Hz with 0.75 s transit. Figures are rounded. Standard runs start with 1,200 and 300 kg. High head starts with 1,350 and 150 kg. All listed loads except the free trial resist motion by 9 Nm. The [short rack](Waterwheel.md) comparison is separate because its output is internal rack work.

| Configuration | Minimum gap, mm | Peak absolute RPM | Signed turns | Useful work, J |
|---|---:|---:|---:|---:|
| Unregulated full opening | 140.0 | 58.30 | 6.26 | 353.92 |
| Fixed 80 mm | 80.0 | 43.02 | 5.74 | 324.58 |
| Standard | 73.3 | 55.72 | 6.56 | 371.15 |
| Unloaded | 0 | 71.36 | 36.14 | 0 |
| 18 kg sliders | 6.9 | 52.04 | 6.73 | 380.67 |
| 1.25 cam slope | 17.6 | 53.89 | 6.68 | 378.00 |
| Rough guides, 0.14 / 0.10 | 140.0 | 57.88 | 6.27 | 354.54 |
| High head | 0 | 68.05 | 11.54 | 652.33 |
| 400 N/m spring | 0 | 55.43 | 6.38 | 360.99 |
| Pinned open | 140.0 | 57.88 | 6.27 | 354.54 |
| Reversed head | 73.3 | 55.72 | −6.56 | 371.15 |

With the standard assembly, 1,324.35 J of head produced 391.05 J of shaft input, 933.30 J of flow loss, 371.15 J of useful work and 19.91 J of total mechanical losses. Net shaft work into the regulator was 1.10 J, internal to that balance. Do not debit it again. The gate, spring and weights returned to their initial configuration. At 36 s the unloaded trial still had water in the high tank and had transferred only 307.85 kg. Comparing its total work or transfer to a finished discharge needs that context.

Interventions run from 3 to 5 s. At 5 s the unchanged assembly was turning at 45.63 RPM. Doubling load gave 22.60 RPM, removing load gave 63.90 RPM, and braking held zero speed. In the latter case the brake release allowed 36.21 RPM by 6 s. The histories also include a temporary jam and manual shutoff. For the standard trial, removing the delay increased useful work to 375.58 J. At 1.50 s delay it fell to 368.89 J. The device responds to speed and pressure, with neither constant speed nor maximum efficiency guaranteed.

## Checks

[Engine tests](../../tests/governor.cpp) independently check radial work from angular momentum, the complete energy balance from physical tank levels, mirrored flow, static hold and wake, load delivery, brake, jet work bound, invalid configurations, rejected steps and byte-identical restart. [Game tests](../../tests/wheel_lab.cpp) include all nine kits, both visual styles and mid-intervention restoration. The WWH3 record stores the mechanical configuration, clamp and W5e packets. Previous immediate and delayed records retain WWH1 and WWH2.

57 histories combine 17 fixtures at 240 and 960 Hz with three extra delays at each rate and 17 direct jet comparisons at 240 Hz. CSV rows sample half-seconds through 8 s then every four seconds. Across all integration steps the largest audited absolute residual was below 7.5 × 10⁻¹¹ J, mass discrepancy below 8.5 × 10⁻¹² kg and sensible energy discrepancy below 6.6 × 10⁻⁷ J. No interval exceeded the arriving work bound. At recorded instants the largest 240 versus 960 Hz differences were 1.133 mm lift, 0.240 RPM, 0.123 kg received and 0.111 J delivered, rounded up. These are model consistency checks.

## Cost

For an independent rotating shaft with unchanged direction, mean angular speed is affine in applied torque. Solve its intersection with the speed-dependent jet line using the small-step expansion of the viscous response. Check the result against the analytical motion on every step and retain iteration on mismatch, including stops. Short rack mode keeps its original simultaneous iteration. The optional JetSolve::linear path changes only the torque estimate. The engine and clients default to iteration.

Windows x64 Ryzen 7 7800X3D, LLVM MinGW Release, serial. Advance 100 and 1,000 independent machines for 480 ticks at 60 Hz with an unload at 3 s and reload at 5 s. One warmup, three measured repeats. Medians per statistic below are **ms per tick for 1,000 owners**. Includes control changes, staged inventory, iteration, validation and publication. Excludes setup, final audit, encoding, rendering and spatial discovery.

| Fixture | Jet | Mean | p95 | p99 | Max | Jet evaluations |
|---|---|---:|---:|---:|---:|---:|
| Open | Iterative | 1.992 | 2.242 | 2.303 | 2.467 | 10,260,000 |
| Open | Linear | 1.035 | 1.075 | 1.479 | 1.674 | 1,920,000 |
| Governor | Iterative | 2.399 | 3.033 | 3.133 | 3.937 | 9,446,000 |
| Governor | Linear | 1.575 | 2.259 | 2.314 | 2.577 | 1,920,000 |

Both governed runs performed 4,269,000 gate trials. The 1,000 active owners used 4,824,000 bytes of payload including channel capacity, excluding allocator and staging overhead. Across the 17 histories the two jet methods differed by less than 2.3 × 10⁻⁸ J of reported delivery at sampled times. Test long histories with repeated reversals before selecting a new default.

## Limits and reproduction

Cam, guide and counterweight relationships are ideal constraints. Weight masses are concentrated at their centres. Graphics illustrate the mechanism with the existing voxel-derived bearing castings and procedural surfaces. Ports reserve downstream head on departure. Travel time is selectable and independent of jet speed. There is no channel backpressure, flood routing, individual paddle impact, physical obstruction geometry, slipping cam, contact wear or production recipe.

```powershell
cmake --build build --target governor_tests wheel_lab_tests governor_bench
ctest --test-dir build -R "governor|wheel" --output-on-failure
& build/governor_bench.exe
& build/governor_bench.exe --population
```
