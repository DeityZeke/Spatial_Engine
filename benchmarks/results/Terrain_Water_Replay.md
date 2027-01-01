# Replaying a wet terrain edit

WATER-17 · I2a on the 1fdb5b5 baseline · 28 December 2026

[World experiment and gallery](Terrain_Water.md) · [300 observed frames](2026-12-28-terrain-water-tour.csv) · [Client driver](../../client/diagnostics/terrain_study.inl) · [Simulation checks](../../tests/terrain_water.cpp) · [Host checks](../../tests/terrain_view.cpp)

## Verification boundary

Test whether a finite release, replacement and restart produce identical GEO1 and WTR1 bytes at the same physical tick under a different camera schedule. Compare a continuous, unrendered owner with one that renders, saves in flight, changes the terrain, reconstructs the saved state, leaves the site and returns. This checks causal independence and restart determinism with a common solver. It cannot independently validate the solver's discharge curve. Separate checks reconstruct mass from geometry, free surface heights and falling volume, compare the initial capacity to the dry terrace and check the first transfer against the hydraulic law.

Run `build\microvoxel.exe --terrain-water-study` and `build\traditional_3d.exe --terrain-water-study` from a Vulkan Release build. Each generates its own `water.csv` and six PPMs in the build tree under `water-grid` or `water-mesh`. The combined CSV prepends the client. A failed byte comparison interrupts the run. The printed checksum allows matching observations across clients.

1. Fill and cut the lip at tick 0. Both owners advance at 60 Hz. Only the observed one requests graphics. Visit the drop at tick 240.
2. Pause and turn on the ledger at tick 360. Encode the combined survey, replace the soil, reconstruct the saved survey and require an identical re-encoding. Water remains airborne. Unpause.
3. Go to the high valley view at tick 420 and return at 540. Replace the soil in both histories at 600. Compare through tick 720. A separate photograph shows the deepened landing at 25 s in another trial.

| Result | Microvoxel | Traditional 3D |
|---|---:|---:|
| Ticks between measured draws | 4 | 6 |
| Matched observed and continuous frames | 180 / 180 | 120 / 120 |
| GPU compute p99 / max ms | 1.400 / 1.400 | 0.999 / 1.000 |
| Total measured upload B | 5,036,032 | 4,472,832 |
| GPU compute p50 / p95 ms | 0.883 / 1.000 | 0.883 / 0.999 |
| Draw through retirement p50 / p95 ms | 6.616 / 20.438 | 6.454 / 20.797 |
| Draw through retirement p99 / max ms | 28.057 / 41.291 | 34.682 / 38.751 |
| Reported renderer allocation B | 35,396,160 | 35,396,160 |

All 60 common observation ticks had equal water checksums. The driver compares full state bytes within each process, excluding observer pose and render caches. Windows x64 Release, RTX 4070 Ti SUPER, Vulkan FIFO at 1920 × 1080. The timing run includes view changes and synchronization. A second run after the neighbouring landing fix and a label change reproduced all 300 tick, view, water checksum and upload records. The gallery uses the updated labels. It excludes simulation and separate capture draws. Upload sums include terrain paging. These numbers cannot predict sustained frame rate.

| Microvoxel at restart | Traditional 3D at restart |
|---|---|
| ![Grid client with balance visible](water-site/resumed.jpg) | ![Mesh client with balance visible](water-site/mesh-resume.jpg) |

## Failure and manual checks

- The engine test reconstructs an independent geology owner from its checkpoint with no retained journal, reloads a release with pending landings and compares another 900 ticks. It rejects stale edits, duplicate transfers, missing support, an incomplete site, blocked return into an incoming landing and damaged data. It also checks the alternative outlet and full recovery. In a separate deep excavation, returning an adjacent block can lift the neighbouring water into a drop. An earlier build left the drop suspended below the surface until the next tick, invalidating an immediate restart. The edit now settles those arrivals before publication. The test saves at that instant and compares the next 60 ticks.
- The survey test starts with a dry SRV1 and a deeper landing. It saves 240 steps after opening and rejects truncation, resealed inner damage and two separately valid owners at different revisions. An injected failure after flushing the temporary file leaves the previous wet slot readable. A single step while paused advances the state. After equalising ticks the test varies residency and checks another 660 advances, including a byte-identical combined checkpoint at the same viewpoint.
- Both regular Terrain windows were opened, driven with keyboard input and inspected. The first playthrough exposed a reload that inherited the dry bed's sleep flag. Water appeared at the saved level but stopped draining. Reload now re-evaluates rest. Repeating the fill, cut, downstream inspection, pause, save, close, load, return and recovery sequence showed continuing discharge in both clients. The scripted captures were also inspected in both games.

A dirty water view uploads 352 records of 32 bytes each. The nearby shaded view uses exact metre beds, water levels and signed fluxes. Glints and ripples are cosmetic. Falling curtains summarize the extent of accepted batches and cannot locate an individual droplet. Sections, diagnostic modes and distant views can omit liquid. Changing view does not suspend a running patch. Explicit pause and host suspension remain separate. This checks eviction of presentation pages and restart of the complete site. It leaves independent simulation-region unload, asynchronous delivery and cross-platform replay open.
