# M1v windmill interactions from identical poses

27 December 2026, following 73376e3 · [Matched trials](2026-12-27-m1v-matched.csv) · [Switch timings](2026-12-27-m1v-switch.csv) · [Long run](2026-12-27-m1v-history.csv) · [Harness](../mill_matched.cpp)

**When given the same pose, all seven policies accepted the same 40 of 60 sleeve insertions.** [M1u](Mill_Phase.md) let the shafts evolve independently before the edit. Its disagreement tells us how much the history matters. These two tests answer different questions.

## M1w shared relationship profiles

27 December 2026 · following 12adab9 · [Raw setup and running times](2026-12-27-m1w-profiles.csv) · [Sharing checks](../../tests/mill_phase.cpp)

An independently built rotor can attach an existing immutable profile after its own crossing qualification and exact comparison of the two local ring supports. Origins, peg order, centres, radii and lengths must agree. Loads, inertia, bearing motion, time and work remain local. The application chooses the source explicitly. Repositioning or detaching one machine leaves other references valid. A mismatched or missing profile is refused without disturbing an existing reference.

| Mills | Preparation, independent | Preparation, shared | Profile bytes, independent | Profile bytes, shared | Mean tick, independent | Mean tick, shared |
|---:|---:|---:|---:|---:|---:|---:|
| 100 | 27.094 ms | 0.391 ms | 237,600 | 2,376 | 0.298 ms | 0.296 ms |
| 1,000 | 265.084 ms | 1.193 ms | 2,376,000 | 2,376 | 3.012 ms | 2.969 ms |

Run `build/mill_matched_bench.exe --share` in the same Release environment as below. One warmup, five measured repeats alternating order, median of each metric. Time qualification and profile construction or matching together, excluding assembly construction. Advance 60 startup ticks with phaseRim using six combinations of standard or heavy stone and standard, stronger or braked wind operation. Every final checkpoint matched its independently prepared control byte for byte. Profile bytes exclude allocator overhead and the existing per-rig pointer. This optimization changes preparation and retained memory. No general cache or automatic promotion was introduced.

## Short branches

Advance a detailed 3 mrad mill once to generate each starting point, then copy the whole physical state before selecting a policy. Each branch lasts 30 ticks at 60 Hz. Compare paired ticks to detailed 1.5 mrad motion. This is a numerical comparison internal to the engine. Some windows overlap.

- Catch the first 60 transitions from no pushing to pushing, starting immediately before the transition. All policies agreed on the tick of first push.
- Apply the brake at 60 consecutive poses beginning at 8 s. All agreed on the tick of the first output stop within 10⁻⁷ rad/s.
- Reverse the wind on the fixed-head fixture at 8 s. Copy 10 states at ticks 596–605 approaching the output reversal. All agreed on the first tick of opposite motion. All 1,006 phase steps in these windows fell back to ordinary integration. Reversal through the compressed profile alone remains unproven.
- Lower the sleeve at each of the 60 brake starting poses, then advance the disconnected mill for 20 detailed ticks **before** copying. Attempt insertion immediately. Rejection must preserve the checkpoint. Every mode uses the same swept geometric edit check. Agreement here tests that contract and identical initial conditions. After a successful insertion all policies also agreed on the first push tick.

[Existing policies](Mill_Phase.md#what-changes) are joined by two opt-in treatments. **phaseRim** uses the analytical finite rim during a fallback step when a phase profile exists. **phaseShort** adds a 1/240 s cap on free-flight integration. Pressure sampling stays at 60 Hz. Both keep normal validation at tick boundaries. In the phase branches each checkpoint was also reloaded through the ordinary cylinder validator.

| Policy | Internal steps | Fallback steps | Push disagreements / 5,700 ticks | Peak relative phase error, rad | Peak arm error, rad | Peak work error, J |
|---|---:|---:|---:|---:|---:|---:|
| fine | 667,659 | — | 0 | 0 | 0 | 0 |
| retain3 | 335,397 | — | 6 | 0.001056 | 0.001550 | 0.00294 |
| rim3 | 335,397 | — | 6 | 0.001052 | 0.001550 | 0.00294 |
| local3 | 127,590 | — | 76 | 0.007612 | 0.002565 | 0.00513 |
| phase3 | 169,485 | 56,956 | 418 | 0.011679 | 0.007575 | 0.01515 |
| phaseRim | 171,483 | 56,955 | 418 | 0.011679 | 0.007575 | 0.01515 |
| phaseShort | 123,839 | 57,595 | 233 | 0.006945 | 0.006740 | 0.01348 |

A disagreement means one policy reported at least one compressive push during that tick and the other reported none. Relative phase wraps the input, carrier and output angle sum by one peg pitch. Arm error uses unwrapped output travel. Fallback counts include unsupported disconnected steps. No sampled penetration was reported and the maximum energy residual stayed below 4 × 10⁻¹² J. This does not establish the correctness of every impulse between observations.

## Switch cost

Windows x64 Release, LLVM MinGW C++20, Ryzen 7 7800X3D. Start 100 identical independent mills from an eight-second detailed state at each wind speed. Prepare profiles separately. One warmup sweep followed by five measured repeats in rotating order. Values are medians of each per-run statistic in ms per population tick, single thread. Timed work includes wind sampling, advancement and counting. It excludes graphics, copies and profile setup. The first window contains 30 ticks and the second 90.

| Wind | Policy | First mean | First p95 | First max | Later mean | Later p95 | Later max |
|---|---|---:|---:|---:|---:|---:|---:|
| 14 m/s | phase3 | 1.376 | 4.045 | 17.813 | 0.505 | 0.813 | 0.986 |
| 14 m/s | phaseRim | 0.864 | 3.541 | 3.626 | 0.505 | 0.814 | 0.978 |
| 14 m/s | phaseShort | 0.845 | 3.552 | 3.617 | 0.481 | 0.818 | 0.963 |
| 24 m/s | phase3 | 0.329 | 1.054 | 1.900 | 0.297 | 1.227 | 1.780 |
| 24 m/s | phaseRim | 0.330 | 1.060 | 1.894 | 0.299 | 1.230 | 1.786 |
| 24 m/s | phaseShort | 0.402 | 1.087 | 2.691 | 0.335 | 1.014 | 2.348 |

At 14 m/s all three took 28,400 fallback steps during the first window. The cheaper rim test cut the maximum tick cost by about 80%. At 24 m/s there were no fallbacks. Shortening flights increased the later step count from 53,400 to 85,200. Preparing 100 independent profiles took another 26.9–27.3 ms across the medians. The CSV repeats that one setup cost on both windows.

## Three minutes without resets

At 14 m/s from rest, phase3 and phaseRim never needed fallback. Both used 45,342 steps and delivered 2,283.364 J, with a peak arm difference of 9.161 rad and a final difference of 0.303 rad against fine. PhaseShort took 74,550 steps, delivered 2,249.498 J and ended 16.630 rad away. Fine delivered 2,282.757 J. The shorter free interval improved local timing while worsening cumulative travel and work in this run.

**Decision.** Keep the current detailed default and matched retained shortcut in Mill Lab. PhaseRim is the stronger candidate for future handovers. Validate local release and reversal in states that stay on the profile, and test staggered preparation before enabling it during play. None of these modes handles arbitrary broken rings through the phase relationship.

```powershell
cmake --build build --target mill_matched_bench mill_phase_tests
ctest --test-dir build -R mill_phase --output-on-failure
& build/mill_matched_bench.exe
& build/mill_matched_bench.exe --switch
& build/mill_matched_bench.exe --long
```
