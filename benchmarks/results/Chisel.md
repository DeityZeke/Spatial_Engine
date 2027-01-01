# GEO2h · Carving into a layered outcrop

29 December 2026 · [Controls](../../games/clearing/README.md#terrain) · [Clipping, mass and history](Chisel_CPU.md) · [Geometry contract](../../docs/Spatial_Information_and_Representation.md#intersecting-floors) · [Previous tower](Tower.md)

![Shale band on the outcrop near the canyon entrance](chisel/chipWide.jpg)

## Try two cuts

In a fresh Terrain survey press **Delete** and **I**. The first view aims at the edge of a blue-grey shale bed. The mint line follows the part of the sloping surface inside a half-metre cube. It crosses into sandstone along the bottom. Press **X**. Only **85.135 L** of the possible 125 L were occupied. The inventory gains 72.741 L of shale and 12.394 L of sandstone, 210.606 kg in total.

| Selected material | First cut |
| --- | --- |
| ![Selected material by bed](chisel/chipHud.jpg) | ![Recess crossing the bed boundary](chisel/faceCut.jpg) |

Press **X** again. This time all 125 L are solid. Look into the continuous opening with **L** for inspection light and **Delete** for additional angles. Use **C** to slice through the centre of the latest cut. **R** twice restores the [starting surface](chisel/faceBefore.jpg).

| Oblique view | Looking through both cuts | Section through the second cut |
| --- | --- | --- |
| ![Side view of the opening](chisel/chipCorner.jpg) | ![Shale over sandstone in the recess](chisel/closeDeep.jpg) | ![Section across the two materials](chisel/chipSlice.jpg) |

For the finest comparison start fresh, press **Delete** four times and **[** six times. The first cut takes **0.229 mL** out of a 0.477 mL cell. The next two take full cells. Save and reload with **F5 F9**. Both clients retained all three cuts and 2.957 g of shale. F5 replaces the current game's Terrain slot.

| First partial cut | Three cuts after load | Section at 7.8125 mm |
| --- | --- | --- |
| ![First partial fine cut in Microvoxel](chisel/fineCut.jpg) | ![Reloaded shale cut in Traditional 3D](chisel/fineLoad.jpg) | ![Fine section in Traditional 3D](chisel/fineSlice.jpg) |

## What persists

- [Recipe 5](../../examples/outcrop.hpp) adds four overlapping corner profiles inside the existing 8 × 8 m rim on owner A. The original station grid and neighbour B are unchanged. The accepted triangles define the slope. Generating a finer curve here would change the amount of rock.
- At the selected pitch the [cell query](../../game/terrain/strata_cell.hpp) clips just the intersected triangles by footprint, vertical limits and horizontal beds. Discard the pieces after use. The [site](../../examples/basin_site.hpp) keeps each disjoint empty box and accounts for the occupied portion once. A regular cut can leave an irregular lip. A second cut can extend under intact rock.
- The [site save](Chisel_CPU.md) takes 8 bytes per cut for local coordinates and width. Restore replays the accepted cuts, including material debits. No decoded cells or duplicate material ledger go to disk. In memory each box takes 48 bytes before spare capacity. Up to 128 cuts can touch. Intersections, invalid support, stale operations and station edits through the protected area are refused.
- The [renderer](../../game/presentation/basin_view.hpp) keeps the existing 1,064,312-byte projection and appends 16 bytes per box. An edit publishes 32 bytes of bounds and metadata plus the current list. One cut sends 48 bytes, clearing the final cut sends 32. No station page is repacked for an isolated chisel edit. Fixed device allocation in the pacing runs stayed at 37,025,712 bytes.
- The [edit tests](../../tests/chisel.cpp) compare an incremental publication against full replay, probe floor, ceiling and back wall, protect a player or light during return and reject resealed invalid saves. Retiring the owner makes the physical query unknown. Readmission restores the opening. The [cell tests](../../tests/strata_cell.cpp) and [independent integration](Chisel_CPU.md) check the geometry and per-bed volume.

## Contact and rendering checks

[GPU data](chisel/gpu.csv) · [CPU driver](../chisel_hits.cpp) · [Compute shader](../chisel_hits.comp)

The GPU shares the gameplay trace and point sampler. For each group of 10,000 rays, quantize origins and directions to floats before querying the double-precision Terrain picker. Check the first contact within 14 m, material at the eye and material 0.25 mm past the contact. Tests cover the front, overhead and oblique views plus rays starting inside adjoining cuts and looking along them or down at the floor. The 500 mm case uses zero, one, three and eight cuts. The 7.8125 mm case uses one, three and eight.

Across 290,000 comparisons there were **zero misses, zero depth differences over 1 mm and zero material disagreements**. Maximum distance difference was 0.123 mm. Initial tests found a near-plane rejection inside the finest cuts and a ray that skipped a thin wedge. Slab exits now accept any positive travel. The slope test uses station-relative coordinates at the exit instead of displacing the contact along the cut normal. This is comparison with a shared input chart. The probes do not establish accuracy for every grazing edge.

[Microvoxel runs](chisel/grid.csv) · [Traditional 3D runs](chisel/mesh.csv)

Windows, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, Vulkan, 1920 × 1080, Release. Each entry averages two warm 75-tick passes with immediate presentation, no frame cap and hidden HUD. P95 uses the larger of the two loop percentiles. These are static views after publication. They exclude live preview clipping, save time and startup.

| View | Microvoxel GPU ms | Traditional GPU ms | Microvoxel P95 ms | Traditional P95 ms |
| --- | ---: | ---: | ---: | ---: |
| Front, intact | 3.770 | 3.776 | 4.98 | 4.93 |
| Front, one 500 mm cut | 3.858 | 3.923 | 5.22 | 5.12 |
| Front, three | 3.924 | 3.893 | 5.28 | 5.22 |
| Close, intact | 1.503 | 1.497 | 2.46 | 2.46 |
| Close, one 7.8125 mm cut | 1.549 | 1.555 | 2.51 | 2.51 |
| Close, 32 | 1.603 | 1.584 | 2.55 | 2.54 |
| Overview, three large cuts | 4.131 | 4.050 | 5.37 | 5.38 |
| Overview, 32 fine cuts | 4.110 | 4.061 | 5.31 | 5.38 |

The close view cost 0.087–0.100 ms more with 32 fine cuts. This narrow channel affects a small fraction of the image. A field of dispersed holes could be more expensive. The flat list can scan all cuts at every candidate exit. Cold pipeline creation remains expensive. The first pacing launch recorded 24.51 s for compute pipeline creation, the following client 4.76 ms. Cache state was uncontrolled.

Both games were played through preview, multiple depths, lighting, section, save/load, travel away, return and full undo in isolated save directories. Both also loaded existing recipe 4 surveys with a tower cut, retaining the 367.0 kg in regional stock and the original terrain at the new outcrop's location. This trial covers one dry roofless patch with horizontal beds. It leaves water, airflow, the fitted tower and its rear slope error unchanged. For larger workloads compare grouped spatial support and overlapping strokes, including the cost of preserving individual undo.

## Reproduce

Run from a configured Release build on Windows with Vulkan. Use the [CPU instructions](Chisel_CPU.md#measurement-and-reproduction) for derivation and persistence.

```powershell
cmake --build build --target chisel_tests strata_cell_tests chisel_hits microvoxel traditional_3d
ctest --test-dir build -R 'chisel|strata_cell|terrain_view' --output-on-failure
.\build\chisel_hits.exe build/chisel_hits.spv
$env:SPATIAL_FPS='0'
$env:SPATIAL_PRESENT='immediate'
$env:SPATIAL_STARTUP='1'
$env:SPATIAL_CHISEL_STUDY='1'
.\build\microvoxel.exe --basin-study
.\build\traditional_3d.exe --basin-study
```

The two `chisel-basin-pace-*-immediate-off.csv` files are written beside the executables. Start with the default basin recipe and no other study switches.
