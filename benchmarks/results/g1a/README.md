# G1a · Modular shapes in the Riverlands workshop

1 January 2027 · Spatial Engine **0.1.6:0** · [Graphical instructions](../../../docs/Make_Voxel_Object.md#modular-profiles) · [Reusing components](../../../docs/Component_Library.md) · [Campaign 01](../../../docs/todo/Consolidation_and_Integration_Plan.md)

**The new mug has a more consistent silhouette and a less accurate average radius.** Matching the slope across adjacent cells eliminated the short backward turns on the measured wall. In the game, the ivory sides have broad, continuous highlights. The stool seat shows the same improvement. The flower's pot benefits more than its thin leaves. Keep the fitted brushes for comparison and irregular detail.

Open [Studio.cmd](../../../Studio.cmd), press **PgDn**, **G**, **F6**, then **PgUp**. Use **PgDn** to advance through the pairs. Press **H** to hide the overlay. **F6 → G → F6 → PgUp** visits the arch and components. Save your draft with **F7** before switching examples. Each switch replaces the private test world.

## A. Compatible profiles

![Native sections in the Maker with cell outlines enabled](maker/compact.png)

The small blue shapes in the [Maker](../../../tools/voxel_editor.inl) have diameters 2, 3 and 4. The last is deliberately coarser in direction. The [recovered cliff profile](../../../docs/research/Modular_Profiles.md) showed how reusing slopes with common endpoints can control the direction of an entire boundary. We applied that idea to closed sections.

![Upper caps from the actual native hulls with cube, fitted and modular controls](profiles/sections.svg)

- Four rotated quarter disks form a regular inscribed 16-gon. The three-cell version distributes those same scaled supports over a cube, four sides and four corners. The one-layer occupied areas are 3.06147 and 6.88830 square cells.
- At diameter four and above, choose a common run sequence for all quadrants. Use axial segments, paired 2:1 slopes with complementary low and high cells, diagonals and their reflections. For diameter D, the axial length is D/2 − 3B − C for B shallow pairs per direction and C diagonals. Minimize worst radial deviation over the allowed integral runs. At D = 10 one axial, one shallow, one diagonal, one steep and one axial segment span the quadrant. Shared endpoints fall on grid vertices or matching half edges. Interior runs use cubes. The coarse diameters cannot express every direction. At D ≥ 9 these solids have 16 exterior facets regardless of depth.
- Extrusion repeats a section. Reverse an inner contour for a bore and keep enough separation for one convex word per cell. Crop the half tube for arch or grip. The chamfer and taper use octagons with integral cuts. Three intersecting octagonal prisms make a coarse knob. A finer round or a tangent-continuous join needs more directions or another representation. The [8–64 facet analytic controls](profiles/controls.csv) quantify the geometric option only.

See [areas, joins, rotations, failure cases and costs](profiles/README.md). The independent whole-section checks cover diameters 2–256 and two-cell walls from 8–256. All admissible bore sizes receive a support-gap check. Opposing faces, winding, volume, open cavities and undo are tested on representative 3D cases. Positive-volume overlap cannot occur between different cell addresses. Placing two components in one cell is refused even if the partial solids might fit. Ordinary additive brushes skip occupied addresses.

## B. Shape library

| Level | Vocabulary and use |
| --- | --- |
| Original native IDs 0–14 | Cube, half slab, wedge, corner ramp, bevel, round edge, round corner, low ramp, corner cut, and the 1, 2, 3, 5, 6, 7 eighth slabs |
| Added native IDs 15–20 | High ramp, quarter disk, disk side, disk corner, simplex and tri bevel |
| Parameterized brushes | Disk, tube, arch, grip, one-course rim, tapered rod and faceted knob. Sizes and wall settings select compositions. Earlier box, cylinder, ring, ellipsoid and fitted tools remain available. |
| Prepared assemblies | One prepared cell vector per selected part. A repeat descriptor supplies pose, reflection, count, offset and optional tint. In the world, multiple placements reference an immutable definition and keep separate removals. |
| Derived output | Preview hulls, cap visibility, boundary faces, pick data and GPU tables. Fully covered neighbouring caps can be skipped. Partially covered polygons can still consume depth and raster work. |

[21 canonical convex templates](../../../engine/geometry/cell_shapes.hpp) × 24 orientations give 504 selectable variants. Material and rotation do not add templates. The same plane descriptions feed clipped measures, targeting, preview and the installed full-word rendering path. Compact experimental packing with a four-bit shape field remains restricted to earlier formats.

## C. Reusable objects

The [saved library](../../../game/content/objects/materials.txt) appends eight authored definitions after the four C3i controls. [Full counts](assemblies.txt) include five reusable source files, occupied, shaped and preview counts and component checks. Volume below is in **cubic cells**, using actual clipped solids. Divide by pitch cubed for cubic metres. Chunk bytes count retained block words only.

| Definition | Cells/m | Occupied cells | Volume | Chunk bytes | MVX bytes | Reuse |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Mug | 256 | 6,716 | 5,594 | 196,608 | 31,402 | Disk foot, tube, lip, saved handle |
| Stool | 128 | 26,048 | 25,544.7 | 1,048,576 | 53,915 | Four copies of one leg, rails, braces, disk seat, chamfer and pins |
| Flower | 256 | 2,546 | 2,222.16 | 229,376 | 12,140 | Pot, fitted stem, mirrored leaf, rotated petals, diagonal petals and disk centre |
| Arch | 128 | 6,148 | 5,820 | 262,144 | 17,519 | Half-tube crown, square piers, collars and brass detail |
| Rod | 128 | 3,168 | 2,808 | 196,608 | 14,457 | Ten-cell disk extended 36 courses |
| Taper | 128 | 7,820 | 7,428.67 | 131,072 | 17,712 | Six narrowing courses |
| Knob | 128 | 4,208 | 3,882 | 131,072 | 10,872 | Brass, three intersecting octagons |
| Sections | 128 | 29 | 23.9498 | 16,384 | 1,447 | Three intentionally separate one-layer examples |

The saved [leg](../../../game/content/objects/parts/leg.mvx), [handle](../../../game/content/objects/parts/handle.mvx), [stem](../../../game/content/objects/parts/stem.mvx), [leaf](../../../game/content/objects/parts/leaf.mvx) and [petal](../../../game/content/objects/parts/petal.mvx) also work as ordinary MVX models. The leaf and petal are one cell deep, about 3.91 mm before clipping. Treat that as an artistic choice. Their biological and mechanical properties remain open.

## D. Graphical workflow

[Desktop automation](../../../tests/MakerDesktop.ps1) drove the actual visible controls, preview, file dialogs, save, reopen and camera. The [design sequences](../../../tests/ModularMaker.ps1) contain those input actions. The only saved models used for the new library came from the graphical editor. [Rerun log](maker.txt) · [Byte comparisons](repeat.csv).

| Build and extend | Place a part |
| --- | --- |
| ![Tube extrusion preview](maker/tube.png) | ![Grip preview](maker/joined-grip.png) |
| ![Repeated stool legs](maker/paired-legs.png) | ![Mirrored leaf](maker/mirror-leaf.png) |

1. Open [MakeVoxelObject.cmd](../../../MakeVoxelObject.cmd). Choose pitch, swatch and a native tile. Click the Shapes heading for page two. **Cell lines** reveals the cell joins. Select a modular brush for a whole section. At Reset, a disk of 10,36,10 extrudes along Y. Increase Y or place a second run against the free end.
2. Use **Preview → Apply XYZ**. **X + / Y + / Z +** rotate by quarter turns. Match size to the rotated axes. **Save MVX** gives a reusable definition. Use **Open / Import** to reopen it alone.
3. In a second object at matching pitch choose the Library entry or **Load part...**. Mirror in local X, rotate, align using the lower corner or a face click, then set Repeat and Step. For the legs use two copies 29 cells apart in X. Advance Z by 29 and repeat. One Undo removes the last pair. The [complete mug recipe](../../../docs/Make_Voxel_Object.md#assemble-the-new-mug) includes sizes and materials.
4. Save the assembly. The baked cells survive removal of all source files. Runtime placement requires [explicit material admission](../../../game/gameplay/Authored_scene.md#placement-and-material-bindings). The [extension test](../../../tests/WorkshopLibrary.ps1) registered the handle as a thirteenth piece without recompiling and rejected an unbound slot.

The first mirrored leaf placement at X = −14 overlapped the stem. Moving the lower corner to −15 gave a connected, legal join. Repeating the builds also found a race where an early swatch click used the default oak before the first paint. Sizing the hit area on resize and painting on open fixed that. All 13 designs reproduced byte for byte. The original editor lacked a part shelf and an easy way to see hidden seams. The new shelf and cell overlay address those gaps. Studio now frames high targets and shallow samples separately, since a ray through the centre of the arch can miss it entirely.

## E. Daylight comparisons

These are game captures from the same [paired plan](../../../game/content/objects/compare.plan), downsampled from 1920 × 1080. Each view targets the centre piece. Camera distance follows the bounds. The side objects show perspective distortion near the edges. The fitted mug body is 25 cells across and the new one is 26 plus a 28-cell lip. Use the matched 26-cell tests below for equal dimensions.

| C3i fitted control | G1a modular |
| --- | --- |
| [![C3i mug](world/clean-704.png)](../c3i/maker/mug-final.png) | [![G1a mug](world/clean-703.png)](maker/mug-final.png) |
| [![C3i stool](world/clean-702.png)](../c3i/maker/stool-final.png) | [![G1a stool](world/clean-701.png)](maker/stool-final.png) |
| [![C3i flower](world/clean-706.png)](../c3i/maker/flower-final.png) | [![G1a flower](world/clean-705.png)](maker/flower-final.png) |

Click a comparison for its Maker view. The stepped grip and fluted highlights on the earlier mug are especially visible against the bench. The new grip has a thicker return and a clear hole. The stool retains the square legs and broad timber faces. Its bevel and seat use different direction sets, leaving a shoulder. The flower has a more regular pot and a raised centre. [From above](maker/flower-high.png) the pointed petals read clearly. Edge-on, the flower head is still flat and some leaves have small steps.

![All six pieces at world scale](world/group.png)

| [Arch in Maker](maker/arch-final.png) | [Ten-cell shaft](maker/rod-final.png) |
| --- | --- |
| ![Arch with an open centre](world/clean-711.png) | ![Extruded shaft](world/clean-712.png) |
| [Taper preview](maker/taper-preview.png) | [Knob from above](maker/knob-high.png) |
| ![Six-course taper](world/clean-713.png) | ![Faceted knob](world/clean-714.png) |
| ![Small sections from above](world/clean-715.png) | ![Object Studio](world/adjusted.png) |

The arch has an open underside and attached crown. The [sphere comparison](profiles/README.md#shape-fidelity-in-three-dimensions) found 27.1% excess volume at diameter 18. Use the knob for decorative flats. Stacked fitted sections came closer to the ideal sphere at that size. Inspect the [reopened mug](maker/mug-reopened.png), [stool](maker/stool-reopened.png), [arch](maker/arch-high.png), [leaf](maker/leaf-high.png), [stem](maker/stem-high.png) and [petal](maker/petal-high.png). A face connection test checks one component per model apart from the three deliberate samples. It does not establish attachment strength.

## F. Geometry and performance

Windows x64 Release, Clang, 1 January 2027. Distances in cells. [Section data](profiles/profile.csv) use one layer and 2,048 outside rays, with a second sweep inside each tube. Median operation times are in µs. The edit removes a cell and undoes it. Each row has the same 26-cell outer diameter and nominal two-cell wall.

| Method | Templates | Cells | Area | Outer runs / backward | Mean / worst radius error | Author | Preview | Edit | Ray |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Cube stamp | 1 | 156 | 156 | 60 / 28 | .212 / .593 | 2.9 | 11.4 | 25.9 | .045 |
| C3i fit | 9 | 204 | 151.496 | 126 / 44 | .067 / .258 | 129.8 | 17.6 | 38.1 | .061 |
| G1a runs | 4 | 208 | 162 | 16 / 0 | .114 / .339 | 8.7 | 14.9 | 32.7 | .054 |

The [26-cell disk](profiles/outlines.csv) had a perimeter of 82.405 cells against the ideal 81.681. Its largest sampled errors were 0.272 inward and 0.339 outward. A pair of positive and negative diagonal player-box collision checks took 0.6 µs median. Summing clipped volumes took 10.9 µs. The corresponding 52-cell checks took 4.5 and 44.1 µs. Contact cost depends on which boundary cells require clipping.

Modular authoring requested 66,396 bytes in six allocations, compared with 69,608 in 14 for fitting. Both retained 65,536 bytes of block words. The serialized versions used 2,518 and 2,736 bytes respectively. For a 52-cell seat, the measured exterior changed from 234 runs with 92 reversals to 16 with none. At diameter 128 local edit time was slightly higher for the modular disk. [Scale sweep and methodology](profiles/README.md).

- [Eight repeated 1,024-cell parts](components.txt) took 35.4 µs median to plan with proven separation and 471.7 µs with a full overlap sort. Publishing the preview brought the first case to 564.2 µs. The prepared part and placement used 16,384 + 40 bytes against a 131,072-byte prepared whole. Baked blocks still used 491,520 bytes. These are payloads, excluding containers, history and window buffers.
- [100 paired large stove edits](edits.csv) measured local boundary maintenance against a full pass. Nearest-rank median paint was 1.17 vs 8.33 ms. Changing 240 words cost 1.22 vs 8.33 ms. These measures exclude screen redraw.
- [Two shared stove instances](instances.csv) cost 4.9 µs median for one sparse cut with two allocation requests totalling 316 bytes. Also copying the definition cost 2,205.6 µs and 8,169,484 requested bytes in total. Checkpoint size grew from 284 to 288 bytes and the view from 188 to 192. Advancing both guides to contact used no ordinary allocations. The original geometry alone contains 8,142,848 raw cell bytes.

### Rendering with the world present

RTX 4070 Ti SUPER, 1080p, embedded Riverlands, FIFO, 60 Hz cap. Eight 350 ms arrow holds per sweep. Nearest-rank P50 / P95 / P99 in ms for changed frames only. The raw files retain all 170 samples each.

| View | Redraws | GPU compute | Draw and present CPU | Frame interval |
| --- | ---: | --- | --- | --- |
| [Stool](world/original.csv) | 168 | 8.59 / 9.94 / 10.31 | 1.24 / 1.48 / 2.05 | 16.99 / 17.43 / 17.85 |
| [After removal](world/cut.csv) | 169 | 8.43 / 9.82 / 10.00 | 1.18 / 1.49 / 1.63 | 16.94 / 17.58 / 17.78 |
| [Mug](world/mug.csv) | 169 | 7.86 / 8.25 / 8.69 | 1.17 / 1.46 / 1.56 | 16.99 / 17.49 / 17.60 |

The authored scene reported 21,909,636 GPU bytes. The process working set was roughly 238–239 MB during redraws. GPU and CPU intervals overlap. The 5–8 ms typical GPU goal remains open. These short runs include landscape and different camera framing from [C3i](../c3i/README.md). They cannot isolate a rendering improvement or prove consistent display latency. [Walking on the comparison deck](SizeComparison-gui.txt) produced 49 and 48 visible changes over 49 and 48 frame intervals despite only 17 raw position changes in each direction.

## G. Compatibility and checks

- The [MVX1 reader](../../../game/content/authored.cpp) preserves native IDs 0–14 and their original marker. New IDs require `spatial-modular-v1`. Unknown markers and new IDs under the older marker are rejected. Existing stool, mug, flower, stove and size-bay controls were retained. The 843,241-cell reference stove passed no-op round trip. The graphical stove repaint reproduced the existing stove-g1 bytes.
- [Seven imports](formats.txt) from OBJ, FBX, BLEND, GLB, glTF, PLY and STL produced the same 38,444 occupied coordinates in 72 chunks with the local Blender 5.1.2 bridge for non-OBJ formats. Import still rasterizes full cells.
- [Physical checks](materials.txt) include targeting, moved copies, bindings and failures. The first new stool had 4.74702835 kg. A cut transferred 10.986328125 g with 4.73604202 kg remaining. The second stool stayed intact. The [private Studio duplicate](world/cut.png) and [original stove comparison](world/stoveCut.png) exercise local removal. One outstanding parcel, eight aligned removals per piece and guided vertical release still apply.
- [C3i checkpoint](../../../tests/fixtures/shared/16ba4f3.srv) came from the previous deployed application after a cut, rack delivery and 22 steps to rest. [Save history](history.txt) checks both first restore and a new save and restore under the extended catalogue. SRV1 v6 validates a complete ordered prefix including every referenced definition. Moving or rebinding existing entries breaks that guarantee. Wire 9 requires current peer content to agree.
- [Release 251/251](final-tests.txt), [engine-only 119/119](engine-tests.txt), [focused Debug 13/13](debug-tests.txt). [Embedded](world/embedded.txt), [listen with traditional display](world/listen.txt), [dedicated](world/dedicated.txt) and [Studio](world/studio.txt) exercised the graphical application. [Mill](RiverMills-gui.txt) and [workshop](Workshop-gui.txt) regressions passed. The [snapshot check](snapshot.txt) verified the archived files.

### Reproduction on Windows

Use [Build.ps1](../../../Build.ps1) with tests enabled. In the commands below substitute a full test build for `build-g`. The launcher package contains the playable programs and content. It omits the test binaries. The desktop probes require an interactive session.

```powershell
ctest --test-dir build-g --output-on-failure
.\build-g\voxel_preview_tests.exe --assemblies build-g/objects
.\build-g\voxel_preview_tests.exe --edits
.\build-g\voxel_components_tests.exe --profile
.\build-g\material_scene_tests.exe --profile
.\tests\WorkshopLibrary.ps1 -Build build-g
.\tests\MakerDesktop.ps1 -Build build-g -Design 'sections,handle,mug,rod,taper,knob,arch,leg,stem,leaf,petal,stool,flower' -CheckExamples
.\tests\RiverMills.ps1 -Build build-g -Objects -Mode Studio
.\tests\RiverMills.ps1 -Build build-g -Objects -Profile
.\tests\RiverMills.ps1 -Build build-g -Objects -Mode Listen -Traditional
.\tests\RiverMills.ps1 -Build build-g -Objects -Mode Dedicated
.\tests\SizeComparison.ps1 -Build build-g -Objects -Motion
.\tests\voxel_formats.ps1 -BuildDir build-g -Blender $env:SPATIAL_BLENDER
```

## H. Remaining work

Keep Campaign 01 open for owner review. Next, use a matched-seat bevel and a shallow cupped petal to test attachment alignment on non-flat sections. Reuse them on a furnished bench under daylight and dusk before deciding whether an extra slope or an editable profile tool is justified. The shelf currently has no socket snapping, search, arbitrary scaling, live nested links or freeform curve designer. A saved component can be reused immediately. A genuinely new native template still requires code. Partial-face clipping, automatic support, general fracture, botanical behaviour and broad GPU qualification remain open. [Campaign assignments](../../../docs/todo/Outstanding_Work.md) keep the longer obligations separate.

## I. Repository state

Local `c3/consolidation` started from `16ba4f3`. Implementation `fbb5a31` is version **0.1.6:0**. Additional collision and knob tests landed at `260feb9` and passed [Release](profiles/release.txt) and [Debug](profiles/debug.txt). The [roadmap](../../../docs/Spatial_Engine_Game_First_Roadmap.md) and [botanical proposal](../../../docs/Modular_Shared_Botanical_Geometry.md) were supplied in the initial working tree and preserved at `a12bbd4`. The reporting checkpoint includes [project memory](../../../PROJECT_MEMORY/README.md), the [status register](../../../docs/Implementation_Status.md) and [authoring guidance](../../../docs/Make_Voxel_Object.md). Use the current Git log for the reporting commit. The active launcher directory is `build-unified` with 60 files including five parts. The snapshot stays frozen. No promotion, merge or push. C3 still has 44 of 232 bounded ordinary routes and zero complete historical qualifications.
