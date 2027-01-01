# Dry Fork across both saved clients

30 December 2026 · WQ3 · [Terrain controls](../../games/clearing/README.md#terrain) · [Section and flow tests](Fork_CPU.md) · [Replay test](../../tests/fork_replay.cpp) · [Measurements](fork/replay.csv)

**Closing the gate stopped transfer at the middle while the downstream half kept draining.** During the first ten seconds after closure, another 68.084 m³ reached the exit. The side collector then removed 165.789 m³ in ten seconds with the gate still closed. Each receipt came from the finite 1,200 m³ supply.

## Test sequence

Launch either fresh **Terrain** survey. Press **P** to pause, **Space** to visit the reach, **F** for the upper feed and **O** six times. A press of **O** advances all terrain sites by 300 ordinary simulation steps, including while paused. The elapsed time reported by **I** includes any idle ticks before the initial pause. Save at this point with **F5**.

The two 1,240-byte SRV8 captures had 49 and 52 initial idle ticks for Microvoxel and Traditional 3D respectively. The test reconstructs that initial quiet interval independently for each file. It compares the entire saved world with the resident reference at the initial pause and after each of five subsequent interventions. For each intervention the tested survey leaves Dry Fork, retires its station array, advances while absent, saves remotely, restarts and returns. The resident reference keeps the original terrain throughout. The paused control also receives a regular tick after each restart to check that it stays still.

| Elapsed since first feed | Controls after previous row | Supply m³ | In transit m³ | Exit m³ | Side m³ | Gate m³/s |
|---|---|---:|---:|---:|---:|---:|
| 30 s | Upper feed | 480 | 716.763 | 3.237 | 0 | +20.644 |
| 40 s | **X** close, **O** twice | 240 | 888.679 | 71.321 | 0 | 0 |
| 50 s | **V** open side, **O** twice | 0 | 874.804 | 159.408 | 165.789 | 0 |
| 70 s | **X V T** reopen main, close side, stop feed, **O** four times | 0 | 646.101 | 388.110 | 165.789 | +15.996 |
| 110 s | **K R** recover, feed from below, **O** eight times | 240 | 960 | 0 | 0 | −2.433 |
| 110.5 s | **K** recover, then 30 single steps | 1,200 | 0 | 0 | 0 | 0 |

All six comparisons passed for the synthetic history and each real save. The largest sampled residual was 4.66 × 10⁻¹⁰ kg for water mass and 2.29 × 10⁻⁵ J for sensible heat. These numbers cover the supply, channel and two collectors. Operating the gate changes the available hydraulic interface. The side branch represents a four-metre intake into a separate inventory. The panel and grate in the [shader](../../client/renderer/shaders/fork.glsl) mark these control conditions. They have no solid inventory or player collision. The collector has no modeled downstream channel. Recovery returns the water and removes its motion while keeping the switches as set.

## Projection and residency

The [host](../../game/terrain/uplands.cpp) retains the [owner](../../examples/dry_fork.hpp) and its measured sections when the local landscape is retired. Ordinary grades stay outside the bed plus a one-station margin. The turn of a camera cannot select the water clock, activate a feed or redirect a flow. Survey checkpoints preserve the liquid inventories, momenta, switches and clock. The [eastern lake record](Eastern_Replay.md) coexists inside the same versioned survey.

The renderer receives a control word and four words per row, 516 bytes at full publication. Changes upload the control only when needed and combine adjacent changed rows into spans. The first two words of each row contain its physical stage and signed speed. **C** shows the measured horizontal stage in a section. The other two words describe the visible ribbon. A flat stage for every row produced stepped edges and gaps on shallow slopes. For presentation, the host estimates mean depth along the low part of the sloping bed, clips partial wet lengths and joins the facing heights of adjacent wet rows. A closed main gate keeps the two heights separate. Empty rows remain dry. The shader clips the resulting sloping surface to the actual terrain and animates small ripples according to the direction of travel. Only the physical sections determine capacity, flux and stock.

The replay mirrors publication after changes and checks the stage, speed, dry flags and shared edge heights. The 15 eastern views and four Dry Fork views are exercised with camera clearance checks. Additional checks cover section return, grade protection, corrupted saves and equality of every station against fresh generation after a grade, an outlet edit and retirement in both landscape versions. The earlier 372-byte SRV7 client saves also passed the [WQ2 replay](../../tests/range_replay.cpp). Loading those saves retains the previous landscape and grade rights.

## Reproduce

Use a Release client build. The first run is self-contained. For the last command use the two saves produced by the paused 30-second sequence above. The recorded run used an isolated `SPATIAL_SAVE_DIR` pointing to `build/forkReview`. Leave `SPATIAL_WQ2_TERRAIN` and `SPATIAL_PRIOR_TERRAIN` unset when making new saves.

```powershell
cmake --build build-cpu --target fork_replay_tests
.\build-cpu\fork_replay_tests.exe
.\build-cpu\fork_replay_tests.exe build/forkReview/Terrain/grid.srv build/forkReview/Terrain/mesh.srv
```
