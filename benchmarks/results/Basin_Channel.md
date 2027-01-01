# W6d · A finite pool at the end of a moving channel

27 December 2026, following 1811309. [Interface](../../engine/simulation/water/basin_channel.hpp) · [Joint step](../../engine/simulation/water/basin_channel.cpp) · [Face flux](../../engine/simulation/water/channel.cpp) · [Playable fixture](../../examples/tailwater.cpp) · [Checks](../../tests/basin_channel.cpp) · [Benchmark](../basin_channel.cpp) · [51 recorded runs](2026-12-27-basin-channel.csv)

**The warm basin first pushes water back up the channel. After 18.15 seconds the current reverses and starts refilling it.** Retaining the basin as a single settled volume saves about 18% of the step cost against a longer resolved reach in this comparison. It also delays reversal by 2.07 s and more than halves the peak return flow. A fast response from a pool at rest comes with a measurable loss of wave behaviour.

## Try it

Open Natural Water Lab in [Microvoxel](../../games/microvoxel/README.md) or [Traditional 3D](../../games/traditional_3d/README.md). Press **8** for a fresh junction and **F** for diagnostics. In the undisturbed release, positive discharge crosses the gate from left to right into the basin.

| Time | Pool level | Gate discharge | Combined water |
|---:|---:|---:|---:|
| Start | 3.250 m | No completed step | 108 m³ |
| 10 s | 2.130 m | −1.162 m³/s | 108 m³ |
| 20 s | 1.977 m | +1.808 m³/s | 108 m³ |

- Press **D** to close the gate. **B** adds 12 m³ of warm water to the basin. Water above its 3.75 m rim leaves through an explicit overflow receipt. **R** withdraws up to 12 m³. Drain the basin below the channel surface and open the gate again.
- **A** adds 8 m³ of cold water upstream when there is room in the first four sections. The 2.75 m depth limit restricts that intervention only. The reach has reflective sides with no overtopping.
- **F5 / F9** save and restore the experiment in motion. The gate, current and water persist. **6** and **7** still start independent channel and flotation controls.

## What moves across the interface

The [W6b channel](Channel.md) samples its bed through shared geometry queries. Its 36 sections each span one metre of length and two metres of width. The 6 × 4 m [settled basin](../../engine/simulation/water/basin.hpp) and channel share a 1 m bed elevation in this example. Their initial water depths are 2.25 and 0.75 m respectively, with 54 m³ in each. The basin starts at 30 °C and the reach at 12 °C.

The terminal face uses the same hydrostatic reconstruction and local Lax–Friedrichs flux as the other faces. At each substep the basin supplies its actual depth and zero longitudinal velocity. This assumes immediate dissipation of directed movement in the pool. A sill exposes only depth above the higher bed. Closed fractions reflect flow. The wave-speed limit includes the pool's depth and its storage area divided by channel width. A small elevated donor can run down without releasing water it does not have. Sub-roundoff transfers below eight double epsilons of the larger adjacent mass are skipped before any debit.

A signed transfer debits the old donor once and carries the donor's share of sensible heat. Channel water in motion still belongs to that section. Excess incoming water leaves the pool without mixing with its retained water first. The staged cells, receiver and overflow publish only after all checks succeed. A failed depth check elsewhere in the reach discards a prepared pool transfer. One BCH1 record holds the box, gate, last mean junction discharge, pool, spill, external supply and withdrawals, with the complete CHN1 reach. TAL1 binds this to the playable layout. The standalone CHN1 stores only internal face rates. Use `BasinChannel::discharge()` at the terminal.

The total signed impulse on the reach includes the closed end, bed, gate and pool boundary. The terminal contribution includes hydrostatic load even in equilibrium. The pool has no directed momentum state, so this reaction goes to the stationary surroundings. Mechanical energy includes gravity and the resolved current. Loss combines numerical dissipation, settlement and any energy exported with overflow. It does not turn into sensible heat here.

[Headless tests](../../tests/basin_channel.cpp) cover still water over a raised bed, equal heads with a moving current, a quarter-open gate, a perched donor approaching empty, multiple substeps, thermal overflow, two independent gates, rejected publication and restart before and after reversal. A separate test stages a 24 m³ transfer from the [W6a valley](Natural_Water.md) lake at 20 s. It advances both experiments for three seconds, saves, restores and returns 24 m³. A proposed 60 m³ delivery without an overflow destination fails on both sides. This is an operator transfer between independent beds. The landscape has no automatically discovered connection to the laboratory channel.

## Matched comparison

A [second run](../basin_channel.cpp) replaces the basin with another 12 m of two-metre-wide reach at matching initial depth, temperature, area and inventory. Its far end reflects. This tests the cost and consequence of retaining a travelling wave. It also changes the shape of the end storage. Neither model is a measured real river. The step is 1/60 s, the duration 60 s. Arrival is the first change in depth exceeding 1 cm at x = 18.5 m. Reversal requires a first discharge above 0.01 m³/s in magnitude and a later one above that threshold in the other direction. Dashes denote no qualifying event within the run. Each pair lists **settled pool / resolved extension**.

| Intervention | Arrival s | Reversal s | Mean µs per step |
|---|---:|---:|---:|
| Level, 1 m deep | — / — | — / — | 0.030 / 0.027 |
| Warm basin release | 2.98 / 2.93 | 18.15 / 16.08 | 1.563 / 1.904 |
| 1.5 m upstream, 0.25 m in pool | 2.88 / 2.88 | 17.58 / 14.65 | 1.561 / 1.945 |
| First 4 m at 2 m depth, rest 1 m | 2.33 / 2.33 | 12.35 / 13.32 | 1.552 / 1.891 |
| Release, closed 2–10 s | 2.98 / 2.93 | 19.93 / 18.87 | 1.573 / 1.918 |
| Release at quarter width | 3.80 / 3.78 | — / 47.77 | 1.550 / 1.902 |
| Level, add 12 m³ to tail at 5 s | 8.42 / 8.38 | 23.58 / 21.13 | 1.442 / 1.774 |
| Dry reach, 1 m in pool | 4.00 / 3.83 | 39.20 / 32.00 | 1.567 / 1.907 |

During the release, the gauge warms by more than 0.25 °C at 6.23 / 5.23 s. Both models initially discharge −7.047 m³/s. Peak return is +1.824 / +4.027 m³/s. The quarter-width extension only just crosses the return threshold at +0.0127 m³/s. In a separate full-rim trial, 3 m of water upstream pushed 18.005 m³ over the basin rim. There is no matching overflow boundary in the longer channel.

Across the recorded cases, maximum mass error was 1.75 × 10⁻¹⁰ kg and maximum sensible heat error was 3.06 × 10⁻⁵ J or less. The largest step discrepancy between tail volume change including spill and integrated interface flux was 2.37 × 10⁻¹⁴ m³ or less. Momentum change matched the applied impulse within 1.44 × 10⁻¹⁰ N s. No step increased measured mechanical energy after external interventions. The CSV uses −1 for missing times. Tail elevations for the longer reach are area means. The separate terminal impulse column applies only to the coupled model.

## Cost and reproduction

Windows x64, Ryzen 7 7800X3D, single-threaded LLVM MinGW C++20 Release, direct build at `-O3 -DNDEBUG`. One warm-up and three repeats. Medians across repeats except the worst individual step. A second run reproduced all 27 non-timing fields in all 51 rows. Rerunning the [W6b benchmark](../channel.cpp) through the unchanged public interface also matched the [archived controls](2026-12-27-channel.csv) on every non-timing field across all 42 rows.

| Warm release | Pool | Extension |
|---|---:|---:|
| CPU µs per simulated second | 93.8 | 114.2 |
| p95 / p99 / worst tick µs | 1.7 / 1.8 / 9.9 | 2.0 / 2.0 / 12.5 |
| First tick µs | 1.7 | 1.7 |
| Retained bytes | 1,904 | 2,120 |
| Checkpoint bytes | 1,752 | 2,096 |
| Setup / save / rebuild and restore µs | 5.0 / 7.5 / 9.7 | 5.0 / 6.0 / 9.0 |

Step timing includes staging, advancement and publication. Audits, rendering, intervention and checkpoint costs are separate. Storage counts solver objects and vector capacities, excluding allocator metadata, terrain and temporary buffers. Activation samples the first step after raising the tail or reopening the gate in those two trials, otherwise the first tick. Idle and gate-command times approach timer resolution.

```powershell
cmake --build build --config Release --target basin_channel_tests basin_channel_bench
ctest --test-dir build -R "^basin_channel$" --output-on-failure
.\build\basin_channel_bench.exe
```

**Limits.** One rectangular vented pool in the channel frame, one terminal opening, a fixed channel bed and one optional internal gate. The solver does not carry waves, currents or stratification inside the basin. Where timing of reflected currents matters, keep the relevant section resolved and test the boundary farther away.
