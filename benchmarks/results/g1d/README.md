# G1d · Workshop library and modular flora

1 January 2027 · A Simple Little World · **0.1.9:0** · [Asset register](../../../docs/Asset_Library.md) · [Replay](../../../tests/README.md#g1d-replay)

**Open Studio.cmd → Page Down → V → G.** Use H to hide the labels and C to see the stand. Save existing drafts first. G replaces both in-memory layouts. The screenshots below come from the running game and the Windows Maker. Game captures are reduced from 1920 × 1080 to 960 × 540.

![Garden and furniture at the Riverlands workshop](world/sample.png)

## A. Asset library

The seven additions bring the [physical catalogue](../../../game/content/objects/materials.txt) to 43 definitions. The existing stock plan and indices are preserved. These are native 128 cells/m assets with one connected group each. Dimensions are occupied-cell bounds in millimetres along local X, Y and Z. Clipping changes the volume inside those bounds. [Measured volumes and counts](joinery.txt) · [sources, bindings and individual files](../../../docs/Asset_Library.md#object-register)

| New or revised model | mm | Cells | Desktop save and Vulkan placement |
| --- | --- | ---: | --- |
| Ladder chair, revised G1b seat and apron with open back rails | 406.3 × 882.8 × 406.3 | 30,770 | [Maker](maker/chair-high.png) · [reopen](maker/chair-reopened.png) · [game](world/chair.png) |
| Orchard crate, spaced courses, handholds and corner posts | 421.9 × 281.3 × 312.5 | 19,004 | [Maker](maker/crate-high.png) · [reopen](maker/crate-reopened.png) · [game](world/crate.png) |
| Mallet, four plane cuts, hoop bands and modular grip | 250 × 406.3 × 109.4 | 7,328 | [Maker](maker/mallet-high.png) · [reopen](maker/mallet-reopened.png) · [game](world/mallet.png) |
| Tea caddy, hollow turned body with painted bands and fixed lid | 187.5 × 218.8 × 187.5 | 4,968 | [Maker](maker/caddy-high.png) · [reopen](maker/caddy-reopened.png) · [game](world/caddy.png) |
| Moss-coloured shale, seeded cut 61 | 359.4 × 101.6 × 281.3 | 17,945 | [Maker](maker/shale-high.png) · [reopen](maker/shale-reopened.png) · [game](world/shale.png) |
| Upright spire, seed 178 | 250 × 406.3 × 250 | 38,873 | [Maker](maker/spire-high.png) · [reopen](maker/spire-reopened.png) · [game](world/spire.png) |
| Worn cobble, seed 44 with edge finish | 187.5 × 164.1 × 187.5 | 8,493 | [Maker](maker/cobble-high.png) · [reopen](maker/cobble-reopened.png) · [game](world/cobble.png) |

| Shape and relief | Shared colour and grain |
| --- | --- |
| ![Crate handholds and separated boards](maker/crate-reopened.png) | ![Caddy on the table beside existing ware](world/caddy.png) |

The crate exercises construction geometry. Its joints have no tested load capacity. The mallet is a model without a striking action. The three stones share the mineral look and a ceramic physical proxy. The green patch uses plant material and has a visibly square boundary. The existing chair base keeps the stool's proportions and some of its details share the new post grain.

## B. Botanical geometry

| Branch attachments with leaves hidden | Transverse frames and terminal sprays |
| --- | --- |
| ![Bare leader, boughs and twigs](world/limbs.png) | ![Close crown with part inspection](world/canopy.png) |

The [generator](../../../game/content/botanical.hpp) uses eleven roles and two analytical solids. Arbitrary inclinations, thin blades and rolled petals made grid-aligned stamps awkward. A tapered octagon serves the segmented leader, roots, branches, twigs and fine stems. A pointed, folded section with its widest cross-section at 40% serves leaves, needle bundles, petals, centres, blades and seed heads. The [ray intersection](../../../client/renderer/shaders/flora.glsl) uses the section frame directly. No new engine cell type or texture per leaf is needed.

Every child retains its parent number and fractional socket on that axis, its own directed length and transverse axis, half-width, half-depth, tip ratio, role and colour in the generated hierarchy. The same branch construction serves both hazel and oak. Scaled full thickness reaches 2.18 mm in this shrub. Sprays and needle groups approximate clusters. They do not resolve individual botanical anatomy. Parts can overlap at a fork and adjacent tapers can meet abruptly.

## C. Procedural specimens

| Oak seed 132 | Same root and scale, seed 133 |
| --- | --- |
| ![First oak](world/oakA.png) | ![Second oak](world/oakB.png) |

The seed moves the leader, fork directions, lengths and terminal groups inside a species recipe. Seven root flares surround the basal leader. Pine uses sixteen levels, narrowing whorls and drooping limbs. Oak uses ten levels with wider forks. Birch uses a thinner pale trunk, rising forks and hanging twigs. Twigs carry successive sprays on the outer forks. The [source file](../../../game/content/objects/leaves.plan) retains the version, ID, kind, seed, percentage size, yaw and position in centimetres. Regeneration recovers the ordered hierarchy. Part numbers depend on the recipe version.

| New planting | Existing prepared Riverlands trees |
| --- | --- |
| ![Open oak](world/oak.png) | ![Original oak](world/old-oak.png) |
| ![Tiered pine](world/pine.png) | ![Original pine](world/old-pine.png) |
| ![Pale birch](world/birch.png) | ![Original birch](world/old-birch.png) |

The [first arrangement](world/first-pass.png) obscured the branch pattern and crowded the reference views. Fewer primary broadleaf forks, finer sprays and changed framing made the crowns easier to compare. The original [forest](../../../game/vegetation/forest.cpp) has more convincing trunk relief, denser mature crowns and better integration with wind and light. The new oak still looks young and open. The birch lacks patterned bark. The original trees remain the regional default.

| Daisy and poppy | Grass and reed | Flowering weed and hazel |
| --- | --- | --- |
| ![Daisy](world/plant4.png) | ![Grass](world/plant6.png) | ![Weed](world/plant8.png) |
| ![Poppy](world/plant5.png) | ![Reed](world/plant7.png) | ![Hazel](world/plant9.png) |

Short stems fork from a basal section. Leaves grow on their own stalks. Inclined radial heads use 13 narrow daisy petals, seven broad red poppy petals or five violet florets around a centre. Reeds alternate seed heads. In the [mixed bed](world/bed.png) the new pointed flowers stand out beside softer existing daisies. Fine grass and the weed can disappear among existing ground cover. Root height is manual.

## D. Geometry reuse and cost

[Release measurements](botany.txt) · [validation and timer boundaries](../../../tests/botanical.cpp). Ten iterations per planting, mean microseconds for generating the source and separately building the ordered bounds and section records. Height is the conservative bound at the saved size. Source bytes count active transient records, excluding container capacity, allocator overhead and scratch. Prepared bytes cover one local definition. Repeated grass uses the first timing.

| Recipe and seed | Height m | Sections | Source B | Prepared B | Generate µs | Pack µs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Oak 133 | 7.494 | 3,741 | 359,136 | 304,936 | 380 | 1,044 |
| Pine 169 | 9.910 | 8,083 | 775,968 | 648,360 | 777 | 2,303 |
| Birch 206 | 8.465 | 3,741 | 359,136 | 304,936 | 384 | 1,024 |
| Daisy 243 | 0.792 | 57 | 5,472 | 4,648 | 4.4 | 13.5 |
| Poppy 280 | 0.776 | 67 | 6,432 | 5,288 | 4.6 | 11.7 |
| Grass 317 × 2 | 0.525 | 85 | 8,160 | 6,440 | 5.6 | 13.3 |
| Reed 354 | 1.074 | 43 | 4,128 | 3,240 | 3.1 | 8.0 |
| Weed 391 | 0.726 | 101 | 9,696 | 7,784 | 6.3 | 16.1 |
| Hazel 428 | 1.457 | 6,887 | 661,152 | 553,832 | 696 | 1,989 |

The 281-byte encoded recipe reconstructs ten placements from nine kind/seed pairs. There are **22,805 unique stored section records and 22,890 occurrences** counting both grass clumps. Expanded source would take 2,189,280 B across all nine definitions. The [preparation](../../../game/content/botanical.hpp) uses the engine bounds index. At 64 B per section, 32 B per node for 11,871 nodes and 8 B per definition, unique prepared data is 1,839,464 B. Ten 32 B placements and a count bring the retained CPU word array and corresponding upload to 1,839,788 B each. Placement records carry the definition offset, ID, position, scale and turn. Only identical complete specimens share a block. Different trees still repeat section data, even when they share a recipe for a twig.

One, ten and twenty copies of oak 133 took **304,972 / 305,260 / 305,580 B** and 1.48 / 1.46 / 1.46 ms to rebuild and compare, averaged over ten runs. This measures preparation only. The editor rebuilds the draft on edits, then uploads dirty words. Orbiting reuses them. Input, capture and save/reopen succeeded. End-to-end edit latency was not instrumented. A 20-plant count limit and a 720,000-word buffer apply independently. Many distinct large trees can exhaust the byte budget first.

The existing forest library built in 1.34 s and used 38,603,400 B including shared detail. The normal game can load its prepared pack. Its oak, pine and birch have 805 / 771 / 805 limbs and 720 / 576 / 720 sprays. Their respective sparse volume envelopes use 2,719,488 / 1,980,160 / 1,533,696 B, calculated from 11,200 directory words and 512 words per occupied block. Shared relief and other data are outside those three envelope figures. Mature canopy detail, secondary sprays, shading and motion differ. The smaller analytic arrays establish storage feasibility only.

### Changed frames

Windows Release, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, Vulkan 1080p, 60 Hz application target. One [eight-input orbit](../../../tests/ObjectFrames.ps1) per condition with 350 ms holds. [Summary and nearest-rank tails](summary.csv) include only newly drawn scenes. Timings cover the whole compute pass and paced frame interval. A/D durations match, individual poses may differ.

| View and frame log | Changed / all | GPU median / p95 ms | Interval median / p95 ms |
| --- | ---: | ---: | ---: |
| [Stand cleared](frames/empty.csv) | 167 / 168 | 6.65 / 7.83 | 17.05 / 17.83 |
| [Stand planted](frames/stand.csv) | 168 / 169 | 10.48 / 11.23 | 17.03 / 17.89 |
| [Oak](frames/oak.csv) | 165 / 168 | 12.60 / 13.50 | 16.97 / 18.01 |
| [Pine](frames/pine.csv) | 165 / 166 | 11.35 / 12.29 | 16.95 / 17.68 |
| [Birch](frames/birch.csv) | 164 / 167 | 12.40 / 14.38 | 17.00 / 18.11 |
| [Original oak](frames/old-oak.csv) | 167 / 168 | 5.92 / 6.14 | 17.06 / 17.74 |
| [Original pine](frames/old-pine.csv) | 168 / 169 | 5.14 / 5.68 | 16.97 / 17.77 |
| [Original birch](frames/old-birch.csv) | 163 / 166 | 7.10 / 8.90 | 17.09 / 17.77 |
| [Flower bed](frames/bed.csv) | 167 / 168 | 6.10 / 6.16 | 17.01 / 17.81 |

| Cleared | Ten placements |
| --- | --- |
| ![Same camera after clearing](world/empty.png) | ![Stand camera after reload](world/stand.png) |

The same stand view gives the useful incremental result, **+3.83 ms median GPU** for all ten placements. Pacing obscures that cost. There were occasional long frames, including 48.94 ms on the pine orbit. The species views include the entire planting. Original reference views use different terrain and hide the garden. Those rows cannot isolate the cost of one tree or establish equal-quality renderer performance.

Peak working set was 259,493,888 B cleared and 261,275,648 B planted. Private commit was 432,263,168 and 434,008,064 B. Vulkan allocation stayed at 140,193,184 B because Studio reserves 2,880,000 B even when empty. This is tracked allocation, with no measurement of driver residency. Studio reported zero simulation advances across 1,494 changed frames. There is no gameplay tick comparison here.

## E. Shared material appearance

[Field and scene uploads](upload.txt) record the existing 245,760 B shared bank, 22.21 ms preparation, 0.037 ms mapped write and 40,300,676 B authored scene. The mallet needed vertical handle grain alongside horizontal head grain. The [optional paint settings](../../../docs/Material_Appearance.md) add a 100 B lookup table per GPU definition. The 43 definitions contribute 4,300 B of tables. The same wood, mineral, ceramic, metal and foliage field families serve multiple models. Grain rotates with the installed object. Baked stamps inherit destination settings. Crate side and front boards share a paint, limiting cross-grain control.

For plants, local longitudinal, transverse and depth coordinates rotate with each component. Physical repeat remains in metres as the specimen scales. Bark uses the wood family and soft parts use foliage. Phase restarts at joints. F2 retains uniform, original and shared comparisons. Analytical plants approximate Original with noise. The [G1c comparison](../g1c/README.md) remains the relevant material-only evidence, with 10.16 ms original and 10.18 ms planar median GPU on its porch. G1d measures the added geometry and scene together.

## F. Tools and actual workflow

| Desktop Maker | Room Studio |
| --- | --- |
| ![Banded mallet and paint controls](maker/mallet-high.png) | ![Furniture editing](world/furniture.png) |

1. In [Maker](../../../docs/Make_Voxel_Object.md), open a model or browse saved parts. The shelf now shows the unrotated millimetre envelope to help choose parts at the right scale. Preview orientation and repetition before stamping. Set the shared base with **Apply look**, select the handle paint and use **Set paint** and **Read paint** to separate its grain. Save MVX and reopen from disk. [Desktop strokes](../../../tests/GardenMaker.ps1) use the ordinary visible controls.
2. In **Studio → Page Down → V**, load the earlier porch with **O** or the new sample with **G**. Use **B** to return from plants to furniture. **Tab** selects an existing placement. **Home** starts a new one. Use arrows and **R** to set position and turn. **+/−** browses definitions and **Enter** places. **Q/W/E/Y** place the four frequent props. **F7/F8** save and reload Studio/porch.room.
3. **B** switches to plants. **1–9** generate the [listed recipes](../../../docs/Asset_Library.md#plant-recipes). Select with **Tab**, change the seed with **+/−**, scale with **Z/X**, turn with **R**, move with arrows and adjust height with **PgUp/PgDn**. **Insert** duplicates with a separate ID. **J** exposes the branch or stem structure. **I** cycles representative component roles with part number, parent and dimensions. **F7/F8** here use Studio/garden.flora.
4. The [Studio replay](../../../tests/GardenStudio.ps1) replaced porch pieces, positioned rocks, changed the oak seed, turned and resized the daisy, copied and rotated grass, saved, cleared and reopened. [Saved draft](world/draft.png) · [replay log](complete.txt). The procedural functions supply arbitrary component orientation, socket composition and repeatable regeneration. The UI edits whole plants. Independent twig selection for editing, reparenting, mirroring a plant, terrain snapping and nested editable stamps remain open.

## G. Tiny sample

| Workshop distance | Edge of the pad |
| --- | --- |
| ![Packaged layout](world/example.png) | ![New flowers beside existing ground cover](world/bed.png) |

The [13 props](../../../game/content/objects/garden.plan) include the existing trestle, seat, bowl, candle, daisy and vase alongside the seven new definitions. The [planting](../../../game/content/objects/leaves.plan) sits immediately beside the existing Riverlands workshop. C cycles the near view, whole stand, selected plant, detail, bed and original forest. A/D orbit. V returns to Object Studio. Ordinary terrain, lighting controls and regional plants remain available. The analytic pass uses a simplified sun and ambient response without new shadow casting or wind. This preview has no world authority, harvesting, collision, growth or damage. Opening it grants no inventory.

## H. Verification

- [Release 255/255](final-tests.txt), [engine only 119/119](engine-tests.txt), [focused Debug 17/17](debug-tests.txt). These are overlapping suites. The engine-only pass covers unchanged engine services.
- [Four desktop saves](proof.txt) and [three stone saves](repeat.txt) reproduced the files with the Maker comparison enabled. [SHA-256 values](reproduction.txt) matched between graphical replay, source and installed game for all seven assets and both plans (LF text here). [Joinery](../../../tests/joinery.inl) checks connectivity, selected openings, invalid settings, appearance round trips and unchanged inspection geometry. [Shaping](shaping.txt) covers selective finish and 48 transforms on controls. [Organic](organic.txt) checks cavity, picking and field behaviour. [Mesh import](formats.txt) reproduced 38,444 occupied cells and a common occupancy hash across OBJ, FBX, BLEND, GLB, glTF, PLY and STL.
- [Botanical checks](../../../tests/botanical.cpp) reconstruct socket positions, compare local transforms and parent IDs after packing, visit each section once, check all roles, vary seeds, reload exact words, test bare branches and exercise shared offsets. Rejections include duplicate ID, zero size or seed, trailing input, invalid parent and overflow. Sparse volume and optical equivalence to the old trees remain untested.
- [Private definition 44](library.txt) worked with a binding and failed without one. [Physical cut and transfer tests](material.txt) and [save history](history.txt) passed. The final 43-definition package passed [Studio](complete.txt), [embedded](embedded.txt), [listen](listen.txt) and [dedicated](dedicated.txt) graphical object tests. [Porch](room.txt), [workshop](Workshop-gui.txt) and [mill](RiverMills-gui.txt) regressions ran before adding the last three stones. The physical checks cover existing installations. Each new model was inspected in Studio. Individual collision, targeting and strength for every new placement are unqualified.

## I. Campaign review

Campaign 01 has a representative small collection for review. A revised seat, open joinery, turned ware, hand tool and varied stones sit together at useful scale. The editor and generator demonstrate that one section vocabulary can support multiple kinds of natural form. Complete specimen sharing is useful for copies. The hazel alone still needs 6,887 sections. A denser regional planting would need further evidence.

**Recommended next step**

Review the oak against the original, then inspect the mixed bed and the mallet at close range. If another art pass is needed, focus on mature crown grouping, bark and the hard-edged moss patch. Recheck the same planted and cleared orbit after changes. Retain the original forest. A full cottage interior and ecological simulation are outside this review. [Campaign transition](../../../docs/todo/Outstanding_Work.md) awaits the owner. C3 remains at 44/232 bounded ordinary paths, zero full qualifications.

## J. Repository and recovery

Local branch **c3/consolidation** started clean at `f7de457`. Implementation **`0e3f4cd`** carries **0.1.9:0**. The documentation checkpoint records evidence, [project memory](../../../PROJECT_MEMORY/README.md), the [library](../../../docs/Asset_Library.md), [botanical limits](../../../docs/Modular_Shared_Botanical_Geometry.md#g1d-implemented-subset), tool instructions, contracts, progress and roadmap. The working tree was clean after the local implementation and evidence commits. No push, merge or baseline change. [Frozen archive verification](snapshot.txt) includes the supplement. Preserve historical content, prior comparisons and recovery files.

The active ignored package is `build-unified`, 106 files at deployment. Its copied outputs were hash checked and the original scene, stove, chair and both plan headers checked in place. The disposable `build-d` build, private saves and full-resolution temporary captures are excluded from the handoff. The retained PNGs, summaries, changed-frame rows and test logs provide replay evidence. After a direct deletion was blocked, CMake cleaned 208 regenerable Debug outputs. The remaining 3,075,880,074 B of this run's scratch tree went to the Recycle Bin. All previous bin entries remained present. Only build-unified remains active.
