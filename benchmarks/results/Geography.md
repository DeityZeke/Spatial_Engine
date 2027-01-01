# GEO2d · Geography and the mirrored ridge

29 December 2026 · after `b5f9773` · [Controls](../../games/clearing/README.md#geography) · [Microvoxel](../../games/microvoxel/README.md) · [Traditional 3D](../../games/traditional_3d/README.md)

**The same volume can hide very different surfaces.** Reflecting a narrow straight ridge changes which grid diagonal joins its high points. The coarse pair each holds 290.78146 m³ above the apron. One crest stays level. The other dips almost three metres between peaks. Normal smoothing cannot restore missing rock.

| **F** across the diagonal, −45° | **F** again along the diagonal, +45° |
| --- | --- |
| ![Teeth on the coarse crest](geography/gfCoarse.jpg) | ![Unbroken crest in the reflected pose](geography/gfAlong.jpg) |
| **F Tab** back across, refined axes | **Tab** again, planes aligned to the ridge |
| ![Small ripples after refinement](geography/gfFine.jpg) | ![Aligned six metre crest with no ripple](geography/gfAligned.jpg) |

## Measuring the shape

The [authoring function](../../examples/ridge.hpp) derives a rounded cap from the planes of [cell shape 5](../../engine/geometry/cell_shapes.hpp), mirrors the section and flares the base to a width of 8 m. It connects sections at 1 m intervals along a 32 m spine. The straight variant has a 6 m high plateau along its centreline. A notched variant and a saddle change the height and width profile. All three use a piecewise planar surface.

The **coarse** grid samples every metre in world X and Z. The **refined** grid quarters intervals spanning the projected feature along each axis. It also pays for the two crossing strips beyond the feature. The **aligned** chart keeps each authored section break and transforms queries into the feature's local frame. The 48 m square apron moves with this frame. Only the central feature and skirt are compared across placements. The two-owner lab transforms the bed slopes and intercepts to keep the geological planes fixed in world space.

| Mode at −45°, zero offset | Above apron (m³) | Crest range (m) | Mean crest loss (m) | Largest sampled hit error (m) | Stations |
| --- | ---: | ---: | ---: | ---: | ---: |
| Coarse | 290.78146 | 2.85651 | 1.46270 | 2.85406 | 49 × 49 |
| Refined | 298.04551 | 0.08521 | 0.04289 | 0.51483 | 139 × 139 |
| Aligned | 297.35537 | 0 | 0 | < 4 × 10⁻¹⁴ | 59 × 49 |

The [72-row sweep](geography/orientation.csv) crosses 0°, 15°, 30°, 45°, 90° and −45° with offsets of 0, 0.25, 0.5 and 0.75 m and all three grids. The [CPU benchmark](../ridge.cpp) compares 16,705 vertical first hits and column queries per row with the authored surface on a 0.125 m lattice. It measures the crest separately at 513 positions 1/32 m apart over the middle 16 m. The maximum aligned first-hit discrepancy across all 24 placements was 3.56 × 10⁻¹⁴ m or less. This is a reconstruction check against the authored planes in double precision. It does not measure GPU precision or establish the cause of each tooth in Red Basin.

- At 30° with zero shift, the coarse volume is within 0.004 m³ of the authored volume yet the crest varies by 0.789 m.
- At 0° with a quarter-metre shift the crest stays level but sits 0.936 m too low. Track mean loss as well as ripple.
- [Ridge tests](../../tests/ridge.cpp) check the mirror case analytically, sweep placement and compare the three aligned profiles with the recipe. The benchmark times five repetitions and reports medians, including the frame transform in query time. It uses one chart without the lab's material layers. Its allocation peak covers generation and construction.

| Notch | Saddle | Apron and placement |
| --- | --- | --- |
| ![Notched spine](geography/gfBroken.jpg) | ![Saddle between high points](geography/gfSaddle.jpg) | ![Extent of the local square](geography/gfFar.jpg) |

## Ordinary landscapes and inclined beds

The [other three families](../../examples/formation.hpp) offer 1 m and ⅓ m samples. Try **2**, **3**, **4** and change the variant with **N**. The mesa section below holds the surface fixed while **T** changes which materials intersect it.

| Crescents | Rolling meadow | Split mesa |
| --- | --- | --- |
| ![Dune field](geography/gfDunes.jpg) | ![Grassland with exposed subsoil](geography/gfMeadow.jpg) | ![Weathered mesa](geography/gfMesa.jpg) |

| X +12.5%, Z +6.25% | X −18.75%, Z +6.25% |
| --- | --- |
| ![Section with beds rising to the right](geography/gfSection.jpg) | ![Same relief with reversed X gradient](geography/gfTilt.jpg) |
| Face normals | Triangles and join |
| ![Plane directions](geography/labNormal.jpg) | ![Gold seam crossing the ridge](geography/labEdges.jpg) |

[Strata](../../game/terrain/strata.cpp) evaluates parallel interfaces at the queried position. It subtracts their common rise when integrating rock. [Passage](../../game/terrain/rock_passage.cpp) expresses bed boundaries in its reflected section frame. The [independent check](../../tests/inclined.cpp) uses signed shell volumes for retained rock and intersections of plane triples with convex face pyramids for passage cuts. Across five gradient pairs including horizontal, two sides and 30 passage comparisons, maximum absolute per-material discrepancies were **2.13 × 10⁻¹³ m³** retained and **8.88 × 10⁻¹⁵ m³** removed by a passage. The passage cases run headless. The inspector edits exposed floors.

## Editing and replay

In a fresh specimen press **F Tab Tab J X X I**. Two cuts at the shared station lower it from 6 to 4.75 m. Combined stock reads **0.0615 m³, 142.7 kg**, including sandstone and a thin shale band. Each half contributes about 0.0307 m³. The display rounds each figure independently. Use **C Z** to check the section and **C** again before undo. Save with **F5**, change the specimen, then **F9 J** and **R R**. Stock returns to zero.

| Microvoxel stock | Section at the join | Traditional 3D after reload |
| --- | --- | --- |
| ![Volume and mass by material](geography/gfStock.jpg) | ![Lowered ridge in section](geography/gfNotch.jpg) | ![Both debits survive replay](geography/meshReload.jpg) |

The [client](../../game/terrain/geography.cpp) stages a copy of each affected tile with its history. An interior cut reuses the other tile. A seam cut validates the pair and commits both sides in one operation. Earlier readers retain their version. [Nine specimens](../../tests/geography.cpp) cover local and paired edits, stale input, blocked undo, invalid replay and incremental versus complete packing. A single edit updates a 3 × 3 neighbourhood including shared normals, **324 bytes** across three row writes. Multiple edits before publication trigger a complete repack. The small upload does not remove the CPU cost of copying a tile.

Both games were played at 1920 × 1080. Checks included mirroring, switching grids, other formations, slicing, a fresh save directory, loading and undoing. After sharing the [chart traversal](../../client/renderer/shaders/chart.glsl) with Terrain, full-size captures of the lower wash, sealed wall and opened passage matched the earlier [GEO2c](Seam.md) controls byte for byte in each client.

## Cost in the two clients

Release · Windows · LLVM MinGW · Ryzen 7 7800X3D · GeForce RTX 4070 Ti SUPER · 1920 × 1080 · immediate presentation. The [study](../../client/diagnostics/geography_study.inl) hides the HUD, renders the initial frame, warms ten frames and takes two passes of 80 frames. It waits for each frame to retire. GPU time covers compute. Wall time includes presentation and the wait. Figures below average the two passes and take the larger pass p95. Entries separated by a slash give [Microvoxel](geography/grid.csv) then [Traditional 3D](geography/mesh.csv).

| Scene | Both providers (B) | Packed chart (B) | GPU mean (ms) | Wall mean (ms) | Wall p95 (ms) |
| --- | ---: | ---: | ---: | ---: | ---: |
| −45° coarse | 100,784 | 86,628 | 0.846 / 0.817 | 1.503 / 1.395 | 1.834 / 1.662 |
| −45° refined | 783,344 | 695,748 | 2.626 / 2.617 | 3.217 / 3.217 | 3.719 / 3.709 |
| −45° aligned | 120,944 | 104,268 | 0.837 / 0.837 | 1.394 / 1.386 | 1.700 / 1.686 |
| Dunes | 851,600 | 757,092 | 3.329 / 3.335 | 3.967 / 3.956 | 4.343 / 4.361 |
| Meadow | 851,600 | 757,092 | 3.385 / 3.260 | 4.015 / 3.858 | 4.459 / 4.370 |
| Mesa | 851,888 | 757,092 | 3.132 / 3.123 | 3.742 / 3.728 | 4.230 / 4.167 |

The aligned ridge used **84.6% fewer provider bytes** than the refined control and about **68% less GPU time** in this pose. The providers count both tiles before edits. The packed chart has one shared seam. Neither column estimates total process memory. Horizontal beds, section mode, renderer allocations, build, initial pack, first draw and maxima are included in the raw files. Both passes reuse the same build and first draw for a scene.

After each pass the study targets the join, cuts, renders, undoes, renders again and checks the upload length and exact restoration of the packed array. For the inclined ridge the four aligned cuts took **29–49 µs** versus **234–257 µs** refined. Aligned partial packing took **5.6–7.4 µs**. These are short samples. Cut time includes picking. Packing excludes the optional crest readout, GPU work and presentation.

[Microvoxel startup](geography/microvoxel-startup.txt) and [Traditional 3D startup](geography/traditional_3d-startup.txt) used FIFO at 60 fps. The [dedicated shader](../../client/renderer/shaders/geography.comp) took about 100 ms to create its pipeline in both samples. Startup through first frame retirement was 412 and 415 ms. Both logs use the common Terrain timer label. The driver cache was left intact. The full Terrain pipeline still has a separate cold-start issue.

## Reproduce

With a configured Release Vulkan build, run from the project root in PowerShell.

```powershell
cmake --build build --target ridge_bench ridge_tests inclined_tests geography_tests microvoxel traditional_3d
.\build\ridge_tests.exe
.\build\inclined_tests.exe
.\build\geography_tests.exe
.\build\ridge_bench.exe | Set-Content -Encoding ascii build/ridge.csv
$env:SPATIAL_PRESENT = 'immediate'
$env:SPATIAL_FPS = '0'
foreach ($client in 'microvoxel','traditional_3d') {
    Start-Process -FilePath ".\build\$client.exe" -ArgumentList '--geography-study' -Wait
}
```

The study writes `geography-grid.csv` or `geography-mesh.csv` beside the executable. For interactive startup timings in a default environment set `SPATIAL_STARTUP=1` and launch with `--geography`. Release checks passed 105/105 with Vulkan, 105/105 with CPU clearing and 82/82 engine only.

**Scope.** These are separate dry specimens. Each grid and placement keeps its own edit history. Only the chosen specimen is saved. The chart supports parallel beds and a shared edge between two roofless tiles. The next test is a local fit to an actual Red Basin ridge, including its transitions and old saves. General independent GPU residency and connected multi-region capacity are still open.
