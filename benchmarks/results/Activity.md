# C1 · Area of Simulation control

On 28 December 2026, skipping calls to 512 stationary material fixtures reduced mean tick cost from 58.48 to 9.95 µs with no readers. With one fixture the difference was small and changed sign with reader count. The largest cost at 512 remained the simultaneous initial support solve.

[Driver](../activity_control.cpp) · [Measurements](2026-12-28-activity.csv) · [Material fixture](../../examples/moving_fixture.cpp) · [Reach](../../examples/drift_log.cpp)

## Matched workload

Both paths run 150 physical ticks at 60 Hz. Each local bar starts at rest. An independent reach advances the floating log on **every** tick, even with no observers. Zero, one or 128 serial readers sample local bar height and vertical velocity after advancement. Readers never sample the reach. All fixtures remain resident.

**Poll** invokes every bar each tick, including the solver's normal contact reuse. **Skip** removes a bar from the work list only after the solver reports reuse. Gravity, timestep and loads are constant. The sole external edit withdraws the first platform before tick 91 and immediately requeues its owner. The aggregate support impulse includes unchanged reactions across dormant intervals.

### Elapsed µs per physical tick, poll → skip

| Bars | Readers | Mean | p95 | p99 | First solve | Edit and wake |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0 | 6.79 → 6.77 | 8.9 → 9.0 | 10.1 → 10.9 | 4.04 → 4.01 | 8.52 → 8.71 |
| 1 | 1 | 7.06 → 7.18 | 10.1 → 10.1 | 13.4 → 13.5 | 4.13 → 4.28 | 9.79 → 9.49 |
| 1 | 128 | 7.90 → 8.10 | 11.2 → 12.3 | 14.0 → 15.8 | 5.03 → 5.03 | 10.10 → 10.51 |
| 512 | 0 | 58.48 → 9.95 | 60.9 → 9.3 | 154.6 → 53.1 | 425.33 → 419.33 | 57.24 → 9.25 |
| 512 | 1 | 58.01 → 9.91 | 59.6 → 9.9 | 84.1 → 53.4 | 418.59 → 404.97 | 58.05 → 9.34 |
| 512 | 128 | 60.80 → 10.79 | 64.0 → 10.6 | 88.3 → 61.4 | 410.09 → 412.19 | 61.53 → 10.32 |

At 512 bars and zero readers, calls fell from 76,800 to 1,050, including the two initial passes to establish rest. Fresh setup took 1.60 ms each. Setup plus all ticks took 10.37 → 3.09 ms. Quiet ticks 3–90 averaged 55.89 → 6.34 µs. Worst ticks were 504.6 → 496.8 µs.

## Checks and limits

An untimed pass compares every bar's pose, velocity, spin, mass, revision, platform and accumulated loss each tick against always-polled released and untouched controls. It checks exact water and log motion checkpoint bytes against a reach running without observers. Timed repetitions check final states, work counts and reader sums. Motion began on tick 91, impact occurred on 114 and the 0.75 m descent dissipated 414.937 J. Total support impulse matched gravity over 2.5 s within 10⁻⁷ N s. The log moved from x = 31 to 29.081 m with 108 m³ in the system.

This is a closed command stream with separate local fixtures. A distant reach is represented by independent work. There is no world-distance query, dependency discovery, networking, unloading or concurrent access. Local step counters count calls, so bar replay clocks differ. A general scheduler would need explicit elapsed time and wake evidence for every changing load, contact and support. Keep this as a quantitative control.

Run `activity_control_bench` in Release. Measured on Windows x64, Ryzen 7 7800X3D, LLVM-MinGW Clang 23.1.8, C++20, -O3. Twelve repetitions alternate path order after verification. Mean includes work-list handling, edits, active water, reads and timer overhead. Percentiles use nearest rank across 1,800 tick samples per row. Setup, validation and teardown are outside the tick timer. Read timing includes the clock floor even for zero readers.
