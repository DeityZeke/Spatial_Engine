# Gully excavation during a shared world workload

[Combined replay](../../tests/combined_replay.cpp) · [Input archives](WQ7_Replay.md) · [48 measured runs](wq7/combined.csv) · [Independent receiver test](Observer_Replay.md)

**One roof edit made a distant, unchanged gallery rediscover 1,462,272 cells.** This was visible as a single slow tick even with no readers. At the same observer settings, checking the actual edited cells reduced the median peak from 45.13 to 11.58 ms. The slower part of the remaining frame is still worth investigating. The test changes several things together and cannot assign that entire cost to one operation.

## Exercise

Both saved clients start with Crown flowing across the raised pass. The driver starts a gallery tracer, cuts the limestone sill and releases 19,000 kg over the three terraces. A separate gully airflow field drives the individual panels of a rotor at the outdoor mark. A 20-lot village starts with four fires. Sixteen observers request the wet surface every six ticks.

The 180 steps include closing the gallery mouth, removing a gully roof cell and switching rain on at tick 60. Reverse the gully and village wind and reopen the mouth at tick 120. The active shaft delivers 0.02051 J. The village and wheel remain trial participants. No mechanical parts or village lots are added to the saved landscape. The rotor samples airflow without injecting a reciprocal drag force.

For each start the direct and shared runs must produce identical observer rows, shaft receipts and serialized village and terrain results. Suppressing all readers must preserve the physical result. The final check reconstructs a cold gallery from the edited geometry, then compares its next 60 steps with the existing response. [Gallery tests](../../tests/gallery_air.cpp) reject changed active support, an incompatible branch and stale geometry.

## CPU results

Windows Release on the development host. Each binary ran three times on each client archive, alternating binaries. Each column reports the median across those six runs. A peak is the maximum of 180 complete host ticks, including interventions. Timings exclude initialization, raster, validation reads, serialization and network traffic.

| Atmosphere and reader preparation | Mean before, ms | Mean after, ms | P95 before → after, ms | Peak before → after, ms |
|---|---:|---:|---:|---:|
| Exhaustive, direct | 0.641 | 0.464 | 0.949 → 0.958 | 44.21 → 11.70 |
| Shared air, direct | 0.604 | 0.418 | 0.910 → 0.915 | 45.50 → 11.70 |
| Shared air, shared selections | 0.628 | 0.408 | 0.864 → 0.858 | 45.13 → 11.58 |
| Shared air, no observers | 0.520 | 0.356 | 0.516 → 0.538 | 44.15 → 11.21 |

The edit improved the worst tick. P95 barely moved and rose slightly for three configurations. Sharing reduced prepared plans from 480 to 30 and projected records from 199,552 to 12,472. Its mean benefit over direct publication was small and changed sign across tests. Keep the direct control.

Run `combined_replay_tests` without arguments for a generated case. For the timing route pass the grid save first and the mesh save second. The comparison predates the additional untimed cold rebuild assertion. This is a three-second CPU workload on a shared machine. Persistent machines, forest editing, renderer input and bandwidth costs are separate questions.
