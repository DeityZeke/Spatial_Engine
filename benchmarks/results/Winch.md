# W5b geared sluice winch

27 December 2026, following 73376e3 · [Trials](2026-12-27-w5b-winch.csv) · [Population](2026-12-27-w5b-population.csv) · [Playable controls](../../games/clearing/README.md#geared-winch) · [Harness](../winch.cpp)

**A 6 Nm crank stalls with 36 teeth driving 36 and raises the same gate with 18 driving 54.** Try [Sluice Lab](../../games/clearing/README.md#sluice-lab) trials 7 and 8. The two meshes use the same shaft centres. Trial 9 opens with 5.7 Nm after a short delay. Water escapes through a 20 mm gap, reducing the guide friction until the gate can rise.

![Crank, meshing gears and gate rack in Sluice Lab](../../games/clearing/winch.png)

## What changes the effort

The [W5a gate](Sluice.md) carries a 10 kg counterweight against a 20 kg blade. A 0.25 m wide blade separating 800 and 200 L initially feels 735.75 N sideways. The guides can hold 73.575 N vertically. Starting an upward stroke requires more than 98.1 + 73.575 = 171.675 N at the rack. The rack pinion advances 20 × 32 mm per turn. For reduction n = driven teeth / driving teeth, the input angle per metre is k = n / r where r = 0.32 / π m. A torque T contributes kT newtons. Divide 171.675 N by k to obtain the two breakaway torques below.

The [lab](../../game/laboratories/sluice_lab.cpp) takes tooth counts and both rotating inertias from the engine's [gear profiles](../../engine/simulation/mechanics/gears.cpp). Gear module is 8 mm. Web openings and the mounted shafts contribute to inertia. Trim, the crank handle, rack pinions and the counterweight linkage add no separate rotating mass. The pair has ideal continuous engagement and a fixed ratio during a trial. Use the peg experiments for intermittent contact.

[Shaft and gate](../../engine/simulation/water/sluice.cpp) share one motion coordinate. The extra inertia expressed as mass is (Jout + n² Jin) / r². The two pairs add 9.573 and 26.760 kg respectively. The 3:1 pair needs three times as much crank travel for the same lift. The crank can turn backwards under the gate's weight.

Every accepted movement segment accounts for crank work T Δθ. Apply dry brake torque against rotation. Only the effort left after rotor acceleration reaches the rack. The gate credits that signed work once. An impact stops the blade and both shafts, with separate losses. The displayed combined balance cancels the internal rack transfer. The separate numerical checks use the sum of absolute residuals to prevent cancellation from hiding an error. At rest a drive can support torque indefinitely with no additional work.

## Six-second tests

The table reports 60 Hz observations. Times are first observed motion or stop. All trials use a 10 kg counterweight unless stated.

| Pair and initial condition | Effort to start, Nm | Input, Nm | First motion, s | Fully open, s | Net transfer, kg |
|---|---:|---:|---:|---:|---:|
| Equal | 17.487 | 6 | — | — | 0 |
| Equal with 22 kg | 5.496 | 6 | 0.017 | 1.117 | 300 |
| 3:1 sealed | 5.829 | 5.7 | — | — | 0 |
| 3:1 with 20 mm opening | 5.729 | 5.7 | 0.350 | 1.617 | 300 |
| 3:1 ordinary lift | 5.829 | 6 | 0.017 | 1.167 | 300 |
| 3:1 reversed tanks | 5.829 | 6 | 0.017 | 1.167 | −300 |
| 3:1 higher input | 5.829 | 7 | 0.017 | 0.800 | 300 |
| 3:1 brake from 0.5 to 1.5 s | 5.829 | 6 | 0.017 | 2.400 | 300 |

- Ordinary lift used 53.014 J of input. The gearbox delivered 47.372 J to the rack and lost 5.642 J of shaft energy at the upper stop. The rack lifted the net weight by 29.43 J, dissipated 11.617 J at the guides and lost 6.325 J at impact. The separate 882.9 J reduction in water potential dissipated in the flow.
- At 2 s reduce input to +1 Nm. The gate pulls the input backwards and returns 8.836 J through the crank, closing at 2.783 s. Applying −6 Nm instead actively drives the descent. Total positive work across both strokes then reaches 106.029 J.
- Release at 2 s with the pin installed. The gate catches at 2.517 s. Water continues flowing. Remove the pin at 4 s and the gate closes by 4.367 s after 245.99 kg net transfer.
- The [independent check](../../tests/sluice.cpp) computes acceleration at the input shaft with smooth guides, then tests braking, return work, collision losses, invalid edits and 2,400 randomized steps with checkpoint replay. The [game tests](../../tests/sluice_lab.cpp) cover all nine trials. All 33 histories at 60, 240 and 960 Hz had combined imbalance below 1.9 × 10⁻¹¹ J. Negative time in the CSV indicates an absent event.

## Population

1,000 independent geared gates start sealed at 5.7 Nm. After 30 of 120 ticks, change zero, one or all inputs to 6 Nm. One warmup sweep then five measured runs, taking the median per statistic. The wall-clock timer includes edits, polling, coupled solves and counters. Allocation, checkpoints, rendering and final audits are outside the timer. Each gate is polled even when stationary.

| Inputs changed | Mean µs/tick | Activation µs | p95 µs | Intervals | Rest calls |
|---:|---:|---:|---:|---:|---:|
| 0 | 7.915 | 7.9 | 8.0 | 0 | 120,000 |
| 1 | 8.162 | 8.3 | 8.3 | 361 | 119,910 |
| 1,000 | 145.922 | 191.5 | 225.8 | 361,000 | 30,000 |

1,000 owners occupy 288,000 contiguous bytes. Their WGC1 checkpoints total 304,000 bytes. Coupling uses a rigid gear train driving a rack. Cable slack, wear, fluid momentum, a dynamic upstream motor and downstream power recovery are open. The crank is an external torque boundary. Returned energy is measured there.

## Reproduction

Windows x64 Release, LLVM MinGW C++20, one thread on a Ryzen 7 7800X3D. The benchmark uses the game fixture without rendering.

```powershell
cmake --build build --target winch_bench sluice_tests sluice_lab_tests
ctest --test-dir build -R sluice --output-on-failure
& build/winch_bench.exe
& build/winch_bench.exe --population
```
