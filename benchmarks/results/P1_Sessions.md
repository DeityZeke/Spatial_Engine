# P1 · Playing the same Riverlands world

31 December 2026 · [Launch guide](../../docs/Shared_Riverlands.md) · [Session test](../../tests/shared_session.cpp) · [Snapshot checks](../../tests/world_image.cpp) · [Server timeline](p1_sessions/timeline.txt)

## What ran

Both games played in embedded mode. Microvoxel also hosted a Traditional 3D guest. In the dedicated run a separate headless process served both Vulkan applications on port 38975. The test drove real window input, captured F12 frames and checked the server log. No user save slots were used.

1. Two players arrived on opposite sides of the same hillside parcel. A dig in Microvoxel was visible in Traditional 3D. The guest's pause request returned **Host only**. The operator saved, the guest restored the parcel, then the operator loaded. Both saw generation 2 with the hole and stock restored.
2. The guest watched the oak while the operator shook it and made four cuts. Both saw one moving log and 1.411 m³ recovered. The pictures are different viewpoints taken 45 physical steps apart.
3. The operator filled the river site. The guest saw 12,000 L and recovered it. The operator saw dry land. During the first inspection the terrace diagnostic painted an empty basin turquoise. Shared play now suppresses that overlay.
4. Back at the plot the operator turned toward the guest. The guest's marker disappeared on disconnect. The dedicated world continued advancing without clients.

| Operating the axe | Watching the same tree fall |
|---|---|
| ![Microvoxel at the stump](p1_sessions/stump.jpg) | ![Traditional 3D facing the falling oak](p1_sessions/felling.jpg) |

![Second surveyor from the first player's viewpoint](p1_sessions/observer.jpg)

The final log counted 17 accepted actions out of 18 and zero malformed application messages. It recorded 260 world encodes, 767 frames with omitted world bodies, 162,848 received bytes and 1,339,608 sent bytes including framing. The nominal 60 Hz owner reached tick 4,074 with zero connected players. Its restored physical clock read 3,958. Those counters differ because of the load. The figures cover a short, scripted local session, including startup, departures and an empty interval.

## Scheduling and failure checks

All 228 Release tests passed. A separate build with SPATIAL_PREVIEW off passed world_image and shared_session. Its standalone executable imported the actual multiplayer checkpoint and advanced 18 manual steps from physical step 732 to 750. Its DLL list contained the Windows kernel, C runtime and Winsock. A second build with both SPATIAL_PREVIEW and SPATIAL_CLEARING off passed causal_schedule and peer_transport.

The first multiplayer run exposed up to 158 overdue opportunities on the first oak interaction. Generating the shared timber profiles now happens before starting the simulation clock. A separate 44-step backlog accompanied loading. Time spent in a successful replacement now belongs to a generation transition. The final load **still took 769 ms**. The host stopped applying input during that interval. The final run reported no outstanding step debt after any pump. This counter excludes lateness cleared within the four-step catch-up allowance. It is not a measure of continuous frame delivery.

The [deadline experiment](P1_Scheduler.md) compares polling, deadline dispatch, wake events and worker partitions. In the playable host the clock is independent of frame pacing. There is one physical owner with a replaceable publication stream and a dirty event. Numerical callbacks remain serial. The manual offline loop on the renderer-free Release build executed 72,000 idle physical steps at 0.054 µs per step on average excluding startup, transport, scheduler, observation and rendering. Both game binaries also entered the same server loop with 1,000 manual steps each. These are idle controls. They say little about busy-world capacity.

The integrated test forces a contested dig in one owner step, verifies stale generation rejection, steps while paused, rejects a damaged save without replacing the world, reloads an active scene into a fresh host, withholds application acknowledgements through 18 or more physical steps and catches up from a single current view. It also checks reconnect identity, motion expiry, result bounds, invalid recipe and fabricated acknowledgements. The [wire tests](P1_Transport.md) exercise partial frames and stopped readers. A slow client still experiences head-of-line blocking within its own TCP stream.

The [observer comparison](P1_Observers.md) checks the final full checkpoint and 120 encoded images per workload against an empty-reader control. Sixteen co-located active clients shared 120 lists instead of building 1,920. Owner publication p95 fell from 7.7 to 3.7 µs, while the serial path through application by all 16 increased from 35.2 to 45.3 µs at p95. That comparison runs on one thread and does not establish 16-player graphics or network capacity.

## Uncapped wet-site comparison

Windows x64, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, LLVM MinGW Release. Each application ran separately at 1920 × 1080 with SPATIAL_FPS=0 and SPATIAL_PRESENT=immediate. The console and CSV confirmed immediate presentation. Use **7** in the original Terrain lab or **3** in shared play, **F** once, **F3**, **X** to open the sill, then **F4** about 4.3 seconds later. Each linked export retains the last 600 frames and selected profiler columns. The active scene was checked visually in each run. Frame intervals include presentation. Memory is peak sampled process working set and private commitment within that window. Remote rows exclude the server process.

| Client and run | Frame p50 ms | p95 | p99 | Max | GPU compute p50 ms | Working MiB | Private MiB |
|---|---:|---:|---:|---:|---:|---:|---:|
| [Microvoxel Terrain](p1_sessions/local.csv) | 3.388 | 3.705 | 3.866 | 5.216 | 1.821 | 140.4 | 296.1 |
| [Microvoxel embedded](p1_sessions/embedded.csv) | 3.161 | 3.477 | 3.610 | 4.258 | 1.820 | 367.9 | 519.0 |
| [Traditional 3D Terrain](p1_sessions/localmesh.csv) | 3.385 | 3.696 | 3.785 | 3.954 | 1.825 | 138.6 | 291.5 |
| [Traditional 3D embedded](p1_sessions/embeddedmesh.csv) | 3.175 | 3.466 | 3.564 | 3.749 | 1.824 | 376.0 | 528.9 |
| [Microvoxel TCP with decoder terrain](p1_sessions/before.csv) | 3.111 | 3.496 | 3.706 | 4.414 | 1.820 | 146.3 | 303.4 |
| [Microvoxel TCP with shared stand](p1_sessions/after.csv) | 3.122 | 3.339 | 3.437 | 3.488 | 1.820 | 140.6 | 294.3 |

Shared play presents a smaller HUD and updates the wet observation at publication cadence. Its client simulation column excludes the owner thread. These are single warm windows with different presentation work. They do not isolate a scheduler speedup. Embedded working set was **228 to 237 MiB higher**. Heap attribution and cold startup profiling remain open. Replacing the extra TCP decoder terrain reduced sampled private commitment by about 9 MiB on this route. Its median interval changed by 0.012 ms.

## Remaining work

**Follow-up.** [P1i and P1j](P1i_Sessions.md) cover regional replacement, first-use memory and transport wakeups. The [warm comparison](P1i_Memory.md) found a 4.26 MiB embedded working set premium and reproduced the earlier large swing with identical binaries.

Keep the original Terrain controls and direct observer baseline. The next scaling question is how much global image replacement can be avoided by sharing dirty geographic records across confirmation histories. Measure cold startup, peak memory, client freshness and end-to-end tails under join bursts and active edits. The broader distant renderer, full environmental replication, persistent player accounts, Internet transport and parallel solver work remain open.
