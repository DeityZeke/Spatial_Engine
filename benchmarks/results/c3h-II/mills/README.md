# Overlapping mill views and independent controls

Windows x64, 1 January 2027. These Release checks isolate the C3h-II mill changes on `c3/consolidation` before the authored-object save extension. [Authoring operations and placement limits](../../../../game/gameplay/River_mill.md) · [Client test](../../../../tests/RiverMills.ps1) · [Authority test](../../../../tests/mill_session.cpp)

## Play and edit

Start a new default Riverlands session. **F1**, **F2**, **F2** takes the player past 401 and 402 to the third mill. The [dedicated server run](Dedicated.txt) used the traditional profile and a second local participant. The player at 403 could see 401 across the hillside at the same time. Each mill used its own local geometry, pose and water readings. The owner and guest then checked the brake, race, competing withdrawals, a disconnect with an outstanding flask, delivery, reconnect and restoration at 401. The [working wheel](wheel.png) shows 401 in motion. The restored cistern held 4.250 kg.

![Mill 403 in front of 401, with the other player on the rise](third.png)

In [Studio](Studio.txt), **Insert** on 401 found a new pad and created 404. The test clicked the radius control, changed yaw, moved east, saved the draft, removed the new site and reloaded. **Tab** returned to the same fourth ID, at (−495, 88.5, −314) m with a 0.75 m radius, rotated 90°. Its new load took 29.156 J after 85 active ticks in play mode. The final edit sequence verified that removing the last playable site fails. Win32 automation drove both checks. The captures are reductions of displayed 1920 × 1080 frames.

![Reopened four-site Studio draft](studio.png)

## Checked scope

[Eight Release suites](ctest.txt) covered waterwheel, installed mill, mill session, range, workshop, laboratory transactions, shared session and history. The [native check](ledger.txt) admitted eight local definitions and rejected a ninth. The new site, 403, settled after 669 active ticks with 1040 kg per column, zero mass in transit and 454.266 J delivered under a held-open gate. The original controls remain available.

The [session run](session.txt) moved a second player between 401 and 403 with the physical clock paused. Both mill views stayed present across all 100 server frames. Nearest selection switched once. A separate trip to 402 received no extra mill detail. A brake command at 403 left 401 unchanged. In the combined run, all three gates were open while a fire and tap were active. Loads received 60.364, 137.049 and 122.259 J respectively and 403 had 50.159 kg in flight. The test also checked observer-independent continuation, rejection of a missing flask and active reload.

The combined interval measured 120 local steps. Every third step included publication and application to two existing clients. Median, P95, P99 and maximum step times were 31.5, 42.3, 43.0 and 43.7 µs. The 40 publications had median 2.8 µs and the 40 applications median 0.7 µs. A single reload took 294.234 ms, including 284.961 ms for terrain. These exclude TCP transmission, cold setup and graphics. The same binary using a [plan with 403 removed](pair.txt) measured 30.1, 40.6, 42.9 and 43.8 µs. The three-site run used extra commands to visit and start the third mill, so the fire and gate histories differ slightly at the start of measurement.

Runtime state scales with actual mill count. The eight-site application bound permits a fixed Vulkan upload allowance of 560 header bytes and up to 16,384 nodes of 32 bytes each per installation buffer. The upload copies only populated nodes. Views outside 80 m receive no mill body records. The nearest site alone provides the controls. The workshop keeps its own projection, so mill centres must remain over 160 m from it. These runs exercise three simultaneously operating mills and four in graphical authoring. The eight-site check is a placement and capacity test.

## Frame measurements

The [per-frame extract](frames.csv) retains the 1080p embedded grid camera sweeps at 401, with 403 also in range. The Vulkan profile used FIFO at the 60 Hz application cap. Each sweep used eight 350 ms arrow holds. The first kept the gate closed. The second opened 401. The table gives nearest-rank values on 167 of 169 stopped frames and 165 of 170 working frames with `scene_reused=0`. The intervals overlap and should be read independently.

| Interval in ms | Median | P95 | P99 | Maximum |
|---|---:|---:|---:|---:|
| Stopped GPU compute | 9.95 | 10.31 | 10.55 | 10.75 |
| Working GPU compute | 9.70 | 10.45 | 10.60 | 10.60 |
| Stopped frame interval | 17.07 | 17.89 | 23.68 | 32.00 |
| Working frame interval | 17.07 | 17.80 | 18.14 | 18.61 |
| Stopped draw and present | 1.32 | 1.85 | 1.96 | 2.84 |
| Working draw and present | 1.32 | 1.86 | 2.06 | 2.30 |
| Stopped wait | 0.0021 | 0.0037 | 9.18 | 14.38 |
| Working wait | 0.0022 | 0.0055 | 0.0127 | 10.11 |

Peak redraw working set reached 330,182,656 bytes. The Vulkan allocation reported 99,892,512 bytes. Both GPU medians exceed the 5–8 ms target for a typical combined scene and the earlier [single visible mill sweeps](../../c3h/ui/README.md#frame-study). The visible set, process residency and sample timings changed. The measurements do not isolate the GPU cost of one extra wheel. Reproduce with `tests/RiverMills.ps1 -Build build-ii-mills -Mode Embedded -Profile`. The other runs used `-Mode Studio` and `-Mode Dedicated -Traditional`.
