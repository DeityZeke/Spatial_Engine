# M4a · Connected supported transmissions

27 December 2026 · following dced411 · [Engine](../../engine/simulation/mechanics/shaft_network.hpp) · [Tests](../../tests/shaft_network.cpp) · [Harness](../../benchmarks/shaft_network.cpp) · [Raw results](../../benchmarks/results/2026-12-27-m4a-network.csv)

**One brake at the far corner stopped a 400-shaft assembly.** With the brake still applied, shifting that corner gear out of mesh let the other 399 shafts accelerate. The mechanism was a connected lattice with 760 gear meshes at startup, including redundant paths around each square. This is an ideal, headless transmission control. The work ends at the load.

## Scope and ownership

The [power contract](../Industrial_Transport_and_Networks.md#7-electrical-and-mechanical-power) and [fidelity research](Simulation_Fidelity.md) call for separately accountable work, stable identity and motion that continues independent of presentation. Related checks cover parts of F-02, F-37 and S-24 in the [verification catalog](../Verification_and_Benchmarking.md).

- [M1b](../../engine/README.md#external-gears) has a single ideal spur pair. [M1e](../../engine/README.md#rotor-trains) allows geometric contact between three supported shafts. Its direct solver enumerates active sets among up to 32 unilateral constraints. Increasing its coordinate count would make those enumerations expensive. [M1t–M1w](../../engine/README.md#phase-dependent-transmission) also show that a cheap retained profile needs explicit validity and phase checks.
- M4a starts with intact external spur gears on parallel bearings. One gear per axle, 18–160 teeth, 25 mm module, 40 mm face, 25 mm shaft radius and 7,870 kg/m³ density. The existing involute, axle and window geometry supply each inertia. The service accepts 1–1,024 axes. IDs are unique and persistent. Input order fixes local indices and reduction order.
- Build candidate edges from overlapping tip circles. Reject a candidate unless the pitch circles meet. Demand compatible tooth phase at each coplanar mesh. Two axial planes are 90 mm apart. Sliding a single gear is an instantaneous external edit with no change of spin inertia. Reject a new mesh that lacks phase or speed agreement. Any rejected operation leaves the accepted state unchanged.
- Copies share the immutable candidate graph and inertias. Controls, angular state, axial placement, time and work are private. Control edits settle per-load receipts and replace reflected effort without reconstructing geometry. A slide also regroups connected axes from their accepted angles and velocities. Checkpoints store physical state and reconstruct the graph on load.
- The sibling [comparison index](SpatialLab.md) leads to EF.4B and EF.4B-performance. Their distinction between registered paths and active connections informed the comparison of shared layout with changing engagement. No external implementation or timing was imported.

## Reduction and accounting

For each component choose one root. Across a mesh, multiply the signed root speed ratio by the negative driving tooth count divided by the driven tooth count. With a single gear per shaft, the magnitude telescopes to root teeth divided by local teeth. Use that quotient directly and check every revisited axis for consistency. Reject a contradictory cycle. Each shaft contributes inertia exactly once, regardless of its number of paths to the root.

For local speed ratio r, inertia and viscous drag reflect with r², passive torque capacity with |r|, and signed drive with r. Advance the resulting coordinate with the [analytical shaft kernel](../../engine/simulation/mechanics/mechanics.cpp), splitting stops and reversals. Opposing drives can simultaneously supply and absorb power. Their cancelled torque magnitude times absolute root travel contributes equally to both receipts. Each useful load receives only its resistance times its own absolute angular travel. An aggregate mesh torque can be recovered from each moving axle's inertia, acceleration and external effort. Individual reactions around redundant loops and static holds are indeterminate in this model.

Tests compare a pair against M1b and a four-gear cycle against integrated generalized impulse, individual kinetic energies, useful work and zero summed internal mesh power. They cover opposing drives, reversal, repeated readout, moving withdrawal, aligned return, failed re-engagement, malformed controls, corruption and restart. After restoring an active split network, 100 more steps led to byte-identical checkpoints. The benchmark also checks a half-second resumed advance.

## Experiment and results

Ryzen 7 7800X3D, Windows x64, LLVM MinGW C++20 Release, one thread. A rectangular lattice alternates 24 and 36 teeth at 0.75 m centre spacing. The 20 × 20 case spans 14.25 m between outer shaft centres in each direction. Both count and extent change here. This experiment does not isolate extent from population.

Every rotor starts with 1 Nm useful resistance, 0.01 Nm dry resistance and 0.08 Nm per rad/s viscous drag. For N shafts, the first drive applies 2N Nm. At 2 s every third load starting with index 1 doubles. At 4 s the last shaft brakes at 20N Nm. At 6 s its gear withdraws. At 8 s the drive reverses to −3N Nm. At 10 s shaft index 2 adds +N Nm. End at 12 physical seconds, 720 steps at 60 Hz.

**Timing in microseconds per assembly.** Five repeats following one warmup. Each timed tick covers 32 independent copies of the full connected assembly to improve timer resolution. Values are medians across repeats of each statistic for the batch time divided by 32. The update includes edits, retesting phase after withdrawal, advancement and receipts. The separate read covers all angles, kinetic energies and useful receipts plus the audit. No renderer, general collision discovery, geometry damage or publication to another process.

| Shafts | Meshes | Mean | p95 | p99 | Max including edits | Median full read |
|---:|---:|---:|---:|---:|---:|---:|
| 10 | 13 | 0.071 | 0.091 | 0.116 | 1.01 | 0.019 |
| 50 | 85 | 0.078 | 0.088 | 0.119 | 3.49 | 0.072 |
| 100 | 180 | 0.086 | 0.088 | 0.109 | 6.36 | 0.141 |
| 400 | 760 | 0.139 | 0.094 | 0.122 | 24.33 | 0.591 |

Only five ticks contain edits, so p99 misses nearly all of the cost of regrouping. For 400 shafts the median setup took 7.67 ms, copying the qualified machine 9.90 µs, checkpoint encoding 103.1 µs and restoration 7.70 ms. The split checkpoint occupied 35,308 bytes. This measures encoded bytes only. Construction uses all pairs, an edit scans the affected machine, and steady advancement touches one coordinate per connected component. Complete reads still scale with shaft count.

Every size stopped by 6 s. The 400-shaft root resumed to 0.342 rad/s by 8 s and finished in reverse. Useful work over 12 s was 1,773.28 J. Across all sizes, summed kinetic energy closed the ledger within 1.4 × 10⁻¹¹ J and individual load receipts matched the aggregate within 1.2 × 10⁻¹¹ J.

```powershell
cmake --build build --target shaft_network_tests shaft_network_bench
ctest --test-dir build -R shaft_network --output-on-failure
& build/shaft_network_bench.exe
```

## Next bounded experiments

1. Compare a three-shaft branch to the geometric train through reversal and a sudden brake. Hand off one uncertain edge to contact while keeping qualified neighbours reduced. Invalidate on contact release, damage, changed mounting or loss of traction. Track insertion timing and reflected impulses.
2. Keep extent fixed, vary branch count and proportion of idle islands, and test concurrent control edits. Compare local regrouping against full reduction under component splits and joins. Retain a complete physical replay control.
3. Couple a finite drive through an explicit work port. Add a physical obstruction, then test withdrawal under load. An applied brake in this control does not establish geometric jamming, impact, belt slip, elastic shafts, tooth damage or safe re-engagement under load.
4. Build toward the [workshop](../todo/Mechanical_Physics_and_Engineering.md) with a flywheel, controllable branches, reciprocating load and later tension elements. Keep production recipes separate from exported mechanical work.
