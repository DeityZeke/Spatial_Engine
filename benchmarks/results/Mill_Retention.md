# M1t · Windmill before and after retention

27 December 2026 · following 690254f · [Mill Lab](../../games/clearing/README.md#mill-lab) · [Engine](../../engine/README.md#retained-peg-crossing) · [Regression tests](../../tests/mill_retention.cpp) · [Previous population measurements](Mechanical_Scale.md)

**100 running windmills at 14 m/s fell from 16.56 to 8.85 ms per tick with identical saved states.** Retaining the geometry removed 96% of the candidate pairs without changing the integration steps. A second experiment used larger intervals based on actual shaft rates and analytical rim contacts. It reached 0.90 ms at a 3 mrad limit and 0.46 ms at 10 mrad. The latter changed six reconnection decisions. Keep the detailed solver as the control. Use **F** for the matched comparison. The interval experiments remain headless.

## What changed

- **Detail 3** runs the full geometric reference at the original 0.003 rad limit. The controls here were rerun with the same instrumentation as the candidates.
- **Retain 3** verifies the two regular rings, full-turn clearance of the supports and a bound on which pegs can reach each other. Shaft phase selects nine possible pairs per check from 225. Contact still depends on actual separation, current velocity, steering and resistance. No imposed ratio or permanent engagement. The general end solver remains available. **Retain 10** changes only the angular limit to 0.010 rad.
- **Local 3** and **Local 10** permit 0.003 and 0.010 rad respectively on each moving ring in the carrier frame. They predict an interval from the local rates, solve at that interval and verify the displacements before acceptance. Overruns retry under the original energy bound. A closed-form rim-to-side calculation replaces general distance where the closest point lies inside the opposite cylinder's length. This combines two changes. The measurements do not isolate their individual contributions.
- An unsupported ring, invalid clearance or separated axis uses detailed discovery. A successful support edit checks the geometry anew. A blocked edit preserves the previous state. Reversal reevaluates both flanks from phase. A missing peg opposite the startup contact, an oversized peg and a displaced peg all failed qualification. Stress damage, compliance, wear and arbitrary peg layouts remain outside this shortcut.

## Population comparisons

Mean wall milliseconds per tick for 100 independent machines on one thread, including pressure sampling and interval work. At 60 Hz the entire tick is 16.67 ms. This measures only the machinery. Startup covers the first 0.5 s. Early covers 0.5–2 s. Late runs restore the same eight-second detailed checkpoint and measure 8.5–10 s. Unless specified, wind is 14 m/s. The fixed head starts aligned. The free head starts at 45°. Mixed repeats free, braked, disconnected and calm. Changed rows cover the last second, when an intervention starts at tick 120 or spreads over 30 ticks.

| Mean ms per 60 Hz tick | Detail 3 | Retain 3 | Retain 10 | Local 3 | Local 10 | Detail / Local 10 |
|---|---:|---:|---:|---:|---:|---:|
| Free, startup | 2.835 | 1.462 | 0.883 | 0.360 | 0.290 | 9.76× |
| Free, early | 4.231 | 2.309 | 1.204 | 0.391 | 0.291 | 14.56× |
| Fixed head, early | 4.497 | 3.113 | 1.244 | 0.482 | 0.333 | 13.52× |
| Free, late | 16.558 | 8.853 | 4.573 | 0.902 | 0.458 | 36.16× |
| Free, late at 24 m/s | 54.393 | 19.553 | 10.515 | 2.406 | 0.931 | 58.39× |
| Still, calm | 0.420 | 0.241 | 0.233 | 0.229 | 0.228 | 1.84× |
| Mixed, early | 3.755 | 2.970 | 1.200 | 1.884 | 0.753 | 4.99× |
| Turn wind and increase load | 11.442 | 6.320 | 2.468 | 0.706 | 0.383 | 29.90× |
| Same, staggered | 9.947 | 5.365 | 2.449 | 0.678 | 0.370 | 26.90× |
| Start wind | 2.930 | 1.270 | 0.870 | 0.339 | 0.273 | 10.72× |
| Same, staggered | 2.352 | 1.102 | 0.678 | 0.324 | 0.272 | 8.66× |
| Disconnect and try to reconnect | 4.645 | 4.613 | 1.604 | 4.412 | 1.572 | 2.95× |
| Same, staggered | 5.500 | 4.666 | 1.699 | 3.040 | 1.194 | 4.61× |

The faster the pegs travel, the more intervals are still required. At 24 m/s the late p95 was 92.02 ms for Detail 3, 54.56 ms for Retain 3, 3.40 ms for Local 3 and 1.22 ms for Local 10. Disconnected gear tests retain little benefit at the same step limit. All sleeves were successfully lowered in the synchronized trial. All attempted returns 20 ticks later were blocked. Those edits still allocate during validation.

| Mean ms per tick | Detail 3 | Retain 3 | Retain 10 | Local 3 | Local 10 | Detail / Local 10 |
|---|---:|---:|---:|---:|---:|---:|
| 1 at 14 m/s | 0.1703 | 0.0945 | 0.0542 | 0.0093 | 0.0072 | 23.60× |
| 10 at 14 m/s | 1.616 | 0.868 | 0.461 | 0.092 | 0.046 | 35.21× |
| 100 at 14 m/s | 16.558 | 8.853 | 4.573 | 0.902 | 0.458 | 36.16× |
| 1 at 24 m/s | 0.5335 | 0.2017 | 0.1188 | 0.0248 | 0.0098 | 54.50× |
| 10 at 24 m/s | 5.244 | 1.909 | 1.065 | 0.246 | 0.094 | 55.77× |
| 100 at 24 m/s | 54.393 | 19.553 | 10.515 | 2.406 | 0.931 | 58.39× |

One and ten mills have one run each. For 100 mills the tables use the median of each statistic across three runs. The 14 m/s late mean ranged from 16.46 to 16.79 ms for Detail 3 and 8.85 to 8.89 ms for Retain 3. Each mode uses the same configuration across repeats. Independent mills that start at the same phase produce correlated bursts. Staggered controls intentionally change the input schedule.

## Full measurements for 100 running mills

14 m/s, 90 ticks from 8.5 s. Setup includes constructing the population from the shared eight-second save. The cost of producing that common save is excluded. Reads, saves, restore checks and grid scene generation occur after all three windows, at 11 s. Those whole-population values repeat on each phase row. CPU time has coarse OS granularity. With 90 observations the nearest-rank p99 equals the maximum.

| Timing | Detail 3 | Retain 3 | Retain 10 | Local 3 | Local 10 |
|---|---:|---:|---:|---:|---:|
| Setup incl. restore, ms | 3.5736 | 3.3679 | 3.4693 | 3.2582 | 3.2075 |
| Policy setup within that, ms | 0.0003 | 0.0860 | 0.0862 | 0.0827 | 0.0838 |
| Wall per 90 ticks, ms | 1490.262 | 796.740 | 411.577 | 81.145 | 41.218 |
| CPU per 90 ticks, ms | 1500.000 | 796.875 | 406.250 | 78.125 | 31.250 |
| Wall per simulated second, ms | 993.508 | 531.160 | 274.384 | 54.097 | 27.479 |
| CPU per simulated second, ms | 1000.000 | 531.250 | 270.833 | 52.083 | 20.833 |
| Mean tick, ms | 16.5585 | 8.8527 | 4.5731 | 0.9016 | 0.4580 |
| Median tick, ms | 12.4837 | 4.5649 | 5.3275 | 0.8453 | 0.4328 |
| p95, ms | 28.8107 | 20.8236 | 7.0098 | 1.2732 | 0.5808 |
| p99, ms | 30.6046 | 22.9262 | 7.7867 | 1.4043 | 0.6852 |
| Max tick, ms | 30.6046 | 22.9262 | 7.7867 | 1.4043 | 0.6852 |
| Read, ms | 0.0004062 | 0.0004000 | 0.0004062 | 0.0004062 | 0.0004062 |
| Save, ms | 1.4410 | 1.4295 | 1.4261 | 1.4100 | 1.4322 |
| Restore, ms | 3.1631 | 3.2489 | 3.1900 | 3.1113 | 3.1611 |
| Grid scenes, ms | 97.677 | 97.665 | 97.382 | 93.065 | 97.114 |

| Storage and output | Detail 3 | Retain 3 | Retain 10 | Local 3 | Local 10 |
|---|---:|---:|---:|---:|---:|
| Setup allocations | 5,801 | 5,801 | 5,801 | 5,801 | 5,801 |
| Peak setup, B | 734,848 | 734,848 | 734,848 | 734,848 | 734,848 |
| Live, B | 716,000 | 716,000 | 716,000 | 716,000 | 716,000 |
| Extra peak, B | 0 | 0 | 0 | 0 | 0 |
| Step allocations | 0 | 0 | 0 | 0 | 0 |
| Process working set, B | 5,160,960 | 5,152,768 | 4,841,472 | 5,066,752 | 5,120,000 |
| Saved, B | 492,800 | 492,800 | 492,800 | 492,800 | 492,800 |
| Restore allocations | 5,801 | 5,801 | 5,801 | 5,801 | 5,801 |
| Peak restore, B | 734,848 | 734,848 | 734,848 | 734,848 | 734,848 |
| Scene primitives | 1,793,600 | 1,793,600 | 1,793,600 | 1,793,600 | 1,793,600 |

The heap counter covers requested C++ allocations, including the vector of machines. It excludes allocator padding, stack and graphics allocations. Resident bytes cover the whole process. The derived evidence and expanded counters live inline. All current variants take 7,160 B per live mill here, versus 7,080 B in the historical M1s run. WML2 stays at 4,928 B per mill. The scene time measures CPU preparation of independent grid scenes, with no renderer, batching, or GPU timing.

| Work in the 90 ticks | Detail 3 | Retain 3 | Retain 10 | Local 3 | Local 10 |
|---|---:|---:|---:|---:|---:|
| Accepted steps | 710,100 | 710,100 | 216,300 | 184,600 | 58,800 |
| Retained steps | 0 | 710,100 | 216,300 | 184,600 | 58,800 |
| Candidate pairs | 161,797,500 | 6,471,900 | 2,027,700 | 1,742,400 | 610,200 |
| General distance calls | 13,646,100 | 616,100 | 223,300 | 27,400 | 18,200 |
| Analytical flank rows | 0 | 426,100 | 205,200 | 116,600 | 57,600 |
| Analytical rim checks | 0 | 0 | 0 | 142,400 | 46,800 |
| Retries | 0 | 0 | 0 | 0 | 0 |
| Normal impulses | 236,300 | 236,300 | 74,600 | 63,400 | 23,600 |
| End impulses | 1,800 | 1,800 | 1,600 | 1,800 | 1,700 |
| Peak impulse, N·s | 0.8482 | 0.8482 | 0.8705 | 0.8506 | 0.7960 |
| Peak observed depth, m | 0 | 0 | 0 | 0 | 0 |
| Supplied, J | 7312.8902 | 7312.8902 | 7313.1002 | 7313.0122 | 7312.8591 |
| Returned, J | 267.9672 | 267.9672 | 267.9524 | 267.9323 | 267.8763 |
| Useful, J | 3817.5263 | 3817.5263 | 3817.6484 | 3817.5345 | 3817.4927 |
| Brake and drag, J | 765.6453 | 765.6453 | 765.6826 | 765.6271 | 765.5426 |
| Contact loss, J | 53.4276 | 53.4276 | 49.6036 | 51.9827 | 59.3824 |
| Step loss, J | 106.8203 | 106.8203 | 110.2897 | 107.9242 | 99.5264 |
| Max residual, J | 9.95e-14 | 9.95e-14 | 3.09e-13 | 4.09e-13 | 3.94e-13 |

Work and losses above are cumulative at 10 s, including the eight-second history. Counts cover the 90-tick window. Counters include the endpoint geometry check for every tick and the search costs of retries. A retained step can be coasting. End impulses are a subset of all impulses. The largest absolute endpoint ledger error across all 825 population rows was below 2.2 × 10⁻¹¹ J. No sampled overlap was reported. These checks cannot prove continuous collision safety between samples.

## Motion and interaction fidelity

The [response traces](2026-12-27-m1t-response.csv) include the original 20 M1k schedules plus reversal, gusts, load edits, braking, locks, disengaged coast, re-engagement and sustained wind. Each runs detailed, retained and local at three angular limits. The 40 original controls at 0.003 and 0.0015 rad reproduced every [M1k](2026-12-27-m1k-mill.csv) non-timing result to its recorded precision. All **84 pairs** of detailed and retained runs at equal limits had byte-identical final checkpoints. Sampled shaft positions and speeds, impulse peaks, work and push status also matched. The [independent first-contact check](../../tests/mill_retention.cpp) catches the adjacent peg hitting a rim slightly before the central peg reaches a side.

The single-machine table uses one uninterrupted minute from rest. Its last three rows compare all 3,600 ticks to the finer **0.0015 rad detailed** numerical control. The finer solver delivered 613.783 J. The timing includes sample collection and validation. Use the population runs for throughput.

| 60 s free windmill | Detail 3 | Retain 3 | Retain 10 | Local 3 | Local 10 |
|---|---:|---:|---:|---:|---:|
| Mean µs per tick | 201.366 | 80.336 | 45.688 | 11.106 | 5.358 |
| Input turns | 48.7055 | 48.7055 | 48.8928 | 48.8586 | 48.9143 |
| Arm laps | -48.7717 | -48.7717 | -48.9565 | -48.9186 | -48.9746 |
| Stone turns | -91.8055 | -91.8055 | -92.1535 | -92.0820 | -92.1875 |
| Useful, J | 612.8828 | 612.8828 | 615.2061 | 614.7291 | 615.4333 |
| Contact loss, J | 20.7531 | 20.7531 | 21.0141 | 20.5817 | 22.4869 |
| Step loss, J | 40.9497 | 40.9497 | 36.6835 | 37.1835 | 31.7085 |
| Peak impulse, N·s | 3.2134 | 3.2134 | 2.9353 | 3.1532 | 2.2539 |
| Max phase difference, rad | 0.45007 | 0.45007 | 0.71158 | 0.47434 | 0.87585 |
| Max work difference, J | 0.9001 | 0.9001 | 1.4232 | 0.9487 | 1.7517 |
| Ticks with different push status | 636 | 636 | 865 | 591 | 969 |

Local 3 delivered 0.30% more useful work than Detail 3 after a minute. Their final output angles differed by 0.147 lap, about 53°. The low energy residual does not establish matching contact phase. The solver still advances through intermittent contact, even with no edits. Prescribed wind is sampled each tick. A whole connected machine cannot yet skip arbitrary time intervals.

### Reconnecting under motion

The [insertion replay](2026-12-27-m1t-edits.csv) isolates all 30 stagger offsets. Each sleeve drops at zero-based tick 120 + offset and attempts to return 20 ticks later. The first ten offsets occur four times each in a 100-mill population, the rest three times. Acceptance depends on the actual swept clearance. No mode snaps pegs into position.

| Policy | Successful offsets | Reconnected out of 100 | Decisions changed vs Detail 3 |
|---|---|---:|---:|
| All three at 1.5 mrad | 9, 10, 11, 14, 28, 29 | 19 | 0 |
| All three at 3 mrad | 9, 10, 11, 14, 28, 29 | 19 | 0 |
| Detail or Retain at 10 mrad | 9, 10, 11, 28, 29 | 16 | 3 |
| Local at 10 mrad | 9, 10, 28, 29 | 13 | 6 |

**Recommendation.** Investigate Local 3 with phase-sensitive controls before promotion. Test longer histories and stops, more initial phases, and the effect of separately enabling analytical rim contact. Simply returning to a detailed solver when a player presses G cannot recover phase already lost. Keep Retain 3 available for history-sensitive comparisons.

## Reproduction and raw measurements

Windows x64 Release, Ryzen 7 7800X3D, LLVM MinGW, one process at a time. Run in a configured clearing build. The [population executable](../mechanical_scale.cpp) warms up, alternates paired order between repeats, records setup and phase counters, reads 16 times, extracts saves, generates scenes, checks restore and replays the first and last owners. The [response executable](../mill_retention.cpp) compares trajectories at 60 Hz. Each command writes CSV on standard output.

```powershell
cmake --build build --target mechanical_scale_bench mill_retention_bench mill_retention_tests
ctest --test-dir build -R mill_retention --output-on-failure
build/mechanical_scale_bench.exe --retained
build/mechanical_scale_bench.exe --coarse
build/mechanical_scale_bench.exe --local
build/mill_retention_bench.exe
build/mill_retention_bench.exe --edits
```

| Raw CSV | Rows | Contents |
|---|---:|---|
| [Paired](2026-12-27-m1t-retained.csv) | 330 | Detail 3 and Retain 3, 11 workloads, 1/10/100 machines |
| [Coarse](2026-12-27-m1t-coarse.csv) | 165 | Retain 10 with the same workload matrix |
| [Local](2026-12-27-m1t-local.csv) | 330 | Both local angular limits, same matrix |
| [Response](2026-12-27-m1t-response.csv) | 252 | Motion, energy, contact, event timing, track travel, wheel roll and errors |
| [Reconnection](2026-12-27-m1t-edits.csv) | 270 | All stagger offsets, phases, work, acceptance and agreement |

In the response CSV, differences without a prefix use the detailed control at the same angular limit. The fine columns always use detailed 1.5 mrad. Event indices there are one-based, with zero for no event. The insertion replay uses zero-based schedule ticks. Timing and storage units are in the headers.
