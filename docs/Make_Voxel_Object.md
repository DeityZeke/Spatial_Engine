# Make Voxel Object

## Fabric and wicker

Open **MakeVoxelObject.cmd** and select the brush near the bottom of the list. Pick a base paint, enter the trim palette number and set spacing in cells. X runs across the folds, Z along them. Preview the form, use **Apply XYZ**, then switch to **Box** for local paint or erase. The saved MVX contains the finished cells, face treatments and appearance. Keep the [desktop recipes](../tests/HouseMaker.ps1) for rebuilding a variant.

| Brush | Suggested size X × Y × Z | Controls and construction |
| --- | --- | --- |
| Pleated cloth | 90 × 10 × 112 at 256 cells/m | Pick 19 and trim 20, spacing 18. Enable smooth fold crests. A single vertical cell measures 3.90625 mm. |
| Draped cover | 116 × 24 × 150 at 128 cells/m | Pick 20 and trim 19, spacing 16. The two outside edges hang down to the base. Allow room beyond the mattress. |
| Cushion | 62 × 16 × 42 | Pick 22, trim 19. Rounded corners, pinched sides, piping and dimples use the box proportions. |
| Woven basket | 58 × 32 × 46 | Pick 17 and trim 18, spacing 5. Inspect the openings and flared rim from above. Add an arch for a handle. |
| Tied sack | 42 × 57 × 38 | Pick 17 and trim 18, spacing 12. Inspect the gathered opening, tie and vertical seam. |

For a woven look choose **Shared 3D → Fabric**, repeat 128 mm, strength 76. Apply per-paint overrides on mixed pieces. The cloth shape works with any paint. [Studio comparison](Asset_Library.md#household-studio)

Use 6–48 cells between folds and 4–48 for basket and sack spacing. Start with a box of at least 12 × 4 × 8. Baskets need 24 × 12 × 24 and sacks need 18 × 20 × 18. The dimensions cap at 256 per side and each stroke at 131,072 occupied cells. The three volume brushes also limit the enclosing box to 450,000 cells. Keep the form clear of existing geometry. Sheet height bounds the relief, which depends on spacing. Very short runs can stay flat. The crease brush uses complementary 1:2 planes. Smoothing changes only selected face normals. Thickness along the surface normal varies with slope. No cloth solver runs.

## Make a stone

Save your draft first. **New stone** starts a new mineral palette at the current resolution. Pick a material in the first row. **Stone by mineral** chooses a starting form, or choose **Fractured**, **Weathered**, **Layered**, **River pebble**, **Mossy** or **Column**. The lower palette row supplies accents and two moss paints.

Try granite at 128 cells/m, size **54 × 39 × 46**, corner **0,0,0**, seed **893**, **8** sides, **34** bevel, **82** rough, **85** split, **0** sand. Choose **Preview**, change the seed to compare, then **Apply XYZ**. Switch to **Box** to paint or erase. Undo, inspect the silhouette and save as MVX. Reopening restores editable cells, appearance and finishing. Keep a separate note of generation settings for another variant. [All twelve recipes](../tests/StoneMaker.ps1) · [See the results](Asset_Library.md#stone-studio)

- X/Y/Z control proportions. Use at least 8 × 5 × 8, at most 256 per axis and 131,072 cells in the enclosing box. Keep within the editing region and clear of existing cells.
- **Sides** sets 4–16 supporting planes. **Rock seed** selects 1–65535 and controls orientation, lean, break direction and variation. The percentages run from 0 to 100. **Bevel** shapes shoulders, toe and exposed beds. **Rough** varies the perimeter and surface. **Split** deepens a directional break. Responses depend on the form.
- **Sand** sets how far up the exposed radial wall to finish. Give X and Z the same size. Unequal sides retain hard facets. Finishing changes shading alone. Use the existing selection tools for further local cuts and sanding.

The generator samples a bounded field and fits native cut planes. It keeps the connected region around the deepest cell, using shared face samples to discard unsupported fragments. A very narrow valid connection may also be lost. Inspect fine features after applying. The older seeded cutting tool remains available.

**G1g workflow** · [Edit the crown](Asset_Library.md#crown-controls) after placing the native blade. Use W to check the grouped approximation against your actual cells and K to refresh the shelf. The [serving dish recipe](../tests/OrchardMaker.ps1) uses a hollow turned section at 128 cells/m, ivory body and four blue courses at layers 0, 5, 8 and 10. Use / in furniture mode to place the saved dish.

**G1f workflow** · Open a copy of a [shelf part](Asset_Library.md#botanical-shelf) in Maker, edit the relief and paint, inspect from both sides and save. For Studio K, preserve the centred contiguous mid-plane section, X length 8–64 cells, even Z width 2–32 and Y layers 0–1. Keep each file within 65,536 bytes. Retain the base socket at X zero and the Z centre. Use [Y, P and E](Asset_Library.md#attached-grove) to inspect both the complete native part and its sampled control, then use L to see placements and F for trees. F7 saves the embedded files. K deliberately rebinds the shelf. Preserve the originals before changing the installed shelf.

For the [G1e botanical shelf](Asset_Library.md#botanical-shelf), start with **Leaf ridge** or **Petal cup** at 256 cells/m. Use a lower corner of 0,0,0 and dimensions 32,2,16 for a broad leaf. Switch to **Box → Erase** and notch matching sides, retaining the midrib. Save a separate working copy. Preview reads a single centred section at mid-height of layer zero, sampled at 33 stations along X. Fit within 64 × 2 × 32, choose an even Z width and keep one continuous interval through the centre at every station. The original ridge, thickness and material stay in the saved model. To replace a shelf part back up its installed file, save the revision under that name in objects/parts and press **K** in the plant editor. F7 embeds the selected sources.

For the [jar pair](Asset_Library.md#orchard-additions), use **Turn 16 sides**, 32 × 25 × 32, flat run 5 and the [station sequence](../tests/OrchardMaker.ps1). Keep the wall and bore on the same axis. Finish the belly selectively or erase one quadrant of the uppermost course and add a raised slip pattern. The original urn has quarter-turn symmetry with more conspicuous facet changes.

For the [G1d models](Asset_Library.md), open a chair or mallet, select a paint and choose **Read paint**. Set **Detail**, family, intensity, repeat and axis. **Apply look** sets a shared base for the object. **Set paint** overrides only the selected slot. Use **Original** with **Set paint** to remove one override. Switching the entire object to Original or using **Reset all** clears overrides. Toggle **Material variation** off for a reversible uniform comparison. Save and reopen to inspect both directions. For procedural plants use [Studio](Asset_Library.md#plant-recipes).

## Profiles and material detail

Use **Add** with the profile list on a blank object. Switch back to **Box** for regional painting and erasing. Set dimensions and lower XYZ, preview and stamp. Rotate the camera to check the side as well as the top. Save the occupied result and reopen it. The brush parameters are working controls. The saved file does not retain an editable construction history.

* For the blue-rimmed bowl use 128 cells/m, **Turn 16 sides**, 36 × 13 × 36 at −18, 0, −18 and Wall 4. Enter `9/0 9/0 10/7 11/8 12/9 13/10 14/11 15/12 16/13 17/14 18/15 18/16 18/16 18/16`. Paint the bottom and last two courses separately. Select just the upper three layers to sand the bore. See the [profile and section checks](../benchmarks/results/g1c/README.md).
* Turn takes one **outer/inner** pair per boundary from bottom to top. Give Y + 1 pairs. Use an even square section. Wall sets the first flat run in an octant. Minimum nonzero radius is Wall for 8 sides and Wall + 3 for 16. Leave at least two cells between radii. Zero inner radius makes a solid course. The first positive inner radius opens a floor at that boundary. Keep it open thereafter. Each continuing radius changes by at most one per layer. Use separate stamps for a lid, handle or foot.
* **Rock cuts** needs empty space, at least 12 × 8 × 12 and seed 1–65535. Compare 36 × 33 × 36 at seed 83 and 84. Keep the same blank when testing a seed. The tool tries shallower compatible cuts if a plane crosses an unsupported case. Use ordinary selective cuts to refine it.
* At 256 cells/m try **Taper stem** 8 × 56 × 2, **Rising leaf** 15 × 6 × 6 and **Rosette 8** 28 × 2 × 28. Save each, then [assemble components](Component_Library.md). Keep the pitch identical. Check leaf contacts after mirroring.
* **Detail** selects the pattern. Choose family, strength, repeat length and axis, then **Apply look**. **Material variation** switches it off. **Original** returns to cell variation. Inspect the same object in [Room Studio](../game/gameplay/Authored_scene.md#room-studio) with **F2**. See [material appearance](Material_Appearance.md) for sampling limits.

## Earlier controls

[Open MakeVoxelObject.cmd](../MakeVoxelObject.cmd) to build, assemble or voxelize an object. [Studio](Application_Lifecycle.md#object-studio) → **PgDn → G → F6 → PgUp** shows the new and previous pieces in daylight. Press **PgDn** to advance. The size deck at **0 → O** preserves earlier controls.

![Attaching a reusable handle to the open cup](../benchmarks/results/g1a/maker/joined-grip.png)

## Start with a brush

1. Choose **New**. Pick **1/128 m** for furniture or **1/256 m** for finer objects such as the mug. Choose before adding the first cell. Opened assets retain their own pitch.
2. Choose a shape on the left and a material along the bottom. Try **Cube** and **Oak**. Use **Size X / Y / Z** of **12, 2, 12** and a lower corner of **0, 0, 0**. Select **Preview**, then **Apply XYZ**. This makes a 93.75 × 15.625 × 93.75 mm block at 128 cells per metre.
3. Set the size to **2, 8, 2** and the lower corner to **0, 2, 0**. Use **Preview** to frame the new post with the block. **Apply XYZ** adds it. Change X to **10** and apply again for a second post. Use **Fit** or **F** to centre the whole object.
4. Alternatively click a visible face. The brush starts just outside that surface along its dominant normal axis. It centres across the face with a positive bias for even widths. **Snap cells** rounds the lower corner on each axis to a multiple of the selected increment. Typed coordinates bypass snap. **Add** fills only empty cells. A partial shape already owns its cell. Change it with erase and add.
5. **Paint** or **Shift + click** changes the palette entry and retains the shape. **Erase** or **Ctrl + click** clears occupied cells. **Pick** samples a cell and highlights it, copies shape, orientation, palette and coordinates, then returns to Add. The green preview marks eligible additions or paint. Red indicates erasure. **Esc** hides the coordinate preview. **Ctrl + Z / Y** undo or redo up to 64 brush operations. The variation setting is separate from brush history.
6. **Right drag** turns the object with the mouse. **Middle drag** pans and the wheel zooms. Use **Front**, **Side**, **Top** or **3D** to reset the angle. The **X +**, **Y +** and **Z +** buttons turn every template in the brush by one positive quarter turn. **Q / E** turn around Y. **Reset** restores orientation 0.
7. **Save MVX** or **Ctrl + S** opens Save As. **Open / Import** or **Ctrl + O** reopens the asset. Always work on a copy of a reference model. Empty scenes cannot be saved.

## Cut and finish

![Maker shows removed material in red on the second set of cuts](../benchmarks/results/g1b/maker/sixteen-refine.png)

1. In a blank object, add an oak cube brush of size **24, 5, 24** at **0, 0, 0**. Switch to **Top**. **Select bounds** fills the coordinate fields from the whole model. For a local edit, type the lower corner and size of just the affected box.
2. In **Shaping**, choose **Cut corner 1:1**, plane **XZ**, corner **High / High**, depth **7**. This targets the high X and high Z edge along Y. **Preview** shows removed front material in red over the retained solid. **Apply XYZ** commits. **Undo** restores the square.
3. Choose **All corners** and apply at 7 for an octagon. Keep the same box and apply **Refine pair 2:1** at **9** for sixteen sides. Try just one quadrant first. **Cut first** and **Cut second** can shave the two ends independently. XY and ZY change the section axes. Depth is an integer threshold on inward distances u + v, 2u + v or u + 2v. An incompatible in-cell intersection refuses the entire stroke. Change the depth or trim a different region.
4. For a sloping upper edge on that extrusion set size **24, 1, 24** at **0, 4, 0** and choose **Bevel top layer**. Check in **3D**. This trims a complete matching eight or sixteen sided XZ course by one cell in height. A broken, hollow or mismatched layer can be refused.
5. Open a copy of [the approved mug](../game/content/objects/mug-mod.mvx). Choose **Sand outside**, XZ, **All corners**, size **26, 20, 26** at **−13, 4, −13**. Include the full diameter so the section centre is correct. Choose a quadrant or shorten the height for a smaller patch. **Finish mask** shows eligible treated faces in turquoise. Preview, apply, turn the mask off and orbit. **Sand inside** targets inward sides of a bore.
6. **Restore flat** with size **13, 20, 26** at **0, 4, −13** clears the positive X half by box. Undo and redo, **Save MVX** to a fresh file and **Open / Import** it. A later cut clears treatment in reshaped cells. Paint keeps the finish. Return to **Use brush / part** for ordinary assembly.

Use a selection up to 256 cells per axis and 131,072 cells in total. A finish covers one side class per cell. It adjusts lighting on near-radial side faces. Caps, mismatched normals and unselected surfaces stay flat. See [the comparisons and limitations](../benchmarks/results/g1b/README.md). In Studio use **PgDn → B → F6 → PgUp** and cycle with **PgDn**.

### Inspect the entrance study

Open [landing.mvx](../game/content/objects/landing.mvx) with **Open / Import**. This full assembly exceeds the single-part placement limit. Compare the two treads with the long slope across their shared threshold. The [entry study](../benchmarks/results/g1b/README.md#entry-study) includes an isolated Studio replay and dimensions.

### Small botanical parts

Try **Curved rod** at 8 × 40 × 2 (even X from 6 to 16, Y at least four times X, Z exactly 2). Use **Leaf ridge** at 18 × 2 × 8 or **Petal cup** at 13 × 2 × 6. Choose even Z of at least 4 and X at least twice Z. Y of 1 gives the flat control. Save each independently and place with the [Library](Component_Library.md). Check there is actual contact at the narrow end.

## Shapes, size and appearance

The [25 cell templates](../engine/geometry/cell_shapes.hpp) use the existing 24 cube rotations. IDs 0–8 are cube, half slab, wedge, corner ramp, bevel, faceted round edge, faceted round corner, low ramp and corner cut. IDs 9–14 are 1/8, 2/8, 3/8, 5/8, 6/8 and 7/8 slabs. Click the **Shapes 1 / 2** heading to see IDs 15–20, High ramp, Quarter disk, Disk side, Disk corner, Simplex and Tri bevel. IDs 21–24 cut four offsets of the same 2:2:1 plane. Click **Modules 2 / 2** to return. Use **Cell lines** to inspect the seams. The top readout separates occupied cell count from actual volume. The cuts change occupied volume within a cell. A rotated slab can cover a wall. Rounded edges use planar facets.

Box, vertical cylinder, hollow ring and ellipsoid are brush footprints. They repeat the selected cell template within the chosen XYZ dimensions. Ring walls are about one cell thick. Brush dimensions are bounding dimensions in cells, with a 131,072-cell box limit. A large wedge brush repeats small wedges. The asset stores one uniform pitch per file and permits partial occupancy. There is no native mixed-resolution storage or automatic simulation resolution change.

New assets have 24 palette entries. The original iron, brass and ember tones are joined by oak, walnut, ceramic, stem, leaf, petal and pollen colours. **Material variation** toggles a correlated brightness change calculated from local coordinates. It follows rotated instances. [Compare the uniform and varied surfaces](../benchmarks/results/c3h-II/README.md). Colour and measured palette volume alone confer no mass or fuel supply.

## Modular profiles

Choose **Brush tools** in the Library, **Add**, a swatch and a profile from **Brush**. Start at **Reset**. The table gives local sizes. With a quarter turn, enter the corresponding world XYZ extents. **Preview** shows the proposed cells. **Apply XYZ** commits them as one undo step. With a component selected the part supplies the geometry.

| Brush | Size XYZ | What to try |
| --- | --- | --- |
| Modular disk | D, height, D | Try 2 × 1 × 2 and 3 × 1 × 3. Use Top to compare the sixteen sides. For a shaft, use 10 × 36 × 10. |
| Modular tube | D, height, D | Wall ≥ 2. Leave a bore at least four cells across. Both ends are open. |
| Modular arch | D, D/2, depth | Use an even D and the same wall rule. Place 48 × 24 × 8 on two six-cell posts with Wall 6. |
| Modular grip | D/2, D, depth | Another half tube. The flat ends face −X. Try 9 × 18 × 4 with Wall 3. |
| Modular rim | D, 1, D | A solid octagonal cap with a one-layer chamfer. Use a wider tube for an open lip. |
| Tapered rod | D, height, D | Straight octagonal shaft, then a 1:1 taper for the final Wall layers. Try 18 × 30 × 18 with Wall 6. Wall must fit the height and stay below floor(D/2). |
| Faceted knob | D, D, D | Intersect three octagonal sections. Try 18 × 18 × 18. The broad flats remain visible. |

D is 2–256 cells, with a minimum of 4 for the rim and taper. Each axis is at most 256 and the bounding box budget is 131,072 cells. Extend a solid or hollow extrusion by starting another matching course at the first free layer. Check the shoulder when joining unlike sections. A different diameter or octagonal cap can leave an intentional step. [Actual sections and errors](../benchmarks/results/g1a/profiles/README.md).

### Assemble the new mug

Start at **1/256 m** and use **Modular grip**, Glaze, size 9,18,4 at 0,0,−2 with Wall 3. Save it as a part. Choose **New** and the same pitch. Work up from the foot with the following settings.

| Brush | Swatch | Size | Lower corner | Wall |
| --- | --- | --- | --- | --- |
| Modular disk | Glaze | 22,2,22 | −11,0,−11 | — |
| Modular disk | Ivory | 26,2,26 | −13,2,−13 | — |
| Modular tube | Ivory | 26,16,26 | −13,4,−13 | 2 |
| Modular tube | Glaze | 26,2,26 | −13,20,−13 | 2 |
| Modular tube | Ivory | 26,2,26 | −13,22,−13 | 2 |
| Modular tube | Glaze | 28,1,28 | −14,24,−14 | 3 |

**Load part...** opens your saved grip. Alternatively select the packaged handle in Library. Reset rotation and use one copy at **13,4,−2**. Preview, apply and save under a different name. Reopen it and check the open bore, both joints and the space for a finger. [Repeat and mirror parts](Component_Library.md) or [inspect the finished examples](../benchmarks/results/g1a/README.md).

## Fitted profiles

Open the **Brush** menu for fitted profiles. Select **Add**, choose a material, set the dimensions and use **Preview** before **Apply XYZ**. The fitted brush chooses native shapes and orientations along the boundary. Clicking a template in the side panel returns to the ordinary box brush. The **Wall / stem** field is measured in cells. Enter a positive integer. It sets wall width, stem width or diagonal leaf width where indicated below.

**Try making a mug.** Start with **New**, pitch **1/256 m**, orientation **Reset** and wall **2**. Make the following additions in order. **Size** and **Lower corner** are XYZ triples. Choose **Fit** and look down through the open rim before adding the handle.

| Brush | Material | Size | Lower corner |
|---|---|---|---|
| Fit cylinder | Glaze | 21, 2, 21 | −10, 0, −10 |
| Fit cylinder | Ivory | 25, 2, 25 | −12, 2, −12 |
| Fit tube | Ivory | 25, 19, 25 | −12, 4, −12 |
| Fit tube | Glaze | 25, 2, 25 | −12, 23, −12 |
| Grip arc, wall 3 | Glaze | 9, 16, 3 | 13, 5, −1 |

The result has a nominal 97.66 mm outside diameter and a 7.81 mm wall. [The illustrated version](../benchmarks/results/c3i/maker/README.md) divides the top few courses into additional colour bands. The base is a separate operation. A tube alone is open at both ends.

| Brush | Form at orientation 0 |
|---|---|
| Fit cylinder | Ellipse in XZ, extruded through Y. Equal X and Z give a circular target. |
| Fit tube | Same outer ellipse with both inner diameters reduced by twice the requested wall. Leave room for a central opening. |
| Slope 1:1 | Solid rising along X up to Y, repeated through Z. Use equal X and Y sizes. Reverse with quarter turns. |
| Fillet XY | Quarter ellipse with the centre at the lower X and Y corner. X and Y set the radii and Z sets length. Try radii from 1 to 3 cells. |
| Leaf / petal | A tapered sine outline along X, widest across Z at the centre. Use Y = 1 for a thin petal. |
| Bent stem | An S-shaped profile along Y within the X range, extruded through Z. Wall sets stem width. |
| Grip arc | The right half of an elliptical tube in XY. X sets reach, Y sets outside height, Z sets depth. Wall sets band width. |
| Leaf diagonal | A tapered diagonal across a square XZ footprint, with width from the wall field and thickness from Y. Rotate about Y for other diagonals. |
| Bevel disk | A one-cell-thick XZ disk with top chamfers on exposed full cells. Add over a cylinder to soften the rim. |

Quarter turns rotate the fitted form inside the typed XYZ box. Dimensions stay on the displayed axes. For example, **X +** makes the fitted tube run along Z. Use equal X and Y for a circular opening in that orientation. Preview identifies the actual eligible cells, including the spaces that remain open. **Paint** and **Erase** affect the whole existing cell at each selected location. They cannot cut away a fraction of an existing cell. Pick or reselect a regular template when you need direct placement.

The [profile fitter](../tools/voxel_profiles.hpp) samples an 8 × 8 cross-section within each cell, approximates each boundary with a single rotated convex template, then repeats it along the third axis. A 1:1 ramp instead uses exact full cells and aligned diagonal wedges. The asset stores the resulting cells. It has no live curve parameters. Facets remain visible and very narrow gaps or tapering tips can change or disappear. Check thin features from several directions. Preview and saved material quantities follow the chosen templates, so dimensions of an ideal cylinder alone do not establish its volume.

## Import and refine

1. Choose **Mesh cells** for the longest side in cells. The default 96 cells gives a longest dimension of 75 cm at 128 cells per metre or 37.5 cm at 256. The editor fits the mesh uniformly to the chosen size at the selected pitch, centres it horizontally and places its base on Y = 0. Source units and the original pivot are discarded.
2. Choose a colour below the preview. Material names containing brass or gold, iron, soot or ember select existing palette entries. Other surfaces and filled interiors use the current brush. The import reads geometry and material names. Texture maps and animation are outside its scope.
3. Use **Open / Import**. Wavefront OBJ opens directly. For FBX, BLEND, GLB, GLTF, STL and PLY the editor runs a local Blender process. Save the source scene first. Blender evaluates mesh instances, transforms and modifiers in the active scene at its saved frame. The bridge also requests geometry for curves, surface objects and text where Blender can convert them.
4. Orbit with **right drag** and zoom with the **wheel**. **Fit** recentres the object. Check holes, openings and thin edges. Select **Z up** to reorient a Z-up OBJ. Blender output already uses Y up.
5. **Fill interior** fills voids unreachable from outside by six face neighbours. Leave it unchecked for a surface shell, internal rooms or sealed cavities. A small crack or sub-cell opening may disappear at coarse resolution. Increase the resolution to check again. **Voxelize** rebuilds the source with the current options. Confirm before discarding unsaved cell edits.
6. Save the result as MVX to continue editing independently of Blender. Keep the original mesh if you want to convert it again.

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

A single source path opens it for editing on Windows. Two paths convert and exit. Add `--view` for an editable preview after saving, `--z-up` to rotate the input or `--solid` for an enclosed fill. `--material` takes a palette index from 1 to 24. `--cells` accepts 4 to 192. `--check` imports and validates through the engine inspection path without writing output. A pre-existing destination requires `--replace`. The CLI refuses a source and output that refer to the same file.

The launcher prefers `build-unified/voxel_object.exe` together with `voxel_blender.py`. On source checkouts it can [build the tool](../tools/voxel_build.ps1) separately. A configured C++ build can run `cmake --build <build-directory> --target voxel_object voxel_mesh_tests` with the graphical game disabled. Ship the bridge next to the tool. The CLI has a Linux process path that remains untested in this Windows run.

## Scope

The [converter](../tools/voxel_mesh.cpp) triangulates simple planar OBJ polygons, including concave faces and positive or negative references. It tests triangle intersection against each candidate cell. The result contains full cells with discrete palette indices. Curved and inclined source surfaces are approximated at the chosen resolution. The conversion makes no claim to preserve exact mass, microscopic seams, smooth normals or analytical planes. Colour selection does not supply a working combustion or mechanical definition.

The [reader](../game/content/authored.cpp) accepts compact full-mode MVX1 with zero pivot, supported 128 or 256 pitch, the original `microvoxel-studio-v2`, `spatial-modular-v1` or `spatial-shaped-v1` shape library and optional `side-v1` finish, the native rotation order and up to 24 plain named colours. It rejects unsupported metadata, formats or pivots. The [original stove](../examples/Cast_iron_stove.mvx) retains its own palette and pitch. The [placement guide](../game/gameplay/Authored_scene.md) describes how to admit an object into a development copy of the shared world. Saving an MVX alone only creates the reusable definition.

The converter bounds OBJ and MVX input at 192 MiB, source scenes for Blender at 512 MiB, polygon length at 256 corners, vertex count at four million and triangle count at two million. Excessive projected work, invalid indices and degenerate faces cause an error. The interactive preview accepts up to 1.5 million exposed faces. Each edit uses coordinates from −256 through 255 on each axis, at most 8,192 chunks and ten million occupied cells. For a heavy model, isolate the desired object in Blender, triangulate it, simplify duplicate surfaces and try a lower resolution.

[Verification, screenshots and reproduction](../benchmarks/results/c3h/voxel/README.md) cover mesh import, native editing and save admission.
