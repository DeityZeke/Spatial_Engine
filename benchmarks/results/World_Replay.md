# A limestone cut during a distant diversion

30 December 2026 · WQ4 · [Fixture](../../tests/world_replay.cpp) · [Raw observations](world/replay.csv) · [Related live save check](Delta_Replay.md)

Start a 1,200 m³ pulse with the main gate closed and branch open. Retire the eastern working sheet after 30 s. Prepare all nine western views. The saved geology must remain byte-identical before and after each observation. At the shaft, compare the packed visibility threshold to a search for the highest solid in each column with air at eye height in a 50 × 50 m window. Dig one cubic metre from the floor and require the local projection to refresh.

| Seed | Open above | Under cover | Limestone in stock | Survey bytes |
|---|---:|---:|---:|---:|
| 3701 | 203 | 1,828 | 2,600 kg | 1,704 |
| 7793 | 207 | 1,609 | 2,600 kg | 1,704 |
| 9187 | 204 | 1,763 | 2,600 kg | 1,704 |

Reload, publish the same record again, and require identical bytes. Readmit the eastern sheet only on the restored side. Run both histories for another 45 s and compare full records. All three pairs matched, with about 235,421 kg in the branch and its two destinations combined. Return the limestone on the restored side and require empty stock and zero remaining excavations. Run `world_replay_tests` to print the rows. This headless client fixture covers simultaneous state, camera observations, residency and restart. The upper bound of the local visibility projection is conservative if the original surface extends above the working window.

[Separate traversal checks](Territories_CPU.md) qualify the dry passage. [Hand-operated clients](World.md) also switched survey seeds on load, resumed moving water and reopened earlier worlds. Wind, flow inside the cave and a direct hydraulic link to the western trough remain outside this experiment.
