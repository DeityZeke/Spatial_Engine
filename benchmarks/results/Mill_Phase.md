# M1u windmill transmission by shaft angle

27 December 2026 · following 44a4c4c · [Timing](2026-12-27-m1u-population.csv) · [Motion](2026-12-27-m1u-history.csv) · [Reconnection](2026-12-27-m1u-edits.csv) · [Harness](../mill_phase.cpp) · [Tests](../../tests/mill_phase.cpp)

**A faster contact calculation and a different way of advancing the machine gave different tradeoffs.** At 14 m/s the analytical rim reduced the mean cost of 100 turning mills from 16.438 to 2.885 ms per tick using the original step policy. Advancing through the clearance between pegs reduced that to 0.529 ms. The second approach drifted far enough to change which reconnection attempts succeeded. Keep both experiments opt-in. The [playable mill](../../games/clearing/README.md#mill-lab) still opens in detailed mode and F selects [M1t](Mill_Retention.md).

## What changes

The M1k mill uses a loaded upright stone and 60 Hz wind sampling. The head steers freely except in the fixed-head reversal trial. A positive braking or load impulse opposes motion. The three shaft coordinates remain independent whenever the pegs separate.

| CSV mode | Geometry treatment | Advancement |
|---|---|---|
| detail3 | All pairs, general finite cylinders | Original energy bound, 3 mrad |
| retain3 | M1t regular crossing and exact flank shortcut | Same bound |
| rim3 | Also use the nearest rim point when it lies within the opposite axial span | Same bound, isolating the cost of the distance calculation |
| local3 | M1t flank and rim shortcuts | Verify a local 3 mrad trial against solved motion |
| phase3 | [Retained limits from both peg rings](../../engine/simulation/mechanics/peg_phase.cpp) | Move within the clearance or follow a compressive constraint. Fall back to retain3 if needed |
| fine | Detailed pairs | Original bound, 1.5 mrad, used for history and edit comparisons |

The 3 in phase3 specifies the fallback cap. An accepted phase step can travel farther. The detailed 1.5 mrad run measures sensitivity to step size within the same approximate dynamics. Only retain3 reproduced the detailed 3 mrad checkpoint throughout the comparison set. A change to the rim calculation can affect later steps through small changes in speed even with the same bound.

## Timing 100 mills

Windows x64 Release, LLVM MinGW C++20, Ryzen 7 7800X3D, single thread. Warm each policy for 60 advances, vary order and take the median of three runs for each statistic. Each trial starts 100 independent identical machines, measuring pressure sampling, integration, endpoint checks and counters. Startup begins at rest with a 45° wind. For the late trials, restore all modes from the same detailed eight-second save for that wind speed. Split the first 30 ticks from the following 90. Times exclude setup, save creation, graphics and file I/O.

Mean ms per **population** tick in the second window, with p95 at both late speeds.

| Mode | Calm 0.5–2 s | Start 14 m/s 0.5–2 s | 14 m/s 8.5–10 s | p95 | 24 m/s 8.5–10 s | p95 |
|---|---:|---:|---:|---:|---:|---:|
| detail3 | 0.415 | 4.223 | 16.438 | 28.562 | 53.890 | 90.015 |
| retain3 | 0.233 | 2.382 | 8.975 | 21.097 | 19.882 | 55.280 |
| rim3 | 0.238 | 0.982 | 2.885 | 4.042 | 9.587 | 14.074 |
| local3 | 0.242 | 0.411 | 0.964 | 1.361 | 2.672 | 3.670 |
| phase3 | 0.244 | 0.446 | 0.529 | 0.853 | 0.311 | 1.289 |

At 14 m/s, detail3, retain3 and rim3 all took 710,100 internal steps in the late window. The number of general distance tests fell from 13,646,100 to 616,100 and then 82,700. The last change replaced 533,500 tests with rim evaluations. Local3 used 184,600 internal steps.

With phase3 the mean rotor speed rose from 3.24 to 14.65 rad/s when wind rose from 14 to 24 m/s. **Cost depends on how long the pegs keep pushing.** Constrained steps fell from 122,500 to 36,300, while free advances changed from 16,800 to 17,100. Neither late window used fallback. The faster rotation happened to cost less on average in this fixture. Its p95 increased. Sustained compression still requires work at every crossed segment.

Switching costs matter. At 14 m/s preparing the phase limits took 25.81 ms for 100 independent owners. Each profile held 2,376 bytes excluding allocator and ownership overhead. The CSV setup time includes qualification, which in turn includes phase preparation. Do not add the three columns. During the **first** 30 ticks after restoring at 8 s, phase3 needed 28,400 ordinary steps and the median of the three maximum tick costs was 18.27 ms. A detailed pose may sit outside the slightly narrower allowed interval. The solver waits for compatible motion instead of snapping it to the profile.

## Long histories

One continuously simulated mill per policy, from rest. Differences are peak absolute discrepancies against fine over all 10,800 outer ticks. Arm travel is unwrapped. Mesh phase wraps the sum of input, head and output angles by one peg pitch.

| Mode | Internal steps | Load at 180 s, J | Peak arm difference, rad | Peak mesh difference, rad | Peak work difference, J |
|---|---:|---:|---:|---:|---:|
| detail3 | 1,661,088 | 2,271.563 | 5.900 | 0.0707 | 11.800 |
| retain3 | 1,661,088 | 2,271.563 | 5.900 | 0.0707 | 11.800 |
| rim3 | 1,669,250 | 2,282.666 | 0.563 | 0.0629 | 1.126 |
| local3 | 417,253 | 2,259.864 | 12.883 | 0.0715 | 25.766 |
| phase3 | 45,342 | 2,283.364 | 9.161 | 0.0689 | 18.322 |
| fine | 3,332,213 | 2,282.757 | 0 | 0 | 0 |

Phase3 finished just 0.3035 rad and 0.607 J away from fine. Its worst arm difference during the run was **1.46 revolutions**. Phase3 divided the run into 23,209 free advances and 22,133 constrained steps. The energy ledger includes dissipation from the time step. A balanced ledger cannot establish correct collision timing.

The motion file also covers braking and release, a wind turn, steering with the rotor held, wind reversal, changing load and a stop/restart over 16 seconds each. Phase3 took 1,029 fallback steps during braking and 13 during reversal. Across all policies and histories, maximum energy imbalance was below 5.5 × 10⁻¹⁰ J. The CSV includes signed movement, first push, stop and reversal ticks, peak impulses, push disagreements, work and losses. Diagnostics reconstruct a representative peg and normal from the active segment. Local stress and wear would require more evidence.

## Reconnection sensitivity

At each start time, copy the running history at 30 consecutive tick offsets. Lower the sleeve, wait 20 ticks, then attempt to reseat it using actual geometry. The original trajectory continues undisturbed. For comparison with M1t, count offsets 0–9 four times each and 10–29 three times each. These are **30 distinct trials per time and mode** weighted to 100. Each cell shows accepted weight / decision disagreements with fine.

| Mode | 2 s | 60 s | 180 s |
|---|---:|---:|---:|
| detail3 | 19 / 0 | 18 / 36 | 14 / 28 |
| retain3 | 19 / 0 | 18 / 36 | 14 / 28 |
| rim3 | 19 / 0 | 18 / 20 | 18 / 4 |
| local3 | 19 / 0 | 24 / 40 | 18 / 10 |
| phase3 | 16 / 3 | 23 / 35 | 20 / 34 |
| fine | 19 / 0 | 24 / 0 | 14 / 0 |

Counting each of the 30 offsets once at 180 s, rim3 disagreed with fine on 1 attempt, local3 on 3, detail3 and retain3 on 8 each and phase3 on 10. With the historical weights, detail3 and fine each accepted 14 by weight and **none of those successes coincided**. The same count alone hides a difference in interaction. The test checks that no detached peg pushes, a refused edit preserves the checkpoint and every post-edit step balances. Profile readiness after a successful insertion only indicates that the geometry qualified.

**Next comparison.** Start each solver from identical poses just before contact, release and attempted insertion. Measure local timing differences separately from drift inherited over minutes. Check the promising rim result with another angular bound and a variety of starting phases before changing any defaults.

## Reproduction

Use a Release build with the clearing fixtures enabled. The three commands emit CSV to standard output.

```powershell
cmake --build build --target mill_phase_tests mill_phase_bench
ctest --test-dir build -R '^mill_(phase|retention)$' --output-on-failure
& build/mill_phase_bench.exe
& build/mill_phase_bench.exe --history
& build/mill_phase_bench.exe --edits
```
