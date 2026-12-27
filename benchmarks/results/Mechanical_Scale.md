# M1s mechanical populations

2026-12-27 · following b8c7d46 · [Population CSV](2026-12-27-m1s-scale.csv) · [Late and activation CSV](2026-12-27-m1s-late.csv)

**100 free mills needed 4.190 ms per tick at 0.5–2 seconds and 16.439 ms at 8.5–10 seconds.** The later window nearly occupied one thread at 60 Hz even without drawing. Long after startup the shafts turn faster, so travel limits demand more internal steps. Use the later trial alongside startup when evaluating future changes.

## Costs for 100 independent assemblies

Milliseconds per population tick at 60 Hz. Each value is the median of the corresponding statistic over three fresh runs. Start covers ticks 1–30, middle 31–120 and end 121–180. The last column reports retained heap bytes per owner. The late trial restores a free mill after eight seconds in steady wind. Other rows start from rest. See [reproduction](#reproduction-and-scope) for changed inputs and exclusions.

| Workload | Start mean | Middle mean | Middle p95 | End mean | End p95 | B/owner |
|---|---:|---:|---:|---:|---:|---:|
| Pair, full geometry | 4.575 | 8.011 | 11.786 | 13.571 | 15.852 | 25560 |
| Pair, adaptive | 3.672 | 0.011 | 0.011 | 1.431 | 11.815 | 25560 |
| Pair, adaptive stagger | 3.678 | 0.011 | 0.011 | 2.154 | 4.715 | 25560 |
| Train, full geometry | 7.315 | 17.352 | 26.189 | 32.044 | 36.790 | 38296 |
| Train, adaptive | 5.943 | 1.984 | 5.949 | 7.131 | 26.847 | 38296 |
| Parallel pegs | 1.774 | 3.505 | 3.891 | 3.894 | 4.004 | 3264 |
| Fixed head, flat stone | 2.508 | 6.178 | 10.683 | 6.867 | 12.893 | 6336 |
| Fixed head, upright stone | 1.884 | 4.439 | 8.904 | 7.240 | 12.053 | 7080 |
| Free head, upright stone | 2.808 | 4.190 | 9.386 | 11.334 | 23.206 | 7080 |
| Free head, stagger | 2.802 | 4.183 | 9.376 | 9.801 | 16.494 | 7080 |
| Calm, still | 0.421 | 0.421 | 0.429 | 0.421 | 0.426 | 7080 |
| Mixed | 2.015 | 3.779 | 5.074 | 6.164 | 7.707 | 7080 |
| Free head, start at 8 s | 18.166 | 16.439 | 28.223 | 17.164 | 29.665 | 7080 |
| Wind switched on | 0.419 | 0.418 | 0.424 | 2.909 | 4.021 | 7080 |
| Wind switched on, stagger | 0.418 | 0.419 | 0.427 | 2.329 | 3.124 | 7080 |

**Wind.** Across repeats, mean cost in the middle window ranged from 4.183 to 4.203 ms early and 16.385 to 16.474 ms late (250 and 979 process CPU ms per simulated second respectively, median). Over the same 90 ticks of 100 mills, internal steps rose from 172,300 to 710,100 and cylinder distance tests from 3.44 million to 13.65 million. In the final second of the late control, p95 reached 29.665 ms. Even calm mills visited 4.05 million part pairs in their middle window. Retain exact stillness when inputs and constraints permit. Geometry-derived retention for sustained peg engagement is another candidate. Neither is implemented in this baseline.

**Gear contact.** The adaptive pair used all 9,000 retained ticks in the middle window with zero polygon tests. Full geometry tested 1,966,200 polygon pairs. Comparing cumulative work at 3 s, adaptive pairs delivered 0.47% more than their full-contact controls. Adaptive trains delivered 1.31% more. The approximations and their existing [pair](README.md#adaptive-gear-contact) and [train](README.md#rotor-trains) accuracy controls still matter. Setup alone cost 63.1 ms for 100 adaptive trains versus 8.2 ms with full geometry.

**Bursts.** In one larger run 1,000 adaptive pairs took 36.74 ms per population tick during initial qualification and 0.114 ms while fully retained. One synchronized load change caused 1,000 exits and 1,000 reentries in the final second. That second averaged 14.36 ms per tick with a 119.38 ms p95. At 100 pairs, staggering the changes reduced p95 but increased mean time. These trials changed the input schedule itself. Delaying an already requested edit would change the simulation.

**Volume and activity.** In the middle window 10,000 active shafts took 0.452 ms across a span of 19,998 m and 0.446 ms across 655,294,464 m, with identical read checksums. No spatial lookup is required in this trial. A single 100,000-shaft stress run took 4.454 ms per tick and retained 36.8 MB. With exactly ten scheduled shafts, cost was 0.45 μs with 100 resident and 0.47 μs with 100,000. Reading all 100,000 in the latter case took 2.57 ms and serializing them took 95.25 ms. No ordinary C++ heap allocations were recorded inside any advancement phase.

**Observation.** For 100 early free mills, one endpoint scan took about 0.44 μs and saving 492,800 bytes took 1.43 ms. Rebuilding the full lab scenes on the CPU took 98.2 ms for 1,793,600 items. Benchmark repeated machinery with shared scenery separately before estimating the cost of a rendered village.

**Checks.** All 89 runs (267 phases) completed. Maximum absolute phase-end ledger error was below 5.41 × 10⁻¹¹ J, including documented numerical losses. Repeated configurations matched counters, work, endpoint residuals and read checksums at recorded precision. The replay controls below matched exactly. These results do not set gameplay budgets or establish performance for arbitrary linked machinery.

## Reproduction and scope

Run from the project root in a Release clearing build.

```powershell
cmake --build build --target mechanical_scale_bench
& build/mechanical_scale_bench.exe | Set-Content -Encoding ascii build/m1s.csv
& build/mechanical_scale_bench.exe --late | Set-Content -Encoding ascii build/m1s-late.csv
```

[Source](../mechanical_scale.cpp) · [Mechanical output contract](../../docs/Industrial_Transport_and_Networks.md#mechanical-output). Windows 10 Pro 19045, AMD Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8 x64, Ninja Release (`-O3 -DNDEBUG`). Single foreground benchmark thread on a shared desktop, no GPU, no rendering loop, no random seed, no conservation repair. The [companion index](../../docs/research/SpatialLab.md) did not identify a matching mechanical population trial.

Each population uses independently owned M1 fixtures advanced serially in index order. All dimensions and constants come from the existing lab kits except where specified. No cross-machine search, island construction, contention, general scheduler, remote publication or transport. The most connected transmission still has three shafts. This measures the cost of invoking supported mechanisms across a population.

- **Shaft.** One iron wheel using Mechanical Lab's mount, 4 N·m drive, 2 N·m load. Every scheduled shaft commits a fresh analytical anchor every tick. Increase spacing from 2 m to 65,536 m in the far run. In `shaft_ten` schedule the first ten. Remaining assemblies have zero drive and retain their initial anchor. Read their analytical state at the requested time. The caller already knows this subset. This case excludes discovery and wake costs.
- **Conventional.** Gear Lab 1 (18/27 teeth) and Train Lab 1 (18/18/18), with 6 N·m drive and 2 N·m output resistance. Compare full contact to adaptive retention using the same geometry. Change load to 3 N·m after 120 ticks.
- **Pegs and mills.** Peg Lab 2 for parallel pegs. Sail Lab 2 for the fixed-head flat stone. Mill Lab 1 locks the aligned head above an upright rolling stone. Mill Lab 2 starts free at 45° from the wind. Only the yaw and stagger cases turn the wind −90° and raise load by 1 N·m after 120 ticks. Staggered pair and mill changes delay by index modulo 30 ticks, so intermediate physical histories differ. The idle control turns off wind before starting. Mixed mills repeat free, braked, disengaged and wind-off in that order. All mills advance, even when still. `moving_output` counts nonzero output speed at phase end, including tiny residuals. A stopped output can coexist with a moving head or rotor.
- **Late and activation controls.** The late mill run starts every machine from an identical Mill Lab 2 snapshot at 8 s. Its setup includes restoration of each machine. No wind edits. Separate wake runs start calm for two seconds and enable wind or shaft drive and load together, then repeat staggered over 30 ticks. Every owner is scheduled throughout. Only the ten-active shaft cases exercise selective advancement.

## Reading the records

Each invocation first runs two free mills through a 3 s trial, excluded from results. Each measured repeat builds a fresh population. The middle 90 ticks of 180 (0.5–2 s of advancement) separate startup and contact qualification from the final 60 ticks. The middle window still includes acceleration. Timings include controls, contact counters and state commits in memory. Nearest-rank percentiles give p99 equal to the maximum for these short windows. Process CPU uses Windows user plus kernel time, coarse enough to read zero in short intervals. Use high-resolution elapsed time for those intervals. Wall and CPU rates are milliseconds per simulated second. Numbers include timer noise and any concurrent desktop activity.

The benchmark counts ordinary C++ new/delete in this single-threaded executable. Heap quantities report requested bytes excluding allocation headers, aligned overloads, C allocations, allocator caches and stack. Setup peak and retained bytes are relative to the live heap before population construction. The extra peak during a phase is above its final live population. Windows working set at phase end includes process overhead and earlier heap caches. The operating system peak and stack scratch remain unmeasured. The extra bookkeeping affects allocation-heavy observations.

Gear counters come from the existing tooth candidate and polygon test counters. Pair reuse counts analytic ticks. Entries and exits count changes between retained and unretained ticks. Train reuse counts retained interface substeps summed across its two meshes. Train impulses count geometric contacts. Cylinder candidates count cross-spindle part pairs per discovery, including the end check. Its tests count the existing axis-specific distance checks at different pruning stages. Do not compare these counters as a common unit of work.

Setup, end-of-trial read, save, scene and checksum columns are **repeated** for the same run on all three rows. Read time averages 16 full population passes gathering speed, work and balance. Save is a separate in-memory serialization of all assemblies, discarded one at a time. Grid scene time for the peg and mill cases includes extraction of one full diagnostic scene per machine and release of the previous one. Zero scene values elsewhere mean unmeasured. No disk, driver, lighting, rasterization or presentation cost is included. These screens include duplicated room scenery and give a stress comparison for rebuilding each lab independently.

Ledger checks at each phase end cover every represented assembly. They reject non-finite readings or absolute work imbalance over 10⁻⁶ J. Each run also replays its first and last scheduled owner individually with extra per-tick queries and compares final checkpoint bytes exactly (partial F-08 and F-09 evidence). For shafts, the same two samples also check final speed and work against constant net acceleration with a 10⁻¹⁰ absolute tolerance. All checks precede the corresponding CSV output. No claim about arbitrary replay order or multi-owner atomic publication follows.