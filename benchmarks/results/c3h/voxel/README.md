# Mesh import and voxel editing

On Windows 10 x64, the [authoring tool](../../../../docs/Make_Voxel_Object.md) imported the same six-spoke pulley from OBJ, FBX, BLEND, GLB, GLTF, PLY and STL. All seven at 96 cells with enclosed fill produced the same 38,444 occupied locations in 72 MVX1 chunks. The [recorded results](formats.csv) include full file and occupancy digests for each source. The independent occupancy reader expands both block encodings, keeps the signed chunk coordinates and compares all 4,096 occupied bits represented as bytes per chunk. Palette assignment varied across loaders. OBJ, BLEND, GLB and GLTF yielded byte-identical files. FBX produced different palette data. PLY and STL used the fallback brush in this fixture.

## Graphical check

The editor's own file picker and input handlers were exercised on 2027-01-01. The [original test fixture](../../../../tests/voxel_fixture.py) uses a toroidal tire and hub, a trim ring, and six separated radial spokes. It has an actual through bore and open space between spokes. All displayed geometry comes from the generated cells.

| Operation | Observed preview |
|---|---|
| Open BLEND at 96 with fill enabled. Inspect the tire profile, hub and openings. | [Three-quarter view](pulley.png) |
| Select Ember 4, paint, add an adjacent cell, erase and undo. Rotate to the front. | [38,445 cells and the two orange marks](edited.png) |
| Use Save MVX and the native file picker to reopen the result. Inspect the back at an angle. | [Edited MVX with unchanged count](reopened.png) |
| Open FBX with the picker, switch to 64 and voxelize again. | [12,712 cells in 32 chunks](fbx.png) |

The preview uses an orthographic projection of occupied cube faces. Visible pixels identify editable cell sides. The script bridge evaluates the scene's geometry with its object transforms. The output is a single static object with palette indices. There is no claim of animated export, exact physical volume, or a live world placement.

## Repeat

The local run used LLVM-MinGW Clang 23.1.8, Ninja, Release and Blender 5.1.2. The optional external binary was the [official portable Windows x64 build](https://download.blender.org/release/Blender5.1/blender-5.1.2-windows-x64.zip), checked against the [published checksum](https://download.blender.org/release/Blender5.1/blender-5.1.2.sha256). The importer launches Blender as an external process. No Blender code or binary is included in the repository.

```powershell
cmake -S . -B build-hmesh -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release -DSPATIAL_PREVIEW=OFF
cmake --build build-hmesh --parallel 4 --target voxel_object voxel_mesh_tests
ctest --test-dir build-hmesh --output-on-failure -R '^voxel_mesh$'
$env:SPATIAL_BLENDER = 'C:\Program Files\Blender Foundation\Blender 5.1\blender.exe'
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File tests\voxel_formats.ps1 -BuildDir build-hmesh
```

The [native checks](../../../../tests/voxel_mesh.cpp) need no Blender installation. They cover independent cube and sheet counts, open-shell leakage, projected diagonal boundaries, a concave corner, reversed winding, axis conversion, negative indices, invalid meshes, corrupted data, deterministic raw and compressed chunks, re-editing and overwrite refusal. The [optional seven-format check](../../../../tests/voxel_formats.ps1) creates fresh files in a unique build subdirectory, invokes the actual CLI, reopens every result and compares its occupancy. General scenes with other exporter versions, linked external resources or degenerate geometry have no universal compatibility guarantee.
