# W3 primed pipe and water counterweight

27 December 2026 · following e23edda · [Pipe CSV](2026-12-27-w3-line.csv) · [Counterweight CSV](2026-12-27-water-lever.csv) · [Pipe controls](../../tests/water_line.cpp) · [Coupled controls](../../tests/lever_lab.cpp)

**A valve changed which end of a balanced lever fell.** Two carriages, each 4 kg dry with 2 kg of water, remained at +0.03 radians while isolated. Opening the connecting pipe carried water into the lower left vessel. This increased its gravitational moment and further lowered its port. With no applied drive, the beam reached +0.25 radians, the left vessel held all 4 kg and the right stood empty. The pipe retained its own 1.98418 kg throughout. Reversing the beam required external work.

## Pipe controls

[WaterLine](../../engine/simulation/water/water_line.hpp) has one primed circular path. Pressure response is immediate. The water is displaced in longitudinal order. Temperatures distinguish the stock. Reversal withdraws at the other end of the same sequence. The [companion transit control](../../docs/research/Water_and_Fluids.md#evidence-from-other-implementations) motivated checking arrival separately from total transfer. All numbers below are from Spatial Engine.

- **S-09.** The 10 m × 100 mm pipe held 78.53981634 kg. Isolation preserved the full contents. A rupture delivered all mass and sensible heat once. An open valve, insufficient collection space or repeated rupture failed without an extra receipt.
- **S-10.** A 0.25 m² donor held 200 kg and a 0.5 m² receiver held 100 kg. Both reached 0.4 m after 100 kg moved. Flow declined to zero. The integral of head loss was 294.3 J. Compare against the square of a linearly declining square root of head at 50 ms intervals and one 30 s advance.
- **Transit.** At 1 kg/s through a 4 kg path the receiver got resident 66 °C water for the first four seconds. The fifth second delivered 14 °C inlet water. A second case used a 1 kg warm pulse between cold runs. After half a kilogram of forward displacement and 40 s isolated, 1.5 kg came back cold before the warm pulse emerged. A mixed-path shortcut would deliver heat too soon.
- **Limits.** Only completely filled lines with constant section and well-mixed finite end stores. The vented mode assumes ports at the floor. Regulated mode prescribes pressure independent of remaining stock. No air admission, partial fills, inertia, water hammer, elbows, friction calibration or live leak. Isolation and rupture transfer the entire stock to an eligible receiver in a single edit. The 10 m drawing compresses length fivefold. Its capacity uses true length.

## Advancement cost

[Workload](../water_line.cpp) runs 30 s from 140 and 20 kg, with 65 and 12 °C stores and a 2 m × 150 mm line initially at 12 °C. Effective area is 0.004 m². Balance uses two vented 0.16 m² columns. Regulated ends hold +0.5 m differential head until depleted. Reversal closes at 3 s, reopens at half aperture under −1 m added head at 4 s and returns to unbiased full aperture at 7 s.

| Trial | Gross kg | Net kg to right | Head loss J | 1 Hz µs | 60 Hz µs | 240 Hz µs |
|---|---:|---:|---:|---:|---:|---:|
| Balance | 60 | 60 | 220.725 | 1.7 | 56.2 | 224.8 |
| Regulated | 140 | 140 | 686.700 | 2.0 | 77.9 | 310.3 |
| Reversal | 100.532 | 60 | 419.534 | 2.1 | 85.4 | 351.1 |

Times cover the entire 30 simulated seconds. Medians of five warmed runs on Windows x64 Release, Ryzen 7 7800X3D, LLVM MinGW, one thread. Sum wall time across one-second windows including interventions, staging, advancement and endpoint statistics. Exclude construction, audits between windows, serialization, drawing and file I/O. The 1 Hz measurements are close to timer granularity. Each path contained at most two runs. Do not extrapolate to many fronts or a network.

All endpoints agreed within 10⁻⁷ kg and 0.002 J of the 240 Hz control for net transfer and right-tank sensible heat. Largest sampled total errors were below 6 × 10⁻¹² kg and 2.4 × 10⁻⁶ J. The regulated receiver filled at 240 Hz with about 2 × 10⁻¹² kg remaining upstream. The 1 Hz comparison works because the input events fall on exact interval boundaries and head is linear in transferred volume. The lever changes head continuously.

## Moving ends

[Lever Lab water trial](../../games/clearing/README.md#lever-lab) connects two upright 0.025 m² vessels at equal offsets below the pins. The sum of the riser lengths is constant. The line is full, 32 mm inside, with 0.0007 m² effective opening. Its own distributed weight, fluid inertia, flex work, vertical momentum exchange and sloshing are omitted. Its stock participates in mass and sensible heat accounting. The moving tanks supply the changing mechanical load.

[The comparison](../water_lever.cpp) starts closed, opens at 1 s, applies −40 N·m from 4 to 6 s in the reversal case, then coasts until 8 s. Per step, first displace at the current pose, then integrate the [guided lever](Guided_Lever.md) with updated masses. Recompute port elevation for the next step. Include gravitational potential of each water column above its floor as mg × depth / 2. Equal arm lengths make the exchange of water between opposite vertical velocities neutral in kinetic energy magnitude. The port-height contribution to flow is internal. Count axle work once and book hydraulic loss and stop loss separately. No loss is converted into thermal energy.

| Rate | Left kg at 2 s | Angle rad at 2 s | Final stop loss J | Final flow loss J |
|---:|---:|---:|---:|---:|
| 30 Hz | 2.893026 | 0.232934 | 8.09377 | 18.10313 |
| 60 Hz | 2.893364 | 0.227620 | 8.10317 | 18.09374 |
| 240 Hz | 2.893470 | 0.223667 | 8.10681 | 18.09010 |
| 960 Hz | 2.893476 | 0.222683 | 8.10649 | 18.09042 |

All rates ended at the opposite stop with 4 kg on the right to reporting precision and 20 J of axle work. At 60 Hz the intermediate angle led the 960 Hz control by about 0.28°. The largest energy discrepancy was below 7 × 10⁻¹¹ J. The control shares the same approximations. A small accounting residual alone cannot establish the accuracy of the motion.

## Reproduce

With the clearing enabled, run from the repository root in a Release build.

```powershell
cmake --build build --target water_line_bench water_lever_bench water_line_tests pipe_lab_tests lever_lab_tests
ctest --test-dir build -R 'water_line|pipe_lab|lever_lab' --output-on-failure
build/water_line_bench.exe
build/water_lever_bench.exe
```
