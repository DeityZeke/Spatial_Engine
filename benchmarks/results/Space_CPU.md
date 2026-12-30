# GEO2k · An elevated opening in Red Basin

29 December 2026 · [Test](../../tests/space_read.cpp) · [Benchmark](../space_read.cpp) · [Forward run](space/cpu.csv) · [Reverse run](space/cpu-reverse.csv) · [Survey updates](space/cpu-survey.csv) · [Excavation controls](Wedge_CPU.md)

**The first cut connects the chamber to the shaft. The lower half of the chamber still holds 4 m³ below the opening.** Both shapes give the same spill elevation. At 250 mm above the sill, the box has four times the submerged opening area of the wedge. These are geometric measurements. This experiment advances no air or water.

## Opening and enlarging the channel

The [fixture](../../examples/chamber.hpp) uses 79 accepted half-metre cuts to make a 2 × 2 × 2 m chamber and a narrow exterior shaft. A 500 mm wall separates them. The three query boxes share faces. The shaft measurement includes the space above the outcrop up to Y = 1 m and totals 2.640625 m³. The 8 m³ room floor is at Y = −9.5625 m. Both path probes are low, at Y = −9.375 m.

The first wall cut removes the upper half of a cube along a plane rising in +Z. The second takes the remaining half in the same bounds. Each stroke recovers 103.125 kg of sand at 1,650 kg/m³. The 62.5 L of clay at the base of the wall stays intact. Values in the table are cumulative from the sealed state.

| State | Components | Lowest pass, Y (m) | Full opening (m²) | Extra space (L) | Sand recovered (kg) | Checkpoint (B) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Sealed | 2 | None | 0 | 0 | 0 | 720 |
| Wedge | 1 | −8.5625 | 0.125 | 62.5 | 103.125 | 728 |
| Enlarged to box | 1 | −8.5625 | 0.25 | 125 | 206.25 | 736 |

To check the stage curve independently, clamp the depth above the sill to 0–0.5 m. At depth *d*, the wedge spans *d* metres along Z. Integrating that width gives *d²/2* m². The box has constant width and gives *d/2* m². Each channel is 0.5 m long, so half the numeric area gives its volume in cubic metres. The pass is the limiting elevation. Positive area appears only above it.

| Depth above sill (mm) | Wedge area (m²) | Box area (m²) |
| ---: | ---: | ---: |
| 0 | 0 | 0 |
| 125 | 0.0078125 | 0.0625 |
| 250 | 0.03125 | 0.125 |
| 375 | 0.0703125 | 0.1875 |
| 500 | 0.125 | 0.25 |

## Checks against accepted geometry

- Verify burial on the other five faces with slabs extending 7.8125 mm to either side. Check the intact chamber and wall against their full rock volumes before excavation. Across the three supports compare the loss per material with the owner's recovered inventory. Check both ends of the channel at 13 levels from 125 mm below to 625 mm above the sill. The inclined sand face has area √2/4 m² and normal (0, 1, −1)/√2 pointing into the opening.
- Reject a stale edit and a graph mixing old and new wall revisions. Capture the wedge, enlarge the live opening, then retire and readmit the captured chart twice. New requests during retirement return unavailable. Already returned parts still describe the wedge.
- Restore the enlarged checkpoint in reverse chart admission order. Undo to the wedge, then add a separate rectangular opening 750 mm lower. Together they expose 0.375 m². The pass drops to Y = −9.3125 m. Undo twice. The wedge and then the seal return with their respective inventories.
- A second buried pair of 500 mm cubes is **99.22% free by volume** across its joint bounds. The 7.8125 mm web still separates them. A single 7.8125 mm wedge through the web creates a 30.52 mm² opening. A box doubles it. Reading the whole support or splitting the two cavities and web into three gives the same connectivity and spill elevation.
- On the sloping outcrop, intersect a 500 mm wedge with an offset box. Check the loss of sandstone and shale against the transaction receipts. At 960 off-boundary points, exactly one returned piece owns each sample and agrees with the live point query.

## CPU cost

Median microseconds per call, with ranges across two run orders. The complete column times a fresh derivation, graph construction, a set of queries and temporary destruction together. The other columns time the phases separately. The query set includes one path, room and shaft capacities, capacities at the sill and through the channel, two wall materials and the opening area at each end at five levels.

| State | Derive three regions | Build graph | Query retained graph and parts | Complete |
| --- | ---: | ---: | ---: | ---: |
| Sealed | 654–670 | 117.8–118.3 | 11.7–12.1 | 829–834 |
| Wedge | 673–678 | 126.0–147.4 | 18.3–18.4 | 889–908 |
| Enlarged to box | 654–689 | 121.8–125.9 | 18.3–18.5 | 851–862 |

Rebuilding the convex parts dominated these reads. The wedge produced 130 free and 14 solid parts, 251 positive-area links and 31 rock contacts. The retained query column uses an already constructed graph. The live survey has a different cost because it rebuilds the links when the level changes.

A cheaper comparison samples only the centre plane of the known tool bounds and assumes a constant section through the wall. On the wedge, 16 × 16 midpoint probes took 7.60–7.65 µs and estimated 0.1328125 m² (+6.25%). At 64 × 64 they took 121.25–122.65 µs and estimated 0.126953125 m² (+1.5625%). All centres on the diagonal belong to the cut. Giving them a whole cell each biases the estimate. Both grids got the sealed and rectangular areas right. This shortcut provides no test of the rest of the path or the enclosure.

## Updating the survey

The [incremental run](space/cpu-survey.csv) times the same `ChamberSurvey::update` used for the readout. One warmup sequence precedes 13 recorded sequences. Each starts with a fresh observer and the sealed geometry. The observer keeps its parts between updates. The clock covers only the update call, including the graph rebuild. Each step checks the new region count, path connectivity, opening area, submerged area and room capacity against the fixture.

| Step | Regions measured again | Median µs | Range µs |
| --- | ---: | ---: | ---: |
| First reading, 125 mm above sill | 3 | 921.3 | 896.9–1,067.1 |
| Cut wedge | 1 | 293.9 | 277.9–324.6 |
| Raise level to 250 mm above sill | 0 | 188.1 | 177.5–230.8 |
| Enlarge to box | 1 | 264.5 | 257.2–328.6 |
| Undo box | 1 | 264.3 | 242.0–352.7 |
| Undo wedge | 1 | 229.1 | 219.7–352.5 |

An edit touching the chamber and shaft only at their faces leaves their interiors unchanged. Rebuilding the wall and joining all three supports recovers the new route. The [test](../../tests/space_read.cpp) also skips a wall edit before reporting an unrelated cut. The generation gap forces all three supports to refresh. Reporting just one remote undo at the next generation keeps all three. This reuse assumes a single live site and a correct change bound.

## Reproduction

Windows 10 Pro 19045, Ryzen 7 7800X3D, 32 GiB RAM, LLVM MinGW Clang 23.1.8 C++20 Release, one thread. From a configured engine build, run the following commands.

```powershell
cmake --build build-engine --target space_read_tests space_read_bench
ctest --test-dir build-engine -R '^space_read$' --output-on-failure
.\build-engine\space_read_bench.exe | Set-Content -Encoding ascii build-engine/space.csv
.\build-engine\space_read_bench.exe --reverse | Set-Content -Encoding ascii build-engine/space-reverse.csv
.\build-engine\space_read_bench.exe --survey | Set-Content -Encoding ascii build-engine/space-survey.csv
```

In the forward and reverse runs each row starts on a fresh site. Reverse changes row order only. Each timing uses a warmup and 13 batches, with one invocation for each build or complete measurement, eight for retained queries and two for point grids. Correctness checks are enabled, including the analytical checks inside timed query sets. Site creation, edits, saving, restoration, disk I/O and rendering are outside the timed work. A blank spill field means disconnected.
