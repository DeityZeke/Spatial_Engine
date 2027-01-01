# M3c · Finite oriented contact

27 December 2026, following 639fdb8. [Solver](../../engine/simulation/motion/local_support.cpp) · [Analytical tests](../../tests/finite.cpp) · [Lab tests](../../tests/impact_lab.cpp) · [Fixture](../../examples/runout.hpp) · [Benchmark](../finite.cpp) · [Rate sweep](2026-12-27-finite.csv) · [Support rerun](2026-12-27-finite-support.csv)

**A centimetre changes which surface catches the ball.** At 86 cm along the launch plate the sphere clips the receiver’s upper edge. At 87 cm it clears the receiver and lands on the tray. All 86 measured first landings agreed with the continuous calculation at 960 Hz. The same comparison found two disagreements at 240 Hz.

## Try it

Open [Impact Lab](../../games/clearing/README.md#impact-lab) in [Microvoxel](../../games/microvoxel/README.md) or [Traditional 3D](../../games/traditional_3d/README.md). Press **8, J**. **K, J** cycles through the three preset releases and stops after the first landing. **A / D** shorten or lengthen the run by 1 cm and rewind. **X** withdraws the lower receiver. The adjacent balls react if struck. **P** runs, **T** slows time and **R** restores the receiver. The six-second trial advances 16 physical steps per 60 Hz host tick. The HUD reports the first loaded fixed support after launch, sampled for display at the end of the host tick. **F5 / F9** replay the release and timed removal from an IMP3 recipe. Camera settings do not enter the calculation.

## Geometry and verification

[LocalSupport](../../engine/simulation/motion/local_support.hpp) reuses paged poses, fixed geometry queries, the change journal, retained mechanical dependencies and the original frictionless [island solver](../../engine/simulation/motion/contact_islands.cpp). The fixed owner supplies boxes or aligned grid boxes in arbitrary rigid frames. The moving bodies are analytical spheres. The fixture has two inclined plates, a floor, two end stops and three 1 kg spheres of radius 0.11 m. It supplies no trajectory or target selection to physics.

A face covering all possible transverse movement can use a plane immediately. For a free approach near a boundary, transform the trial drift into the solid’s frame. Split the segment where the closest feature can change. Between crossings, squared separation from the solid is quadratic. Find the first entry into the radius offset, derive the tangent and solve again at the original accepted time. Check the new trajectory for further contacts. Touching a seam can describe one load through two coplanar faces. Retain the strongest fixed reaction’s domain and feature as a diagnostic. A reaction can involve more than one constraint.

- [Controls](../../tests/finite.cpp) cover chords with clear endpoints through edges and corners, grazes, near misses, rotated geometry, a joined ramp against explicit planes, projected motion redirected into a second stop, support across a gap, journal removal and unrelated sleep. Invalid geometry and initial penetration must fail without advancing.
- [Lab tests](../../tests/impact_lab.cpp) advance all 96 selectable starts from 10 to 105 cm with the receiver present and with four withdrawal times. Check bounds, energy closure, first landings around both transitions, timed replay, corrupted input and both visual styles.
- The [continuous reference](../finite.cpp) starts at 20 cm. Compute release time from distance along the 20° upper ramp using acceleration `g sin(20°)`. Launch at the endpoint with the centre one radius above the surface in its normal direction. Follow the parabola until the distance to the upper segment of the 30° receiver or the floor reaches one radius. Bracket with 0.1 ms samples, then bisect. The slowest measured launch has sufficient speed to separate at the lip. Slower playable starts can continue around it and are excluded from this reference. This comparison covers the first landing only.

| Physical Hz | Face | Edge | Tray | Wrong feature / 86 | Mean absolute time error ms | Worst ms | Worst with matching feature ms |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 120 | 23 | 45 | 18 | 4 | 6.807 | 131.91 | 6.838 |
| 240 | 23 | 43 | 20 | 2 | 2.733 | 130.67 | 3.623 |
| 480 | 24 | 42 | 20 | 1 | 2.171 | 130.67 | 2.140 |
| 960 | 24 | 43 | 19 | 0 | 0.308 | 1.62 | 1.617 |

At 120 Hz the classifications differed at 43, 86, 87 and 89 cm. At 240 Hz they differed at 43 and 86 cm. At 480 Hz only the 86 cm miss remained. Missing an edge postpones contact until the floor. The worst sampled penetration across rates was below 1.2 × 10⁻¹⁵ m and the mechanical energy balance closed within 2.4 × 10⁻¹² J, even in runs with the wrong first contact. The balance includes the implicit velocity update and contact losses. These losses do not heat the material.

## Timing and memory

Windows x64, Ryzen 7 7800X3D, LLVM MinGW C++20 Release. Single thread, unpaced. Run from the repository root.

```powershell
cmake --build build --config Release --target finite_tests finite_bench local_support_bench
ctest --test-dir build --output-on-failure -R "finite|local_support|spatial_contact|impact_lab"
.\build\finite_bench.exe
.\build\local_support_bench.exe
```

One warm-up and three recorded passes at each rate. Each pass runs 86 starts for three physical seconds each. One timed call per physical interval covers candidate discovery, re-solves, dependencies and publication. Setup, body reads, control checks, trace, replay, rendering and the lab’s extra staging are outside the timer. Means and p95 are medians over the passes. Worst includes every recorded step. At 960 Hz, 122,847 of 247,680 calls had active work and 1,678 required a second solve. Idle timings approach timer granularity. Retained payload at the end of a run was at most 1,840 bytes by the [local estimate](Local_Support.md#protocol-and-limits), excluding fixed geometry and scratch.

| Hz | Active step µs | All steps mean µs | p95 µs | Worst µs | Derived ms per simulated second |
|---:|---:|---:|---:|---:|---:|
| 120 | 1.859 | 0.949 | 3.1 | 25.5 | 0.114 |
| 240 | 1.818 | 0.929 | 3.1 | 106.7 | 0.223 |
| 480 | 1.802 | 0.921 | 3.1 | 97.1 | 0.442 |
| 960 | 1.794 | 0.916 | 3.1 | 28.2 | 0.879 |

The final column multiplies mean step time by rate. The lab pays for more steps to resolve the release choice. No other solver or lab adopted this rate.

## Earlier support jobs

Repeated the [M3s protocol](Local_Support.md) unchanged at 60 Hz. This checks whether qualifying finite solids disrupted the existing workload. Times below are from separate runs on the same machine. Small timing differences do not establish a speedup.

| Workload | M3s first µs | M3c first µs | M3c active | M3c mean µs | M3c worst µs |
|---|---:|---:|---:|---:|---:|
| Remove one from 1,000, eager | 11253.4 | 11044.3 | 999 | 10568.76 | 11678.0 |
| Same, whole packet | 11275.1 | 10566.2 | 999 | 5127.47 | 11105.8 |
| Same, local | 113.3 | 92.3 | 9 | 27.73 | 105.5 |
| Lower one plate, 100 | 18.8 | 19.8 | 10 | 7.97 | 64.6 |
| Lower one plate, 1,000 | 20.3 | 18.8 | 10 | 8.44 | 61.7 |
| Lower one plate, 10,000 | 23.8 | 25.7 | 10 | 9.04 | 62.5 |
| Lower all plates, 10,000 | 10276.5 | 10493.1 | 10,000 | 6827.57 | 58219.7 |

The 10,000-body estimate grew from 3,614,792 to 3,774,808 bytes including support diagnostics. Sampled position and speed discrepancies remained zero against the earlier controls. Aggregate impulse errors were below 3.6 × 10⁻¹⁰ N·s. Simultaneous collapse still has a substantial tail.

**Limits.** Each trial drift must stay within half a radius. The tangent constrains a straight drift in an implicit step. The solver does not split time at each impact. Use local frames for precision. Arbitrary moving obstacles, triangle contacts, tangential friction, rolling and general rigid-body tipping remain open. Next compare spin and translation on the same incline with friction enabled and disabled, including the transition to rolling and work lost to sliding.
