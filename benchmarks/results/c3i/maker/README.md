# Fitted object authoring

1 January 2027 · Windows x64 · Clang Release · Ryzen 7 7800X3D · [Authoring guide](../../../../docs/Make_Voxel_Object.md#fitted-profiles) · [Art guidance](../../../../examples/VOXEL_ART_DIRECTION.md)

## Working through the visible editor

The [desktop driver](../../../../tests/MakerDesktop.ps1) selected visible controls in Make Voxel Object, entered brush dimensions and positions, exercised the preview, saved through the native file dialog, reopened the saved file and orbited it. Each new object began empty. The stove began as a separate copy of the reference. The original four comparison definitions and their scene remain separate. Repeating all four sessions after optimizing edit preparation produced [byte-identical outputs](repeat.csv).

| Object | Working view | Saved and reopened | Cells / shaped | Occupied cell equivalents |
|---|---|---|---:|---:|
| [Mug](../../../../game/content/objects/mug-g1.mvx) | [Tube](mug-fit-preview.png) · [Grip arc](grip-preview.png) | [Final](mug-final.png) · [Side](mug-reopened.png) · [Opening](mug-high.png) | 6,049 / 2,937 | 4,914.13 |
| [Stool](../../../../game/content/objects/stool-g1.mvx) | [Brace](stool-frame.png) · [Bevel](bevel-preview.png) | [Final](stool-final.png) · [Side](stool-reopened.png) · [Seat](stool-high.png) | 25,882 / 1,220 | 25,408.3 |
| [Flower](../../../../game/content/objects/flower-g1.mvx) | [Bent stem](stem-preview.png) | [Final](flower-final.png) · [Side](flower-reopened.png) · [Petals](flower-high.png) | 2,501 / 780 | 2,187.06 |
| [Stove](../../../../game/content/objects/stove-g1.mvx) | [Local paint](stove-paint.png) | [Final](stove-final.png) · [Side](stove-reopened.png) · [High](stove-high.png) | 843,241 / 9,332 | 838,547 |

The first [full ring handle](intruding-grip.png) extended into the mug. The revised half-ellipse grip attaches on the outside. The [first petals](first-petals.png) left large gaps, so a diagonal leaf operation added a second staggered course one cell thick. The stool retained its square legs and brass pins. The first version reused four narrow brace strips that met their neighbours along edges only. The shared-face test found five components. Turning the continuous slopes against the legs and apron and rebuilding through the GUI brought that count to one. A single cell at 256 per metre is 3.90625 mm wide. The mug and flower retain this pitch. The stool and stove retain 128 cells per metre.

## Geometry controls

The [fitter](../../../../tools/voxel_profiles.hpp) compares sampled cross sections with masks of existing oriented cuts, air and full cells. The score uses 64 sample disagreements and a five-sample penalty on axis-aligned slabs to reduce abrupt risers. Equal scores favour the smaller area error. A fitted cross section repeats along its extrusion axis. No new template or serialization type was needed. The 1:1 ramp uses a coherent analytical diagonal. Other ratios remain open. The disk chamfer affects full cells on exposed cardinal sides. A curved wall may still show seams where support planes change. Lighting and the local appearance function are unchanged.

The [native controls](../../../../tests/voxel_profiles.inl) integrate signed tetrahedra from preview polygons and compare the accepted volume against the shared world's native fraction for each used shape and orientation. The [results](native.txt) include two different comparisons. The table uses a one-cell extrusion and 2,048 angular positions. The targeting service traces toward the outer wall and, for the annulus, outwards from the empty centre. Each reference cube control uses the same target radius, pitch and wall width as the fitted control.

| Target | Ideal volume | Cube volume | Fitted volume | Mean absolute radial error in cells, cube → fit | Peak radial error, cube → fit |
|---|---:|---:|---:|---:|---:|
| Annulus, diameters 25 and 21 | 144.513 | 140 | 144.705 | 0.206 → 0.076 | 0.645 → 0.394 |
| Solid, diameter 52 | 2,123.72 | 2,128 | 2,125.60 | 0.215 → 0.066 | 0.603 → 0.395 |

These measurements compare accepted geometry with the source form. Actual volume in cubic metres equals the occupied cell equivalents divided by the cube of the cells-per-metre scale. A palette colour alone establishes no physical material. Tests also check ramp volume in all 24 orientations, 191 ray heights across cell seams, quarter-ellipse radii one to three and refusal of invalid widths and dimensions. A flood using an 8 × 8 shared-face sample found one component each for the revised mug, flower and stool. The stove comparison found exactly two changed palette indices, unchanged templates, unchanged palette and unchanged occupied coordinates. The sample controls cannot guarantee watertightness for arbitrary profiles or continuity of sub-sample features.

The [seven-format conversion run](formats.csv) reproduced the [earlier occupied locations](../../c3h-II/voxel/formats.csv) for the 96-cell filled pulley, 38,444 cells in 72 chunks. OBJ uses the native reader. The six other formats used Blender 5.1.2. Colours still vary between loaders. The tested converter keeps full cells. Replacing arbitrary imported triangles with an extruded profile requires detecting a valid extrusion, preserving material boundaries and checking openings across the entire depth. This first fitter accepts explicit brush dimensions.

## Editing costs

The [preview implementation](../../../../tools/voxel_preview.inl) stages a complete candidate object and derives exposed faces for changed chunks and adjacent chunks whose shared faces may change. It merges these ordered spans with unchanged faces before publication. Empty or small models below 16 chunks, strokes over 1,024 changes or edits touching more than half the chunks retain complete extraction. Both paths check the old words. A forced out-of-bounds failure after a valid edit kept the original object and face list. Tests compare each resulting face, position, order and colour against full extraction before and after undo.

The [100 paired measurements](edits.csv) alternate execution order on the reference stove. Times below are nearest-rank milliseconds for the complete model and boundary transaction, including copy, edits, face preparation, replacement and release. The 240-word fitted tube crosses the origin and chunk boundaries. Profile selection and input handling, history management, redraw and presentation are outside this timer. Constructing the tube mask measured 0.069 ms median separately. Temporary data and the final face list still scale with total object size.

| Operation | Full median | Local median | Local P95 | Local P99 | Local maximum |
|---|---:|---:|---:|---:|---:|
| Single paint | 7.449 | 1.415 | 2.937 | 3.750 | 3.990 |
| Undo paint | 7.358 | 1.359 | 2.042 | 3.765 | 4.345 |
| Tube | 7.526 | 1.450 | 2.990 | 3.932 | 4.800 |
| Undo tube | 7.541 | 1.408 | 3.343 | 3.682 | 3.956 |
| Redo tube | 7.421 | 1.412 | 2.897 | 3.503 | 3.783 |

## Repeat locally

Use a configured build containing the indicated targets. The desktop driver opens a visible window. Omit the destination for a new test directory on each run. Set `SPATIAL_BLENDER` before running the optional format comparison.

```powershell
cmake --build build-i-art --target voxel_object voxel_preview_tests voxel_mesh_tests
ctest --test-dir build-i-art -R '^voxel_(preview|mesh)$' --output-on-failure
.\build-i-art\voxel_preview_tests.exe --edits
foreach ($case in 'mug','stool','flower','stove') {
    powershell.exe -NoProfile -File tests/MakerDesktop.ps1 -Build build-i-art -Case $case -Fitted
}
.\tests\voxel_formats.ps1 -BuildDir build-i-art
```
