# P1k · Regional stress and multiplayer return traffic

31 December 2026 · [Play and wire contract](../../docs/Shared_Riverlands.md) · [Burst probe](../region_burst.cpp) · [Session checks](../../tests/shared_session.cpp) · [Stalls and idle cost](P1k_Soak.md) · [Moving timber](P1k_Timber.md)

**Six synchronized returns to the river averaged 56,339 bytes for 16 players, down 70.1% from 188,544.** The same players at a distant dig site received 83.5% fewer bytes while water and leaves continued moving. When 15 guests disconnected and joined again, their first river visit still cost the group 179,904 bytes. That cold transfer now sets the peak queue in this trace.

## Traffic

The table reports mean application bytes written by the server across all peers per action barrier, rounded to the nearest byte. It includes framing and other observations during the wait. TCP/IP headers, retransmission and client requests are excluded. Each column comes from one Windows Release run per group size. The middle build has the seat fixes, the small-scene direct wind path and confirmed roster reuse. The last adds one bounded water baseline. No parameter tuning between visits.

| Readers | Phase | Barriers | P1j | Roster reuse | Roster and water |
|---:|---|---:|---:|---:|---:|
| 8 | Together at river | 24 | 12,374 | 7,500 | 7,561 |
| 8 | Half at oak | 24 | 10,119 | 7,770 | 7,708 |
| 8 | All at plot | 24 | 5,016 | 1,432 | 1,432 |
| 8 | River return | 6 | 90,688 | 90,688 | 24,585 |
| 8 | Two readers held | 16 | 20,019 | 16,662 | 16,386 |
| 8 | First river visit after reconnect | 2 | 81,244 | 80,960 | 80,960 |
| 16 | Together at river | 24 | 33,263 | 15,098 | 15,098 |
| 16 | Half at oak | 24 | 22,859 | 15,515 | 15,645 |
| 16 | All at plot | 24 | 17,176 | 2,840 | 2,840 |
| 16 | River return | 6 | 188,544 | 188,544 | 56,339 |
| 16 | Four readers held | 16 | 45,345 | 32,887 | 33,025 |
| 16 | First river visit after reconnect | 2 | 179,904 | 179,904 | 179,904 |

A player record costs 56 bytes. For 16 stationary players at the plot, omitting 16 copies of the same 16-person list saves exactly 14,336 bytes each step. Movement of any visible camera resends the full list. Every short river return changed the roster, so that phase isolates water reuse. Both endpoints immediately retire water from the visible state on departure. Each may retain one serialized record of at most 64 KiB per peer over 120 publication serials, at most 1 MiB of eligible payload across 16 server connections before sharing. Only a checked patch or replacement restores the field. A new connection or world generation always starts fresh.

## What the measurements cover

The [probe](../region_burst.cpp) uses one 60 Hz host, 20 Hz scheduled publication plus command replies, a TCP listener and 8 or 16 loopback clients with separate decoders and Terrain copies. A single harness thread services the listener with a 1 ms wait and installs ready copies sequentially. This includes decoding on remote workers, observation, command processing and application on the path to the barrier. It excludes rendering. Busy clients, packet loss, latency across machines and player counts above 16 remain untested.

The operator pauses, transfers 12,000 L and digs the sill. Most phases use one physical step per command to compare identical states. Half the group visits the oak and shakes loose 17 groups. All leave both sites. After 24 distant steps, everyone visits and leaves the river six times with one more step between visits. One quarter then withhold application for 16 steps. The harness checks the frozen copy, releases it and compares the installed state. Twice, all guests depart, the operator waits for one remaining seat, then guests reconnect together with fresh IDs. A free-running interval of at least 90 physical steps ends with a pause and a final oak visit.

At synchronized boundaries an independently advanced, unobserved Terrain checks the excavation, water checkpoint bytes at the river, loose group identities, positions and motion at the oak, and absence of distant fields. The live interval compares its end state. Both final runs reached physical offset 186 with zero peak scheduler debt and no unexpected refusals. This tests publication against the same physical rules. It cannot establish real-world accuracy.

| 16 readers | Wall time p50 ms, before → after | Wall time p95 ms, before → after | Final p95 slowest install µs | Final mean capture µs per barrier |
|---|---:|---:|---:|---:|
| Together | 20.26 → 20.41 | 34.16 → 35.86 | 33.7 | 5.95 |
| Split | 20.14 → 20.58 | 27.42 → 31.98 | 36.6 | 6.94 |
| Away | 16.59 → 17.57 | 25.44 → 24.20 | 25.1 | 9.14 |
| Return | 29.63 → 20.06 | 38.44 → 27.54 | 30.0 | 0 |
| Four held | 20.13 → 19.92 | 35.14 → 36.34 | 29.7 | 8.04 |

Wall time includes alignment with the next owner tick and waits for the last participating reader. Install time measures only successful application on the harness thread. Percentiles use nearest rank. Return p95 is the maximum of six. Split p95 increased despite lower traffic. Cold re-entry p50 rose from 13.37 to 23.68 ms across just two observations. These samples support byte savings, with no general latency claim. Peak total queued bytes fell from 188,672 to 179,904 at 16 and from 90,752 to 80,960 at 8. Active distant water still incurs capture, moving logs remain global, and each peer still computes its own patch. The final live interval at 16 sent 3,624,432 bytes over 512 frames in 1.55 s. The river remained active.

## Failure cases

- The direct 16-seat test closed and replaced one player 128 times before any intervening tick. The original host refused all 128 first attempts. After a tick and retry, 105 new players could no longer reach the parcel as IDs grew. The updated run had zero refusals, unreachable targets or overlapping stations. The loop took 12.1 ms before and 3.9 ms after, including the original retries. Other bookmarks can still coincide.
- With an unconfirmed image and 65 undelivered command outcomes, the old owner retired the player but the socket remained open after three seconds. The new listener closed it in the test window, about 0.32 s including command submission. The operator continued receiving frames. Version mismatch, wrong recipe and fabricated acknowledgement also isolate the offending peer.
- The shared session tests exercise a moving neighbour, an unchanged list, paused water re-entry, generation invalidation, horizon expiry and oversized payload rejection. The renderer-free server resumed a copy of a version 1 SRV1 save at step 732 and reached 750 after 18 steps.

## Play checks

Connected Microvoxel and Traditional 3D to the same dedicated process. Checked a shared dig, guest pause denial, save, restore and reload, [oak fall](p1k_burst/traditional_3d-kpairwatch.jpg), [paused return](p1k_burst/traditional_3d-kpairpausedreturn.jpg), sill opening, [moving river on return](p1k_burst/microvoxel-kpairreturn.jpg), recovery and guest departure. The owner accepted 26 commands and denied the guest pause as expected. It recorded zero invalid frames and zero peak debt. Each embedded game was also minimized for 3.2 seconds after opening the sill. Captures before and after, including capture and restore time, spanned steps 276–519 in [Microvoxel](p1k_burst/microvoxel-kstallresult.jpg) and 279–522 in [Traditional 3D](p1k_burst/traditional_3d-kstallmeshresult.jpg). Both showed further spread and cleared the field on recovery. The [unread mailbox test](P1k_Soak.md) measures a controlled reader stall separately.

## Reproduction

Windows 10 x64, Ryzen 7 7800X3D, LLVM-MinGW Clang 23.1.8, C++20 Release, seed 3701. Other development activity could affect timings. The original executable used the probe against the unmodified 35bc24d session code. The roster-only build preceded the water cache. The final executable uses protocol 3. Rebuild both ends together. A nonzero exit invalidates the run.

| TCP trace | Eight | Sixteen |
|---|---|---|
| Original | [CSV](p1k_burst/before8.csv) | [CSV](p1k_burst/before16.csv) |
| Roster only | [CSV](p1k_burst/roster8.csv) | [CSV](p1k_burst/roster16.csv) |
| Both | [CSV](p1k_burst/after8.csv) | [CSV](p1k_burst/after16.csv) |

```powershell
cmake --build build --target region_burst_bench shared_session_tests
.\build\shared_session_tests.exe
.\build\region_burst_bench.exe 8
.\build\region_burst_bench.exe 16
```
