# Signed faces and cross-boundary terrain picks

[Replay](../../tests/seam_replay.cpp) · [Terrain](../../games/clearing/terrain.cpp) · [Before](wq7/pick-before.csv) · [After](wq7/pick-after.csv)

WQ7 · Run `seam_replay_tests` alone for the fresh 2,060-byte fixture. Pass the two [Crown saves](WQ7_Replay.md) as additional arguments to repeat the same test on both 29,520-byte client records. All three passed.

## SP-01

The replay looks down each side of the x = 0 face at z = 188 m, removing intact cubic metres to a common depth and restoring them in reverse. At each step check ±1 tick, ±1 µm and the face itself against the signed engine index, two half-open boxes and actual terrain material. Both reloads must return byte-identical saves. The left cell ends just before zero. Exactly zero remains in the right cell even when both sides are empty. The stock returns to zero. This tests one shared face and whole-metre edits.

## SP-14

A cast from the unit grid stopped on reaching the regional sheet. A cast leaving the sheet could also miss an occupied metre. The fix asks the triangle owner once along the ray, keeps precise distances and continues in the unit grid after leaving a clear sheet. Unavailable coverage ends discovery. Digging across providers is refused. Step onto the corresponding ground to edit it.

Both directions at x = 320 and 1,856 m pass at z = 439.5 m, including the exclusive upper edge. Each cast checks the direct and cached paths against 1/256 m occupancy probes bisected 32 times to within 0.1 µm. The tests repeat after admission, an edit at the seam, alias eviction by 256 m, a save and reload, and return of the rock. Attempts to dig from the opposite owner preserve the save. The occupancy reference assumes one crossing in the final probe interval. This comparison covers local picks within 14 m.

## Existing workloads

The same `sx_pick_bench` batches on this desktop produced identical hit counts and checksums. Selected medians in nanoseconds per ray with reuse enabled follow. These single runs during development can include contention.

| Query | Before | After |
|---|---:|---:|
| Ore, cold | 1,440.94 | 1,442.19 |
| Ore, resident | 143.09 | 141.33 |
| Ore, dirty | 1,174.61 | 1,191.94 |
| After cut, resident | 143.16 | 142.33 |
| Gallery, resident | 319.73 | 321.12 |
| Shaped, resident | 7,209.03 | 7,291.16 |

These timings characterize ordinary casts. The benchmark does not time the newly successful boundary hits separately.
