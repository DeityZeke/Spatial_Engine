# Reed Hollow restart and live checks

30 December 2026 · [WQ5 results](Watershed.md) · [Host test](../../tests/watershed_replay.cpp) · [Numerical controls](../../tests/watershed.cpp)

Both Vulkan clients ran a fresh seed 3701 survey. Pause with **P**, press **J F**, then **O** eight times and **F5**. This captures an open spring at 960 seconds with 1,776 m³ in reserve. Run `watershed_replay_tests.exe` with the two paths to Terrain's grid.srv and mesh.srv in that order. Without arguments CTest creates the equivalent state internally.

The test aligns the few dry startup ticks that elapse before each client pauses using the existing Dry Fork clock. Each whole save round-trips byte for byte. Compare the spring state with the headless control, excavate while wet and check the 80 m³ receipt. Repeated excavation and obstructed repair must leave the state unchanged. Publish one copy, visit the skylight, retire its eastern station cache and continue for 7,203 ticks. Restart between sweeps, return east, replace the soil, then advance 7,200 more ticks. Compare the entire eastern checkpoint through these steps with the resident control.

| Source | Save bytes | Final reserve m³ | Eastern checkpoint comparisons |
|---|---:|---:|---|
| Internal | 4,512 | 1,620 | Match |
| Microvoxel | 4,512 | 1,620 | Match |
| Traditional 3D | 4,512 | 1,620 | Match |

SRVA pairs GEO1 recipe 3 with the same regional seed and the regular grading journal. Replay regenerates the bed before reading the water. It checks the source, bed checksum, ordered wet IDs, positive inventories, capacity, total mass, heat and record checksum. The save omits derived stages, flood paths, atlas images, terrain buffers and camera-dependent caches. Sheet retirement keeps the hydraulic patch and CPU publication alive. It does not demonstrate unloading an active liquid solver.

In both clients the visual run also compared the original and cut catchments at 1,440 s, opened the six atlas layers, returned wet soil, reloaded the earlier save, toured the west and ran the earlier fork controls. Loading SRV9 from the sixth map selection returned to the three-layer map and running Dry Fork history. Traditional 3D also visited 7793 and 9187 and returned to 3701 via F9.

Release CTest passed 103 engine-only, 135 CPU and 135 Vulkan-build entries. These include repeated tests across configurations.
