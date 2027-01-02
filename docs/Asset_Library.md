# Workshop library and garden

## Household Studio

Open **Studio.cmd → Page Down → V → F6** to inspect the [eight-piece household sample](../game/content/objects/home.plan) on the Riverlands workshop pad. Press **F6** again to return to the previous editor. The sample initially leaves the room draft alone.

| Key | Action |
| --- | --- |
| U, then Tab | Isolate a piece on a clear part of the pad, then browse the others. Isolation preserves size and turn. |
| Home, C | Frame the selection or restore all eight pieces. |
| A/D, Space | Orbit or switch to free flight. Use WASD, Q/E, drag and wheel. |
| F2, H | Cycle appearances or hide controls. Compare the linen with uniform colour and original detail. |
| Enter | Replace the current room draft with the sample for editing. Save any other work first. |
| F7/F8 in room editing | Write or reopen `Studio/porch.room`. Use Tab, arrows and R to select, move and turn pieces. |

The [collection](../benchmarks/results/g1i/README.md) contains the bed with folded bedding, open hutch with stacked linens, open storage chest, woven hamper, thin linen, tufted cushion, tied sack and bevelled chisel. Every entry is a separate MVX file. Bedding is part of the bed, and fittings are part of the furniture. The lid, hinges, tool and fabric are static. The [physical linen plan](../game/content/objects/linen.plan) exercises four native definitions in a fresh workshop. Local previews grant no material. [Maker recipes](Make_Voxel_Object.md#fabric-and-wicker) · [Catalogue and stock](../game/gameplay/Authored_scene.md#catalogue-and-working-geometry)

### Deferred geological refinement

The owner considers the G1h library sufficient for this stage. Preserve the pail as a reference for tapered hollow sections, staves, reinforcing bands, grip and grain orientation. Revisit the pickaxe tips when making functional tools. Keep the actual mineral bindings and the current generator available.

For later cliffs and outcrops, establish broad proportions and coherent primary fracture planes first. Add secondary chips and weathering where the silhouette warrants them. Use shared mineral fields for fine grain, veins and much of the small variation. Review cell noise on granite, regular sandstone ledges, triangular fragments between beds, repeated basalt proportions, abrupt moss on spherical rocks and the fracture planes and sheen of obsidian. Preserve the thin slate as a comparison.

## Stone Studio

Open **Studio.cmd → Page Down → V → F5**. F5 returns to the previous editor. Use **H** to hide the overlay or **F2** to compare detail. [Gallery and measured limits](../benchmarks/results/g1h/README.md) · [Make a stone](Make_Voxel_Object.md#make-a-stone)

| Key | What to look for |
| --- | --- |
| 1 | Two rows of native pieces. Compare the fractured granite, limestone with moss, veined marble, iron ore, clay-bearing shale and quartz pebble with the basalt, sandy strata, pickaxe, pail, obsidian and slate. |
| 2 | Scattered gravel on the workshop pad. Check gaps, cast shadows and variation. |
| 3 | A granite boulder with smaller worn neighbours in the meadow. |
| 4 | Stepped basalt columns, fractured talus and thin beds below. |
| 5 | A curving line of bank stones on the same meadow. This tests arrangement only. |
| 6 | Start on a 1 mm quartz fragment. **Tab** steps through 10, 35, 120 and 400 mm, then 1.3, 3 and 6 m. These are longest dimensions. The camera reframes at every stop. |

**A/D** orbits. **Tab** selects and frames, **Home** reframes, **U** isolates and **C** restores the group. **Space** switches to flight and back. Drag to look, use the wheel to move forward or back, **WASD** to fly, **Q/E** for height and arrows to turn. Ctrl slows movement and Shift speeds it up. Speed follows framing distance, down to millimetre studies.

**+/−** changes the arrangement seed in views 2–5. **F7/F8** save and reopen `Studio/stones.plan`. STONES1 stores the page, seed, index, framing and isolation flags. It recreates the layout from the installed definitions and recipe. It omits flight pose and source bytes. Changes to installed models can therefore change a later view. Invalid selections and malformed records leave the previous study in place.

Use the [physical plan](../game/content/objects/quarry.plan) for five native pieces in a fresh workshop. The Studio studies reuse the actual saved cells, with display transforms for scale. Scaled groups may intersect and grant no inventory, collision or terrain edits. Individual definitions still work through the ordinary catalogue. The production forest and regional geology are unchanged.

## Crown controls

Save your current drafts before opening a sample. In **Studio.cmd → Page Down → V → S**, press **G** while editing plants to switch between G1f and G1g. The sample starts facing the stand. Press **Home** to frame the selected plant and **U** to isolate it. **Tab** advances through the oak, pine, birch and smaller plants. Use **R** for a 15° turn. **T** twice takes you to the outer foliage.

In G1g tree or branch view, **W** switches between prepared twig surfaces and direct native cells on the same scaffold. Choose direct for detailed inspection of veins, needles and painted edges. Use **L** for the reference branch and **J** to expose the wood. **Y** always opens the individual part and **E** there compares the sampled sheet. **F** returns to trees. The regional landscape keeps its original trees.

Use **E** in the G1g tree or branch view to cycle these settings and **[ ]** to adjust them. Settings apply across the draft. **F7** saves them with the planting, selected view and five part files. **F8** reconstructs them. Save in G1g to keep your adjustments. G1f writes the earlier recipe.

| Setting | Default | Range | Effect |
| --- | ---: | ---: | --- |
| Density | 100% | 20–140% | Thin or fill deterministic blade and stalk sites while retaining the supporting twigs |
| Side shoots | 2 | 0–3 | Lateral leaf-bearing twigs on each shoot |
| Spread | 110% | 75–135% | Overall assembly scale, including its leaves |
| Leaf size | 100% | 70–130% | Length and width relative to the assembly |
| Inclination | 40° | 0–75° | Maximum random roll around the blade axis |
| Bud gaps | 5% | 0–40% | Omit groups at selected tree buds. The reference branch keeps all nine attachments |
| Bend | 100% | 0–150% | Curve fine wood and change the lean of the main shoot |

See [the matched captures](../benchmarks/results/g1g/README.md) and [representation limits](Modular_Shared_Botanical_Geometry.md#g1g-prepared-shoots).

## Garden camera

**Space** switches between flying and editing plants. You can also start flying by dragging with the left mouse button or scrolling. The camera starts from the current view. Press **Space** again to edit from that position. Camera moves stay local to Studio and are excluded from saved recipes.

| While flying | Action |
| --- | --- |
| W / S, A / D | Fly forward or back, strafe left or right |
| Q / E | Descend or rise |
| Left drag or arrows | Look around |
| Mouse wheel | Move along the viewing direction |
| Shift / Ctrl | Fly faster or slower |
| Home / Tab | Frame the selected plant or move to the next one |
| U / H | Isolate the selection or hide the overlay |
| C | Leave flight and cycle the preset views |

When editing, **W**, **E** and **Q** resume their normal editing functions. **A / D** returns to the preset orbit. **F1** toggles the full tool panel in tree views. **Home** also works from edit mode. In the furniture editor Home still starts a new placement. The free camera can pass through branches and surfaces. Use Home to recover your bearings.

## Attached grove

**Studio.cmd → Page Down → V → S** opens the [16 props](../game/content/objects/canopy.plan) and [ten specimens](../game/content/objects/attached.plan) on the same Riverlands pad. Save both drafts before opening an example. Use **B** to switch between furniture and plants. **F7** and **F8** save and reopen the active draft. The original **P** and **G** samples remain available from furniture mode.

| In plants | Operation |
| --- | --- |
| C, A / D, H | Cycle porch, stand, selected, detail, bed and forest cameras. Orbit and hide the HUD. |
| Tab, U, T | Select, isolate and inspect bark or an outer bud. |
| L, I, Q, J | Generate a branch from the selection, inspect stalk and parent IDs, hide or restore the secondary fork, toggle foliage. Q and J are inspection filters. |
| Y, P, E | Inspect a solid, cycle species default and the five shelf parts, compare with a folded width sample. F2 changes the appearance override. |
| F, M | Generate attached trees or enter the earlier sculpted → production → G1d comparison. F returns to the attached system. |
| 1–9, + / −, Z / X, R | Add a planting, change seed, scale or rotate it. Insert copies a planting under a new ID. |
| K | Rebind the entire kit to the five current shelf files. Use F8 to recover a saved kit. |

P changes the shared woody blade selection across the draft. The small flower and grass recipes retain their species-specific assignments. L and Y start isolated. In branch view C once moves below and twice above. Use F to return to the planting. Loading a saved branch preserves the selected row and isolation. Cold tree edits can pause Studio briefly.

| Furniture key | New model at 128 cells/m | Occupied cell envelope XYZ | Material |
| --- | --- | --- | --- |
| I | [Two-tier shelf](../game/content/objects/shelf.mvx) | 687.5 × 671.9 × 250 mm | Two timber grains, brass pins |
| [ | [Slipware bottle](../game/content/objects/bottle.mvx) | 140.6 × 250 × 140.6 mm | Two ceramic paints |
| / | [Serving dish](../game/content/objects/dish.mvx) | 281.3 × 85.9 × 281.3 mm | Ivory ceramic with blue foot and rim bands |
| ] | [Tack hammer](../game/content/objects/tack.mvx) | 179.7 × 320.3 × 62.5 mm | Iron, brass, timber |

The G1g catalogue contained 51 definitions. G1h raised it to 63 and G1i to 71. Use / in furniture mode for the dish. The new sample exchanges three props in the old layout. The stove, jars, bench and candle remain available. No new live stock or tool action. [Visual review and measurements](../benchmarks/results/g1f/README.md)

## G1e sample

**G1e · Studio.cmd → Page Down → V → P** opens the updated [16-piece layout](../game/content/objects/pottery.plan) and [ten plantings](../game/content/objects/orchard.plan). **G** still opens G1d from furniture mode. Both commands replace the unsaved drafts. **B** switches between furniture and plants. [Illustrated comparisons](../benchmarks/results/g1e/README.md)

## Orchard additions

| Furniture key | Native object | Occupied bounds XYZ in mm | Reuse and bindings |
| --- | --- | --- | --- |
| Z | [Turned jar](../game/content/objects/porcelain.mvx) | 250 × 195.3 × 250 | Sixteen-sided profile, two ceramic paints, selected shoulder finish |
| X | [Hand-shaped jar](../game/content/objects/pinched.mvx) | 257.8 × 195.3 × 250 | Same profile, lowered quarter rim, raised blue slip on one shoulder, flat finish |
| M | [Bench](../game/content/objects/bench.mvx) | 1031.3 × 445.3 × 343.8 | Three clipped boards, timber legs and rails with brass fasteners and differing grain axes |
| U | [Hand cultivator](../game/content/objects/cultivator.mvx) | 140.6 × 390.6 × 70.3 | Three bent iron tines, modular timber grip and brass ferrules |

All four are 128 cells/m MVX1 models with [desktop authoring](../tests/OrchardMaker.ps1), save/reopen, [geometry checks](../benchmarks/results/g1e/vessels.txt) and game inspection. G1e reached 47 physical definitions. The room is a private composition. The cultivator has no digging action.

### Botanical shelf

| Native part | Maker mm at 256 cells/m | Prepared use |
| --- | --- | --- |
| [Lobed](../game/content/objects/parts/lobed.mvx) | 125 × 7.8 × 62.5 | Oak and hazel twig sprays |
| [Serrate](../game/content/objects/parts/serrate.mvx) | 93.8 × 7.8 × 46.9 | Birch sprays and small plant leaves |
| [Quill](../game/content/objects/parts/quill.mvx) | 101.6 × 7.8 × 15.6 | Pine needles |
| [Cupped](../game/content/objects/parts/cupped.mvx) | 78.1 × 7.8 × 39.1 | Daisy, poppy and weed petals |
| [Rush](../game/content/objects/parts/rush.mvx) | 140.6 × 7.8 × 23.4 | Grass and reed blades |

These files supply full native geometry in G1f and mid-plane sections in G1e. The [botanical preparation](Modular_Shared_Botanical_Geometry.md#g1e-sculpted-preview) supplies fold, physical size, local orientation and colour. They add no stock. In plant mode use **C** once for the stand, twice for the selection. **Tab** selects a plant. **U** isolates it, **M** cycles sculpted → production → G1d and **T** visits bark and terminal foliage on a sculpted tree. **P** cycles the shared tree outline override. **K** loads the five current shelf files. **J** hides foliage and **I** inspects structural roles. **+/−** changes seed. **F7** saves all placements including hidden ones. **F8** restores the package. Production compares the fixed reference crown at the same transform. Switch back to sculpted to see seed changes.

[Studio.cmd](../Studio.cmd) → **PgDn → V → G** opens the Riverlands workshop sample. **H** hides labels. **C** advances from the bench to the stand, selected specimen, detail, bed and original forest reference. **A/D** orbit. Press **B** to edit the furniture and **V** to leave the room. [Illustrated G1d review](../benchmarks/results/g1d/README.md) · [Maker](Make_Voxel_Object.md) · [Room controls](../game/gameplay/Authored_scene.md#room-studio)

## Object register

Dimensions below measure the occupied cell envelope in XYZ order, rounded to 0.1 mm. Actual solids can occupy fractions of those cells. Each new object was created, saved, reopened and inspected from several angles with the desktop Maker and the in-game Vulkan renderer. [Geometry checks](../benchmarks/results/g1d/joinery.txt) · [Maker actions](../tests/GardenMaker.ps1) · [physical bindings](../game/content/objects/materials.txt)

| Key in room | Asset and envelope in mm | Structure | Appearance and material |
| --- | --- | --- | --- |
| Q | [Ladder chair](../game/content/objects/chair.mvx) · 406.3 × 882.8 × 406.3 | Revised copy of G1b seat with paired upright posts, slats, cross rails and pins | Oak and walnut timber, brass caps. Vertical grain on walnut. |
| W | [Orchard crate](../game/content/objects/crate.mvx) · 421.9 × 281.3 × 312.5 | Construction study with corner posts, floorboards, open grip slots and separated plank courses | Timber, brass fixings. Vertical post grain, horizontal long boards. |
| E | [Mallet](../game/content/objects/mallet.mvx) · 250 × 406.3 × 109.4 | Four cuts form octagonal ends. Two bands frame the head. A modular grip ends in a flared stop. | Oak head, walnut handle, brass bands. Grain changes axis at the handle. |
| Y | [Tea caddy](../game/content/objects/caddy.mvx) · 187.5 × 218.8 × 187.5 | Hollow turned body, painted courses, stepped wood lid and knob baked into one object | Ivory and blue ceramic, timber lid and brass finial. No opening action. |
| +/− | [Shale](../game/content/objects/shale.mvx) · 359.4 × 101.6 × 281.3 | Seed 61, low chipped slab with patches of green on the crown | Stone and foliage fields. Ceramic and plant bindings approximate stone and moss. |
| +/− | [Spire](../game/content/objects/spire.mvx) · 250 × 406.3 × 250 | Seed 178, tall fractured stone | Shared mineral field, ceramic proxy |
| +/− | [Cobble](../game/content/objects/cobble.mvx) · 187.5 × 164.1 × 187.5 | Seed 44, selectively sanded edges | Shared mineral field, ceramic proxy |

All seven are native MVX1 at 128 cells/m. They reuse existing planes, brushes and shared appearance resources. The game registers them as physical definitions. Placing them in Room Studio gives a private composition preview. Only a new physical workshop plan can grant stock. The crate's side boards share a slot with the front boards. For a distinct cross-grain treatment, allocate a separate paint. The chair's posts share the walnut override with some earlier stool details.

Earlier controls remain useful. See the [G1a mug, modular grips and arch](../benchmarks/results/g1a/README.md), [G1b seats, trestle, compound patio and entrance](../benchmarks/results/g1b/README.md), [G1c turned ware, candle, seeded rocks and stamped flowers](../benchmarks/results/g1c/README.md). The [new furniture plan](../game/content/objects/garden.plan) keeps thirteen independent placements. The trestle, stool, daisy, vase, bowl and candle reuse the earlier definitions. The crate illustrates construction joints without establishing their strength.

## Plant recipes

The [garden](../game/content/objects/leaves.plan) stores independent root placements. The repeated grass clump shares one preparation. Tree and ground cover rows do not grant physical stock. These analytical components have continuous positions in metres, independent of Maker cell pitch. [Measurements](../benchmarks/results/g1d/botany.txt) give actual part counts, bounds and retained data.

| Add | Recipe | Retained form |
| --- | --- | --- |
| 1 | Oak | Wide irregular forks, dark buttresses, broad green sprays |
| 2 | Pine | Narrowing multi-branch tiers and dark pointed needle groups |
| 3 | Birch | Slender pale leader, ascending forks, hanging twigs and amber sprays |
| 4 | Daisy | Two stems with inclined radial heads and pale narrow petals |
| 5 | Poppy | Three stalks and broad scarlet petals with dark centres |
| 6 | Grass | Tuft of stalks with narrow folded blades |
| 7 | Reed | Tall paired blades with alternate seed heads |
| 8 | Weed | Five flowering stems with violet florets |
| 9 | Hazel | Low shrub using the woody fork family |

In the garden editor, a number adds a specimen at its initial planting position. **Tab** selects, **+/−** changes seed, **Z/X** changes uniform size by five percentage points, **R** rotates 15°, arrows move 10 cm and **PgUp/PgDn** change height by 5 cm. **Insert** copies with a new ID and **Delete** removes the current plant. Check soil contact visually. Height is manually set relative to the pad. Plants do not snap to terrain or exclude other crowns.

Use **J** for branches and stems alone. **I** cycles through examples of present component types, showing the part number, parent and section dimensions. The numbers are local to the same recipe version, species and seed. **F2** compares detail. **N** clears the temporary planting. **F7** saves `Studio/garden.flora` and **F8** reloads it. **O** restores packaged plants only. In the room, **F7/F8** operate separately on furniture in `Studio/porch.room`. **G** replaces both drafts with the packaged example. Save changes first.

For a quick comparison, add an oak to a clear garden, press **C** twice, toggle **J**, then change the seed. Use **Insert** and move the copy clear to share its definition. Adjusting yaw, size or position keeps the same local branching. Change the seed again to prepare a distinct tree. The [botanical contract](Modular_Shared_Botanical_Geometry.md) explains versioning and limits. These previews do not modify the regional forest or its harvest records.
