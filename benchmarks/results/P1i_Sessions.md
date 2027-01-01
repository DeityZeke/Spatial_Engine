# P1i and P1j · Regional updates and transport wakeups

31 December 2026 · Windows x64 Release, Ryzen 7 7800X3D, RTX 4070 Ti SUPER · [Play guide](../../docs/Shared_Riverlands.md) · [Region experiment](P1i_Wire.md) · [Checked deltas](P1i_Delta.md) · [Startup memory](P1i_Memory.md)

## Three versions of the same route

Two TCP clients shared a paused world and requested 304 steps. Both left the active water, returned, withheld one reader's acknowledgements through 16 steps, shed oak foliage and split up again. A third, unobserved Terrain advanced independently. Water checkpoints matched byte for byte at the river and after re-entry. At the oak the 17 loose groups matched by identity, count, position and velocity or resting normal. The harness requires a matching result and applied observation for each command.

| Build | Server bytes through last return | Both away after shake, B/step | Median barrier | p95 | p99 | Owner capture per step |
|---|---:|---:|---:|---:|---:|---:|
| Global, 6e98bf1 | 10,063,860 | 47,692 | 62.05 ms | 64.39 ms | 77.14 ms | 5.85 µs |
| Regional and deltas, 1e4cb86 | 1,221,007 | 624 | 41.44 ms | 60.63 ms | 67.08 ms | 8.27 µs |
| Regional and deltas with wakes, d5736f3 | 1,217,727 | 600 | 20.50 ms | 33.08 ms | 38.30 ms | 7.64 µs |

The final trial used **87.9% fewer server TCP bytes** than the global control. Traffic includes the join, moves, returns and frame lengths. Cross-thread wake signals stay inside each process and are excluded from peer counters. The region trial reports [re-entry costs](P1i_Wire.md#results). A client which discarded the water needs the current checkpoint again. Preparing local pages still costs the owner more in this workload. Capture time excludes encoding, transport and remote decoding.

Timings are medians of three run statistics, using nearest-rank percentiles. The [probe](../regional_session.cpp) measures command submission through required application, including the next 60 Hz deadline and the probe's own 1 ms service poll. Periodic publication is 1 Hz during the test, with immediate results. The games use 20 Hz by default. These are loopback barrier measurements. They omit rendering and do not establish display latency. Scheduling, timeout granularity and other machine activity varied between runs. The large drop in bytes was already present before the wake changes.

Use the [same build and run steps](P1i_Wire.md#reproduction). The final [first](p1i_wake/wake1.csv), [second](p1i_wake/wake2.csv) and [third](p1i_wake/wake3.csv) runs reported 1,218,207, 1,217,727 and 1,217,727 bytes respectively through the last return on stderr. Step windows alone used 1,079,281, 1,078,801 and 1,078,801.

## What wakes the service

A [transport](../../network/transport/peer_transport.cpp) can opt into a private nonblocking loopback datagram socket in its readiness set. The [channel](../../server/application/shared_world.cpp) releases its lock before notifying the service. Input, application receipts and published observations can interrupt a wait. Concurrent signals share one pending notification. The mailbox holds the actual work. The socket carries a single byte, with no world state. No timer resolution setting changes. Direct embedded play has no sockets.

The normal service wait is bounded at 50 ms. A missing wake endpoint restores the short connected poll. A missed signal can delay work until the next timeout or ordinary socket readiness. The [transport test](../../tests/peer_transport.cpp) interrupts a two-second poll, coalesces four threads sending 4,096 notifications each, checks framed traffic, and races shutdown with late notifications. Windows passed. The POSIX implementation still needs a native run.

## Playing both games

On the [dedicated server](p1i_wake/dedicated.txt), Microvoxel dug, saved and reloaded a parcel. Traditional 3D saw the change, could return the parcel and was denied host-only pause. It watched Microvoxel shake and fell the oak. Both visited the river. The operator filled it and cut the sill. Both left while water was still moving. Microvoxel saw the extended outflow on return. The guest recovered the water. The marker disappeared on guest disconnect and the host continued after both left. The log reports 22 accepted commands of 23, zero invalid messages and a synchronous 748 ms load.

| Traditional 3D watching the outlet | Microvoxel away with the shared water total |
|---|---|
| ![New outflow](p1i_wake/observer.jpg) | ![At the distant dig site](p1i_wake/away.jpg) |

| Microvoxel returning after both left | Traditional 3D hosting a second trial after recovery |
|---|---|
| ![Water advanced](p1i_wake/return.jpg) | ![Recovered water, excavation retained](p1i_wake/recovered.jpg) |

In the second trial the Microvoxel guest saw the 12,000 L total from the plot, visited the river and recovered it while the listen host was away. Returning as host showed the dry excavation. Closing the host gave the guest a session-ended message. The renderer-free server also loaded the earlier P1 save at step 732 and advanced 18 manual steps to 750.

## Embedded frame check

Each game ran the river route before and after regional publication, pressing **3 F**, enabling **F3**, digging with **X** and exporting the final 600 intervals with **F4**. Captures showed the filled pool and open outlet in both games. These were separate warm 1920 × 1080 uncapped immediate trials. The wake socket is absent in this mode. Each extract keeps the original frame number, mode, interval and process counters.

| Client | Median interval | p95 | p99 | Peak sampled working set |
|---|---:|---:|---:|---:|
| [Microvoxel before](p1i_wake/ibase.csv) | 3.217 ms | 3.518 ms | 3.667 ms | 144.4 MiB |
| [Microvoxel after](p1i_wake/iafter.csv) | 3.229 ms | 3.609 ms | 3.786 ms | 145.4 MiB |
| [Traditional 3D before](p1i_wake/ibasemesh.csv) | 3.153 ms | 3.451 ms | 3.511 ms | 143.4 MiB |
| [Traditional 3D after](p1i_wake/iaftermesh.csv) | 3.156 ms | 3.601 ms | 3.815 ms | 145.1 MiB |

The initial p95 intervals rose by about 0.09 and 0.15 ms. We repeated in reverse order and then in the original order using the final executable and the preserved original under a second filename, with the same production shaders. The [repeat traces](p1i_wake/repeat.csv) include both extra pairs and one further original run per game. In the sample names, `base` means the preserved executable, `new` is the wake build, and `mesh` indicates Traditional 3D.

| Repeat | Microvoxel p95 before → after | Traditional 3D p95 before → after |
|---|---:|---:|
| 2, new first | 3.398 → 3.488 ms | 3.698 → 3.518 ms |
| 3, old first | 3.516 → 3.495 ms | 3.508 → 3.469 ms |
| 4, additional warm old control | 3.681 ms | 3.520 ms |

The copied originals showed unusually high working sets in repeats 2 and 3, falling from 441–442 MiB to 365–366 MiB and finally 144–145 MiB in repeat 4. The two new runs per game stayed within 143–147 MiB. These runs do not establish a consistent frame-rate change. The [memory control](P1i_Memory.md) shows why first-use samples need a separate comparison.

## Verification boundary

Windows Release passed 229 tests. A renderer-free build passed the four session, projection, transport and delta tests. A build without Clearing or preview passed scheduling, transport and delta tests. The controls cover a fixed site and two real clients. Bursts of 16 simultaneous rejoins, idle CPU, high-volume timber motion and the long tail of many cold page refreshes remain unmeasured.
