# C3g measurements and verification

1 January 2027 · Windows x64 · Ryzen 7 7800X3D · RTX 4070 Ti SUPER · pinned LLVM MinGW Clang 23.1.8 Release. The [implementation report](../../../docs/Consolidation_Report.md) defines the supported interactions. All figures are local samples. Keep foreground, GPU and waiting intervals separate because they overlap. Times in the summaries use nearest rank.

## Reviewed checkpoint and feature

The reviewed control is e0d127e18cac3cbaf513520b0abb1c69fda38d13. The control renderer used the existing product from that checkout. The control session benchmarks were rebuilt in an isolated export. Both sides used the same machine, seed 3701, pinned tools and ordinary launch policies for each comparison. The [summary](summary.csv) includes p50, p95, p99 and maxima. These are single paired runs except where specified. The desktop was active, disk and driver caches were warm and process affinity was unrestricted.

### Same-camera Riverlands study

[Before frames](control/frames.csv) · [After frames](feature/frames.csv) · [Before startup](control/startup.txt) · [After startup](feature/startup.txt) · [Verification phases](visual-comparison.csv)

Use the same [motion route](../c3/README.md) with separate executable directories. The timing route uses immediate presentation, no rate cap, motion and startup tracing, without per-frame readback. Exclude the first four frames per scene. Pool the five turns, flight, fall, spill and reverse for 856 warm movement samples. A separate readback run with verification and photos enabled passed the [comparison script](../../../scripts/compare_riverlands.ps1) with [all 1,308 frame hashes](hashes.csv) and [24 photo digests](photos.csv). This checks the existing survey route. It does not show the new installation. The final adjustment to the peer camera edge was checked separately in [paired play](ui/guest.png).

| Interval in ms | Control p50 / p95 / p99 / max | Feature p50 / p95 / p99 / max |
|---|---|---|
| Motion frame | 8.534 / 11.107 / 11.767 / 13.546 | 8.588 / 11.115 / 12.051 / 13.050 |
| GPU | 7.853 / 10.164 / 11.002 / 11.987 | 7.871 / 10.217 / 10.999 / 11.980 |
| Fence | 7.961 / 10.301 / 11.090 / 12.106 | 7.987 / 10.385 / 11.099 / 12.075 |
| Foreground draw | 0.477 / 1.340 / 1.478 / 1.515 | 0.476 / 1.347 / 1.465 / 1.568 |
| Startup, one process each | 1,240 | 1,269 |

The candidate added 32,816 reported Vulkan allocation bytes. Startup and frame p99 were higher. There is no speedup or new frame-rate guarantee here. Startup includes ordinary terrain preparation, atlas, Vulkan and first draw. It differs from preparing a headless world. The motion route does not exercise the shared workshop shader.

### Matched sessions

Run [c3_measure.ps1](../../../scripts/c3_measure.ps1) with fresh output directories and `-Observers` on each build. Run the litter study separately. CPU tick, publication, total application and protocol timings represent different work. The TCP barrier includes servicing both clients and waiting for their applied states. It is sensitive to scheduling.

| Control and feature data | Reviewed → feature |
|---|---|
| [Observers](control/observers.csv) / [after](feature/observers.csv) | No-reader idle tick median 0.1 → 0.1 µs. River and leaves without readers 11.5 → 11.6 µs. Sixteen split readers with shared plans, no hold, delivery median 23.7 → 23.6 µs active and 2.0 → 2.5 µs idle. |
| [Timber](control/timber.csv) / [after](feature/timber.csv) | Both groups, regional policy, 30 emissions. Third tick p50 11.70 → 11.49 ms, publish 175.7 → 177.3 µs, decode 1,064.6 → 1,101.6 µs. Rover application p95 rose from 44.5 to 125.8 µs. Both 62,298,288-byte physical traces matched SHA-256 A5A8E815E479DF0CF04F8ADE02EF76A8784EDE330AD8CAEE60712B8CBBAFBE79. |
| [Litter](control/litter.csv) / [after](feature/litter.csv) | Retained grouping p50 2.5 → 2.4 µs and p95 4.6 → 4.9 µs. |
| [Regional](control/regional.csv) / [after](feature/regional.csv) | 304 barriers including paired, split, absent, held and returning views. First pass p50 18.85 → 20.57 ms, p95 29.20 → 34.63 ms, p99 34.82 → 41.52 ms, max 38.24 → 41.74 ms. |
| [Eight peers](control/burst8.csv) / [after](feature/burst8.csv) | Barrier p50 15.56 → 18.69 ms, p99 39.72 → 50.36 ms. |
| [Sixteen peers](control/burst16.csv) / [after](feature/burst16.csv) | Barrier p50 20.20 → 20.35 ms, p99 48.38 → 41.71 ms. The maxima above 1.5 seconds in both burst sizes include 90 live steps by design. Both sizes had zero recorded peak scheduler debt. |
| [Short soak](control/soak.csv) / [after](feature/soak.csv) | The held consumer skipped frames. Both authorities resumed delivery with p95 displayed age two steps in the last interval. No recorded peak debt. These are five-second checks. |

The opposite-order repeat ran the [feature](feature/repeat.csv) first and the [reviewed control](control/repeat.csv) second. Control → feature p50 was 20.52 → 20.47 ms, p95 34.68 → 34.26 ms, p99 41.40 → 37.92 ms and worst 62.41 → 43.41 ms. The first slowdown did not reproduce. Keep both pairs. The tests give insufficient grounds to attribute a speed change to the feature.

## Active site and shared host

Build the `river_workshop_bench` target, then run it with stdout to [site.csv](feature/site.csv). See [source](../../../benchmarks/river_workshop.cpp), [terminal state](feature/end.txt) and [process samples](feature/site-memory.csv). A tick includes authority scheduling, inbox, numerical work and accepted edits. The benchmark drives physical steps directly, without sleeping or TCP. It publishes every third step, forcing publication after commands. Complete rows include any scheduled publication and all embedded applications. Command submission, including the client pick, is separate. One startup took 2.082 s. A client terrain copy took 723 ms median. The sampled private peak was 97,824,768 bytes and the reported process working-set peak was 90,820,608 bytes. Polling about every 80 ms can miss short peaks. See the [allocation census](labs/README.md) for narrower scope.

| Complete interval in µs | n | p50 | p95 | p99 | max |
|---|---:|---:|---:|---:|---:|
| Idle with no seats | 1200 | 0.2 | 0.3 | 0.3 | 257.6 |
| One viewer | 1200 | 0.3 | 0.8 | 0.9 | 3.3 |
| Four viewers | 1200 | 0.2 | 1.1 | 1.2 | 2.4 |
| Four near cold equipment | 1200 | 0.2 | 1.0 | 1.1 | 1.9 |
| Falling oak and leaves | 180 | 2.6 | 24.7 | 26.9 | 42.9 |
| Burning, four near | 1200 | 32.2 | 38.0 | 41.7 | 58.3 |
| Burning with tap | 180 | 32.4 | 36.7 | 44.9 | 46.4 |
| Burning, all at plot | 600 | 31.9 | 32.9 | 36.3 | 39.5 |
| Combined, four seats | 600 | 34.8 | 39.9 | 43.1 | 49.2 |
| After restart and all leave | 600 | 33.7 | 46.6 | 47.3 | 58.0 |

The combined phase activates the range, cistern, river reserve, existing vegetation and an independent wheel trial, with observers at the site, oak, plot and river. Eight dig and return pairs interrupt the 600 measured intervals and have separate command rows. The log fall was earlier. The wheel has its own water supply. The installed cup and pan share water, the river and wheel do not. Checkpoint restoration matched the hot reading and retained 625 wheel steps. Four-seat tick p50 was 34.5 µs. Publication and applying four views took 4.3 and 0.3 µs median respectively on 200 updates. The host uses a shared immutable view. These are small local workloads.

Command intervals include their enclosing tick. Dig p50 was 89.4 µs over ten uses. Parcel handling took 1.7 µs over four, beam placement or recovery 4.5 µs over sixteen and sawbench use 2.816 ms over five. One gather took 259 µs of submission and 290 µs of processing plus publication. Worst axe and workshop visits were 7.07 and 8.15 ms. The first view pays preparation work. One 27,472-byte save took 2.30 ms and load **751.48 ms**. Replacement is synchronous and explicitly rebases the owner clock. This is substantial user-visible latency. No frame target follows from the much cheaper steady-state steps.

### Paired desktop timing

Run [Workshop.ps1](../../../tests/Workshop.ps1) with `-Mode Listen -Profile`. The guest fills the river while the host watches the hot range. F3 and F4 record six seconds of FIFO presentation with HUD and profiling overhead. [Host](feature/owner.csv) and [guest](feature/guest.csv) retain selected profiler columns. [Distributions](feature/sessions.csv) include waiting, synchronization, memory, CPU preparation and GPU work. The shared client simulation columns do not time the independent host thread.

| Frame interval in ms | n | p50 | p95 | p99 | max |
|---|---:|---:|---:|---:|---:|
| Host, 60 cap | 345 | 17.699 | 18.425 | 18.784 | 18.915 |
| River guest, uncapped, last 600 samples | 600 | 6.152 | 20.951 | 25.236 | 29.663 |

The host reused 222 frames. The other 123 had GPU compute median 12.07 ms and p95 13.55 ms. All 600 retained guest frames reused scene colour. They cannot establish moving-water rendering cost. The profiler showed up to one step of client backlog. The two views have different pacing and content. Avoid interpreting this as a matched profile comparison.

## Independent checks

Use [the owner guide](../../../game/gameplay/River_hearth.md) for endurance, historical control and checkpoint tests. [Laboratory work](labs/README.md) records the eight paired comparisons, initial baseline, recovery and allocation sizes. [Graphical evidence](ui/README.md) covers authorization, concurrent manipulation, reconnect, exact fields at capture precision and process restart. [Recovery verification](recovery.txt) includes the large archives.

[Executed tests](verification.txt) · [Material ledger](ledger.txt) · [Owner profile repeat](hearth-profile.txt) · [Owner endurance repeat](hearth-endurance.txt). The owner guide retains the first profile. The repeat on the integrated Release build again showed about 32 µs per advance and 75 µs with a checkpoint per tick. CTest ran the short exhaustion control. The two full charges were explicit additional runs.
