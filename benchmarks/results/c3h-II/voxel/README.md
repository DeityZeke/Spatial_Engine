# Full MVX1 editing and conversion checks

1 January 2027 · Windows x64 · Ryzen 7 7800X3D · Clang 23.1.8 Release · [Maker guide](../../../../docs/Make_Voxel_Object.md) · [Template IDs and visual guidance](../../../../examples/VOXEL_ART_DIRECTION.md#editing-full-mvx1-objects)

## What survived editing

The [shared content reader](../../../../game/content/authored.cpp) accepts the compact full MVX1 layout used by the reference and the maker. It checks scale, named palette, library versions, pivot, chunk coordinates, material indices, template IDs, rotations and complete record consumption. It retains source chunk order. Unrecognized metadata and unsupported pivot or shape conventions fail admission. The parser accepts the documented field order and plain names only. Other equivalent JSON layouts may be rejected.

The [asset tests](../../../../tests/voxel_mesh.cpp) read the [original cast-iron stove](../../../../examples/Cast_iron_stove.mvx) into memory and edited a copy. The [native run](native.txt) found 843,241 occupied cells, 9,332 of them shaped, in 497 nonempty chunks. A no-op save was byte-identical across all 1,079,179 bytes. The separately implemented fixture reader produced the same inspection image. Changing one shaped cell's palette index preserved the header and orientation. Restoring its original word after reopening gave exact equality with all original blocks. A separate replacement test removed an old chunk and added a new one across signed coordinates. Byte identity is a measured result for this fixture. Re-encoding another file can change its compression.

The [preview tests](../../../../tests/voxel_preview.cpp) used signed tetrahedra to integrate the actual clipped face polygons. The cube, slabs, ramps, bevel, corner cut and five-plane rounded edge agreed with analytical volumes within 10⁻⁶ cell volumes. The sixteen-plane rounded corner has a broad volume bound between 0.8 and 1. All fifteen templates kept the same volume under all 24 cube rotations. A front view selected the two opposite halves of a wedge before and after a half turn. Pixels above a thin slab remained unoccupied. A seeded block of mixed shapes across signed chunk boundaries matched the straightforward per-face lookup in face order, identity, cell and display colour.

## Mesh regression

The [seven-format run](formats.csv) used the [pulley fixture](../../../../tests/voxel_fixture.py), direct OBJ, and Blender 5.1.2 for FBX, BLEND, GLB, GLTF, PLY and STL. Each input used 96 cells on the longest side, 128 cells per metre and enclosed fill. Every output reopened with **38,444 occupied cells in 72 chunks**. An independent PowerShell reader compared every occupied location and signed chunk key, reproducing the [previous occupancy digest](../../c3h/voxel/formats.csv). OBJ, BLEND, GLB and GLTF produced identical bytes. FBX produced a different palette assignment. PLY and STL matched each other. This one fixture establishes no universal equivalence between import formats.

## Full stove editing cost

The simplified [baseline](profile.csv) looked up the neighbouring chunk through the ordered map for every axis-aligned face. The [revised pass](profile-after.csv) resolves six adjacent chunks once per chunk, reads other neighbours directly and skips enclosed full cells. Both passes returned 232,529 faces. The second version still rebuilds the complete boundary for each accepted edit.

Each column below uses nearest-rank percentiles over 100 samples in milliseconds. Raw CSV entries are in microseconds. Each sample loaded the reference, prepared its boundary, drew a 1080 × 640 CPU colour, depth and picking buffer and repeated a fixed edit sequence. The original and revised runs were sequential on a working desktop.

| Operation | Original median | Revised median | Revised P95 | Revised P99 | Revised maximum |
|---|---:|---:|---:|---:|---:|
| Open original file | 3.98 | 3.86 | 4.95 | 5.27 | 5.71 |
| Build full preview boundary | 72.85 | 7.13 | 8.22 | 11.66 | 15.62 |
| Draw preview buffers | 9.18 | 9.47 | 10.06 | 12.29 | 12.95 |
| Repaint one cell | 74.10 | 8.67 | 11.75 | 17.59 | 22.98 |
| Set rotated wedge | 74.13 | 8.58 | 10.14 | 15.41 | 16.73 |
| Restore original word | 73.80 | 8.50 | 10.90 | 15.62 | 16.36 |
| Repaint 256 occupied cells | 74.58 | 8.37 | 10.09 | 12.30 | 13.93 |
| Reverse those 256 changes | 75.26 | 7.93 | 10.22 | 11.23 | 11.71 |
| Apply the 256 changes again | 74.56 | 8.82 | 10.48 | 13.86 | 20.71 |
| Validate and publish temporary save | 8.43 | 8.31 | 9.16 | 11.25 | 11.86 |
| Reopen temporary save | 9.04 | 8.36 | 10.64 | 11.39 | 11.80 |
| Import 96-cell pulley OBJ | 10.11 | 10.00 | 11.35 | 12.91 | 17.82 |

Each edit row includes a full candidate copy, word replacements, boundary rebuild and replacement of the previous result. The benchmark applies fixed changes directly with the maker's object and preview functions. It excludes pointer event handling, history stack management, window presentation and game rendering. These measurements cannot predict continuous stroke latency. The CPU drawing median increased slightly. The boundary improvement does not establish a drawing speedup or a GPU timing claim.

Both runs retained 8,142,848 bytes of raw chunk payload and 8,388,608 bytes of reserved face storage. Sampled peak process working sets were 47,489,024 and 47,509,504 bytes respectively. These readings include other process data and are not allocator totals.

## Repeat

With the project's CMake tools on PATH, configure a Release build and run the following from the checkout. Set `SPATIAL_BLENDER` to the Blender executable before generating local test inputs. The last command consumes the OBJ generated by the format test.

```powershell
cmake --build build-ii-assets --target voxel_mesh_tests voxel_preview_tests voxel_object
ctest --test-dir build-ii-assets -R '^voxel_(mesh|preview)$' --output-on-failure
.\tests\voxel_formats.ps1 -BuildDir build-ii-assets
$file = Get-ChildItem build-ii-assets -Filter wheel.obj -Recurse | Sort-Object LastWriteTime -Descending | Select-Object -First 1
.\build-ii-assets\voxel_preview_tests.exe --profile $file.FullName
```
