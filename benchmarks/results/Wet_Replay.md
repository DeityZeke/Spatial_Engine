# Wet chamber · Survey replay

29 December 2026 · WATER-23 · [Playable experiment](Wet.md) · [Headless controls](Wet_CPU.md) · [World check](../../tests/wet_replay.cpp) · [Raw rows](wet/replay.csv)

**Reproducing the original record after WQ2.** Set `$env:SPATIAL_PRIOR_TERRAIN='1'` before starting either client for these SRV6 byte comparisons. Clear the variable for [the current survey](Eastern_Replay.md). Fresh SRV7 worlds wrap the earlier record with independent eastern ground and lake state.

## A save during transfer

In each 1920 × 1080 Vulkan client with a fresh **Terrain** survey, press **Page Down**, **P**, **F**, **X**, **N**, **F5**. Both clients saved exactly 1,036 bytes, identical to each other and to the headless survey after one tick. At that instant 0.259394686 L had entered the shaft. The rounded depth is already visible at the bottom of the section. Leave with **Home**, then load with **F9**. The paused wet view, wedge and balances return. Resume with **P**.

![Traditional 3D loaded on the first paused water tick](wet/mesh-replayK.jpg)

## Interrupted versus uninterrupted

The [test](../../tests/wet_replay.cpp) builds a resident reference and an interrupted history. It can also load the two live saves. After the first tick it compares the complete saved bytes before continuing. Each interruption publishes the latest drawing packet, leaves for the vista, retires the district and checks that material reads there give unknown. It advances the **resident hydraulic state** on the retained geometry while the terrain archive is immutable. It then saves remotely, restores, verifies the remote bytes and returns to the same survey position. Camera and tool are normalized equally in every history.

| After action and elapsed ticks | Total ticks | Room L | Shaft L | Gross return L | Displaced by edit L | Additional sand kg | Bytes |
|---|---:|---:|---:|---:|---:|---:|---:|
| Wedge, one tick | 1 | 4999.741 | 0.259 | 0 | 0 | 103.125 | 1036 |
| Continue 299 | 300 | 4928.976 | 71.024 | 0 | 0 | 103.125 | 1036 |
| Widen, 120 | 420 | 4806.812 | 193.188 | 0 | 0 | 206.250 | 1044 |
| Open lower, 240 | 660 | 4635.417 | 364.583 | 0 | 0 | 412.500 | 1052 |
| Restore lower, 120 | 780 | 4687.500 | 312.500 | 52.083 | 125 | 206.250 | 1044 |
| Restore upper incline, 180 | 960 | 4701.810 | 298.190 | 66.394 | 34.722 | 103.125 | 1036 |
| Seal, 120 | 1080 | 4701.810 | 298.190 | 66.394 | 7.726 | 0 | 1028 |

All seven full snapshots match byte for byte across all four histories. The remaining 4,000 L stay in the tank. The test independently reconstructs volumes from depth and cut cross sections, checks rock inventory against the initial dug room, and checks 9,000 kg and 677.16 MJ of sensible energy including the tank. It rejects a damaged save and checks the dry round trip after recovery. The [other closure trace](Wet_CPU.md#closing-a-wet-wall) prefills the shaft and therefore ends with different quantities.

## Other live owners

A separate regression starts the surface reach with 19,000 kg, cuts the channel, opens the wind experiment and saves a dry chamber in the existing SRV5 envelope. A control resumes that record. The second world adds the 5,000 kg charge, opens a wedge, pauses and restores SRV6 at tick 60. One paused update leaves the entire snapshot unchanged. After 120 ticks the chamber has transferred water. The reach and wind checkpoint bytes match their dry control independently. This checks isolation and persistence. Air pressure and surface water have no exchange path to the chamber.

## Format and scope

[SRV6](../../games/clearing/terrain.cpp) wraps an unchanged SRV5 district, a district checksum, a versioned 104-byte water record, pause and optional chamber controls and return camera. Save the three liquid masses and energies, both cumulative crossing counters, last displacement, ticks and source revisions. Restore the district first, validate the paired record, remeasure geometry, reject inconsistent totals or overfill and rebuild the process-local binding. Keep the inner record with its district. Equal revision numbers alone cannot identify a branch. The outer checksum detects corruption. It provides no authentication.

The settled shortcut is derived again on the next tick. Recovery returns the entire charge and ends this experiment. Dry saves retain their prior format. The test covers this district on this build. Streaming a liquid owner out of memory, unobserved edits to archived geometry and cross-platform bitwise equivalence remain open.

## Reproduce

Run from the project root with the configured Release build. This example uses a separate save directory for the two live sessions. Complete the key sequence above and exit each game before the next command.

```powershell
cmake --build build --target wet_replay_tests microvoxel traditional_3d
$env:SPATIAL_SAVE_DIR = Join-Path (Resolve-Path build) 'wetReview'
.\build\microvoxel.exe --terrain
.\build\traditional_3d.exe --terrain
.\build\wet_replay_tests.exe build/wetReview/Terrain/grid.srv build/wetReview/Terrain/mesh.srv
```

Without file arguments CTest runs both synthesized histories. The CSV records the two additional comparisons performed with locally captured saves.
