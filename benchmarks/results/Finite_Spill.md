# W2 finite spill and re-settlement

27 December 2026 · following 5ec0669 · [Raw results](2026-12-27-w2-spill.csv) · [Workload](../spill.cpp) · [Tests](../../tests/spill.cpp) · [Engine](../../engine/simulation/water/spill.cpp) · [Water research](../../docs/research/Water_and_Fluids.md)

One 16 kg source fed a shallow shelf. Closing the valve left the falling water en route. Opening a gate after settlement drained the shelf into a lower depression. Raising one floor displaced some of the water. The remaining water settled again. **At fixed local activity the frontier kept tick times close to 1.2 µs while storage and restart costs grew with represented area.**

## Physical and numerical checks

- **Flight.** In the benchmark the first drop starts at 1.5 m with zero vertical speed. The dry shelf is at 0.14 m. The first 60 Hz tick reaching the shelf is ceil(60 × √(2 × 1.36 / 9.81)) = 32. All six runs at each tray size arrived on tick 32. There were up to 31 batches in flight. A closed-valve interval delayed exhaustion to tick 104.
- **After the gate and floor edits.** Each tray ended with 0.189810 kg on the upper side, 15.317745 kg on the lower side and 0.492445 kg collected as displacement overflow. The upper residue is meaningful. The solver stops at a local 0.1 mm head tolerance per edge. Several such differences can accumulate along a flat shelf. The last active tick was 850, leaving 350 consecutive quiet ticks. The trial included 510 active and 690 resting ticks overall.
- **Accuracy scope.** The two methods run the same redistribution law on different sets of candidate tiles. They matched serialized state at seven comparison points in each fixture. The largest measured absolute mass and sensible-heat deviations at those points across all fixtures were 1.14 × 10⁻¹³ kg and 2.99 × 10⁻⁸ J or less. No corrections or reserve. The heat account excludes gravitational potential, mechanical displacement work and impact heating.
- **Independent controls.** The tests integrate falling head, check ballistic arrival on a wet tile, raise the landing surface while a packet falls, reject a floor intersecting a packet and preserve separate targets through redirection. They verify one-hop redistribution, simultaneous donor limits, obstruction, overflow, wake from rest, mixed-temperature conservation and restart. One 700-tick history compares frontier and sweep checkpoints byte for byte at every tick, including four frontier restores. Corrupted and truncated checkpoints fail.
- **Exhaustion regression.** A 2 kg source with tank area 0.03 m² and effective opening 0.003 m² once left a 5.42 × 10⁻²⁰ kg packet after the last physical withdrawal. Its tiny mass could not be credited at arrival. The solver now takes the full inventory at the analytical drainage endpoint. A regression checks that exact tick and the final receiver.

## Warming and measurements

Windows 10 Pro 19045, Ryzen 7 7800X3D, x64 LLVM MinGW Clang 23.1.8 Release. C++20, one thread, master v0.3. Reproduce with a configured Release build in PowerShell.

```powershell
cmake --build build --target spill_tests spill_bench
ctest --test-dir build -R '^spill$' --output-on-failure
build/spill_bench.exe
```

Each fixture runs a comparison first to warm both paths. Then three timed pairs alternate which path goes first. Each run covers 1,200 steps of 1/60 s. The monotonic wall timer includes scheduled interventions, rest check, source, transit, neighbour transfers, work-list maintenance, overflow and commit. The full sweep iterates every tile and retains the same staging and frontier maintenance. This isolates the effect of visiting fewer candidates. It is one baseline and includes that shared maintenance overhead. Checkpoint comparison, audits, setup and save/restore measurements are outside those tick times. No worker pool, disk I/O, rendering, player observation or CPU pinning.

Medians of the three run means in µs/tick follow. Active ticks include changes to the source or in-flight packets before a tile becomes wet. The last two columns are medians of each run's nearest-rank p95 over all 1,200 ticks.

| Fixture | Sweep mean | Frontier mean | Sweep active | Frontier active | Sweep p95 | Frontier p95 |
|---|---:|---:|---:|---:|---:|---:|
| Trays 16² | 2.05 | 1.23 | 3.48 | 2.85 | 5.0 | 4.5 |
| Trays 64² | 14.38 | 1.21 | 15.85 | 2.82 | 17.4 | 4.5 |
| Trays 256² | 211.52 | 1.22 | 214.16 | 2.84 | 217.1 | 4.5 |
| Checker 16² | 2.86 | 1.11 | 8.05 | 6.81 | 9.2 | 8.2 |

On the largest tray, frontier means ranged from 1.217 to 1.229 µs/tick rounded to three decimals. Sweep means ranged from 211.32 to 212.63. A quiet frontier update only advances the field clock. Some individual timings round to zero at this clock's granularity. The apparent sub-0.1 µs quiet averages should be treated as timer-scale results. The [CSV](2026-12-27-w2-spill.csv) includes p50, p99, maxima and both intervention tick times.

## Geometry and history

- Both cases use a 0.2 m horizontal pitch, 0.3 m rim, 1,000 kg/m³ liquid and 20 °C initial temperature. Positions below are zero-based X and Z indices. Interventions apply immediately before the stated **one-based** tick.
- **Trays.** A 10 × 5 patch occupies X = 1…10 and Z = 1…5. X ≤ 4 has a 0.14 m floor and the remainder a 0.02 m floor. Exterior tiles are at 0.295 m. A wall separates the elevations. A vented 0.04 m² tank discharges through a 0.01 m² effective opening onto (2, 3). The valve closes on tick 31. Aim changes to (3, 2) on tick 46. The valve opens again on tick 66. One gate opens between (4, 3) and (5, 3) on tick 361. Tile (7, 3) rises to 0.299 m on tick 841. Left and right inventories are split between X = 4 and 5.
- **Checker.** All 256 tiles start wet on level terrain with alternating 1 and 3 kg. No tank flow. Tile (1, 1) rises 0.04 m on tick 361 and returns to zero on tick 841. Left and right sums split the square in half. Only 191 ticks were active. This is a brief widespread disturbance with two later local edits.
- Each paired control checks activity and transfer counters every tick. It compares full checkpoint bytes and audits source, transit, both sides and displaced inventory after ticks 47, 91, 360, 361, 840, 841 and 1,200. The CSV repeats those preflight error measurements alongside timed rows.

## Scaling limits

The three tray sizes each made 20,003 transfers and visited 28,011 frontier candidates over 20 simulated seconds. Full sweep visits rose from 307,200 to 78,643,200. The frontier helps most when activity stays local. It still sorts resolved work lists. Tile storage, the reverse index and the save image scale with the entire represented field.

| Trays | Owner bytes | Checkpoint bytes | Setup µs | Encode µs | Restore µs |
|---|---:|---:|---:|---:|---:|
| 16² | 15,824 | 7,276 | 2.4 | 15.0 | 12.0 |
| 64² | 154,064 | 114,796 | 35.4 | 276.3 | 198.4 |
| 256² | 2,365,904 | 1,835,116 | 579.6 | 3,921.7 | 2,936.9 |

Times are frontier medians over three runs. Owner bytes include the final vector capacities of the represented tiles, slot indices, changing work lists, packet buffers and staged changes. Allocator overhead, growth peaks, the temporary setup geometry, checkpoint allocation and restore workspace are outside this count. The largest in-memory checkpoint exceeds the ordinary 1 MiB file budget. Restore reactivates wet tiles for requalification. Its first post-load solve is outside the reported restore time.

The tested motion is a bounded four-neighbour redistribution heuristic with a per-step coefficient of 0.2, explicit walls and instantaneous delivery across a shared face. Only the vertical jet has elapsed flight time. Ground flow speed, turbulence and barriers below the rim have no physical validation here. The fixture couples a vented tank to a dense tray. The [W1 irregular settled owner](Settled_Basin.md) remains a separate control. Testing transfer between those representations and inlet/outlet accounting under steady flow are future work.
