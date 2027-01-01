# P1 · Sharing nearby-player lists

31 December 2026 · [Probe](../shared_observers.cpp) · [Authority and consumer](../../server/application/shared_world.cpp) · [First](p1_observers/comparison.csv), [second](p1_observers/comparison-2.csv) and [third](p1_observers/comparison-3.csv) runs

**One shared roster per occupied observer tile saves work when players gather.** With 16 observers by the river, the owner built 1,920 player entries over six simulated seconds instead of 30,720. Splitting them across three sites reduced that advantage. Two players in separate tiles had no lists to share. Every recipient still received a private frame with its own position, administrative flag and command results.

This is a bounded test of [spatial observation](../../docs/todo/Chunk_x_Chunk_AoI_Profile.md) in the game session. Both paths reuse one immutable public terrain image per revision. The only policy change is whether observers in the same 32 m tile share the player list for the surrounding three-by-three tiles. No cross-publication roster cache runs here. The [earlier spring experiment](Observer_Replay.md) measures a different source and history policy.

## Direct → shared

Each cell shows direct lookup followed by shared lookup. Plan and player counts span 120 publications. List bytes describe **one** publication. Timing columns report the median of three per-run p95 values in microseconds. These rows have no stalled readers.

| Readers | Layout | Plans | Players built | List bytes | Idle publish | Active publish | Active publish + apply all |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | together | 120 → 120 | 120 → 120 | 80 → 80 | 0.3 → 0.2 | 2.1 → 2.3 | 5.6 → 6.4 |
| 2 | together | 240 → 120 | 480 → 240 | 272 → 136 | 0.4 → 0.3 | 2.5 → 2.8 | 7.8 → 7.8 |
| 2 | split | 240 → 240 | 240 → 240 | 160 → 160 | 0.4 → 0.4 | 3.6 → 3.5 | 10.1 → 8.4 |
| 8 | together | 960 → 120 | 7680 → 960 | 3776 → 472 | 1.9 → 0.6 | 4.7 → 2.9 | 17.8 → 17.0 |
| 8 | split | 960 → 360 | 2640 → 960 | 1760 → 632 | 1.4 → 1.2 | 3.7 → 4.5 | 20.8 → 22.1 |
| 16 | together | 1920 → 120 | 30720 → 1920 | 14720 → 920 | 4.7 → 1.0 | 7.7 → 3.7 | 35.2 → 45.3 |
| 16 | split | 1920 → 360 | 10320 → 1920 | 7552 → 1416 | 3.7 → 1.3 | 6.9 → 5.1 | 33.7 → 51.5 |

**The authority saved time, but applying active snapshots had a longer tail.** With 16 readers together, idle tick p95 was 0.2 µs in the control and 0.4 µs in both observed cases. Active tick p95 was 24.5 µs with nobody watching, 25.1 µs direct and 25.5 µs shared. Active publication through the last application improved at p50 from 28.7 to 23.8 µs. At p95, the application stage alone rose from 26.9 to 42.6 µs. All three runs showed this reversal with 16 active readers in both layouts. The order was fixed and the clients ran back to back on the host thread. Retain the direct control and vary client ordering and allocation reuse before attributing that tail to roster sharing.

List bytes count each distinct roster vector once, including its vector object and reserved player slots. This estimate samples the final setup frame of the fixed layout. It excludes allocator overhead, reference counts, per-seat state, older retained frames, terrain, transport buffers and verification data. The same fixed memberships determine the player counts. Projection deliveries stayed at 1,920 per 16-reader trial. The last public image encoded to 92 bytes idle or 25,648 bytes active. Local consumers shared the image pointer. Those sizes cannot predict network egress.

## Stale reader and recovery

In separate trials the sixteenth client kept its last frame for 40 publications. The world advanced 120 steps during that two-second gap. Each trial replaced 40 pending frames, applied 1,880 frames and processed 1,864 application proofs before measurement stopped. All 16 last-frame confirmations were waiting for the next authority tick. No drain steps enter these counts.

The first read after the gap recovered the full current view. The twelve active single-client recovery samples ranged from 1.7 to 2.6 µs. The unaffected readers applied every publication and their positions and rosters passed the same checks. A skipped client still incurred projection work. Dropping replaceable frames saved backlog and applications, with no reduction in plans.

## Method and limits

- Windows 10 Pro build 19045, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, C++20 Release. Build with `cmake --build build --target shared_observer_bench -j 2` and run `build\shared_observer_bench.exe` three times. Each invocation checks 38 cases and prints one CSV. Cases run in fixed order. Percentiles use nearest ranks. The 0.1 µs clock granularity limits small comparisons.
- Riverlands seed 3701, fresh authority each case. Each local client owns a separate primed terrain copy reused between trials. Together puts everyone at the river. Split cycles through river, plot and oak. The active operator shakes the oak, visits the river, pours 12,000 kg and cuts the aimed cell. Pouring alone had settled before measurement in an exploratory run. The cut kept water moving, and leaf clouds remained airborne through all 360 measured steps.
- Each case advances 360 steps at the nominal 60 Hz with one publication every third step. Idle runs reuse a clean image. Active runs capture 120 images. The zero-reader control withdraws the setup operator before measurement, advances the same number of steps and omits publication. Setup, verification and encoding stay outside the reported intervals.
- For every publication the test compares public image bytes to an independent capture from the zero-reader control. It checks each applied roster against a coordinate-range scan over the initial stationary actors, plus self, visit, privilege and clocks. It compares the returning and final client copies to the control, then compares the entire final authority checkpoint byte for byte using the same bookmark. All cases passed. The CSV checksum is a convenience for spotting drift.
- This serial benchmark times authority ticks, publication and immediate in-process application separately. It excludes wall-clock pacing, thread contention, queue waits, networking, render work and process startup. The [loopback probe](P1_Transport.md) exercises transport separately. These figures establish no simultaneous remote player limit or sustained deadline guarantee.
