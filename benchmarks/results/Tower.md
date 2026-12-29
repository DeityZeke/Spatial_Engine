# GEO2g · Twin towers and the shape inspector

29 December 2026 · [Play Terrain](../../games/clearing/README.md#terrain) · [Play Geography](../../games/clearing/README.md#geography) · [CPU comparison](Tower_CPU.md) · [Stacked cells](Stack_Fit.md) · [Contract](../../docs/Spatial_Information_and_Representation.md#intersecting-floors)

![Sandstone towers and the mouth of the lower tunnel](tower/freshAbove.jpg)

## One wall in Red Basin

In a fresh Terrain survey, press **Insert**. Follow the bottom of the blue-grey shale band. At the foot of the wall, the old surface bridged the turn into the gentler slope. The new one keeps both planes until they meet. **Insert** again moves to the right corner, then the saddle behind the tower and the overview above.

| Same stations, recipe 3 | Local intersection, recipe 4 |
| --- | --- |
| ![Old shale edge](tower/priorFoot.jpg) | ![New edge above the apron](tower/freshFoot.jpg) |
| ![Old East corner](tower/priorEast.jpg) | ![New East corner](tower/freshEast.jpg) |

**Adopt recipe 4 for new surveys only.** Against the authoring curves, RMS height error along the west and east foot fell from 76.5 and 41.0 cm to 15.4 and 8.4 cm. Over the full 72 m² footprint it fell from 26.4 to 21.9 cm. Of 73,728 points, 5,739 improved and 2,731 worsened by more than 1 mm. The largest regression was 87.1 cm on the back facing the divide. The [CPU report](Tower_CPU.md) identifies the coordinates and costs. More accurate slope intersections still leave errors where the underlying surfaces curve between stations.

[Red Basin](../../examples/red_basin.hpp) keeps 68 differences at the endpoints of crossing edges. The incident cells use both floor heights. The surrounding ring agrees with the previous surface. The cave roof, fitted X stations and opposite owner keep their original geometry. There are 136 extra exposed triangles on A and 2,048 extra bytes of provider capacity in this build. The station count and 1,064,312-byte projection stay fixed. A cell flag selects the meaning of the two existing height slots. This applies to primary and shadow rays and to sections. The charts can contain all three kinds of geometry, but the same cell cannot combine a folded floor, a roof or displaced stations. Spill queries still decline a chart containing folds. The dry hollow on B remains available.

At the first view use **I X**, save with **F5**, reload with **F9** and restore with **R**. The cut removes 156.25 L on both recipes. The new contact with the beds changes its mass from 368.586 to 367.018 kg. Starting with the new recipe also reduces initial volume by 2.945339 m³. Neither that difference nor the old survey's edits are credited to the new survey.

![Recovered material and reloaded cut on owner A](tower/freshReplay.jpg)

## From one corner pattern to a landscape

In Geography, press **6**. Mask 9 raises opposite corners. **F** changes which diagonal connects them. On a 4 m tile the same corners enclose 42⅔ m³ with the high diagonal and 21⅓ m³ with the low diagonal. **Comma** and **Period** cycle all 16 patterns. **Tab** cycles linear, recessed and bulging profiles. **N** changes the segment count and **O** switches between 4 m, 1 m and 125 mm tiles. Each choice keeps its own edits. The HUD reports initial profile volume above zero inside the assembly. Retained inventory includes the sloping rim and supporting rock as well.

| High diagonal | Low diagonal |
| --- | --- |
| ![Ridge](tower/sceneFlat.jpg) | ![Valley](tower/sceneFlip.jpg) |
| **Recess, high diagonal** | **Bulge, high diagonal** |
| ![Inward bend](tower/sceneIn.jpg) | ![Outward bend](tower/sceneOut.jpg) |
| **7 · Nine neighbours** | **8 · Three rises** |
| ![Connected corner profiles](tower/groupArt.jpg) | ![Composite outcrops](tower/topArt.jpg) |

The [assembly](../../examples/shape_inspector.hpp) uses the [shared profiles](../../examples/shape_profiles.hpp) for each rise. Neighbours share heights along the complete edge. The breakpoints lie on a common triangular grid, so the rises can be summed on it. Two editable Strata charts then own the surface. These shapes support excavation and seam edits. Removing an individual block from under another, changing MVX identities and moving edits between recipes remain out of scope.

Try **6 Tab Tab N O O J X I**. A cut lowers the central station by 15.625 mm and transfers about 1.907 mL to each owner. On the first playthrough the host clamped the aiming angle and could select only one side. The corrected pose fits the input range. A shorter ray tolerance also removed false slivers at the top of the narrow bevel. Both games were opened and played at 1920 × 1080. Checks included the two diagonals, bends, scales, cuts, save, reload, undo, sections, the tower tour, the fitted mesa and the upper passage. Both clients also loaded existing recipe 3 saves with a cut on the mesa and previous Geography saves with an edited alpine ridge. The old surveys showed the original tower foot.

![Shared cut on the small bulging specimen](tower/seamShot.jpg)

## What the checks establish

- [Basin quality](../../tests/basin_quality.cpp) compares the surrounding columns and station heights, edits a ring vertex, rejects overlapping or malformed layouts and checks surface incidence. [Terrain replay](../../tests/terrain_view.cpp) exercises both edit sites with all four recipes, the gallery open, retirement, reload, an obstructed undo and recovery. Only local records differ in the fresh GPU images. Publishing an edit transfers 324 bytes and matches a full rebuild. Both CPU charts still retire together.
- [Geography](../../tests/geography.cpp) compares 288 single-tile settings with the source integrals and 93,312 point samples. A further 18 cases cover both diagonals and three sizes across the assemblies, including seam debits, replay, malformed headers and full restoration.
- [Terrain depth](tower/gpu.csv) compares 200,000 Vulkan contacts with CPU first hits. Each recipe before and after a cut uses 10,000 rays per group. Groups 0–2 cross the tower vertically and along two diagonals, 3 crosses fitted geometry and 4 looks up at the vault. Maximum difference **0.075 mm** rounded up. The probe does not subtract the gallery, which lies outside these paths.
- [Inspector depth](tower/shapes.csv) checks another 73,728 rays plus column heights on a small bulge, nine recessed neighbours and the outcrops before and after seam cuts. Worst discrepancies were under 0.004 mm for depth and 0.002 mm for height. Neither GPU comparison had misses. These figures measure agreement with accepted support. They do not measure fit to an authoring curve.
- [Stacked cells](Stack_Fit.md) derives vertical pieces from accepted planes in a separate headless trial. Clipping covered all 2,488 footprints rejected by a single native cell. Refining a clipped piece preserves its support within the tested tolerance. Resampling a profile at more bands can change it. The deepest example used 4,760 B for one derived column versus 2,465,872 B for an exhaustive cache of 9,216 columns. Keep the derivation local for now.

## Frame measurements

Windows Release, Ryzen 7 7800X3D, GeForce RTX 4070 Ti SUPER, 1920 × 1080, immediate presentation, application cap off. Terrain used the same shader for both recipes, 12 warm-up draws, then two passes of 75 simulation ticks per view. Values below average the two pass means for GPU pipeline time and the two pass p95s for loop time. The grid client ran 3 then 4, the mesh client 4 then 3. [Grid 3](tower/prior-grid.csv) · [Grid 4](tower/joined-grid.csv) · [Mesh 3](tower/prior-mesh.csv) · [Mesh 4](tower/joined-mesh.csv)

| View | Grid GPU ms, 3 → 4 | Mesh GPU ms, 3 → 4 | Grid p95 ms, 3 → 4 | Mesh p95 ms, 3 → 4 |
| --- | ---: | ---: | ---: | ---: |
| Wall foot | 2.477 → 2.534 | 2.452 → 2.547 | 3.568 → 3.676 | 3.676 → 3.624 |
| East corner | 2.733 → 2.746 | 2.706 → 2.734 | 3.815 → 3.819 | 3.796 → 3.857 |
| Saddle | 3.600 → 3.673 | 3.557 → 3.655 | 4.801 → 4.822 | 4.782 → 4.871 |
| Overview | 5.682 → 5.614 | 5.595 → 5.655 | 6.993 → 7.003 | 6.956 → 6.954 |

The foot consistently costs a little more in these views. Downward CPU picks at the foot cost about 2.3× the original. Differences elsewhere vary with run order. This comparison cannot isolate the shared shader changes. Pipeline creation on the first observed Traditional 3D Terrain launch took 23.23 s. Later launches took milliseconds. Startup remains a separate issue.

Geography used two passes of 80 frames after warm-up, HUD off. Both clients used the same geometry. The view and screen coverage differ across specimens. [Grid data](tower/inspector-grid.csv) · [Mesh data](tower/inspector-mesh.csv)

| Specimen | Knots | Providers B | Projection B | Grid / mesh mean GPU ms |
| --- | ---: | ---: | ---: | ---: |
| Single, 4 m linear | 81 | 5,376 | 3,108 | 0.484 / 0.485 |
| Nine, 1 m recessed | 289 | 14,208 | 10,596 | 0.841 / 0.843 |
| Outcrops, 4 m bulging | 2,401 | 100,960 | 86,628 | 0.228 / 0.229 |

Every measured paired edit published 324 bytes and undo returned the packed baseline. The CSV times the cut, staging and undo outside the frame loop. Tracked bytes exclude allocator overhead.

## Reproduce

Use a configured Vulkan Release build. Repeat the client commands with `traditional_3d.exe`. The CPU reports give their own commands. Set `SPATIAL_BASIN_V3=1` for a comparison survey or `SPATIAL_BASIN_V2=1` for the earlier vault. The older `SPATIAL_FIT_STUDY` retains its recipe 3 comparison. Use separate fresh launches with only the intended switches set.

```powershell
cmake --build build --target fit_hits joint_hits microvoxel traditional_3d
.\build\fit_hits.exe build/fit_hits.spv --tower
.\build\joint_hits.exe build/joint_hits.spv --shapes
$env:SPATIAL_FPS='0'
$env:SPATIAL_PRESENT='immediate'
$env:SPATIAL_STARTUP='1'
$env:SPATIAL_TOWER_STUDY='1'
$env:SPATIAL_BASIN_V3='1'
.\build\microvoxel.exe --basin-study
$env:SPATIAL_BASIN_V3='0'
.\build\microvoxel.exe --basin-study
.\build\microvoxel.exe --geography-study
```
