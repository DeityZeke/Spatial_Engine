# C2 · Wake discovery and persistent physical time

28 December 2026, following `d036351`. [Engine interface](../../engine/runtime/activation.hpp) · [Advancement](../../engine/runtime/activation.cpp) · [Stand](../../examples/activation_fixture.hpp) · [Tests](../../tests/activation.cpp) · [Benchmark](../activation.cpp) · [99 runs](2026-12-28-activation.csv)

**At 10,000 resting beams, withdrawing one platform took 15.2 µs for the whole tick with indexed discovery, compared with 332.5 µs checking every owner's retained support.** The cost shifts to qualification, motion and publication. The first indexed tick took 8.98 ms. With all 10,000 released together we saw an 84.32 ms tick. This is a bounded headless experiment. The existing games keep their lab controls and file formats.

## What changed since C1

[C1](Activity.md) gave the benchmark advance knowledge of which fixture lost its support. Here the host only submits the edit to the terrain. The support solver discovers the affected owners from its existing spatial evidence.

1. Each [MovingMaterial](../../engine/simulation/motion/moving_material.cpp) owns its assembly, material state, velocities and pose. A motionless upright prism under vertical gravity can certify exact rest against a complete horizontal support. The test covers the largest support sweep required for the permitted step. At rest the normal reaction equals weight. No material is restaged for this case.
2. One derived [Domains](../../engine/spatial/domains.cpp) snapshot indexes only sleeping support footprints. Equal extents share immutable local query boxes within a publication. This follows [LocalSupport](../../engine/simulation/motion/local_support.cpp). The boxes are conservative dependencies and carry no material, contacts or authoritative poses.
3. Given a fixed snapshot and [journal](../../engine/spatial/changes.cpp) from one owner, query both the old and new supports of all unseen changes except appearance. Merge hits with already active motion, swept arrival candidates and explicit loads in stable identity order. Multiple invalidations trigger one evaluation. A missing cursor forces a full check. Unavailable support or a failed solve rejects the interval.
4. Stage only moving or forced material. Validate all proposed motion and the new index before committing the packet and its clock. Retain aggregate resting weight across untouched intervals. Terrain and other external owners remain the caller's responsibility. The caller must publish complete world-space changes to every affected support.

The movement test drops a sphere onto a resting beam's actual placement snapshot. LocalSupport discovers the recipient and supplies the downward contact impulse. The beam is backed by a rigid deck. Its additional reaction matches that impulse. A swept near miss wakes the potential receiver without applying a load. This is a one-way contact input with a stationary receiver, separate from general moving-body collision.

## Time and restart

- [WorldCalendar](../../engine/runtime/calendar.hpp) counts 60,000 units per physical second. An accepted interval spans 1–1,000 units. The host splits at an intervening edit or load and may batch multiple intervals per frame. Pause adds no physical time. The 10× and 24× profiles affect calendar time only.
- Each owner's physical age equals the accepted packet time. Last evaluation is local. A sleeping receipt spans the interval from evaluation through current acceptance. Recheck on a dependency change. A moving owner is due each interval. A solver call counter remains diagnostic.
- ACT1 stores the clock, ordered IDs, evaluation times and MOV1 material records. Checksum and size limits use the large-field budget. Restore discards support evidence and requalifies all owners on the first unpaused interval. The caller restores the matching terrain and pending commands. The packet has no hidden event queue, reader state or copy of the water simulation.

Tests compare to the full solver after each interval. They include a support crossing x = 0 and returning within a tick, repeated edits, a distant edit, a shared support, withdrawal, journal retirement, unavailable geometry and rollback of an earlier motion proposal. Other cases cover ten skipped physical seconds, changed loads, repeated wake and sleep, saves while paused, asleep, just before an intervention and in flight, and a support withdrawal 317 units into a 1,000-unit tick. Gravity acts on the freed body for the remaining 683 units only. Changing host batching and passive read frequency leaves material and unobserved water records identical.

## A cut in generated terrain

The [excavation test](../../tests/activation.cpp) materializes two narrow columns from the [I1 site](Geology.md) at x = −3 and 2, z = −30. Each supports a 25 cm cube. Both qualify for sleep. Removing the upper metre from the first column updates the geological journal. Its changed support wakes only the first cube even though the test rebuilds the entire two-column placement snapshot. The other stays asleep. The test restores GEO1 and ACT1 during the fall, compares position, velocity, physical time, impacts, reactions and losses with an uninterrupted eager control and checks a one-metre drop to rest.

Returning the excavated material at that point would bury the cube. Testing a proposed copy of the terrain rejects the conflicting placement before the caller adopts it. The physical clock, motion and original stock remain intact. This is a headless caller-managed transaction for two known vertical paths. General moving contact, a shared transaction coordinator and playable support failure remain open. The timing tables below use the separate platform fixture.

## Matched measurements

Windows x64, Ryzen 7 7800X3D, LLVM-MinGW Clang 23.1.8, C++20, `-O3`. One untimed warm-up. Each measured history starts fresh and runs 90 ticks at 60 Hz. The host withdraws terrain before tick 51. The [unobserved log and water trial](Drift_Log.md) advances every tick. Each bar falls 0.75 m and loses 414.937 J on tick 74. The driver checks every starting, release and ending height, wake and impact ticks, aggregate support impulse, work, reads, elapsed time, retained water and log displacement. All measured packets round-trip byte for byte before their first recheck.

| Mode | Work |
|---|---|
| Eager | Advance every owner through M3e, clearing the internal receipt between calls. Timed on the 512-owner baseline. |
| Poll | Qualify all resting contacts spatially every interval. Use M3e for actual motion. |
| Retained | Scan owners and check each retained footprint against unseen journal changes. |
| Selective | Find affected sleeping owners through the paged footprint index. |

One support removed, one beam per support, no readers. Each cell is the median of three runs except worst, which takes the largest individual indexed tick. Timing in µs. Quiet covers ticks 2–50. The final column gives indexed CPU milliseconds per physical second including first qualification. Cold setup and checkpoint work are separate.

| Owners | Poll mean | Retained mean | Indexed mean | Indexed quiet | Indexed first | Indexed wake | Indexed p95 | Worst | ms/s |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 7.89 | 7.05 | 7.22 | 5.93 | 4.6 | 10.5 | 11.2 | 13.0 | 0.43 |
| 100 | 47.41 | 8.23 | 8.04 | 5.94 | 71.5 | 16.5 | 11.0 | 71.5 | 0.48 |
| 512 | 239.40 | 12.24 | 11.37 | 6.06 | 367.0 | 13.1 | 10.7 | 551.7 | 0.68 |
| 1,000 | 494.73 | 17.07 | 15.86 | 5.97 | 783.2 | 13.4 | 10.6 | 785.0 | 0.95 |
| 10,000 | 5,548.30 | 167.90 | 107.57 | 6.51 | 8,981.1 | 15.2 | 12.1 | 9,279.0 | 6.45 |

Nearest-rank p99 equals the maximum within a 90-tick run. Full advancement at 512 averaged 598.04 µs. The indexed run evaluated 537 owners cumulatively, including 24 moving solves. With 1 and 128 local readers the indexed mean rose to 11.56 and 14.18 µs. The independent reach retained 108 m³ and its log moved from x = 31 to 30.517 m. These fixtures have distinct beds and no exchange between them. A remote dependency across a shared world remains an open comparison.

### Simultaneous activation

Indexed wake tick in µs, including the actual terrain edit, discovery, physical work, index maintenance, water and instrumentation. The component timers omit some allocation, cleanup and logging. Component medians need not add to the median total. The 10,000-owner bursts each have one measured history per mode.

| Owners | Supports withdrawn | Bodies released | Edit | Discovery | Solve and stage | Publication | Whole tick |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 512 | 1 | 1 | 1.4 | 0.6 | 2.2 | 1.9 | 13.1 |
| 512 | 1 | 16 | 1.7 | 3.7 | 26.7 | 4.3 | 44.0 |
| 512 | 16 | 16 | 4.8 | 4.4 | 25.7 | 4.3 | 47.0 |
| 512 | 512 | 512 | 104.6 | 111.8 | 922.2 | 108.8 | 1,271.6 |
| 10,000 | 100 | 100 | 29.0 | 26.6 | 223.7 | 32.3 | 321.2 |
| 10,000 | 10,000 | 10,000 | 2,213.3 | 2,464.7 | 24,058.4 | 5,425.6 | 34,409.4 |

The large simultaneous release exposes two different costs. Scanning each owner's history spent 117.35 ms in discovery alone. Indexed selection reduced that to 2.46 ms, but a full poll still won on the wake tick at 30.28 ms. Subsequent motion dominated the worst indexed tick. No release was deferred. Compare pooled staging and independent proposal preparation before attempting parallel publication.

### Memory and recovery

Single release, indexed medians. Tracked memory counts material payload and motion, packet records, active capacity and footprint placement and shared local evidence. It excludes map links, fixed terrain, external retained snapshots, water, allocator overhead and temporary staging. The synchronized 10,000-owner run finished at 85,793,208 tracked bytes after motion populated the per-body journals. Save and restore cover only the in-memory packet codec. Recheck measures the first interval after restore without reader or water work.

| Owners | Tracked bytes | ACT1 bytes | Setup ms | Save ms | Restore ms | Recheck ms |
|---:|---:|---:|---:|---:|---:|---:|
| 512 | 1,059,848 | 380,976 | 1.07 | 1.50 | 2.13 | 0.33 |
| 1,000 | 2,060,584 | 744,048 | 2.23 | 2.89 | 4.20 | 0.71 |
| 10,000 | 20,519,736 | 7,440,048 | 21.73 | 30.62 | 47.68 | 8.72 |

**Limits.** One intact M3e assembly per owner, constant 9.81 m/s² gravity, fixed horizontal supports and independent trajectories. Caller-supplied loads and sweep evidence must be complete. A change with a missing history is detectable. A producer omitting a change from an otherwise plausible journal is outside this contract. There is no shared-world streaming, arbitrary inter-body response, partial support, structural graph or concurrent dependency discovery. Keep the simple retained scan for comparison at small scale.

```powershell
cmake --build build --config Release --target activation_tests activation_bench
ctest --test-dir build -R "^activation$" --output-on-failure
.\build\activation_bench.exe
```
