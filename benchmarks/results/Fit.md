# GEO2e · Fitting two fractures into Red Basin

29 December 2026 · [Play Terrain](../../games/clearing/README.md#terrain) · [Placement](../../examples/red_basin.hpp) · [Geometry contract](../../docs/Spatial_Information_and_Representation.md) · [Separate Geography mesa experiment](Mesa.md)

The repeated teeth along the east mesa were largely caused by triangles crossing the two sides of each fracture. Following the centre and both shoulders with **existing vertices and selected triangle edges** reduced the largest sampled height error on the main floor from **2.130 m to 0.045 m**. Moving vertices alone made that worst case worse.

| Previous survey, recipe 2 | Fresh survey, recipe 3 |
| --- | --- |
| ![Looking up the stepped fracture](fit/oldEast.jpg) | ![Looking up the fitted fracture](fit/eastUp.jpg) |
| ![Alternating wedges on both lips](fit/oldReturn.jpg) | ![Continuous lips looking back down](fit/eastDown.jpg) |
| ![Two broken lines in the old plateau](fit/oldPlateau.jpg) | ![Both breaks from above after fitting](fit/eastAerial.jpg) |

Matched Microvoxel Terrain captures, same shader and viewpoints. Both clients produced identical full-resolution images for these three fitted poses. The side terraces still show some teeth.

## Walk and edit

Open **Terrain.cmd** in either game and start fresh. **End** cycles through the two directions, the west lip and the overview. Try **G** and walk from the first view. At the third pose press **I** and **X** to cut limestone. **F5** replaces the game's one Terrain save. **F9** reloads the survey, **C** shows a section and **R** restores the cut when unobstructed. **M** shows the facets. The normal tour and the Geography lab remain separate.

| Microvoxel | Traditional 3D |
| --- | --- |
| ![West lip after excavating limestone](fit/eastStock.jpg) | ![Saved cut reloaded at the lip](fit/meshLoaded.jpg) |
| ![Section through the beds](fit/eastSlice.jpg) | ![Restored terrain and empty stock](fit/meshRestore.jpg) |
| ![Walking along the bottom](fit/eastWalk.jpg) | [Playing and saving a survey](../../games/clearing/README.md#terrain) |

Recipe 3 yielded **0.32191 m³, 835.7 kg** in A and no change in B. The lower wash, sealed gallery and opened gallery matched earlier full-size captures byte for byte in both clients. The [earlier save reloaded in Microvoxel](fit/v2resumed.jpg) still gives 0.3125 m³ at the lip. SRV5 preserves each original recipe and its excavations. The fitted surface changes A's initial retained volume by +2.538 m³. Replaying an old cut against this shape would change its inventory, so earlier surveys keep their original geometry.

## Geometry and controls

The [east mesa recipe](../../examples/red_basin.hpp) moves X positions by up to half a metre on 38 Z rows spaced 0.5 m apart. It stores 26 positions per row with a diagonal selector. Coordinates are local to the district centred at (−96, 672) m. Positions from X 18 to 43 m and Z −33 to −14.5 m can move. The surrounding fixed lines at X 17.5 and 44 m and Z −33.5 and −14 m join the regular survey. Each shoulder has its own nearest station. The deeper break takes precedence where the lines converge. End weights taper to the original grid.

These remain procedurally authored triangular prisms. The [provider](../../game/terrain/strata.cpp) and [renderer](../../client/renderer/shaders/chart.glsl) use the same vertices and splits for surface contact, sectioning and excavation. Each row must stay ordered. This experiment supports one patch per chart, with movement along X only. It adds no cells and has no independent visual overlay.

[Height measurements](fit/tracks.csv) from [fit_bench](../fit.cpp) compare reconstructed ground with the original author function evaluated directly at each point. The main track uses 417 points at 1/32 m Z intervals from −32 to −19 m, with shoulders ±1.94 m away in X. The branch uses 353 points from −26.5 to −15.5 m, with shoulders ±2.61 m away. All columns below give maximum absolute vertical error in metres.

| Track | Original | Diagonals only | Positions only | Both |
| --- | ---: | ---: | ---: | ---: |
| Main west | 1.082 | 0.708 | 1.415 | 0.116 |
| Main floor | 2.130 | 1.399 | 2.724 | 0.045 |
| Main east | 1.276 | 0.945 | 1.845 | 0.128 |
| Branch west | 0.372 | 0.335 | 0.448 | 0.002 |
| Branch floor | 0.751 | 0.543 | 0.966 | 0.148 |
| Branch east | 1.708 | 1.148 | 2.126 | 0.070 |

On the main floor the mean signed error fell from +1.241 m to −0.00032 m. The sum of absolute changes in that error fell from 43.399 m to 0.257 m along the 13 m track. These quantities distinguish a smooth bias from a jagged edge.

A wider sweep of 138,993 points at 1/16 m spacing across [17, 44] × [−34, −14] m gave RMS error of 0.354 → 0.295 m and peak error of 2.124 → 1.927 m. Outside both bands (over 3 m from the main line and 4 m from the branch), RMS error increased slightly from 0.334965 to 0.335122 m across 72,485 points. The maximum there stayed at 1.926 m. This is a local improvement. The [Geography tower](Mesa.md) shows a second mechanism where a single triangle bridges the intersection of two slopes.

## Query, boundary and replay checks

- [Station tests](../../tests/stations.cpp) check synthetic skewed, reversed and mixed triangles against exhaustive contacts, including oblique rays, shared edges, inclined beds, connected space, invalid layouts and edits.
- [Basin tests](../../tests/basin_quality.cpp) check the fitted lines, outer join, old signatures and unchanged neighbour. [Survey tests](../../tests/terrain_view.cpp) cover stock by bed, blocked undo, retirement, reload, undo and partial publication across the three recipes.
- [Vulkan first hits](fit/hits.csv) compare the [shipping chart traversal](../fit_hits.comp) with double-precision CPU hits for the same float inputs. Each recipe ran 10,000 vertical and 20,000 opposing oblique downward rays, before and after a cut. Across **120,000 rays** there were zero misses and zero differences above 1 mm. Maximum difference was below 0.092 mm. This covers the sampled patch and nearby joins. Grazing angles and arbitrary warps remain outside this comparison.
- Release suites passed in Vulkan (106/106), CPU clearing (106/106) and engine-only (83/83) configurations. Both games were opened and played with terrain following, excavation, saving, reloading, sections, undo and the gallery breach.

## Cost

Windows Release, LLVM MinGW, Ryzen 7 7800X3D, RTX 4070 Ti SUPER. [CPU measurements](fit/cost.csv) use medians of seven runs for construction with a checkpoint comparison, full packing and checked restore, and 31 cycles for cut, repack and undo. The provider count covers both owners' tracked storage. The projection is the packed chart payload. Neither is total process memory.

| Operation | Recipe 2 | Recipe 3 |
| --- | ---: | ---: |
| Provider bytes | 1,195,888 | 1,204,780 |
| Packed projection bytes | 1,064,312 | 1,064,312 |
| Build and check | 18.66 ms | 18.86 ms |
| Full pack | 7.07 ms | 6.88 ms |
| Pick and cut | 4.7 µs | 5.2 µs |
| CPU repack of 324 bytes | 2.2 µs | 2.4 µs |
| Undo with staged copy | 162.5 µs | 160.8 µs |
| One-cut save bytes | 244 | 244 |
| Restore and check | 28.89 ms | 29.06 ms |

The extra 8,892 bytes equal 988 double positions plus one selector byte per position. The existing nine-word GPU record holds the position and flags. A small transfer still leaves a measurable staging cost during undo.

### Matched views

1920 × 1080, immediate presentation, uncapped, HUD hidden, 12 warmup views and two passes of 75 ticks per pose. The first four time columns average the two GPU pipeline means. The last two use the larger fitted wall-frame p95 of the two passes. All values are milliseconds. Both recipes run through the updated renderer. These runs isolate recipe cost and cannot quantify the change from the previous shader build.

| View | Original grid | Fitted grid | Original mesh | Fitted mesh | Fitted p95 grid | Fitted p95 mesh |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| approach | 5.35 | 5.37 | 5.30 | 5.29 | 7.07 | 6.79 |
| mesa | 5.26 | 5.22 | 5.20 | 5.21 | 6.26 | 6.32 |
| up_fracture | 4.60 | 4.87 | 4.61 | 4.86 | 5.99 | 6.01 |
| down_fracture | 5.52 | 5.99 | 5.53 | 5.95 | 7.24 | 7.24 |
| west_lip | 3.64 | 3.94 | 3.67 | 3.95 | 5.03 | 4.99 |
| plateau | 4.34 | 4.49 | 4.33 | 4.49 | 5.66 | 5.63 |
| blocked | 1.97 | 1.96 | 1.97 | 1.96 | 2.73 | 2.76 |
| breach | 2.76 | 2.75 | 2.76 | 2.74 | 3.72 | 3.72 |
| seam | 5.96 | 5.97 | 5.99 | 5.97 | 7.09 | 7.06 |
| far | 4.45 | 4.54 | 4.42 | 4.44 | 5.73 | 5.53 |
| gates | 4.41 | 4.46 | 4.40 | 4.39 | 5.57 | 5.36 |

The largest observed increase among these GPU means was 0.47 ms looking down the fracture. Frame timings exclude startup. A first launch after rebuilding took about 23 s, including about 22 s in backend setup. A repeat took about 0.67 s. Driver caches were uncontrolled. Startup remains an open issue.

[Grid control](fit/original-grid.csv) · [Grid fitted](fit/fit-grid.csv) · [Mesh control](fit/original-mesh.csv) · [Mesh fitted](fit/fit-mesh.csv)

## Reproduce

From a configured Release Vulkan build in a fresh PowerShell session, run the clients serially. Keep each survey's output files separate from player saves.

```powershell
cmake --build build --target fit_bench fit_hits mesa_bench microvoxel traditional_3d
.\build\fit_bench.exe
.\build\fit_bench.exe --cost
.\build\fit_hits.exe build/fit_hits.spv
.\build\mesa_bench.exe
$env:SPATIAL_FIT_STUDY='1'
$env:SPATIAL_FPS='0'
$env:SPATIAL_PRESENT='immediate'
foreach ($control in '1','0') {
    $env:SPATIAL_BASIN_V2=$control
    foreach ($game in 'microvoxel','traditional_3d') {
        $exe = (Resolve-Path ".\build\$game.exe").Path
        Start-Process -FilePath $exe -ArgumentList '--basin-study' -Wait
    }
}
```

The control switch selects the previous geometry for a fresh survey. Close the session to return to normal launch settings.
