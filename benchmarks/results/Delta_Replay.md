# Connected Dry Fork across both saved clients

30 December 2026 · WQ4 · [Terrain controls](../../games/clearing/README.md#terrain) · [Flow experiments](Delta_CPU.md) · [Replay test](../../tests/delta_replay.cpp) · [Measurements](delta/replay.csv)

**The branch can flow back out of its destination.** Two seconds after moving the full supply into the receiving bowl, the measured inlet carried 3.147 m³/s back toward the junction while 2.089 m³/s crossed the bank toward the floodplain. The branch already held 6.973 m³. None of this water had reached the main channel yet.

## Test sequence

Start a fresh **Terrain** survey. Press **P** to pause, **Space** for Dry Fork, **X** to close the main gate, **V** to open the east branch and **F** to release upstream. Press **O** six times for 30 seconds of ordinary fixed steps, then **F5**. The 1,668-byte SRV9 captures from Microvoxel and Traditional 3D included 52 and 46 quiet ticks respectively before the release.

The [test](../../tests/delta_replay.cpp) loads each capture and independently recreates its initial delay and release in a fresh world. A third run starts from an in-memory restart. The first row is the saved starting point. The following seven interventions run headlessly. Between observations, the tested world retires the eastern stations, advances with the observer in the west, saves there, restarts, checks pause and returns. The resident comparison keeps the original stations. Each pair of complete checkpoints matched byte for byte at all eight observations. Both use the same hydraulic model, so this tests residency and save continuity. The [section tests](Delta_CPU.md) examine the hydraulic assumptions separately.

| Seconds since release | Action and elapsed time | Main m³ | Branch m³ | Bowl m³ | Floodplain m³ | Into bowl m³/s | Over bank m³/s |
|---:|---|---:|---:|---:|---:|---:|---:|
| 30 | Save after release | 705.569 | 14.430 | 0.001 | 0 | +0.001 | 0 |
| 70 | Wait 40 s | 986.184 | 124.276 | 89.540 | 0 | +5.178 | 0 |
| 125 | Wait 55 s | 780.901 | 91.335 | 327.764 | 0.000215 | +3.796 | +0.000171 |
| 150 | **B** lower crest, 25 s | 705.767 | 81.000 | 406.917 | 6.316 | +3.108 | +0.327 |
| 160 | **B** restore, 10 s | 676.505 | 79.813 | 437.183 | 6.499 | +3.003 | +0.025 |
| 162 | **K U U** recover and fill bowl, 2 s | 0 | 6.973 | 1188.794 | 4.233 | −3.147 | +2.089 |
| 162.5 | **Y** withdraw from plain, 0.5 s | 0 | 8.514 | 1186.212 | 1.041 | −3.023 | +2.076 |
| 163 | **K** recover, 0.5 s | 0 | 0 | 0 | 0 | 0 | 0 |

The main exit stayed empty. The 1,200 m³ supply still held 480 m³ at 30 seconds. The **Y** intervention returned 4.233 m³ to supply, then the bowl replenished part of the floodplain. Each **U** transfers up to 600 m³ of available supply. **Y** returns up to 200 m³ of floodplain water. **K** returns all liquid and clears its motion. These are finite transfers for experimentation. The largest sampled residuals over the supply, all sections, both pools and exit were 1.40 × 10⁻⁹ kg and 8.40 × 10⁻⁵ J of sensible heat, rounded upward. The check sums individual stocks once, excluding the derived total of the side route.

## Geometry and display

- **B** changes one shared soil station. Its six incident triangles each cover 8 m². Lowering one vertex by 0.5 m removes 8 m³ across the six triangles. The test checks parcel mass and energy, ray hits, point material, published heights, reconstruction after retirement and exact dry restoration. Restoring under the eye or a beacon fails without a state or publication change. Ordinary grading cannot overwrite this reach. Seed 4617 also exercises the eight camera positions, terrain following, section return, restart and a rejected version mismatch.
- The [host](../../game/terrain/uplands.cpp) adds 292 bytes for a header and 18 records of four words each to the [WQ3 publication](Fork_Replay.md). Lowering or restoring the dry bank emitted only eight bytes each, for the changed station and header. During remote advances the test bounds the incremental payload by the two hydraulic spans and compares the resulting mirror with a complete rebuild. These are host payload sizes. They exclude upload alignment, driver traffic and frame costs.
- The [shader](../../client/renderer/shaders/fork.glsl) clips the branch and both pool surfaces against the same triangular terrain. The main ribbon yields the two overlapping rows to the branch at x = 876 m. For display, neighboring wet branch sections meet at averaged heights. **C** shows physical stages. Pool ripples near openings use signed flux as a visual cue. The pools have no solved velocity field. The wood panels indicate control conditions and have no solid inventory or collision.
- The earlier SRV7 and SRV8 pairs also passed their [range](../../tests/range_replay.cpp) and [fork](../../tests/fork_replay.cpp) replays. Their original terrain and control policies remain available.

## Reproduce

Use a configured Release build. The first replay needs no files. For the second, capture the paused sequence above in each client with `SPATIAL_SAVE_DIR` pointing at `build/deltaCheck` and the prior terrain switches unset.

```powershell
cmake --build build-cpu --target delta_replay_tests
.\build-cpu\delta_replay_tests.exe
.\build-cpu\delta_replay_tests.exe build/deltaCheck/Terrain/grid.srv build/deltaCheck/Terrain/mesh.srv
```
