# G1b · Cut, finish and furnish

1 January 2027 · Campaign 01 · Spatial Engine **0.1.7:0** · Implementation `2354e8a` on `c3/consolidation`, from `4f323c3`. Owner review is open.

![Table, stools and bowls at the mill workshop after release](world/near.png)

Open [Studio.cmd](../../../Studio.cmd) and press **PgDn → B → F6 → PgUp**. This opens the first mug in the private comparison world. Use **PgDn** for the next item. **F6 → B → F6 → PgUp** advances to the next layout. **H** hides the interface. On the fourth layout use **End**, wait for the drop and use **PgUp** to inspect the table at deck height. **G** in the editor still cycles earlier controls. The standard workshop and [accepted mug](../../../game/content/objects/mug-mod.mvx) remain unchanged.

## A. Shaping

| Square | High X and Z only | All four corners | Refine one | Refine all |
| --- | --- | --- | --- | --- |
| ![Square](world/731.png) | ![One cut](world/732.png) | ![Eight](world/733.png) | ![Ten](world/734.png) | ![Sixteen](world/735.png) |
| 4 directions | 5 | 8 | 10 | 16 |
| 576 cells² | 551.5 | 478 | 474 | 462 |
| 2,880 cells³ | 2,757.5 | 2,390 | 2,370 | 2,310 |

These are camera captures of five different occupied objects. The [controls](../../../tests/shaping.inl) use 1,024 horizontal probes per object to count distinct exterior directions. For the 24 × 5 × 24 blank, removing four half squares of side 7 removes 98 square cells from each course. Shaving both ends of each new flat at depth 9 removes another 16. The [results](shapes.txt) compare analytic areas times height with occupied volume across four chunks. A partially filled cell contributes only its retained fraction.

[Maker](../../../tools/voxel_shaping.inl) measures inward distances u and v from the selected low or high edges of an XZ, XY or ZY box. Retain u + v ≥ depth, 2u + v ≥ depth, u + 2v ≥ depth or both weighted tests. Depth and box extent control each stroke. One quadrant, one end or a short axial run can differ from the rest. The surviving convex section uses the existing word and palette slot. Nested fits and the supported paired diagonal ramp are exact within the grid family. Unrepresentable crossings fail before publication. Repeated strokes leave a usable asset without the operation history. No arbitrary plane solver or 32-direction family is claimed.

The bevel measures diagonal and shallow supports from the current vertices. It requires a matching solid square-bounded eight or sixteen sided extrusion layer. It moves the axis and diagonal supports by one cell and the weighted supports by two over one layer. The bottom interface stays aligned. Four [2:2:1 plane offsets](../../../engine/geometry/cell_shapes.hpp) cover the new slopes with the same 24 rotations. Integrating the test section at bottom, middle and top gives **2,276.67** retained cubic cells, matching the clipped sum. An unmatched layer is refused. This is a single-course upper rim. Partial bevel widths, free curves and arbitrary compound intersections remain open.

## B. Selective finishing

| Accepted flat wall | Part restored to flat | Outer wall sanded |
| --- | --- | --- |
| ![Original](world/721.png) | ![Half](world/722.png) | ![Outer](world/723.png) |
| 0 marked cells · 31,402 B | 720 · 31,713 B | 1,416 · 32,033 B |

All three have **6,716 occupied cells, 5,594 cubic cells, 7,704 preview faces** and identical physical inspection words. The [same physical trial](physical.txt) returned **0.783556700 kg**, a **0.210178513 m** first hit and **21.290779 g** recovered for each. Tests compare the actual hit cell, word, distance, sibling state and transfer. A separate [Studio cut](world/sand-cut.png) exercises the finished wall. Shading creates no material supply, friction change or contact surface.

| Outer selection | Half restored | Bore trial | Upper grip trial |
| --- | --- | --- | --- |
| ![Wall mask](maker/glazed-mask.png) | ![Half](maker/half-mask.png) | ![Inside](maker/bore.png) | ![Handle](maker/grip-patch.png) |

Flat is the default. Sanding selects exposed near-radial side facets in a round section or quadrant. At each shaded point the [CPU](../../../game/content/authored.cpp) and [shared Vulkan shader](../../../client/renderer/shaders/mvx_volume.glsl) use the radial direction only on the chosen face class, with dot product above 0.86 and no axial slope. Inside reverses the radial direction. Caps, the handle junction and other unselected faces keep geometric normals. Intersections, silhouette, shadow bias and physical queries use geometry. The blue rim course and foot stay sharp. The lighting difference is subtle at playing distance. Toggle the turquoise mask to see exactly where the operation applies.

One sparse entry per marked cell stores a local axis, twice the transverse centre, inward flag and one signed axial face or oblique class. More than one eligible oblique facet in a cell cannot be addressed separately. The selection is geometric. Restrict the box around neighbouring material or restore a patch where necessary. There is no automatic seam discovery or freehand normal painting. Repainting retains the mask. A geometry change clears it in changed cells. Newly exposed faces without a matching treatment remain flat. Undo restores the original words and treatment together. Runtime removals still use an independent instance overlay.

MVX1 keeps its older markers through shape 20. IDs 21–24 require `spatial-shaped-v1`. Optional `side-v1` adds a count and 8 bytes per vertical run of up to 32 cells. Bounds are 131,072 marked cells and 127 distinct descriptions per object. Display preparation uses seven spare word bits and reserved palette space in the shared view. [Physical inspection](../../../game/content/authored.hpp) stays separate. Unfinished objects require no finish stream. Older readers may reject new metadata. Preserve the definitions with a saved world.

## C. Graphical workflow

![Maker refinement preview with the four red pairs and retained material](maker/sixteen-refine.png)

1. Follow [Cut and finish](../../../docs/Make_Voxel_Object.md#cut-and-finish) to make the square. Use **Select bounds**, **Top**, **Cut corner 1:1**, **High / High**, depth 7, **Preview**, **Apply XYZ**. Check [the discarded corner](maker/single-cut.png). Undo, choose all corners and repeat. Use **Refine pair 2:1** at 9 on [one corner](maker/one-pair.png) or [all four](maker/sixteen-final.png). The red overlay compares front depths. Orbit to see occluded removals.
2. **Ctrl+Z** returns to [eight sides](maker/undo.png). **Ctrl+Y** restores sixteen. **Esc** hides a preview. The [matched seat](maker/matched.png) uses **Bevel top layer** at (−26,56,−26) with size (52,1,52) after replacing only the old top course.
3. On a mug copy choose **Sand outside**, XZ, (−13,4,−13), size (26,20,26). Apply, then **Restore flat** at (0,4,−13), size (13,20,26) for [the half control](maker/restore.png). Try **Sand inside** on the complete section or **Sand outside** on XY High / High at (4,4,−2), size (18,18,4). These [extra trials](trial.txt) marked 1,200 and 52 cells respectively. Both were undone before saving the outer version.
4. **Save MVX**, close, **Open / Import** and orbit. Check [the reopened mug](maker/glazed-reopened.png) and [seat](maker/seat-reopened.png). A saved object requires no linked parts. Open [the Studio draft](world/draft-finishes.png) to test the registered copies.

The [visible control sequence](../../../tests/ShapeMaker.ps1) starts blank except for copies of the approved mug and previous stool. It uses the [desktop driver](../../../tests/MakerDesktop.ps1), part loader, brush, previews and file dialogs. The [18-design replay](final-maker.txt) compared every save byte for byte to the packaged file, reopened it and changed views. An additional replay checked the two temporary mug selections. This verifies reproducibility through controls. Owner usability review remains necessary.

## D. Authored objects

| Previous seat | Matched top | Previous flower | Revised flower |
| --- | --- | --- | --- |
| ![Previous stool](world/741.png) | ![New stool](world/742.png) | ![Earlier flower](world/743.png) | ![Flower](world/744.png) |

The [previous seat](previous.txt) carried 26,048 occupied cells. The [revision](maker/seat-high.png) has 26,272 and retains square legs, rails and brass pins. Its top series uses the lower modular disk footprint before beveling. The earlier cap projected a separate band. The new sloping edge reads as a narrower highlight.

| Curved rod | Leaf ridge | Flat petal | Cupped petal |
| --- | --- | --- | --- |
| ![Stem](maker/s-stem-final.png) | ![Blade](maker/blade-high.png) | ![Control](maker/flat-petal-high.png) | ![Raised edges](maker/cup-high.png) |
| 352 cells | 152 | 66 | 74 |

| Top | Side | Reopened | Back at player distance |
| --- | --- | --- | --- |
| ![Plan](maker/bloom-top.png) | ![Side](maker/bloom-side.png) | ![Turned](maker/blossom-reopened.png) | ![Player view](world/garden.png) |

The 8 × 40 × 2 stem sweeps a clipped diamond through straight and half-cell lateral steps. Its cross-section has area 6 and volume 240 cells³. The 18 × 2 × 8 blade has a raised centre and the 13 × 2 × 6 petal raises two flanks. The first leaf placement touched without a face connection. Widening the blade base at [the branches](maker/branch.png) joined the two leaves. [Four rotated and mirrored cups](maker/four-petals.png) sit on the green crown. The final flower is one connected group in the face test. At a distance the thin pink profile is still easy to lose against the deck. The sweep remains angular and the petal bends in one short band.

| Wood and brass grip | Asymmetric stone | Hollow bowl | Trestle |
| --- | --- | --- | --- |
| ![Handle](world/745.png) | ![Stone](world/746.png) | ![Bowl](maker/bowl-high.png) | ![Table](maker/trestle-final.png) |

The grip begins as 16 × 54 × 16, receives cuts at 5 and 6, a top bevel, [side sanding](maker/sand-handle.png) for 42 layers and two brass rings. The charcoal sample starts at 32 × 20 × 32 with unequal depths 9, 6, 13 and 7. One pair is refined at 12 and [a ZY fracture](maker/fracture.png) cuts at 9. A single quadrant receives finish on 460 cells. [Inspect the high side](maker/stone-high.png). The dark swatch is an appearance choice. Its [ceramic binding](../../../game/content/objects/materials.txt) is a physical proxy, without a new rock substance.

![Furnished deck at normal viewing distance](world/settled.png)

The [table assembly](maker/terrace-reopened.png) repeats [two saved stools](maker/seating.png) and two bowls with a decorative candle on the top. All use 128 cells/m. The tabletop and tableware share a group. The stools remain two separate connected groups within the same baked MVX. That asset counts as **one placement, one inventory and one guided fall**. [Before release](world/751.png) the plinth raises the whole setting. The props are not individually movable in this example. There is no active flame, seating action or room-level support solver.

### Entry study

| [Sloping cut in Maker](maker/ramp-62.png) | [Settled on the deck](world/landing.png) | [Close view](world/threshold.png) |
| --- | --- | --- |
| ![Preview](maker/ramp-62.png) | ![At rest](world/landing.png) | ![Treads and ramp](world/threshold.png) |

The nineteenth [Maker replay](entry-maker.txt) creates a [standalone entrance sample](../../../game/content/objects/landing.mvx). Two 125 mm risers with 250 mm runs and a continuous 1:2 grade reach the same 250 mm high landing. Cut the upper X/Y corner with **Cut second 1:2** at depth 64 on two contiguous 64 × 32 × 58 strips. [Reopen](maker/landing-reopened.png) and [orbit](maker/landing-high.png) to see the slope, supports and low jambs. The posts mark two clear widths of 843.75 mm between shafts. Base collars narrow them. No door leaf or overhead clearance test is present.

The [195 probes](shapes.txt) cover both treads, both sides of the ramp join and the common landing. The 397,440 occupied cells exceed the 131,072-cell single-part limit. Use **Open / Import** to inspect this complete object. The [private entry test](entry.txt) temporarily adds a 25th binding in a separate package and checks focus and guided descent. Player motion up the steps, safe clearance and camera collision remain Campaign 02 work.

## E. Geometry and performance

Release on Windows, Ryzen 7 7800X3D, RTX 4070 Ti SUPER. [Storage](sizes.csv) and [CPU measurements](costs.csv) compare the actual designs. The early mug is a legacy stamp control with some partial cells. The uncut blank is the strict full-cell control. Pitch, geometry and complexity vary between generations. Only the finish pair holds the mug geometry fixed.

| Model | Cells | Cubic cells | MVX bytes | Chunk bytes | Volume µs | Preview boundary µs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Legacy mug | 2,932 | 2,927.16 | 15,030 | 196,608 | 15.5 | 172.1 |
| Fitted mug | 6,049 | 4,914.13 | 34,326 | 196,608 | 33.9 | 513.6 |
| Modular mug | 6,716 | 5,594 | 31,402 | 196,608 | 35.6 | 340.1 |
| Finished mug | 6,716 | 5,594 | 32,033 | 196,608 | 35.4 | 553.3 |
| Square | 2,880 | 2,880 | 3,048 | 65,536 | 5.5 | 35.8 |
| Sixteen | 2,420 | 2,310 | 5,080 | 65,536 | 10.6 | 40.4 |
| Seat | 26,272 | 25,736.7 | 54,634 | 1,048,576 | 141 | 606.6 |
| Patio | 145,008 | 143,121 | 264,971 | 3,801,088 | 687.6 | 2,828.2 |

Timings are medians of 51 warmed operations with a separate ordinary allocation count. The CSV includes p95 and maximum. Chunk bytes exclude containers and derived surfaces. Cuts need no persistent plane list. The finished mug adds 631 file bytes, plus a sparse in-memory map. Reopening it requested 266,060 bytes in 1,436 calls against 197,932 in 15 for flat. These are cumulative requests. They do not measure live heap size.

| Operation | Median µs | p95 µs |
| --- | ---: | ---: |
| Plan four cuts | 78.5 | 83.3 |
| Apply and undo cuts | 91.3 | 141.2 |
| Select exterior | 197.8 | 209.2 |
| Apply and undo finish | 457.3 | 499.8 |
| Encode flat / finished | 66 / 104.2 | 72.3 / 141.2 |
| Decode flat / finished | 33.8 / 127.4 | 40.8 / 203.6 |
| Prepare display flat / finished | 115.8 / 136 | 239.9 / 260.9 |
| 640 × 480 CPU canvas flat / finished | 1,465.5 / 3,858.8 | 1,737.3 / 4,519.4 |
| 256 geometric rays flat / finished | 54.4 / 56.3 | 56.3 / 67.6 |

The finish stroke retains preview polygons but still copies candidate state and refreshes face metadata. Apply plus undo requested 531,960 bytes in 2,867 calls. Both ray loops were allocation free. Encoding and decoding exclude disk and dialog time. The largest cost difference in the mug preview is per-pixel lighting. A fresh patio boundary requested 8,388,576 bytes and reached 8.54 ms at p95. Work scales with occupied data and exposed surfaces. There is no measured guarantee of constant-cost editing.

- [Eight repeated components](components.txt) used 16,384 prepared cell bytes plus a 40-byte placement versus 131,072 prepared bytes for the whole. Median planning cost 87.4 µs repeated, 67.1 µs prepared whole, 385.5 µs decode and plan, 578.1 µs repeated with boundary publication. A prepared whole can be faster.
- [100 paired stove edits](edits.csv) gave median paint 1.194 ms local vs 8.881 ms full and 240-word stroke 1.254 vs 8.845 ms. [Shared stove cuts](instances.csv) took 4.7 µs and 316 requested bytes vs 2,479.5 µs and 8,169,484 bytes with a full definition copy. Advancing both releases to contact used no ordinary allocation.

### Live renderer

| Same first position, flat | Same first position, sanded |
| --- | --- |
| ![Flat wall](world/721.png) | ![Sanded wall in the same position](world/swapped-721.png) |

Two private [Studio](studio-final.txt) captures at 1920 × 1080 used the [same key sequence](../../../tests/ObjectFrames.ps1). The [second run](reverse.txt) exchanged the first and last mug files only in the temporary build plan. The original plan was restored and matched the launcher copy. F12 images here are reduced to 960 × 540. The table uses changed frames with scene_reused equal to zero and nearest-rank percentiles in milliseconds.

| Position and finish | Changed / total | GPU p50 / p95 | Frame p50 / p95 / p99 / max |
| --- | ---: | ---: | ---: |
| [721 flat](world/mug-721.csv) | 146 / 163 | 9.65 / 10.38 | 16.95 / 17.99 / 43.96 / 50.85 |
| [721 finished](world/swapped-721.csv) | 158 / 160 | 8.55 / 10.50 | 16.99 / 18.08 / 51.24 / 51.93 |
| [722 partial](world/mug-722.csv) | 168 / 169 | 8.28 / 9.52 | 17.03 / 17.61 / 18.06 / 18.29 |
| [722 partial again](world/swapped-722.csv) | 169 / 170 | 8.33 / 9.40 | 16.99 / 17.65 / 18.10 / 18.27 |
| [723 finished](world/mug-723.csv) | 167 / 168 | 8.24 / 9.43 | 17.04 / 17.76 / 18.09 / 18.21 |
| [723 flat](world/swapped-723.csv) | 168 / 169 | 8.29 / 9.25 | 17.04 / 17.73 / 18.04 / 18.23 |

The long frames followed the first position in both orders. At the third position the median GPU gap was only 0.057 ms. These short whole-scene sweeps cannot resolve isolated shader cost or distinguish startup from position effects. The working set was about 247 MB. The 5–8 ms GPU target and first-view spikes remain open. Smoothing leaves the same geometric work.

## F. Verification

| Executed checks | Scope |
| --- | --- |
| [Release 252/252](final-tests.txt) · [Engine only 119/119](engine-tests.txt) · [Focused Debug 14/14](debug-tests.txt) | Separate CTest executions. Debug covers the named subset in its log. |
| [Geometry and finishes](shapes.txt) · [transforms](components.txt) | Clipped volume, 600 oriented variants, 48 signed transforms, 3,686,400 occupancy comparisons, transformed normal check, identical canvas depth and pick IDs with changed RGB, recut and undo, stale and truncated edits, invalid flags and incompatible shapes. |
| [Maker replay](final-maker.txt) · [previous assemblies](previous.txt) · [stove](stove-final.txt) | A shortened viewport shifted an old paint click. Restoring 33 pixels to the test window reproduced the prior stove repaint byte for byte. Source assets retained. |
| [Seven imports](formats.txt) · [catalogue extension](library.txt) · [save history](history.txt) | OBJ, FBX, BLEND, GLB, glTF, PLY and STL. A 25th definition was accepted with its binding and rejected without. Prior workshop damage, delivery and mill transit resumed. |
| [Studio](studio-final.txt) · [embedded](embedded.txt) · [traditional listen](listen.txt) · [dedicated](dedicated.txt) | New galleries in private Studio. Existing object interactions, independent siblings, return and transfer on the shared paths. No claim of multiplayer authoring. |
| [Watermill](RiverMills-gui.txt) · [workshop](Workshop-gui.txt) · [size deck](SizeComparison-gui.txt) | Hydraulic and workshop regressions. Display positions changed on all 49 intervals in each direction of the size walk. |
| [Full snapshot check](snapshot.txt) | Frozen archive and supplement verified. |

Reproduce the graphical edits in a fresh output directory with a built Maker. The [driver](../../../tests/ModularMaker.ps1) loads the earlier saves in this order. Run the commands from the repository root. Use a separate test build with the test executables for headless profiling.

```powershell
.\tests\MakerDesktop.ps1 -Build build-unified -CheckExamples -Design 'blank,single,octagon,selected,sixteen,glazed,half-glaze,seat,tool-grip,stone,s-stem,blade,cup,flat-petal,blossom,bowl,trestle,terrace'
.\tests\RiverMills.ps1 -Build build-unified -Objects -Mode Studio -Profile
.\tests\MakerDesktop.ps1 -Build build-unified -CheckExamples -Design landing
.\tests\RiverMills.ps1 -Build build-unified -Objects -Mode Studio -Entry
```

The full suites precede the separate entrance fixture. The expanded shaping test passed again in [Release](entry-release.txt) and [Debug](entry-debug.txt) alongside the extra Maker and Studio runs.

These checks cover the existing ray queries, retained geometry and vertical guide. They do not verify a free rigid-body manifold against every bevel, prove universal continuity, or establish exact CPU and GPU pixel agreement. The new plant is a baked demonstration. General branching, arbitrary sweeps, live links and physical sanding remain proposals.

## G. Campaign decision

The author can now create asymmetric flats, repeat compatible cuts, match a seat edge, build thin and hollow parts, selectively light a side and reuse the saved models in a furnished composition. The accepted mug stays the default. Choose between the mug variants in motion, inspect the top bevel under angled light and judge whether the flower still reads at normal distance. The dark stone has weak contrast and the raised petals are easiest to see from above. The new numeric selections merit a hands-on usability review.

**Next focus — furnish the adjoining workshop.** Use the same materials for storage and a work surface, give a door, stair and slope usable approaches and check daylight and dusk. Resolve individual placement and support where the scene needs them. Add geometry families only for visible failures. The patio alone cannot meet the scene and traversal gate. Campaign 01 awaits owner approval. C3 qualification stays open at 44 of 232 ordinary routes and zero complete historical qualifications.

## H. Repository handoff

Implementation `2354e8a` with the follow-up entrance study `a9bde75` is local to `c3/consolidation`. The documentation checkpoint includes this report, the [guide](../../../docs/Make_Voxel_Object.md), [library](../../../docs/Component_Library.md), [campaign crosswalk](../../../docs/todo/Outstanding_Work.md), [status](../../../docs/Implementation_Status.md) and [handoff](../../../PROJECT_MEMORY/README.md). The active launcher output is **build-unified**, 83 files totalling 138,583,394 bytes at deployment. Recycled the temporary 4,839,202,522-byte build-b tree after staging the evidence. The Recycle Bin retains those files. No unrelated working directories were removed. Preserve the [frozen snapshot](snapshot.txt), history and authored work. No push, merge, baseline promotion or change to the default workshop.
