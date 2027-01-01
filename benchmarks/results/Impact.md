# M3b · Simultaneous impacts and first M3s support measurements

27 December 2026, following 55b9195. [Play Impact Lab](../../games/clearing/README.md#impact-lab) · [Body API](../../engine/simulation/motion/rigid_body.hpp) · [Discovery and support](../../engine/simulation/motion/rigid_body.cpp) · [Island solver](../../engine/simulation/motion/contact_islands.cpp) · [Impact CSV](2026-12-27-m3b-impact.csv) · [Settling CSV](2026-12-27-m3b-settling.csv).

**The 2,197-body lattice took 0.706 ms per tick on average but 11.71 ms at impact.** The 1,000-body settling run reached 18.69 ms. An unchanged resting population cost 0.102 ms per tick with reuse. These workloads exercise distinct paths. Budget for bursts as well as typical cost.

These are the original M3b and early M3s timings. The subsequent [shared discovery comparison](Spatial_Discovery.md) measures four search methods after moving broad-phase work into spatial services. The [tray](../../game/laboratories/impact_lab.cpp) now derives its plane constraints from fixed domain geometry. The original plane trial remains the control.

## Simultaneous impacts

The [earlier sweep](Rigid_Body.md) could discover a collision but rejected two strikes reaching the same body together. The new sweep advances to the earliest relative sphere contact under common gravity. It tests distances again there, including neighbours already touching without an approaching trajectory of their own. The distance tolerance is 10⁻¹⁰ m. A closing speed at or below 10⁻¹¹ m/s is treated as roundoff. Each connected group of touching bodies forms an island. A group needs an approaching contact to activate. Stable body IDs order the contacts, irrespective of storage order or sweep axis.

Independent pairs keep their analytical impact and friction path. Shared contacts use a common restitution coefficient and frictionless normals. Each impulse pushes the pair apart along the line of centres. The solve has three stages.

1. Find the smallest mass-weighted velocity change giving non-closing relative normal speeds. Require nonnegative impulses. A loaded contact has zero residual normal speed at compression.
2. Return the restitution fraction of those impulses. With an incoming and an already separating neighbour, imposing a separate rebound target on each can add energy. An early candidate failed this test.
3. If the release would leave any contact closing, project again without another rebound. Reject material energy gain. Record total loss from the work of the net impulses against mean pre/post normal velocity.

A straight chain of at least four bodies uses sorted, mass-weighted pooling of adjacent velocities. With offsets from the minimum permitted speeds removed, merge adjacent groups while an earlier one would overtake the next. Prefix momentum changes supply the contact impulses. More general groups use projected Gauss–Seidel with relaxation 1.45 above six constraints, otherwise 1. The iterative stopping tolerance is 2 × 10⁻¹² m/s. Limit each island to 4,096 iterations and each swept call to 256 event passes. An invalid participant, unsupported shared friction, excessive overlap or failed solve leaves every caller body unchanged. RBD1 remains unchanged.

### What transmits the strike

- Equal opposing 2 m/s strikes leave a 1 kg centre ball still. At restitution 1 the two strikers reverse. At 0.25 each returns at 0.5 m/s and the group loses 3.75 J.
- For N touching equal spheres struck at speed v, full restitution under this rigid model gives the first sphere (2/N − 1)v and the others 2v/N. With gaps the same pair law can send the last sphere away at v. A real deformable chain can transmit a wave differently. This is an explicit modelling choice.
- [Independent oracle](../../tests/impact.cpp) enumerates subsets of touching pairs and solves small dense impulse systems directly for a rotated tetrahedron and a branching impact. It includes unequal masses, nonzero spin, a stationary neighbour, a slowly separating neighbour and one that escapes. It compares motion, energy, linear and angular momentum, storage reversal and replay. [Further controls](../../tests/rigid_body.cpp) include rollback after an earlier independent impact and partial loading of a touching chain.
- [Game tests](../../tests/impact_lab.cpp) compare both rows in one world. The upper row stays quiet when later lower-row impacts occur. Ten impulses in six groups are counted across the two rows. All five flight trials at three restitution settings replay from the compact IMP1 recipe.

### Impact cost

[Harness](../impact.cpp). One excluded warmup and three measured runs. Each run advances 120 steps at 60 Hz. The first strike occurs at 0.5075 s. Each sphere is 1 kg and 1 m in diameter. Pair lanes use the previous gravity control. Other fixtures use free motion without gravity. Rows contain ten spheres each. The contracting lattice starts with separated spheres moving toward the centre at speeds proportional to distance. Along each axis, neighbouring centres reach one diameter of separation at the same instant. The exact outgoing field for this geometry is the incoming field reversed and scaled by 0.75.

Medians of each statistic in **µs per tick**. Impact peak counts only ticks with impulses. All use the adaptive axis unless marked fixed.

| Fixture | Bodies | Impulses | Largest group | Mean | p95 | p99 | Impact peak |
|---|---:|---:|---:|---:|---:|---:|---:|
| Opposing pairs across Z fixed | 1000 | 500 | 2 | 493.08 | 676.6 | 767.7 | 1460.5 |
| Opposing pairs across Z | 1000 | 500 | 2 | 227.94 | 305.1 | 311.6 | 326.2 |
| Opposed | 3 | 2 | 3 | 0.80 | 0.8 | 1.7 | 3.3 |
| Opposed at 0.25 | 3 | 2 | 3 | 0.78 | 0.8 | 0.9 | 2 |
| Three-way fork | 5 | 4 | 5 | 1.32 | 1.5 | 2.1 | 3.8 |
| Touching chain | 16 | 15 | 16 | 3.51 | 3.5 | 5 | 7.9 |
| Gapped chain | 16 | 15 | 2 | 3.23 | 3.7 | 4.3 | 4.3 |
| Touching chain | 64 | 63 | 64 | 13.02 | 13 | 18.1 | 23.4 |
| Gapped chain | 64 | 63 | 2 | 12.38 | 13.2 | 14 | 14 |
| Touching chain | 2000 | 1999 | 2000 | 410.79 | 433.9 | 619.9 | 741.2 |
| Parallel rows fixed | 1000 | 900 | 10 | 357.40 | 381.5 | 442.2 | 739.5 |
| Parallel rows | 1000 | 900 | 10 | 215.43 | 284.7 | 317.6 | 366.2 |
| Parallel rows fixed | 2000 | 1800 | 10 | 1101.05 | 1542 | 1631.2 | 2153.5 |
| Parallel rows | 2000 | 1800 | 10 | 411.02 | 448.2 | 708 | 831.5 |
| 3D lattice | 27 | 54 | 27 | 5.71 | 5.8 | 9.4 | 39 |
| 3D lattice | 125 | 300 | 125 | 26.59 | 27.8 | 36 | 207.7 |
| 3D lattice | 1000 | 2700 | 1000 | 276.62 | 326.4 | 505.4 | 3090.9 |
| 3D lattice | 2197 | 6084 | 2197 | 705.85 | 875.9 | 1213.5 | 11706.5 |

Over all raw repeats, the largest final speed error was below 2.6 × 10⁻¹¹ m/s, linear momentum error below 5.9 × 10⁻¹¹ kg m/s, angular momentum error below 1.1 × 10⁻⁷ kg m²/s and energy discrepancy below 4.9 × 10⁻¹⁰ J. The most expensive individual impact tick was 11.913 ms. The 2,197-body case joined 6,084 contacts and needed 161 solver sweeps. The 2,000-body line used one direct solve. Spatial arrangement alone changes both discovery and solution cost.

## Support, settling and removal

[Settling harness](../settling.cpp) · [Support controls](../../tests/settling.cpp). The separate settleBalls path uses frictionless, inelastic compression under gravity with fixed inward-facing planes. It first updates velocities and solves current support. For gaps it checks closest approach along the resulting drifts. Add a constraint only if a pair would overlap and retry from the free velocities until safe. An earlier approach constrained every possible pair against its initial tangent plane. That incorrectly blocked a diameter-wide passage when one column fell past another. The grazing and secondary-contact regressions cover both sides of this decision.

The solver limits each drift to half a radius, bounds discovery retries to 64 and accepts initial overlap up to 10⁻⁹ m. It may constrain oblique motion early. It snaps speeds below 10⁻¹⁰ m/s to zero under a gravity step above 10⁻⁹ m/s. Fixed planes supply external impulse and never join two islands through a shared immovable wall. This path has no bounce or sliding friction. It advances by final velocity. The energy audit reports negative endpoint contact work and a separate numerical term Σ m|Δv|²/2. The latter includes dissipation from the first-order time step. Neither becomes heat or damage.

BallRest optionally reuses a whole stationary packet after a stationary-to-stationary step. Velocity and spin must be zero. The same IDs, order, centres, radii, densities, planes, gravity and duration must still match. The solver validates the bodies and advances clocks on every reuse. It keeps the support receipt but runs no search or impulse iterations. No cache is necessary to resume. The benchmark checks byte-identical body checkpoints after cached and eager stepping. Changing one support invalidates the entire packet.

### Gravity cost

Start aligned cubic arrays inside a square bin. The bottom layer starts 0.125 m above the floor, with 0.08 m gaps between layers. Run 60 ticks per phase. Compare one second of stationary eager stepping with the same second using retained support. Remove one bottom sphere at the central column and run the remaining bodies for one more second. The removed sphere and its energy leave before that phase's audit. All remaining centres are checked against their individual expected endpoints.

| Phase | Bodies | Mean µs | First µs | p95 µs | Max µs | Reused ticks |
|---|---:|---:|---:|---:|---:|---:|
| Drop | 27 | 9.40 | 19.9 | 43 | 63.3 | 44 |
| Rest, eager | 27 | 42.65 | 43.9 | 47.7 | 58.1 | 0 |
| Rest, retained | 27 | 2.85 | 3 | 2.9 | 3.5 | 60 |
| After removal | 26 | 19.24 | 42.8 | 40.7 | 43.8 | 31 |
| Drop | 125 | 59.16 | 110.6 | 250 | 466.7 | 40 |
| Rest, eager | 125 | 352.58 | 352.2 | 367.5 | 391.9 | 0 |
| Rest, retained | 125 | 12.80 | 12.8 | 12.9 | 16.8 | 60 |
| After removal | 124 | 170.29 | 365.6 | 354 | 418.3 | 31 |
| Drop | 1000 | 1778.34 | 986.9 | 10798.5 | 18689.1 | 33 |
| Rest, eager | 1000 | 10775.46 | 10666.2 | 10958.1 | 11384.5 | 0 |
| Rest, retained | 1000 | 101.69 | 103.1 | 102.9 | 106.5 | 60 |
| After removal | 999 | 5173.88 | 10743.5 | 10764.5 | 10855 | 31 |

In the 1,000-sphere drop, endpoint contact loss was 1,539.55 J and the implicit step accounted for 3,218.30 J. The audit closes, but numerical dissipation is substantial. After removing a base sphere the nine directly above it dropped 1 m, releasing 88.29 J. Across all runs the maximum final height error was below 3.6 × 10⁻¹³ m, momentum error below 1.9 × 10⁻⁷ N s and energy discrepancy below 1.5 × 10⁻⁸ J. These are structured fixtures. The separate playable fourteen-ball pyramid exercises sloped contacts and side-wall release at 240 Hz.

### Measurement scope and next test

Windows x64, Ryzen 7 7800X3D, LLVM MinGW Release, C++20, one CPU thread. Same excluded warmup and three-run median protocol for both harnesses, nearest-rank percentiles. Timers include staging, validation, discovery, solution, statistics and body publication. They exclude game rendering, input, disk and external audits. The impact CSV includes separate fixture creation and RBD1 encode/decode times, body vector capacity and record payload bytes. Temporary bounds, contact and sort storage, caches and allocator overhead are extra. Neither harness measures peak process memory.

The retained 1,000-body control is about 106× cheaper than eager rest. **Only nine bodies fall after support removal, yet the first tick still takes about 10.7 ms.** Next compare local invalidation with this full rebuild, including bridge loads and irregular packing where changes propagate sideways. Measure work saved and verify every accepted reaction against an eager solve. General oriented solid contact, tipping, frictional piles, moving boundaries and resilient materials remain open.

```powershell
cmake --build build --target rigid_body_tests impact_tests settling_tests impact_lab_tests impact_bench settling_bench
ctest --test-dir build -R "rigid_body|impact|settling" --output-on-failure
& build/impact_bench.exe
& build/settling_bench.exe
```
