# GEO2i · Enlarging and crossing cuts in layered rock

29 December 2026 · [Controls](../../games/clearing/README.md#terrain) · [CPU results and 100,000 strokes](Union_CPU.md) · [Geometry contract](../../docs/Spatial_Information_and_Representation.md#overlapping-excavations) · [Earlier disjoint cuts](Chisel.md)

![Oblique view of a hole through shale and sandstone on Red Basin](union/angledCross.jpg)

## Try the same excavation two ways

Start **Terrain.cmd** in either game with a fresh Red Basin survey. Press **Delete** for the face and **I** to inspect the rock. Keep the camera still. The line for each material shows what the next stroke would collect, what the last one collected and the running total.

| Keys in sequence | New rock | Running total | What changed |
| --- | ---: | ---: | --- |
| **[ X** | 12.978 L | 12.978 L | [Cut a 250 mm recess](union/firstSmall.jpg) in the sloping face. |
| **]** | — | 12.978 L | [Preview a 500 mm cube](union/withHole.jpg) enclosing the recess. |
| **X** | 72.157 L | 85.135 L | [Enlarge the recess](union/largeHole.jpg). The two strokes share one empty box. |
| **T X** | 66.360 L | 151.495 L | [Center the tool on the hit](union/partial.jpg). It crosses the previous cut and the local grid. |
| **X** | 62.500 L | 213.995 L | [Advance half a tool width](union/halfCut.jpg). Half of the 125 L cube was already empty. |

Use **C** for the [side section](union/sideDeep.jpg), **T** there for the [front section](union/frontDeep.jpg) and **C** again to return. The [view from the mouth](union/deepCross.jpg) shows the two beds inside. **R** once restores just the fourth stroke. **F5** replaces the client's save slot. Move or undo, then **F9** to [recover the third stroke](union/reloaded.jpg). The photographs above are in-game captures from Microvoxel and Traditional 3D.

To compare, start fresh and press **Delete I X** at the default width. The single stroke and the first two strokes above produce the same hole, 72.741 L of shale and 12.394 L of sandstone, **210.606 kg** total. Only the two-stroke history can restore the smaller recess. For a much finer example press **Delete** four times from a fresh start, **[** six times, then **X** four times. [The 7.8125 mm channel](union/tinyRun.jpg) holds four strokes in one box.

## What survives an edit

- [The site](../../examples/basin_site.hpp) keeps separate receipts and inverse changes. The [engine service](../../game/terrain/excavation.cpp) tests only the affected half-metre pages for new rock. A captured reader keeps the current disjoint boxes. An unloaded chart reports unknown until admitted again.
- [The terrain projection](../../game/presentation/basin_view.hpp) has a 1,064,312 B base. A chisel change publishes 32 B of metadata and bounds plus 16 B per current box. Each box uses three lower coordinates and packed extents at 1/128 m. Above 32 boxes, add a 16 B directory header and 4 B per occupied page. The edit replaces the current cut data without rebuilding the chart. The device allocation in the pacing runs stayed at 37,025,712 B.
- Ten strokes merged to three boxes and published 80 B. In another run 32 → 33 → 32 boxes on edit and undo cost 544 → 704 → 544 B. At 1,031 strokes, 1,024 boxes in 485 pages needed 18,372 B. The game stops at 4,096 strokes or 1,024 current boxes, including during replay. The [headless histories](Union_CPU.md) run under a separate budget.
- Recipe 6 is limited to cubic tools in the dry 8 × 10 × 8 m outcrop on A. Layers remain horizontal underneath the accepted slope. Undo requires clearance in the rock about to return. V5 saves retain the 128-cut disjoint rules. Both clients were played with isolated save slots, including restored V5 surveys, section switching and travel away and back.

## Contact checks

The [Vulkan comparison](../chisel_hits.cpp) uses the terrain shader's contact code and the CPU terrain query with matching input precision. The [prior control](union/gpu-control.csv) covers 290,000 rays. The [overlap run](union/gpu.csv) adds 391,233 across 13 V5 and V6 cases, including touching cuts, partial overlaps, undo, merges, the directory transition and the playable box limit.

Across **681,233 rays** there were zero missed hits and zero sampled material disagreements at the eye or 0.25 mm behind contact. The largest depth difference was **0.122786 mm**. All 22,194 section samples at box faces and 0.5 mm to either side agreed. Both runs reproduced their CSVs after the final changes. These checks measure agreement on the accepted terrain. The [independent partition and slope tests](../../tests/union_cuts.cpp) check subtraction and material accounting separately.

## Frame cost

The [terrain trace](../../client/renderer/shaders/strata_view.glsl) can skip searching for cut exits when a ray from air starts outside the cutters and crosses no removed face. Both variants use the same packed boxes and directory. **Scan** calls the exit search even for those rays. **Selected** applies the early rejection. At 512 dispersed cuts this saved **46%** of GPU pipeline time in Microvoxel and **48%** in Traditional 3D. The difference is small in front of one hole.

Windows 10, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, 1920 × 1080, Vulkan Release with immediate presentation and no frame cap. All values are milliseconds. GPU columns average the two warm passes of 75 simulation ticks each (1.25 simulated seconds). P95 is the higher of the two selected loop percentiles. The static views exclude startup, publication, live HUD preview and saving. Separate launches took **25.65 and 26.32 s** to create the compute pipeline. Cold startup remains an issue.

| View | Microvoxel scan | Selected | Traditional 3D scan | Selected | Microvoxel P95 | Traditional 3D P95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| intact | 3.991 | 4.071 | 3.977 | 3.969 | 5.37 | 5.35 |
| small | 4.044 | 3.983 | 4.063 | 3.988 | 5.30 | 5.20 |
| enlarged | 4.130 | 3.996 | 4.071 | 4.030 | 5.25 | 5.27 |
| cross | 4.074 | 4.044 | 4.029 | 4.058 | 5.37 | 5.34 |
| undo | 4.047 | 4.039 | 4.071 | 4.002 | 5.34 | 5.28 |
| direct | 4.052 | 3.972 | 4.037 | 3.992 | 5.24 | 5.22 |
| close | 1.625 | 1.610 | 1.622 | 1.627 | 2.56 | 2.58 |
| fine_32 | 1.665 | 1.653 | 1.651 | 1.644 | 2.60 | 2.67 |
| wide | 4.176 | 4.214 | 4.161 | 4.171 | 5.50 | 5.38 |
| scattered_32 | 4.663 | 4.414 | 4.633 | 4.403 | 5.63 | 5.71 |
| scattered_33 | 4.630 | 4.270 | 4.715 | 4.248 | 5.45 | 5.65 |
| scattered_128 | 5.597 | 4.309 | 5.515 | 4.271 | 5.65 | 5.68 |
| scattered_512 | 8.610 | 4.646 | 8.585 | 4.490 | 5.83 | 5.90 |

The [study](../../client/diagnostics/pacing_study.inl) runs the first three cuts above, undoes the third, then resets and makes the large cut directly. The close view tests a 32-stroke fine channel. The wide view samples the same overview with deterministic, separated fine cuts. Compare each group to its own uncut view. The short passes cannot resolve small timing differences reliably.

Raw data for Microvoxel [scan](union/scan-grid.csv) and [selected](union/grid.csv), Traditional 3D [scan](union/scan-mesh.csv) and [selected](union/mesh.csv).

## Reproduction

Use a configured Release build with Vulkan on Windows. Run from the repository root in a fresh PowerShell session. See the [CPU commands](Union_CPU.md#reproduction) for the larger histories.

```powershell
cmake --build build --target chisel_tests union_cuts_tests union_cuts_bench chisel_hits microvoxel traditional_3d
ctest --test-dir build -R 'chisel|union_cuts|strata_cell|terrain_view' --output-on-failure
.\build\chisel_hits.exe build/chisel_hits.spv
.\build\chisel_hits.exe build/chisel_hits.spv --overlap
$env:SPATIAL_FPS='0'
$env:SPATIAL_PRESENT='immediate'
$env:SPATIAL_STARTUP='1'
$env:SPATIAL_UNION_STUDY='1'
.\build\microvoxel.exe --basin-study
.\build\traditional_3d.exe --basin-study
```

The study writes `build/union-basin-pace-grid-immediate-off.csv` and `build/union-basin-pace-mesh-immediate-off.csv`. For the scan control, compile `terrain.comp` with `-DSTRATA_SCAN_ALL_CUTS` in a separate build and repeat both launches.
