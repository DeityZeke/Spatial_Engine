# M2c guided lever and counterweights

2026-12-27 · following e23edda · [Trials](2026-12-27-m2c-lever.csv) · [Scale](2026-12-27-m2c-population.csv) · [Test controls](../../tests/lever.cpp) · [Benchmark](../lever.cpp)

**The beam changed which side won.** With 0.5 m and 1 m arms, 6 kg on the left and 3 kg on the right, the two load moments cancel. The 7.2 kg beam itself has its centre of mass 0.25 m to the right of the hinge. Its −17.658 N·m moment took the right carriage down to the stop. Raising the left mass to 9.6 kg balanced all three contributions.

## Mechanical scope

[LeverRig](../../engine/simulation/mechanics/lever.hpp) reduces the assembly to one angular coordinate θ, positive counterclockwise. Each carriage slides vertically. A pin on each end moves freely along a horizontal slot, transmitting vertical force in both directions. With arm lengths a and b the heights relative to the pivot are −a sin θ and b sin θ. Changing the angle changes effective inertia because only vertical carriage motion costs kinetic energy.

For beam mass M at signed offset c and masses L and R, let B be beam inertia about the pivot, S = La² + Rb², G = g(La − Rb − Mc), and T the applied couple. In SI units,

- Effective inertia I = B + S cos² θ. Kinetic energy is Iω²/2 and potential is −G sin θ.
- Free acceleration is (T + G cos θ + S sin θ cos θ ω²)/I. Generalized momentum is Iω. Guide constraints mean ordinary angular momentum of the assembly need not be conserved.
- The [solver](../../engine/simulation/mechanics/lever.cpp) uses fourth-order Runge–Kutta steps up to 4 ms, shortened with angular speed and a bound on the drive. It bisects reversals and stop arrivals. A terminal approach within eight relative floating-point epsilons of the limit counts at that deadline. A perfectly inelastic stop absorbs only the kinetic energy at the event. The signed reaction impulse includes subsequent holding torque. Mean pin and pivot forces come from the corresponding linear momentum changes.
- Supported zero speed is retained only in equilibrium or under load into a stop. New loads invalidate the prior result. A stop releases immediately on inward drive. There is no automatic damping or low-speed sleep. LVR1 binds the recipe, loads, clock and state. Restore rechecks retained equilibrium. Invalid edits, unsupported states and exceeding the 8,192-interval work bound reject the step before publication.

A mass change occurs at accepted time with the transferred mass sharing the carriage velocity. The returned change in mechanical energy is external to the lever, separate from axle work, stop losses and numerical error. The potential datum is the level beam. The [separate water experiment](Water_Line.md#moving-ends) coordinates inventory, elevation and energy with a full line under an equal-arm restriction. These trials change prescribed mass only. They model no reservoir, sloshing, attachment discovery, guide friction, compliance or material processing.

## Independent evidence

The [controls](../../tests/lever.cpp) compare the unloaded beam against constant angular acceleration, angular impulse and exact stop work. A separate constant-energy test integrates reciprocal speed over angle by Simpson quadrature to recover elapsed time. Reactions are checked against carriage and beam velocity changes. Other cases cover motion from a weak sustained drive, short reversals, exact-deadline impacts, changing mass in motion, rejected edits, retained rest, replay and rejection of false saved rest. For 256 seeded launches (1982), 0.5 s in one call matched 512 calls at 1/1024 s to 10⁻⁸ absolute in angle and angular speed, and 10⁻⁷ J for stop loss and residual.

Six-second trajectories use 9.81 m/s² gravity, 600 kg/m³, a 0.08 m × 0.10 m beam section, equal 0.8 m arms and ±0.52 rad travel unless varied. Start level at rest unless specified. The two offset-arm cases use the lengths above. The table reports the 60 Hz run.

| Case | Input | End angle, rad | Stop loss, J |
|---|---|---:|---:|
| Lift | 9 kg left, 8 kg right | +0.52 | 3.900 |
| Level | 8 kg each | 0 | 0 |
| Offset | 6 kg left, 3 kg right | −0.52 | 8.774 |
| Balanced offset | 9.6 kg left, 3 kg right | 0 | 0 |
| Short travel | Lift with ±0.26 rad stops | +0.26 | 2.018 |
| Axle drive | 8 kg each, −10 N·m | −0.52 | 5.200 |
| Launch | 7 and 9 kg from −0.2 rad at +1 rad/s | −0.52 | 10.420 |
| Inclined | 8 kg each at +0.31 rad | +0.31 | 0 |
| Held | 6 and 9 kg at −0.52 rad | −0.52 | 0 |
| Changing | Held trial with staged mass changes | −0.52 | 38.256 |

The changing trial adds 1 kg on the left every 0.25 s through 1.5 s. At 9 kg each the beam stays still. The next increment at 1 s starts motion. The left side reaches 12 kg, travels down to the other stop and then rises again when reduced to 7 kg at 4 s. Two impacts, 42.155 J signed external energy across edits and zero axle work. Repeating all cases at 480 Hz recovered the same final angles and impact counts. Maximum absolute cumulative energy imbalance across both sets was below 1.49 × 10⁻⁹ J. Peak speeds are sampled at tick boundaries, so they can miss pre-impact peaks.

## Scaling independent owners

The population pass gives each lever two 8 kg loads and a 1/64 s qualification step before timing 192 more ticks. Moving controls start at 0.08 rad/s. The other two schedules start at rest. After 32 timed ticks one known lever gains 1 kg on the left. Polling visits all owners. Selective scheduling visits the changed owner until it rests and brings every retained clock to the common endpoint before checking saves. At every size the two schedules yielded byte-identical endpoint checkpoints. Each solved 325 active intervals in total.

Median of three per-tick means in microseconds including amortized final clock catch-up, after one excluded sweep.

| Owners | All moving | One edit, poll | One edit, selective |
|---:|---:|---:|---:|
| 1 | 0.219 | 0.122 | 0.121 |
| 100 | 19.865 | 0.745 | 0.122 |
| 10,000 | 1,963.193 | 65.631 | 0.200 |

At 10,000 owners the contiguous payload was 1.12 MB. Mean moving cost ranged from 1.953 to 2.007 ms per tick. In the selective pass initial qualification took a median 426.2 μs, final clock catch-up 15.1 μs and checkpoint comparison about 4.72 ms. Setup, qualification and checking are separately timed and excluded from the table. Sub-microsecond measurements are near timer resolution. No spatial search, automatic wake discovery, contacts between assemblies, renderer, file I/O or allocator peak is measured.

## Reproduce

Windows 10 Pro 19045, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, x64 C++20 Release, single-threaded monotonic elapsed time on a shared desktop. No conservation repair. Timing used a direct static build of `engine/simulation/mechanics/lever.cpp` and `benchmarks/lever.cpp` with `-O3 -DNDEBUG`. The CMake executable produced identical trajectory rows.

```powershell
cmake --build build --target lever_tests lever_bench
ctest --test-dir build -R '^lever$' --output-on-failure
& build/lever_bench.exe
& build/lever_bench.exe --population
```
