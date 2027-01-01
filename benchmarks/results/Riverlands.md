# Riverlands · 31 December 2026

New Terrain surveys in both games start looking north across a lake. The same regional plan shapes the ground, places vegetation and draws the first atlas page. It keeps the northern high country, wooded west, dry east and southern lake in familiar positions across seeds. The bends, local shorelines, stand boundaries and relief vary.

![Riverlands viewed in Terrain, with labelled districts and a gold position marker](riverlands/atlas.jpg)

Press **Backtick** to open the atlas. Click a location in the overview for an aerial view. **Tab** cycles through the other seven layers. **Esc** returns to the world. The named districts describe the regional plan. Use the habitat and rock layers for finer local information.

| **L** · Southern lake | **R** · Main river |
| --- | --- |
| ![Inlet and outlet of the lake](riverlands/lake.jpg) | ![Valley and river bend](riverlands/R.jpg) |
| **A** · Alpine overlook | **B** · Badlands |
| ![Alpine peaks and forest margin](riverlands/A.jpg) | ![Eroded dry uplands](riverlands/B.jpg) |
| **O** · Old-growth forest | **W** · Marsh |
| ![Redwood stand](riverlands/O.jpg) | ![Shallow pools and willows](riverlands/W.jpg) |

## What the map represents

- [One seed plan](../../game/generation/riverlands.hpp) defines a descending river, four tributaries, the lake and western marsh pools. [Geology](../../game/generation/riverlands.cpp) shapes the ground. The [eastern sheet](../../examples/landscape.cpp) blends toward that surface at its edges. Protected landforms and measured water sites retain local relief. Compare the [relief layer](riverlands/layer1.jpg) with the chart above.
- The regional water shader intersects the surface at the reference stage, falling 2 cm per metre toward the south until it reaches 6 m at Z = 1200 m. The lake and outlet share that level. The visible shore uses the four-metre survey mask and terrain intersections. There is **no regional water inventory or simulated discharge** yet. Crown Spill, Reed Hollow, High Tarns and Dry Fork retain their own local experiments.
- [Seeded stands](../../game/vegetation/forest.cpp) reuse the sculpted tree library. A 250 × 250 directory indexes overlapping instances in 16 m tiles. The packet sizes below include that directory, references, trees and ground details, excluding the shared model library. Beyond the eastern sheet the renderer uses each fitted root height. Tree support, harvesting, material persistence and wind shelter remain open.
- GEO recipe 4 opts in to Riverlands. Existing saves retain their recipe, eastern profile and seed. **F9** loads the previous survey. **F5** writes the current survey to the same client slot. To create a fresh survey with the previous WQ7 terrain, set `SPATIAL_RELIEF=wild` before launching.

## Checks

| Regional seed | Trees excluding ground detail | Published stand bytes |
| ---: | ---: | ---: |
| 3701 | 34,810 | 3,781,328 |
| 1 | 35,104 | 3,637,624 |
| 7793 | 34,207 | 3,677,900 |
| 9187 | 35,490 | 3,815,084 |

[riverlands_tests](../../tests/riverlands.cpp) sampled 3,330 main-stem positions and 2,001 positions on each tributary per seed against the accepted ground. It checked the lake core, a marsh pool, the western edge of the eastern sheet, label anchors, preserved sites, tree directory membership and identical regenerated stand bytes after reload. [territories_tests](../../tests/territories.cpp) exercised the gallery route and rejected the next unknown recipe. These are sampled checks for four seeds.

Both clients ran in their own windows on seed 3701. The route used pause, HUD visibility, Backtick, eight Tab presses, six regional jumps, click travel, Reed Hollow, save and restore. Each loaded a copy of its WQ7 Crown Spill survey with 240 m³ released and opened the original Wild map. The two previous archives also round-tripped byte for byte. For that extra check pass the paths of the two WQ7 archives to `riverlands_tests`. The pictures are reduced Microvoxel frame captures. The paused overview matched across clients at 1920 × 1080.

## Cost of the wider scene

Windows Release, RTX 4070 Ti SUPER, 1920 × 1080, seed 3701. Run each client with `--terrain-study` and `SPATIAL_RELIEF=riverlands`, then repeat with `SPATIAL_RELIEF=wild`. The table uses the second comparison, with both standard client executables and the other game session closed. Startup timings are log readings in milliseconds. GPU and submit-through-retire columns use median / 95th percentile in milliseconds over the 241 `flight` frames in each linked 388-row trace. The route follows the same horizontal path relative to the generated ground. Its heights, tree coverage and visible scene change with the layout. Atlas screenshots happen after the timed route.

| Client and layout | Eastern preparation | Relief build | GPU | Submit through retire |
| --- | ---: | ---: | ---: | ---: |
| [Microvoxel Wild](riverlands/grid-wild.csv) | 113 | 469 | 6.53 / 8.69 | 7.28 / 9.69 |
| [Microvoxel Riverlands](riverlands/grid-riverlands.csv) | 240 | 903 | 18.37 / 20.93 | 19.19 / 22.06 |
| [Traditional Wild](riverlands/mesh-wild.csv) | 101 | 481 | 6.52 / 8.04 | 7.22 / 8.89 |
| [Traditional Riverlands](riverlands/mesh-riverlands.csv) | 247 | 899 | 18.43 / 21.12 | 19.22 / 22.48 |

Median GPU cost rose about 2.8× on this flight and exceeds the 16.67 ms budget for 60 Hz. The far terrain atlas still occupies 8,016,008 bytes. The wider scene uses the existing device allocation reported by this test (91,106,032 bytes). The traces include timing for this route only. They do not isolate the cost of forest traversal, water shading and changed relief. Profile these separately before choosing a rendering optimization.
