# Make Voxel Object

[MakeVoxelObject.cmd](../MakeVoxelObject.cmd) opens the Windows asset editor. Pick **Import / Open** to bring in an existing mesh. **New** starts with one editable cell. The saved file is an MVX1 object with real occupied cells, using the [cast-iron stove palette](../examples/VOXEL_ART_DIRECTION.md). The editor works outside a live game session.

![An imported wheel with a pierced hub, open spokes and brass trim](../benchmarks/results/c3h/voxel/pulley.png)

## Import and refine

1. Choose **Longest side** in cells. The default 96 cells gives a longest dimension of 75 cm. The editor fits the mesh uniformly to the chosen size at 128 cells per metre, centres it horizontally and places its base on Y = 0. Source units and the original pivot are discarded.
2. Choose a colour below the preview. Material names containing brass or gold, iron, soot or ember select existing palette entries. Other surfaces and filled interiors use the current brush. The import reads geometry and material names. Texture maps and animation are outside its scope.
3. Use **Import / Open**. Wavefront OBJ opens directly. For FBX, BLEND, GLB, GLTF, STL and PLY the editor runs a local Blender process. Save the source scene first. Blender evaluates mesh instances, transforms and modifiers in the active scene at its saved frame. The bridge also requests geometry for curves, surface objects and text where Blender can convert them.
4. Orbit with **right drag** and zoom with the **wheel**. **Fit** recentres the object. Check holes, openings and thin edges. Select **Z up** to reorient a Z-up OBJ. Blender output already uses Y up.
5. **Fill interior** fills voids unreachable from outside by six face neighbours. Leave it unchecked for a surface shell, internal rooms or sealed cavities. A small crack or sub-cell opening may disappear at coarse resolution. Increase the resolution to check again. **Voxelize** rebuilds the source with the current options. Confirm before discarding unsaved cell edits.
6. Click a visible face to **add** an adjacent cell. **Shift + click** paints that cell and **Ctrl + click** removes it. Use **Ctrl + Z** or **Undo** to reverse an edit. At least one cell remains. The status line counts occupied cells and populated chunks.
7. **Save MVX** or **Ctrl + S** writes an editable object. **Import / Open** or **Ctrl + O** reopens it. The saved content is independent of the source mesh, and no Blender install is needed to reopen it. Retain the source mesh for later re-voxelization.

## Blender setup

The [bridge](../tools/voxel_blender.py) was exercised with Blender 5.1.2 on Windows. Use trusted local scenes. The process starts with factory settings, automatic scripts disabled and offline mode enabled. A large scene can take time to load and the editor waits during conversion. Blender is an optional external application. No Blender libraries are bundled in the executable.

Set `SPATIAL_BLENDER` to the full executable path to select a particular installation. Windows also checks the SpatialEngine tools cache for portable 5.1.2, Blender Foundation folders under Program Files, and PATH. For example, from PowerShell in the project root, with an installed copy, run

```powershell
$env:SPATIAL_BLENDER = 'C:\Program Files\Blender Foundation\Blender 5.1\blender.exe'
.\MakeVoxelObject.cmd
```

## Command line

```powershell
.\MakeVoxelObject.cmd .\my-wheel.obj .\wheel.mvx --cells 128 --solid --material 6
.\MakeVoxelObject.cmd .\mechanism.fbx .\preview.mvx --cells 96 --view
.\MakeVoxelObject.cmd .\workshop.blend .\workshop.mvx --cells 160
.\MakeVoxelObject.cmd .\wheel.mvx --check
.\MakeVoxelObject.cmd .\wheel.mvx
```

A single source path opens it for editing on Windows. Two paths convert and exit. Add `--view` for an editable preview after saving, `--z-up` to rotate the input or `--solid` for an enclosed fill. `--material` takes a palette index from 1 to 16. `--cells` accepts 4 to 192. `--check` imports and validates through the engine inspection path without writing output. A pre-existing destination requires `--replace`. The CLI refuses a source and output that refer to the same file.

The launcher prefers `build-unified/voxel_object.exe` together with `voxel_blender.py`. On source checkouts it can [build the tool](../tools/voxel_build.ps1) separately. A configured C++ build can run `cmake --build <build-directory> --target voxel_object voxel_mesh_tests` with the graphical game disabled. Ship the bridge next to the tool. The CLI has a Linux process path that remains untested in this Windows run.

## Scope

The [converter](../tools/voxel_mesh.cpp) triangulates simple planar OBJ polygons, including concave faces and positive or negative references. It tests triangle intersection against each candidate cell. The result contains full cells with discrete palette indices. Curved and inclined source surfaces are approximated at the chosen resolution. The conversion makes no claim to preserve exact mass, microscopic seams, smooth normals or analytical planes. Colour selection does not supply a working combustion or mechanical definition.

The [editor](../tools/voxel_editor.inl) displays exposed faces of the same occupied cells it edits. Its MVX input is deliberately limited to this tool's full MVX1 layout, fixed palette, pivot and cube cells. Other MVX variants and shaped assets are rejected to protect their metadata. The game inspection adapter can consume the resulting chunks. Saving an asset does not place it in Riverlands.

The converter bounds OBJ and MVX input at 192 MiB, source scenes for Blender at 512 MiB, polygon length at 256 corners, vertex count at four million and triangle count at two million. Excessive projected work, invalid indices and degenerate faces cause an error. The interactive preview accepts up to 1.5 million exposed faces. Each edit uses coordinates from −256 through 255 on each axis, at most 8,192 chunks and ten million occupied cells. For a heavy model, isolate the desired object in Blender, triangulate it, simplify duplicate surfaces and try a lower resolution.

[Verification, screenshots and reproduction](../benchmarks/results/c3h/voxel/README.md) cover mesh import, native editing and save admission.
