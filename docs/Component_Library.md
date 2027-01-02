# Build an object from saved parts

[G1g](Asset_Library.md#crown-controls) reuses the five blade files across prepared and direct views. The grouped shoot image is derived per variant. Use the native view to judge the source. [Dish](../game/content/objects/dish.mvx) adds a hollow two-paint ceramic profile. Both paint slots use the ceramic binding.

[G1f branch and component browser](Asset_Library.md#attached-grove) uses complete Maker display images. Several seeds share three prepared shoots per species and five native images per draft. A repeated placement also shares its specimen hierarchy. Use I to inspect one stalk and its blade in a shoot, Q to check a whole fork and P to substitute the woody blade. These nested visual instances are separate from ordinary baked stamps and physical workshop claims.

[G1e shelf](Asset_Library.md#botanical-shelf) · Open the five MVX files in Maker to inspect the authored cells. In Studio, use K to load their sections, P to compare tree profiles and T for close inspection. Changes to the shelf leave saved GARDEN2 packages intact. Twig assemblies and their preparation are shared per species and outline. Whole specimens share per species, seed and bare setting. Arbitrary plant inclinations and scaled sections are display transforms. Ordinary baked stamps retain their native restrictions.

The [library register](Asset_Library.md) gives dimensions, physical bindings and placement keys for the new models. Selecting a library part reports its unrotated millimetre envelope. Use **Preview** to see the applied rotation and repetition. Stamps keep destination paint mapping. [Studio plants](Asset_Library.md#plant-recipes) retain inclined component frames and parent sockets as a separate procedural authoring path.

[G1c plants](../benchmarks/results/g1c/README.md) reuse **shoot**, **sprig** and **corolla** from the parts folder beside [corolla.mvx](../game/content/objects/parts/corolla.mvx) at 256 cells/m. Stamp the shoot centred on the pot, add short connecting cells on opposite sides at heights 16 and 34, place the rising leaf at each join with one reflected, then centre the rosette at 56. Repaint the second rosette before stamping to vary the planting. [The desktop replay](../tests/OrganicMaker.ps1) gives exact offsets. A shared face establishes geometric continuity only. Baked stamps take the [destination appearance frame](Material_Appearance.md). For independent placements that reuse definitions use [Room Studio](../game/gameplay/Authored_scene.md#room-studio).

The **Library** row in [Make Voxel Object](Make_Voxel_Object.md) places the occupied cells of a saved MVX inside the current design. **Open / Import** replaces the current design. Use **Load part...** to add another object while keeping the first one.

## Reuse a finished piece

Saved examples include a [swept stem](../game/content/objects/parts/s-stem.mvx), ridged blade, flat petal, cupped petal, bowl and trestle. Set the pitch before placing. The flower uses 256 cells/m. The [deck group](../game/content/objects/terrace.mvx) uses 128 cells/m and repeats the [seat](../game/content/objects/seat.mvx) and bowl twice each. Its three connected groups share a single physical instance. Save a separate placement when independent movement or inventory matters.

The [component operation](../tools/voxel_components.hpp) carries finish with occupied cells, transforming the section centre, axis and face under turns and reflection. Material binding stays separate. A baked copy survives removal of its source. Treat the timings below as the original G1a measurements. See [G1b](../benchmarks/results/g1b/README.md) for finish costs.

## Make a pair of posts

1. Choose **New**. Set the pitch to **1/128 m**. Choose **Box**, **Cube** and **Walnut**. Enter **5, 49, 5** for size, **0, 0, 0** for the lower corner and press **Apply XYZ**. Save to a new file such as `post.mvx`.
2. Choose **New** again. Click **Load part...** and select the saved file. For a packaged part choose its name in the Library list instead. The controls on this row become available.
3. Set **Repeat** to **2**, **Step XYZ** to **29, 0, 0** and **Lower corner XYZ** to **−17, 0, −17**. Press **Preview**, then **Apply XYZ**. The two post origins are X = −17 and X = 12. The combined placement occupies 2,450 cells. **Undo** removes both posts together. **Redo** restores both.
4. Change the lower corner to **−17, 0, 12** and apply another pair. Choose **Brush tools** in the library to return to cell editing. Add the seat to the first free layer above the posts at Y = 49. Use the top and side views to inspect support, thickness and clearances.
5. Save to a different MVX file. Close it and reopen the result. To reuse the assembly in another design, load that new file as a part. The complete cell geometry survives even if the original post file moves or changes.

### Discover and align parts

The list groups named **Part** entries from `objects/parts` beside the executable, followed by **Object** entries from `objects`. Entries are sorted within each directory. Files chosen with **Load part...** are available in this editor session. Restart to rescan the directories. Load again to read a changed source file. The selected component is an in-memory snapshot.

| Control | Effect |
| --- | --- |
| **Lower corner XYZ** | Lowest cell index of the rotated and mirrored occupied bounds. Source padding and distance from the original pivot are omitted. Partial boundary cells count towards these bounds. |
| **X +**, **Y +**, **Z +**, **Reset** | Rotate using the 24 supported MVX orientations. Reset selects rotation 0. |
| **Mirror X** | Reflect in local X before rotation. Try it with an asymmetric grip. The tool reflects cell positions and their clipped shapes together. |
| **Repeat**, **Step XYZ** | Place 1–64 copies. Step is the distance in destination cells between consecutive lower corners. Use 0–511 on each axis. For a negative direction, start at the lower end of the run. |
| **Tint with pick** | Replace all source material indices with one selected destination swatch. Otherwise each used source slot must match its destination index, label and RGB. The host design controls the appearance variation setting. |
| **Preview**, **Apply XYZ** | Inspect the occupied proposal, then validate and submit the entire group as one edit. A face click in Add mode uses the whole transformed group for alignment and the existing snap setting. |

The part determines its own dimensions. Brush size fields do not stretch it. Choose the same pitch as the source before adding the first cell. A part or repeat group may add up to 131,072 occupied cells per operation within −256 through 255 on each axis. The [original stove](../examples/Cast_iron_stove.mvx) exceeds that placement budget and can still be opened and edited directly. The maker's overall cell, chunk and preview limits also apply.

Overlap with the current model or another copy rejects the entire placement. Two partial solids cannot occupy the same cell. Separate occupied cells may interlock even if the outer boxes overlap. Check for actual shared faces and sufficient contact at important joints. Empty cells between parts stay empty. The shelf checks placement conflicts, not attachment strength.

## Authoring and persistence

The [shelf](../tools/voxel_library.inl) and headless checks use [Component](../tools/voxel_components.hpp). Load a full MVX with `voxel::open`, construct one immutable component and reuse it with different placements. The default output of `place` is a batch of cell changes. The maker passes these to the same checked boundary and history operation as a stamp. A caller must check the expected previous cells and stage the complete operation before publication.

```cpp
voxel::Component post(voxel::open(path, {}));
voxel::Placement pair{{-17, 0, -17}, 0, false, 2, {29, 0, 0}};
auto changes = post.place(destination, pair);
```

The result is a complete editable MVX. Individual placements, source filenames, attachment points, pivots and construction history are not stored as nested links. A loaded assembly has the same independent lifetime as a hand-edited model. A part placement creates no world stock or physical receipt. [Game admission](../game/gameplay/Authored_scene.md) separately controls physical bindings and live instance changes.

## Validation and limits

The [component test](../tests/voxel_components.cpp) enumerates rotations independently and compares 128 interior samples per oriented shape under all 24 rotations with and without local reflection. This covers 3,096,576 membership comparisons in the 21-template library. The test also checks negative coordinates, chunk crossings, overlapping and interlocking repeats, stale application, undo and redo, source replacement, palette conflicts, pitch conflicts and a second placement from a reopened assembly. Reflection uses an orientation-reversing symmetry derived from each canonical plane set. A future shape lacking such a symmetry will be refused.

The [Release measurements](../benchmarks/results/g1a/components.txt) use a synthetic 1,024-cell part placed eight times across chunk boundaries. The test checks all resulting addresses and words against placement of the reopened whole assembly. Run `voxel_components_tests.exe --profile` to repeat. The timings cover an empty destination and warmed code, with 100 measurements per case.

| Operation | Median µs | P99 µs |
| --- | ---: | ---: |
| Plan eight disjoint copies of one prepared part | 35.4 | 72.8 |
| Same plan plus a full overlap sort | 471.7 | 497.3 |
| Plan one prepared whole assembly | 104.2 | 117.7 |
| Decode the whole assembly and plan | 364.7 | 414.9 |
| Plan eight copies and publish the preview boundary | 564.2 | 631.0 |

A step at least as large as one transformed part on any axis establishes separation for the whole run. Other repeats sort candidate addresses to test actual overlap. The single prepared cell vector retained 16,384 bytes plus a 40-byte placement descriptor. The prepared whole retained 131,072 bytes of cell vector capacity. Its baked chunk words used 491,520 bytes and its serialized MVX used 26,519 bytes. These quantities exclude palette, labels, container overhead, transient changes, undo history and display. The timings exclude file I/O, UI input, rasterization and game rendering. The library uses the repeated definition while preparing the edit and publishes the resulting cells in one model.
