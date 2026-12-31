# Dry Fork and the Eastern Ranges

30 December 2026 · WQ3 · [Play](../../games/clearing/README.md#terrain) · [Regional generation](Regional_CPU.md) · [Water model](Fork_CPU.md) · [World replay](Fork_Replay.md) · [Cave performance](Caves.md)

For this historical recipe set `SPATIAL_WQ3_TERRAIN=1` before launching. Fresh [WQ4 surveys](World.md) now send the branch into a finite bowl and floodplain.

![Looking upstream along Dry Fork during a release](fork/mesh-footFork.jpg)

**Close the gate while a pulse is travelling down the wash.** The downstream section continues to drain. Water backs up on the uphill side until the gate opens or the side intake draws it off. Both games use the sloping gravel bed from the eastern terrain. The survey measures storage and transport over 128 m, using 32 sections with their own levels and signed velocities.

## Reproduce the release

Start either Terrain launcher on a fresh survey. **P** pauses. **Space** visits the wash and cycles between the overview, source, gate and foot. **F** starts the upstream feed. **O** advances all terrain sites by five simulated seconds, even while paused. The images below show the same wash at successive pairs of steps.

| [Dry](fork/grid-canyonDry.jpg) | 10 s | 20 s | 30 s |
|---|---|---|---|
| ![Empty bed](fork/grid-canyonDry.jpg) | ![First 240 cubic metres](fork/grid-water10.jpg) | ![Flow advancing](fork/grid-water20.jpg) | ![First outlet receipts](fork/grid-transit.jpg) |

**F5** saves the moving water. At 30 s, 480 m³ remains in the supply, 716.763 m³ occupies the channel and 3.237 m³ has left the foot. **I** shows the depth and speed at the gate. **C** shows the measured section. Each section has a single stage across its width. The shaded surface joins adjacent stages along the reach, except across a closed gate. Foam follows the signed velocity and the simulation clock.

| [Source](fork/grid-headFork.jpg) | [Flow at the gate](fork/grid-runFork.jpg) | [Section](fork/grid-sectionFork.jpg) |
|---|---|---|
| ![Head](fork/grid-headFork.jpg) | ![Current](fork/grid-runFork.jpg) | ![Bed, water and banks](fork/grid-sectionFork.jpg) |

**C** returns. Advance to the gate with **Space**. Close the main gate with **X**, open the side intake with **V**, then press **O** four times. After reopening with **X**, advance another 15 seconds. The timber marks a closed face. The grate drains into a separate measured inventory. Move to the foot, recover everything with **K**, close the branch with **V** and use **R** to supply the lower end. After 40 s, water is travelling uphill across the gate. **F9** restores the original pulse.

| Gate and intake | Intake alone | [Recovered](fork/mesh-resetFork.jpg) | Lower feed |
|---|---|---|---|
| ![Closed with branch open](fork/mesh-stopFork.jpg) | ![Reopened gate](fork/mesh-spillFork.jpg) | ![Empty channel](fork/mesh-resetFork.jpg) | ![Water moving uphill](fork/mesh-reverseFork.jpg) |

The [replay test](Fork_Replay.md) varies those timings to isolate closure and diversion. A [second pair of saves](fork/final.csv) from the final walkthrough started at ticks 1,849 and 1,853. Both match the resident reference across all six phases. [Reloaded overview](fork/mesh-backFork.jpg). The path and external stores are selected for this trial. The solver has no lateral momentum, overbank flow or second channel for the diverted volume. The water site excludes ordinary grading.

## Three more districts

From **Page Up**, tap **,** three times. These views use the same triangular stations as movement and grading. [All 52 additions](Regional_CPU.md) change accepted elevation. The catalogue now records [43 of 132 IDs](../../docs/research/Formation_Coverage.md) with an inspectable shape. Only three IDs have active water evidence. Reed Hollow demonstrates low relief and clay cover on dry ground.

| Amber Sands | Reed Hollow | Kettle Vale |
|---|---|---|
| ![Sand crests below the bluff](fork/grid-amber.jpg) | ![Clay shelves and hummocks](fork/grid-marsh.jpg) | ![Streamlined hills under the ridge](fork/grid-kettle.jpg) |

The districts reuse the existing 1,536 m square. The surrounding 4 km square retains its prior providers. New saves use SRV8. For the [WQ2 six-district control](Landscape.md), set `SPATIAL_WQ2_TERRAIN=1` on a fresh survey. Old saves retain their original recipe. The earlier High Tarns feed and the new wash have separate inventories.

## Pacing

Windows Release, RTX 4070 Ti SUPER, 1920 × 1080, FIFO. [Microvoxel at cap 60](fork/fork-east-basin-pace-grid-fifo-60.csv) and [Traditional 3D at cap 120](fork/fork-east-basin-pace-mesh-fifo-120.csv). Each pair restarts at the same checkpoint, primes the renderer and advances 75 ticks per pass. All 32 passes retained the same eastern checksum as their matching scene in the other client. The two caps give different work per frame. Use the figures to assess these workloads, keeping both the client and cap in view.

| Scene | Grid loop FPS | Grid GPU ms | Grid p95 ms | Mesh loop FPS | Mesh GPU ms | Mesh p95 ms |
|---|---:|---:|---:|---:|---:|---:|
| Overview | 58.57 | 5.52 | 17.14 | 112.21 | 5.38 | 9.04 |
| Kettle | 58.88 | 5.99 | 17.62 | 115.92 | 5.71 | 9.21 |
| Hollow | 59.17 | 6.17 | 17.46 | 115.65 | 6.17 | 9.25 |
| Sands | 59.16 | 5.40 | 17.48 | 115.61 | 5.13 | 9.08 |
| Dry Fork | 59.10 | 3.98 | 17.33 | 115.49 | 3.07 | 9.21 |
| Moving pulse | 58.89 | 5.81 | 17.59 | 115.62 | 3.08 | 9.16 |
| Divert | 59.00 | 5.80 | 17.54 | 115.97 | 4.86 | 9.15 |
| Section | 58.94 | 0.23 | 17.58 | 115.37 | 0.19 | 9.17 |

Each cell averages two pass statistics. GPU is the primary pipeline. The p95 columns are complete loop intervals including pacing. The pulse consumed 0.031 and 0.015 ms of CPU simulation per frame respectively. Check the [CPU trials](Fork_CPU.md) for cost per fixed step. The manual pass included both cave sites, High Tarns and the wedge chamber in each game.

Run in a fresh PowerShell session from the repository root.

```powershell
$env:SPATIAL_RANGE_STUDY='1'
$env:SPATIAL_FORK_STUDY='1'
$env:SPATIAL_STARTUP='1'
$env:SPATIAL_FPS='60'
.\build\microvoxel.exe --basin-study
$env:SPATIAL_FPS='120'
.\build\traditional_3d.exe --basin-study
```
