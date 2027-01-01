# Eastern Ranges · Grades, water and restart

29 December 2026 · WQ2 · LAND-17 and WATER-24 · [Play](Landscape.md) · [Test](../../tests/range_replay.cpp) · [Replay rows](east/replay.csv) · [Timing samples](east/lifecycle.csv)

To repeat the six-district survey on a newer build, set `SPATIAL_WQ2_TERRAIN=1` before starting a fresh client. The [current survey](Dry_Fork.md) uses SRV8.

## Matching two real saves

From each fresh 1920 × 1080 Terrain client, press **P**, **Tab**, **X**, **X**, **N**, **F5**. Both runs had 48 undisturbed ticks before the pause. The manual step moved 52.415 kg east. Each **372-byte** save includes the two excavations, 259,200 kg of recovered soil and the state after that step. Loading with **F9** after **Home** returned to the paused flight view.

| Traditional 3D before saving | After leaving and loading |
|---|---|
| ![A paused one-metre opening with a positive discharge](east/mesh-twoCuts.jpg) | ![The same lake levels, stock and cut count after loading](east/mesh-againR.jpg) |

The [check](../../tests/range_replay.cpp) synthesizes the exact flight and intervention sequence. It adjusts the initial idle ticks to the client clock. Automatic histories start at tick one. For each history the initial full save and six later full saves match the continuously resident control byte for byte. The test leaves the area, retires the station array, continues the hydraulic clock, saves remotely, restarts, returns and compares. The control runs the same physical steps with its terrain available throughout. The private placement seed, station dimensions and water geometry are also checked on reconstruction.

| Operation | Pass m | Current m³/s east | Cumulative east m³ | Cumulative west m³ | Displaced on repair m³ |
|---|---:|---:|---:|---:|---:|
| Two cuts and one step | 95 | 3.145 | 0.052 | 0 | 0 |
| Two more cuts, run 5 s | 94 | 16.773 | 87.001 | 0 | 0 |
| Add 2,000 m³ east, run 10 s | 94 | −9.323 | 87.001 | 115.669 | 0 |
| Restore one layer, run 2 s | 94.5 | −5.869 | 87.001 | 127.759 | 91.166 |
| Restore one layer, run 2 s | 95 | −2.907 | 87.001 | 133.658 | 88.907 |
| Restore one layer, run 2 s | 95.5 | −0.771 | 87.001 | 135.207 | 84.192 |
| Restore last layer, run 2 s | 96 | 0 | 87.001 | 135.207 | 73.944 |

The repaired pass leaves a net **48.206 m³** on the west side that crossed from the east. The pond retained 205.792806 m³. The remaining reserve held 53,986.790 m³. Each comparison includes the reserve in the 64,000,000 kg and 3.21024 × 10¹² J totals. See [independent geometry, opening and balance checks](Lakes_CPU.md) for the actual physical controls.

## Geometry and failure cases

- The [client adapter](../../game/terrain/uplands.cpp) uses the [same triangular ground](Landscape_CPU.md) for movement, picking, water support and the projection. The check decodes the packed heights independently at asymmetric interior samples on all 294,912 triangles. It queries material at the surface, 1 mm below and under the cover. It checks vertical rays along tile rows and columns and advances from each of the twelve poses for 600 steps. This tests the CPU packet and movement. It does not prove every rendered ray.
- One dry grade at the shared corner (1216, 1536) m changes six triangles and recovers 4 m³. The test verifies the fixed granite interface and sensible heat, combines this edit with a live lake cut, reloads, compares the entire projected packet and returns the dry stock. Each ordinary grade adds four bytes to the record, with limits of 256 unreversed strokes and 16 per station. A protected halo keeps them outside the hydraulic support. The wet tool has its own four-step count.
- SRV7 wraps the original SRV5 or SRV6 participants. A separate versioned eastern record stores the ordered grade addresses and the [112-byte lake record](Lakes_CPU.md). Controls include pause, the active eastern landmark and an optional 40-byte section return pose. Section save, load and exit restore the prior flight pose. A damaged envelope fails to load. A pre-eastern world round-trips without assigning it new terrain. A separate test adds the chamber, moving surface reach and dry wind site to a live eastern cut. Across 120 ticks with a paused restart at tick 60, all three earlier participant records match the control without the east.
- A retired chart returns unknown for material and refuses bed changes. Its last immutable measurements continue to drive the water. The [renderer](../../client/presentation/terrain_view.inl) retires the CPU stations beyond a 240 m margin after publication and the [host](../../game/terrain/terrain.cpp) prepares them within 80 m or on direct visit. The CPU publication buffer and its GPU counterpart remain available to shade distant ground. The test repeats retirement explicitly. A headless observer does not need to publish for water to advance.

## Admission and publication

Median of nine measured cycles after one warm-up, Release on the development machine. [Raw samples](east/lifecycle.csv). Timings include the complete operation in the test and, where applicable, packing and copying changed words to an allocated host mirror. They exclude Vulkan submission, disk and window setup. Tracked bytes count retained stations, lake data including curve capacities, publication vector capacity and grade entries. This excludes allocator overhead, map node links, the test mirror, other survey systems and renderer allocations.

| Operation | Median ms | Bytes copied | Tracked bytes afterwards |
|---|---:|---:|---:|
| Generate and qualify water | 49.106 | 0 | 616,764 |
| First packet | 1.658 | 593,944 | 1,210,708 |
| First cut and publication | 7.887 | 100 | 1,210,204 |
| 300 live steps with publication | 1.075 | 4,800 | 1,210,204 |
| Retire array | 0.021 | 0 | 617,304 |
| Next 300 steps with publication | 1.074 | 4,800 | 617,304 |
| Readmit unchanged ground | 39.755 | 0 | 1,210,204 |
| Serialize survey | 0.0068 | 0 | 1,210,204 |
| Reconstruct survey and copy fresh packet | 96.826 | 593,944 | 1,210,204 |

The packet has four dynamic words, 148,225 station words and 257 words reserved for the shared water edges. An ordinary stroke changes four bytes. The first divide stroke changes 21 stations and the four dynamic words. The host compares the bounded catchment rectangle to find changed spans. Unchanged water and ground send zero bytes. The two 300-step samples are consecutive intervals of the same run. They illustrate the cost with and without stations. The separate replay supplies the synchronized correctness comparison.

**Limit.** Saving is cheap. Synchronous readmission and restart both exceed one 60 Hz frame. A smaller unit of admission or background preparation deserves a comparison before extending this strategy across the map. Preserve immutable state until a complete successor is ready.

## Reproduce

Run in a configured Release client build. Supply the two real saves created above for the final command. The profile and replay write CSV to standard output.

```powershell
cmake --build build --target range_replay_tests
.\build\range_replay_tests.exe
.\build\range_replay_tests.exe --profile
.\build\range_replay_tests.exe build/rangeReview/Terrain/grid.srv build/rangeReview/Terrain/mesh.srv
```

For the recorded run both clients used an isolated `SPATIAL_SAVE_DIR` pointing to `build/rangeReview`. The generated rows are retained. The temporary player saves stay in the build directory.
