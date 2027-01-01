# M2b friction-driven disc traction

2026-12-27 · following 5ec0669 · [Trajectory CSV](2026-12-27-m2b-traction.csv) · [Population CSV](2026-12-27-m2b-population.csv) · [Solver](../../engine/simulation/mechanics/traction.cpp) · [Tests](../../tests/traction.cpp) · [Benchmark](../traction.cpp)

**Backspin reversed a moving stone without an applied drive.** The centre started at +0.72 m/s, with +14 rad/s of spin. The bottom moved to the right at 3.10 m/s. Friction slowed the centre past zero and reduced the spin until both motions agreed at −0.3133 m/s and +1.8431 rad/s. On a smooth track an unspun launch stayed unspun.

## Control and bounds

[DiscRig](../../engine/simulation/mechanics/traction.hpp) advances one uniform solid cylinder in XY with spin about +Z, gravity toward −Y, a stationary floor at y = 0 and optional smooth end planes. A positive angle is counterclockwise. Inputs are a constant horizontal axle force F and signed couple T for the accepted interval. The bottom velocity relative to the floor is u = vx + rω. An impulse J along the floor changes this velocity by J(1/m + r²/I) = 3J/m for I = mr²/2.

- At zero slip, the force needed to keep rolling on the open track is −(F + 2T/r)/3. If within static grip, the centre accelerates at (F − T/r)/(1.5m). At a blocking end plane with the centre held, friction must balance −T/r. Otherwise kinetic friction opposes slip or its incipient direction.
- Each constant-acceleration interval ends at the next landing, end stop, slip cancellation or deadline. The unforced floor does no work under exact rolling. Normal impacts are perfectly inelastic. At simultaneous corner impact the floor resolves first, then the smooth wall. The normal kinetic loss and friction work including tangential impact loss have separate accounts. A signed residual reconciles drive work with changes in kinetic and gravitational energy and these two losses.
- Exact supported rest requires zero translational and angular velocities with admissible balancing reactions. Changes to the track or drive invalidate that qualification. DSC1 preserves it after validation. No low-speed threshold suppresses a small unbalanced force. Invalid edits and failed intervals leave the original owner unchanged.
- This model excludes other bodies, deformation, rolling resistance, tread width scrub and multi-contact corner optimization. It does not transfer losses to material heat. The moving mill and its contact solver remain separate.

## Matched rolling and slip

All trials last 3 s at 60 and 240 Hz. The default stone has a 170 mm radius, 90 mm width, density 2,600 kg/m³ and mass 21.2453 kg. Default gravity is 9.81 m/s², with static and kinetic coefficients 0.45 and 0.30. The centre starts at x = 0 on an unbounded floor at rest unless stated. Values below are signed endpoint speeds and total losses.

| Case and change | vx (m/s) | ω (rad/s) | Impact (J) | Friction (J) |
|---|---:|---:|---:|---:|
| Axle force 20 N | 1.883 | −11.075 | 0 | 0 |
| Same force, 144 mm width | 1.177 | −6.922 | 0 | 0 |
| Launch at 0.65 m/s | 0.433 | −2.549 | 0 | 1.496 |
| Same launch, both coefficients zero | 0.650 | 0 | 0 | 0 |
| Backspin trial above | −0.313 | 1.843 | 0 | 34.028 |
| Drop 0.22 m at 0.75 m/s and −9 rad/s | 1.010 | −5.941 | 45.852 | 2.154 |
| Axle force 70 N, coefficients 0.12 and 0.08 | 6.590 | −38.763 | 0 | 0 |
| Same surface, 80 N | 8.942 | −27.699 | 0 | 105.877 |
| Torque −6.8 N·m | 3.766 | −22.150 | 0 | 0 |
| Rolling at 2 m/s toward plane x = 1.4 m | 0 | 0 | 42.491 | 21.245 |
| Balanced 20 N and +3.4 N·m | 0 | 0 | 0 | 0 |

At 0.12 grip the analytical centre-force threshold is 75.03 N. Above it, the centre accelerated faster but the stone spun more slowly. At both rates final position, angle, velocity, spin, work and both loss accounts matched at CSV precision. Maximum absolute per-interval residual was below 3.02 × 10⁻¹³ J. Peak slip and rolling error use initial and sampled states, so impulses can produce a larger instantaneous peak.

The [M1k mill](README.md#rolling-grindstone) supplies an ideal tread-phase reference. For signed centre travel x, unwrap the orbit as sweep x/0.32 and reverse the spin convention for the straight track. The 20 N trial stayed within 9 × 10⁻¹⁵ rad of that phase. The 80 N trial slipped by 37.35 rad after three seconds. The comparison includes the distance travelled before floor contact for the drop, so its phase error alone cannot measure friction.

The test independently unwraps one full orbit, subtracts the transverse steering contribution from the M1k inertia and checks straight-track work and phase to 10⁻¹⁰. Other controls include angular momentum about the point of impact, impulse balances, weak forces, equilibrium release, rollback, replay and rejection of a false saved rest flag. For 1,000 seeded cases (317), one 0.7 s advance agreed with 70 advances of 0.01 s to 10⁻⁸ absolute in horizontal position, angle, velocity and spin. This partition check tests event handling within the same model.

## Activity and scale

Independent owners at 64 Hz, one warmup sweep and three measured repeats. First qualify all owners for one tick, then time 192 ticks. The table shows the median of the three per-tick means including final clock catch-up, in microseconds. Construction, qualification, endpoint serialization and comparisons are outside these means.

| Owners | All rolling | Poll all with one edit | Schedule one known edit |
|---:|---:|---:|---:|
| 1 | 0.069 | 0.063 | 0.060 |
| 100 | 5.444 | 0.665 | 0.061 |
| 10,000 | 544.889 | 58.068 | 0.142 |

All rolling uses 20 N at each axle. The other rows initially balance that force with +3.4 N·m, then remove the first owner's torque after 32 measured ticks. Polling calls every owner every tick. Selective advancement calls the changed owner from its edit onward and advances resting clocks to the requested time before edit or final comparison. At each size, all corresponding endpoint checkpoints matched exactly across the two schedules.

10,000 owners used 1.36 MB of contiguous object payload. Initial qualification in the selective case took a median 568 μs. Catching up the other 9,999 clocks together at the end cost 16.3 μs. Both one-edit paths solved 160 moving intervals. Polling incurred 1.92 million calls. Sub-microsecond readings are near timer resolution. A known edit list excludes discovery and cross-group propagation. No heap or process high-water measurements, scheduler, scene extraction, GPU or synchronization costs are included.

## Reproduce

Windows 10 Pro 19045, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8 C++20 Release, one thread and monotonic elapsed time on a shared desktop. No conservation repair, passive player input or camera-dependent advancement. Nearest-rank timing percentiles over each 192-tick sample. Run from the repository root.

```powershell
cmake --build build --target traction_tests traction_bench
ctest --test-dir build -R '^traction$' --output-on-failure
& build/traction_bench.exe
& build/traction_bench.exe --population
```
