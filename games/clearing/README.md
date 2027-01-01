# Woodland clearing

[Shared Riverlands](../../docs/Shared_Riverlands.md) is the ordinary game. This reference guide describes independent local comparisons. See the [shortcut index](../README.md) to translate historical launcher names.

Open the clearing with `Play.cmd --clearing` or `Play.cmd --traditional --clearing` from the repository root. Both profiles use the same controls, simulation and input script. The grid cabin has a stepped roof. The triangle cabin has planar roof slopes. Trees and the stream use shared analytical boxes in both.

![Woodland clearing with the cabin open and fireplace lit](clearing.png)

The default render target and screenshots are **1920 × 1080**. The starting window has a 1920 × 1080 client area when the desktop can accommodate its borders. On smaller desktops it fits the available work area. The HUD, click coordinates and construction guides use the same 16:9 framing.

## Geography

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md) with the Vulkan build, or pass `--geography`. This dry lab has its own saves. [Joined slopes](../../benchmarks/results/Joint.md) · [Ridge comparison](../../benchmarks/results/Geography.md)

**Inspect a shape.** Press **6**, then **F**. The same opposite high corners can form a ridge or a valley. Watch the initial volume change from 42.667 to 21.333 m³. Press **Tab** twice for a recess and a bulge. **7** repeats the corner pattern over nine tiles. **8** assembles two outcrops from three rises. Try **V** for a side view or **C** to see the layers. [Examples and limits](../../benchmarks/results/Tower.md)

| Keys in 6–8 | Action |
| --- | --- |
| **Comma / Period** | Cycle the 16 corner masks on 6 and 7. Bits 1, 2, 4 and 8 raise corners 00, 10, 01 and 11 in X, Z order. The outcrops supply their own heights. |
| **F**, **Tab** | Flip the connecting diagonal. Cycle linear, recessed and bulging faces. |
| **N**, **O** | Cycle 4, 8 or 2 segments per rise. Cycle tile sides of 4 m, 1 m or 125 mm. |
| **J X I** | Cut both sides of the join by one eighth of the tile side and inspect the returned rock. Initial profile volume excludes the base and rim. Stock tracks actual cuts across both owners. |
| **End**, **B**, **C**, **T** | Close view, inspection modes, section or bed slope. **R** restores the last cut outside section view. |

Changes to the defining shape settings select a separate experiment. The outcrops share one continuous surface. You can cut into it, but cannot pull out individual blocks. The following presets and controls cover specimens 1–5.

**Try the tower.** Press **4 End**. Look at the lower edge of the light limestone band. **Tab** switches to the same spacing with a single plane per triangle, then to 1 m spacing, then back to joined slopes. **B** four times shows the intersection in gold. Two more presses step through flat lighting and back to regular lighting. **I X** shows the two kinds of rock removed. **C** slices through this end of the tower. Leave the section before using **R**.

**Try the alpine crest.** Use **5 End** to sight along the crest and **Tab** to compare the silhouettes. **J X** cuts through the shared row. With **I** on, both A and B should have rock in stock. **F5** replaces the current Geography save, **F9** restores the saved specimen, and **J R** shows the ridge after undo.

1. Press **F** for a straight 6 m ridge across the grid diagonals. Watch the crest range. Press **F** again to reflect the ridge and **F** once more to return. **Tab** twice takes you through the refined grid to the aligned planes. Keep the same view and watch the silhouette.
2. Press **J X X I** to lower the crest by 1.25 m where the two regions meet. Check the stock from A and B. **C Z** shows the cut in section. Move the slice with **Q/E**. Return with **C** before cutting or undoing.
3. Press **F5**, choose **4 C** and cycle **T** to follow the beds through the mesa. **F9 J** returns to the saved cut. Press **R** twice to restore it.

| Keys | Action |
| --- | --- |
| **1–5**, **N** | Ridge, dunes, meadow, split mesa and alpine arête. Cycle three variants of each. |
| **Comma / Period**, **O** | Rotate a ridge in 15° steps from 0° through 90° plus a −45° control. Move its centre by a quarter metre per step. |
| **F**, **Tab** | Select the diagonal ridge control, then reflect it. Tab cycles grid choices. Specimens 4 and 5 have joined slopes, ⅓ m and 1 m controls. |
| **T**, **B** | Cycle four bed slopes including horizontal. Inspect lighting, materials, face normals, shading normals, triangles and flat lighting. The triangle view highlights both owner seams and slope intersections. |
| **End** | Close view of the mesa or alpine ridge. Also positions the section plane. |
| **V**, **Home**, **J** | Cycle five cameras, return to overview or aim at the join. |
| **WASD**, **Q/E**, drag or arrows | Fly, change elevation and look around. |
| **C**, **Q/E**, **Z** | Toggle section, slide through it and zoom. |
| **X**, **R**, **I** | Lower the targeted station 0.625 m, undo a cut or inspect retained rock and excavated stock. Outer borders stay fixed. Move clear before undoing. |
| **F3**, **H**, **F12**, **Esc** | Statistics, hide overlays, capture or exit. |

Each combination of shape, variant, placement, grid and slope has separate cuts. Switch back to revisit them during this session. **F5** saves just the active specimen. **F9** restores its recipe and history at the overview. Slots are `Terrain/formation-grid.bin` and `Terrain/formation-mesh.bin` under the normal save root. Switching grids after a cut compares different specimens.

## Terrain

Open **[Microvoxel Terrain](../microvoxel/README.md)** or **[Traditional 3D Terrain](../traditional_3d/README.md)**. Both survey the same 4 km × 4 km landscape. The generator and transfer rules are shared. Saves are separate. This is the first site in the [reference world](../../docs/todo/Consolidation_and_Integration_Plan.md). The woodland cabin and earlier labs have their own worlds.

**Eastern trails.** Press **'** to tour ten [seeded landmarks](../../benchmarks/results/WQ7_Landforms.md). Press **semicolon** to cycle through oak, ash, redwood, willow, pine, birch, fir, acacia and sedge. **H** hides the survey overlay. Trees and loose scree are scenery. You can still move through them. Set `SPATIAL_REGION_SEED=1` before launch for the eroded coast and exposed seabed. The standard seed is 3701. Press **3** for the chamber with a wide beam or **4** for the ore face with a close inspection light. **L** cycles intensity.

**Inspect the trees.** Press **;** to select a stand. Each **Shift + ;** switches between a close view of its bark and its foliage. Move with **WASD** or change height with **Q** and **E** to see the gaps from another angle. **H** hides the overlay. The [detail study](../../benchmarks/results/Tree_Relief.md) shows the same oak and redwood before and after carving. The sloped leaf layers, branch cuts and bark fissures are part of the shared visual models. They cast shadows, and you can still fly through them.

**Ground-level stops.** On the Riverlands map use **G** for prairie, **T** for the marsh bank, **F** for the old-growth forest floor, **E** for a flowering meadow or **S** for dry steppe. Back in flight, **G** follows ground. Walk with **WASD**. Ground vegetation is visible in normal relief. **M** hides the grass and marks the actual parcel edges. Digging a surface cell hides its tufts and replacing the soil restores them. The [habitat study](../../benchmarks/results/Habitats.md) compares sightings and GPU costs. These plants have no harvestable stock or growth clock yet.

**Fell a tree in Riverlands.** Press **Ctrl + semicolon** to approach the current tree, initially oak. **Semicolon** cycles stands. Aim at the lower trunk within 4 m and tap **Ctrl + X** four times. The first stroke determines the side. You get wood from the notch and a stump stays rooted. The crown and remaining trunk fall together. Use **Ctrl + semicolon** during the fall for a wide view. **P** pauses and **N** advances one tick. **F5** saves and **F9** restores the moving log.

**Recover the wood.** Wait for **Settled**, then use **Ctrl + semicolon** to approach the next cut and **Ctrl + X** once. Repeat after the log comes to rest until all three sections are recovered. The readout separates stock from the remaining log. The lee reading uses a local 4 m/s crosswind probe. [Felling and terrain checks](../../benchmarks/results/Felling.md) describe the support limits, foliage accounting and save migration.

**Try two pines on seed 3701.** Press **Ctrl + K**, tap **Ctrl + X** four times and press **Ctrl + semicolon** during the fall. Look for **Caught on tree**. Approach the lower pine with **Ctrl + Shift + K** and fell it. Watch the first pine move again. After both stop, the first can read **On a log**. Approach the lower pine again and saw one section to release the upper tree. The shortcuts only place the camera. The same contact test runs elsewhere.

**Shake a tree.** Approach with **Ctrl + semicolon**, then **Ctrl + L** to shed a share of the crown. Repeat up to four times for broadleaves and twice for conifers. **Ctrl + B** cycles reversed, calm and forward drift. **Ctrl + J** visits a large group from the most recent release. Press it again after the group has landed. **P**, **N**, **F5** and **F9** pause, step, save and load. An individual tree's shed counter sits next to the site totals for airborne groups and grounded foliage cells. The 4 m/s lee test stays fixed for comparison. The separate drift reading samples the local wind used by loose leaves. See [physical vegetation](../../benchmarks/results/Physical_Vegetation.md).


**Check a slope.** Open the atlas with **backtick** and select **G** for prairie. Look down and toggle **M**. Dark lines mark parcel edges and gold lines show the supporting triangles. Cut with **X**, inspect the exposed sides, then use **R** to return the parcel. **G** outside the atlas follows the ground. The section viewer still shows the underlying material cells.

**Vegetation distance.** On the map choose **E** or **G**, then rise above the meadow or prairie. Individual plants give way to crossed projections and a seeded pattern across the hills. **Shift + semicolon** cycles bark and leaf views. Look for long pine needles, flat redwood sprays and short fir needles. The [WQ9 comparison](../../benchmarks/results/Vegetation.md) includes matched views and timings.

**Crown spill.** Press **0** and **P** to pause on arrival. **F** toggles the 4 m³/s spring. **O** advances the whole survey 30 seconds here. Compare the pocket and downstream readings. **B** raises the pass and pressing it again returns the material. **U** cuts or replaces the original crest. Return the previous change before making a different one. **K** recovers the water. [Experiment](../../benchmarks/results/Crown_Water.md)

**Skylight Hall.** Press **Shift+0**. **F** releases a single pulse of 1 kg tracer and 100 kJ. Save first with **F5** to repeat a trial with **F9**. **B**, **U** and **Y** shutter the north, south and overhead openings. **K** isolates the blind branch. **T** reverses the wind. **O** advances 30 seconds. Cyan clouds sample the tracer. Closing a shutter changes the airflow boundary without adding a rock wall. [Two experiments to try](../../benchmarks/results/WQ7_Replay.md)

**Riverlands.** New surveys open above the southern lake. Press **Backtick** (below Esc on a US keyboard) for the [regional overview](../../benchmarks/results/Riverlands.md). Click inside the chart to fly to that location. From the atlas use **L** for the lake, **R** for the river bend, **O** for old-growth forest, **A** for the alpine overlook, **W** for the marsh or **B** for the badlands. Blue follows the generated waterlines. Only the local water experiments simulate changing inventories. **F9** restores a saved survey with its original layout. Load it before using **F5** if you want to keep that slot.

**Field atlas.** **Tab** cycles relief, potential habitats, terrain coverage, climate tendencies, surface material, Reed Hollow drainage and major biomes, then returns to the overview in Riverlands. The regional maps show your position in gold. Time runs until **P**. **Backtick** or **Esc** closes the atlas. [Compare three seeds](../../benchmarks/results/Regions.md).

**Crown Massif.** Press **M** in the atlas for the mountain overlook. Compare layer **07** (broad climate and elevation) with **02** (local potential habitat). Set `SPATIAL_RELIEF` before starting Terrain to `riverlands` (default), `wild` (previous layout), `uplift`, `incised` or `rugged`. The chosen profile and regional seed are saved. Loading a previous survey uses its original terrain. The new trails, spring and gallery work in both `wild` and `riverlands`.

**Western terrain.** From the atlas, choose **1** for Ice Gate, **2** for Folded Hills, **3–4** for a dry river and its abandoned bend or **5–9** for the limestone field, entrances and skylight. **Shift + Page Up** jumps west directly. **,** and **.** cycle western views. At **8**, look down, inspect the ground with **M** and try **X** and **R** on the floor. **L** changes the lamp. Use **G** near the floor for terrain following.

Set `SPATIAL_REGION_SEED=7793` or `9187` before launch for another western landscape and spring catchment. Default 3701. **F5** saves the seed, excavations and water. **F9** restores the saved recipe. Start fresh for the new features. Set `SPATIAL_WQ5_TERRAIN=1` for the authored mountain belt and contiguous catchment. Set `SPATIAL_WQ4_TERRAIN=1` for the older sixteen territories and three atlas layers. WQ3 and WQ2 have their own switches with the same naming pattern.

### Reed Hollow

Dotted lines on layer 06 mark 32 m hydraulic regions. The live display counts wet regions and triangles. Litres across seams is gross transfer in the last 0.1 s sweep. A parcel passing two boundaries contributes twice. A restart clears this transient counter until another sweep. The reserve is the better measure of water supplied.

1. In fresh Terrain press **P** to pause, **J** to visit and **F** to open the spring. **O** advances all Terrain sites 120 seconds even while paused. At twelve presses the spring has delivered 936 m³. Watch the right-hand arm.
2. Press **K** to recover this site's water and close its spring. **B** excavates a surveyed alternative with ordinary 25 cm strokes. **F**, then twelve more **O** presses, gives the same input. Compare the left-hand basin. **U** returns the soil if those cuts are still last and clear of the player and lamp. Water already delivered stays in place and can redistribute. **X** grades one aimed station, **R** reverses the latest stroke.
3. On atlas layer **06**, gold marks the source, white the depressions and cyan the first predicted receiver. Mint traces a minimum spill path and coral shows the original cut plan. Blue follows the current water surface. This close-up faces the same way as **J** with +X to the left. The plan can be absent, as on seed 9187. Keep the spring off for a dry survey.


**Eastern Ranges.** Fresh surveys start above the eastern region. **Page Up** returns. In the east, **,** and **.** cycle fifteen viewpoints. Tap **,** three times from the overview for Amber Sands, Reed Hollow and Kettle Vale. **Home** returns to the original vista. **Backslash** cycles the eight [cave performance views](../../benchmarks/results/Caves.md) with the bright lamp on. [Regional gallery and timings](../../benchmarks/results/Dry_Fork.md)

### Dry Fork

In the east **Space** cycles eight views, starting with the junction. The final four follow the side channel, receiving bowl, crest and entire route. From a fresh survey press **P Space X V F**. This closes the main gate, opens the branch and feeds the upper end. **O** runs five seconds of ordinary terrain ticks including sites out of view.

1. After six **O** taps, save the advancing front with **F5**. The receiving bowl is still dry.
2. After another eighteen taps, the bowl is almost level with the crest. Press **B** to lower the bank by half a metre. Step another twelve times and compare floodplain storage at 180 seconds with a run from **F9** that leaves the bank intact.
3. Press **K**, then **U** twice. Watch the signed flow at the bowl turn negative as water runs back through the branch. **B** repairs the crest if it was lowered. **C** at the crest shows the section.

| Controls at the wash | What to watch |
|---|---|
| **F**, **X**, **V** | Start an upper feed, toggle the main gate, toggle the side intake. |
| **X** then **O** twice | Close the gate. Water below the gate keeps moving. **X** again reopens the gate. |
| **B**, **U**, **Y** | Cut or repair the crest. Transfer up to 600 m³ from supply to the bowl or up to 200 m³ from the plain back to supply. |
| **T**, **K**, **R** | Stop the feed, recover water and feed from the lower end. Check the gate and intake settings before repeating. **K** keeps those settings. |
| **I**, **C**, **N** | Show depth and velocity, inspect a cross section or advance one tick. **C** again leaves the section. |
| **F9** | Reload the moving pulse. **Tab** goes to High Tarns. |

The gate and side intake are flow controls. Normal grading is locked along the route. The main exit still collects water outside the simulation. Earlier SRV8 saves retain four views and a side collector. [Measurements](../../benchmarks/results/Delta_CPU.md) · [Save replay](../../benchmarks/results/Delta_Replay.md)

### High Tarns

| Try this | What to watch |
|---|---|
| **Tab** in the east, then **P** | Inspect High Tarns while paused. The view looks toward decreasing Z, so the western lake is on the **right**. Press **.** once for the divide. |
| **X** up to four times | Each cut lowers the central pass by 0.5 m and recovers 96 m³ of soil. A positive reading means flow to the east. **C** shows a section. Press **C** again to return. |
| **N**, then **P** | Advance one tick, then run. **I** toggles counters for net water transfer and displacement in the last repair. |
| **U** twice after the fourth cut | Raise the east lake from the reserve. Watch the sign reverse. Use **R** four times to return soil. If there is too little room for water, drain the affected side first. Move clear of the cut. |
| **F / T**, **U / Y**, **[ / ]** | Add or return 1,000 m³ west and east respectively. The isolated pond uses 100 m³ per stroke, with **[** removing and **]** adding. Press **F** once on fresh terrain to see the untouched pass spill. |
| Outside both water sites, **G**, look down, **X** | Follow the surface. Aim at ground within 14 m. Lower the nearest station by 250 mm across six sloping faces. **R** undoes the last ordinary grade. The perimeter and water survey have protected margins. |
| **F5 / F9** | Save and load the complete terrain slot, including the clock, water, grades and section return view. Earlier saves retain their original geography. Start fresh to explore the new region. |

The [eastern study](../../benchmarks/results/Eastern_Replay.md) uses a separate finite reserve. **Page Down** remains available for the earlier chamber. For a fresh survey using the pre-WQ2 geography, set `SPATIAL_PRIOR_TERRAIN=1` before launch and clear it afterwards. For the six WQ2 districts use `SPATIAL_WQ2_TERRAIN=1` instead. Loading a save restores its own terrain version.

**Chamber and shaft.** In a fresh survey press **Page Down**. This digs a 2 m room and an exterior shaft using 79 normal strokes. They share a 500 mm wall. Earlier survey recipes and conflicting cuts block setup. You can return to an existing chamber with the same key. The top left shows the full opening. The right side shows room capacity and open area below the test line. Shading marks all empty space below this elevation, even in isolated pockets. The survey starts dry. Press **F** to run the [wet experiment](../../benchmarks/results/Wet.md). The room and the bottom 2.25 m of shaft have finite capacity and equal prescribed air pressure. The tank holds 9,000 L and stays separate from the river sites.

| Key | Chamber experiment |
|---|---|
| **X** | Cut the wall at the pinned position. The first wedge exposes 0.125 m². |
| **T**, **C** | Switch between the shaft and the opening in section. **C** takes you inside in 3D and back. |
| **F**, **U** | Add up to 5,000 L to the room or 375 L to the shaft. Both draw from the same tank. Start with **U X** for reverse flow. |
| **O** | Cut a second rectangular opening 750 mm below the upper sill. Wait for equal levels with both ports open. Press **R** once to try reversing the flow. |
| **P**, **N**, **K** | Pause or resume, advance one paused tick, or return both pools to the tank. **K** keeps the cuts. |
| **[ ]** when wet | Return up to 250 L from the room to the tank or add up to 250 L. |
| **[ ]** when dry | Move the depth line in 62.5 mm steps. Try four steps down from the initial 1.25 m. The opening still connects to the shaft, but the area below the line falls to zero. |
| **Y X** | Change to the box and remove the other half. The sill stays 1 m above the floor. |
| **R** | Return the last wall cut. Each side keeps its water. Drain some first if the replacement would overfill it. Clear the camera and lamp first. **Delete** returns to normal outcrop tools and full undo history. |
| **F5**, **F9** | Save or load the terrain slot. Wet saves retain water, pause and chamber view. For a dry save press **Page Down** again after loading. The dry test depth is temporary. |

The signed rate points toward the shaft when positive. The arrows show direction. **Net** counts water that crossed the wall since filling, excluding tank transfers. **Displaced** reports the water moved within both sides by the last wall change. Opening the room does not rewind earlier transfers. After **Delete**, **V** cycles the [ordinary terrain widths](../../docs/Terrain_Scales.md) of 250, 125 and 62.5 mm. The full chisel range still reaches 7.8125 mm.

The [gallery](../../benchmarks/results/Space.md) shows how the section relates to the [measured areas](../../benchmarks/results/Space_CPU.md). **X** in this experiment always uses the wall position, including when looking elsewhere. Leave with **Delete** or **Home** to resume ordinary aiming.

**Carve a wedge.** In a fresh Red Basin survey press **Delete** once, then **I** for material amounts. Keep the camera still. **Y** changes the box to a wedge, **X** cuts a 45° incline rising toward +Z. The mint outline follows the selected tool. The ramp takes **28.533 L**. Repeating the same stroke removes nothing. Press **[** to halve the width, **Y** for the box, then **X**. You now have **36.144 L**. **C** opens a side view through the latest cut. Press **T** there for a front view. **C** returns. **R** should leave just the slope.

To reverse the order from a fresh face use **Delete I [ X ] Y X**. The last receipt changes and the total stays the same. Each section passes through the center of the last tool, so the two sections show different slices. **W S** move the side slice across the face. The [gallery](../../benchmarks/results/Wedge.md) shows both cuts. At other viewpoints the ramp always rises along the same local axis. Switch to a box, shift the aim or use a different size to remove more rock.

**Enlarge a recess.** In a new survey press **Delete**, **I** and **[**. The tool is now 250 mm. Press **X** for 12.978 L, then **]** to select the surrounding 500 mm cell. The preview shows 72.157 L remaining. **X** finishes the larger cut. You now have **two cuts and one box**. Press **R** to get the small opening back. **I** shows the next stroke, the latest accepted stroke and total recovered rock by bed.

**Cut across the grid.** **T** switches between grid placement and centering on the hit, snapped down to a 7.8125 mm grid. In centered mode press **X** again to advance roughly half a tool width on a flat face. Try changing size partway through a tunnel. Section mode (**C**) starts with a side view through the latest stroke. **T** there switches between side and front sections. Use **[ ]** to zoom, **A D** to pan, **W S** to sweep through the rock, and **C** to return. [Gallery and checks](../../benchmarks/results/Union.md)

Each game permits 4,096 strokes and 1,024 active pieces, including boxes and ramps. The counts can differ. Compact boxes can split again during undo. Unsupported edits leave the stock and history unchanged. Earlier saves retain their original rules. Use `SPATIAL_BASIN_V6=1` for the overlapping box control. To start the earlier disjoint-only version use `SPATIAL_BASIN_V5=1`.

**Red Basin chisel.** Start a fresh survey and press **Delete** for the shale band. **I** shows the selected and recovered amounts by material. The mint outline follows the surface inside the tool. **X** takes only occupied rock. Press **X** again to deepen the recess. **C** centres a section on the last cut. **[** and **]** adjust zoom there. **C** returns you to the previous camera if clear. **R** restores the latest outcrop cut. Move yourself and any placed light clear first.

Try **Delete** four times from the starting vista for the close-up. **[** halves the tool, **]** doubles it. Six halvings take 500 mm to 7.8125 mm. **Ctrl** slows movement in proportion to the tool. Press **L** to light the interior. In the older recipe 5 survey up to 128 cuts can touch and overlap is refused. **F5** replaces this game's Terrain save. **F9** loads the recorded landscape and sets the tool to the last cut's size and shape. Off-grid strokes resume with centering enabled. Aligned strokes resume in grid mode. Earlier surveys stay on their original geometry. Set `SPATIAL_BASIN_V4=1` for the previous starting recipe. [Photos, tests and limitations](../../benchmarks/results/Chisel.md)

**Twin towers.** Press **Insert** in a fresh survey. The thin blue-grey shale band crosses the foot of the nearer tower. Use **I X** to inspect the excavated volume, **R** to restore it and **Insert** three more times to see the corner, rear saddle and both towers. The [new survey](../../benchmarks/results/Tower.md) preserves the intersection of the wall and apron. For the previous surface set `SPATIAL_BASIN_V3=1` before launching. Loading a save restores its own version. **F5** replaces the selected game's Terrain save.

**East mesa.** In a fresh survey press **End** to look up a fracture. Press it again for the opposite view. The third press aims at the limestone lip. Use **I** for stock, **X** to cut, **F5** to save, **F9** to reload and **R** to undo. **C** slices the formation and **M** shows the facets. A fourth press of **End** gives an aerial view. The fitted ridges use the same terrain queries and stock as the [rest of Red Basin](../../benchmarks/results/Fit.md). Loading a previous survey restores its original geometry and cuts. Start fresh to see the new fit. Each game has one Terrain slot and **F5** replaces that slot.

**Red Basin.** Press **Enter G**, then hold **W** to walk beneath the divide and through the join between two regions. Look up at the skylight. Press **Enter** and use **Period** and **Comma** to tour eleven views. The third and fourth look down at clay on opposite sides. Use **X** at each, then **I** to compare stock. **R** returns the most recent cut on the targeted side. Ordinary digging protects the outer rims, shared row and upper passage.

**Open a second route.** Press **Enter Tab** to face the upper wall. Aim across the rock or strafe with **A/D** to move the green outline. Keep the HUD on. The offset snaps to eighths of a metre and stops before the opening leaves either region.

| Key | Effect |
|---|---|
| **[** and **]** | Narrow or widen by 25 cm, from 1.5 to 4 m |
| **−** and **+** | Lower or raise the crown by 25 cm, from 2 to 4 m |
| **T** | Cycle through level sills at 0, 0.5 and 1 m, then two 0.75 m sills with opposite 25% slopes across the opening |
| **Y** | Toggle bevelled and rounded shoulders |
| **X** then **I** | Cut once and inspect the excavated beds, open area, lowest lip and the volume of the cut below world Y = 1 m |
| **G** then hold **W** | Walk through. A high sill can require **E** to fly up |
| **R** | Return the rock from the gallery when the eye and placed lamp are clear. The tool unlocks again |

For a sloping arch try **[ [ − − T T T Y X** from the default. To see both levels, press **Enter**, then **Period** six times and **C**. [Upper crossing](../../benchmarks/results/Seam.md) · [Lower route](../../benchmarks/results/Red_Basin.md)

**Dry hollow.** Press **Enter**, then **Comma**. Note the volume to the lowest escape route. Press **X** to deepen the floor and **R** to undo. This measures the shape of a depression. It doesn't add water.

[![The lower passage below the divide](../../benchmarks/results/red_basin/redwide.jpg)](../../benchmarks/results/Red_Basin.md)

**Walk into the mountain.** Press **2 L L G** from a fresh start and hold **W** for about eight seconds. The high lamp shows the passage leading down to the chamber. Back out with **S**. Ground following uses the connected open space at the eye, so you can travel beneath rock. It still stops at walls and steep rises. **Q/E** resume flight.

**Stone gates.** Press **9 G** and hold **W** to pass beneath the sandstone bridge and the limestone vault. Look up for the skylight. Press **9** again and use **Period** or **Comma** for eight views. **M** switches between the authored smoothing groups and flat faces here. **C** shows a vertical section. Press **9**, then **Period** twice for a nearby patch of sand. **X** cuts the surface at a vertex of the triangle you hit. **R** returns the last local cut when clear. The rim, bottom and last thickness of a roof are protected. The stock readout here is separate from the metre parcels. Water and wind run at their original sites. [Views, measurements and limits](../../benchmarks/results/Gorge.md)

[![Two natural arches and fractured columns](../../benchmarks/results/strata/doorway.jpg)](../../benchmarks/results/Gorge.md)

**Walk the channel.** Press **Z F Space K G**, then hold **W** to climb out and **S** to walk back down. **G** eases the camera towards the surface even when engaged high above the ground. Slopes in the camera path leave the metre steps, water capacity and pick targets intact. Use **Q** or **E** to go back to flight.

**Open the cave roof.** **F7** starts the wind experiment. **F8** aims at the thin roof. **X** opens it. Look up through the new hole with **F11**. **Comma** reverses the driving wind, **Period** turns it a quarter turn, and **Minus** cycles 4 m/s, 8 m/s and calm. The drive changes over time. Watch the sign of the upward flux. **R** returns the last piece. **/** hides or shows the arrows. **I** adds solver statistics. **P** and **N** pause and step both air and water. The two patches can run together but are physically separate. The arrows show sampled velocity, including local currents beside a sealed roof.

**Take light underground.** Press **4** for the copper seam. **L** cycles the inspection beam through low, high and off. Press **F1** to put a warm light at your current position. Back away and look back towards it. **Backspace** removes it. The light stays in the survey save and blocks replacement in its own cell. [Lighting and airflow comparison](../../benchmarks/results/Terrain_Integration.md)

**Cut a shaped spillway.** **F6** opens the [limestone experiment](../../benchmarks/results/Rock_Site.md) in its own frame. **1** looks down the gorge, **2** faces the notch and **3** looks over both pools. Drag to look around. **X** removes a 650 kg wedge, **R** returns it. **U X** starts with a full downstream pool and opens the lip to reverse the flow. **Home** resets to the original supply. **P** pauses this experiment, **N** steps once. **F5** and **F9** save and load the pools separately. **F6** returns to the survey. Both clocks keep running unless paused individually. Once you visit, the main Terrain save also includes the [pools, wedge and local pause state](../../benchmarks/results/Limestone_Replay.md). Load it outside F6 to bring back the entire survey. Survey fast-forward advances the pools if they are running.

**Frame limits.** The default is 60 fps and FIFO. Set `SPATIAL_FPS=0` to remove the application wait or use an integer cap from 1 to 1000. `SPATIAL_PRESENT` selects `fifo`, `mailbox` or `immediate` where supported. See [pacing controls and results](../../benchmarks/results/Terrain_Pacing.md).

**Terrain reuse.** Direct Vulkan Terrain, embedded and TCP clients keep the last submitted 1080p scene (7.91 MiB extra) and draw a fresh HUD over it. Camera or marker changes and any terrain buffer publication force fresh shading. The world keeps advancing. Set `SPATIAL_RETAIN=0` before launch for a redraw control. The last F4 CSV column `scene_reused` reports a hit. To benchmark flight, turns, edits and stills, use [the Riverlands route](../../benchmarks/results/P2_Riverlands.md#repeat-the-test).

**Moving terrain.** In both games, Terrain, embedded and TCP views prepare one approaching strip of terrain pages in the background. A camera turn still gets fresh lighting. Missing or edited ground is prepared from the current world before drawing. Set `SPATIAL_STREAM=0` for synchronous page preparation. The experimental `SPATIAL_SUN=1` adds a 1 MB Riverlands table that can skip distant sunlight checks in clear areas. Set `SPATIAL_ROUTE_MOTION=1` with `--riverlands-study` to add repeated cut and repair, two diagonal out-and-back flights and a fixed view over a running world. See [motion results](../../benchmarks/results/P2_Motion.md).

**Tree visibility trials.** Leave `SPATIAL_SCREEN` unset for normal play. In a PowerShell window set `$env:SPATIAL_SCREEN='32'` before launching either game to use GPU screen tiles. Sizes 8 and 16 work too. Use `'canopy'` instead to test a separate fixed-sun filter for standing trees. Each client chooses independently. Set `$env:SPATIAL_SCREEN=$null` to restore the default. [P2e](../../benchmarks/results/P2_GPU_Visibility.md) covers controls, memory costs and image verification.

[![View along the valley](../../benchmarks/results/terrain/refined-ridge.jpg)](../../benchmarks/results/Terrain_Views.md)

**Try the cascade.** From a fresh survey press **Z**, **F**, **Space**. That puts 19 m³ in the upper pool from a finite 32 m³ reserve, then excavates 22 m³ of the ridge. **K** looks up the fall from the trench. **Z** returns to the overview. After about four seconds press **Tab** to raise a dam from the original stone. Watch the upstream rise, then press **Tab** again to release it or **V** to divert the flow. The dam can overtop. **F** tops up only the available space up to the original lip. **T** recovers water but leaves the channel open, so the next fill starts draining immediately. Small amounts and slow flow display in litres and L/s.

**O** frames the divide between the lower hollows. Leave the channel open and watch water spill over it into the west pool. **X** lowers that sill and **R** returns the last parcel. **I** shows the balance including liquid in flight. **P** pauses, **N** steps and **F5 / F9** save or resume the whole survey. See [how the current works](../../benchmarks/results/Ridge.md) and [replay images](../../benchmarks/results/Ridge_Replay.md).

[![Natural overflow into the third hollow](../../benchmarks/results/ridge/overflow.jpg)](../../benchmarks/results/Ridge_Replay.md)

**Try the twin pools.** Press **J**, **F**, then **X** without moving the aim. The left pool fills with 6 m³ and the cut opens a path to the right. Press **R** after a few seconds. The water stays on both sides of the new dam. Press **V**, **X** to open the bypass. **U** fills the southern pool using the remaining reserve. **[** takes up to 3 m³ out of the north. Watch the current reverse. **I** shows mass and heat errors. **F5** saves both pools, camera and stock. **F9** restores them.

[![Two communicating pools](../../benchmarks/results/twin-pools/open.jpg)](../../benchmarks/results/Twin_Pools.md)

**Try a fall.** Start fresh and press **O X**, **J F X**. The first cut deepens the landing, so water falls through air before reaching the south pool. **P** pauses and **N** advances by one step. The two pools share 14 m³ with their reserve. **Y** withdraws up to 3 m³ from the south. **T** recovers all water but leaves the cuts. Use **R** once per cut to put the soil back. A return can fail when displaced water has nowhere adjacent to go or a drop is about to land there.

Use **T** before switching water experiments. Each survey runs one active water site at a time. All three sites share the terrain save slot in that game.


**Try a spill.** Press **7**, **F**, then **X** without moving the aim. Watch 12 m³ of water start draining through the cut. Press **Ctrl+0** to watch it drop, then **I** to inspect the balance. **F5** saves during the spill. Press **R** to close the breach and **F9** to return to the active release. See the [measurements and gallery](../../benchmarks/results/Terrain_Water.md).

[![Water crossing the shelf](../../benchmarks/results/water-site/drop.jpg)](../../benchmarks/results/Terrain_Water_Replay.md)

**Change the landing.** From a fresh start press **K**, **X** before **7**, **F**, **X**. Go back with **K** after 25 seconds. The deeper pool catches water that used to flow away. **T** recovers all the water. **R** returns the last piece of soil, so press it twice to undo two cuts.

**Inspect the dry route.** Without adding water, **7** shows the closed depression in mint. Press **X** to trace the dry route to lower ground in amber. These marks predict connectivity only.

[![Dry route from the cut](../../benchmarks/results/terrain/spill.jpg)](../../benchmarks/results/terrain/spill.jpg)

| Key | Try this |
|---|---|
| **1** or **Home**, **6** | Start on the ridge or look down the valley from altitude. |
| **WASD**, **Q / E**, **Shift**, **Ctrl** | Fly, descend or ascend, travel quickly or slowly. Drag the mouse or use arrows to look around. **G** follows the accessible floor. |
| **2**, **3**, **L** | Look into the cave mouth and fly forward. Jump to the chamber. Cycle the survey lamp through low, high and off. |
| **4**, **X**, **R** | Face the copper seam. Dig twice. Stock rises to 2 m³ and 6.60 tonnes. Return the last piece to its original position. Move clear first. |
| **M** | Inspect the nearby metre cells used by excavation. The reticle selects the first occupied cell or shaped surface within 14 m in 3D. At Stone gates and in Red Basin this key changes only the normals. |
| **Z**, **K**, **O** | Visit the cascade. While nearby, **K** frames the fall and **O** the lower sill. |
| **Space**, **Tab**, **V** | At the cascade after filling, dig the main cut, raise or lower the dam, or excavate the bypass. **U / Y** add or withdraw up to 3 m³ below. |
| **J**, **V**, **O** | Visit the twin pools first with **J**, then frame the bypass or southern landing. **X** cuts at the crosshair. |
| **U**, **Y** | At the twin pools fill the southern side or withdraw up to 3 m³. **F** and the brackets operate on the northern side. |
| **7**, **Ctrl+0**, **K**, **8**, **Shift+9** | Visit the inlet, downstream drop, first landing, grassy hill or dry lake margin. In Red Basin surveys the new apron meets the lake here. |
| **F**, **[**, **]**, **T** | Fill from the finite reserve, withdraw or add up to 3 m³ at the inlet, or recover all water and end the trial. The terrain edits remain. |
| **P**, **N**, **I** | Pause or resume, step once and pause, or toggle the water ledger. |
| **B** | Cycle shaded, unlit, normals, cover and slope, occlusion, direct sun, detail weights, pixel footprint, cell difference and geological material. |
| **5**, **C** | Inspect the chamber section or toggle a vertical section at your location. Slide with **A/D**, change elevation with **Q/E** and depth with **W/S**. The reticle reads the cut. Exit with **C**. A cursor inside rock returns to the surface. |
| **F5**, **F9** | Save and restore stock, cuts, camera, section mode and active water including drops in flight, wind and the placed light. Dry survey saves still load. |
| **F3**, **F4**, **H**, **F12**, **Esc** | Inspect timing, export the profile, hide labels, capture the frame or leave. |

[![Copper-bearing fracture in the chamber](../../benchmarks/results/terrain/refined-cave.jpg)](../../benchmarks/results/terrain/refined-cave.jpg)

**Reading the diagnostics.** Detail weights fade from cyan near the camera to red in the distance. In cell difference mode, green means similar depth, red means the smooth hit is farther away, blue means closer, and magenta means just one surface hit within 48 m. Distant comparisons are dimmed. Use **M** for a precise cut, particularly at cliffs. Section mode reads cells on GEO1 and continuous layers and openings at both shaped sites. Cyan in the cell comparison means the metre test is unavailable there.

Flight checks point clearance. The original hillside and twin pools cover 22 × 16 m each. The cascade covers 16 × 17 m. The hillside and cascade count any water leaving through the perimeter in a collector. The twin pools have a closed boundary. The nearby shaded view shows the surface over the exact stepped beds. Distance, diagnostics and sections can hide water while it continues to move. The gully uses a separate dry wind field. On GEO1 each **X** transfers one intact cubic metre, up to 8,192 outstanding pieces. The game's finer working pitch remains open. Relief blends into a 4 m atlas between 20 and 53 m. Distant cuts disappear and caves reduce to one coarse interval per sample. See the [refinement measurements](../../benchmarks/results/Terrain_Refinement.md), [matching views](../../benchmarks/results/Terrain_Views.md) and original [valley](terrain.png) and [chamber](terrain-chamber.png).

### Save slots

A new survey saves as SRV5 with district recipe 2. **F5** keeps a cut's shape and **F9** restores it. A preview is temporary. Earlier SRV5 surveys retain the first basin and its fixed opening. Start fresh for an adjustable crossing. SRV4 keeps Stone gates and its original lake, without Red Basin. Loading an older SRV1–3 file preserves its original GEO1 landscape, including the unmodified lake at **9**. Start a fresh session to explore the new geology. Back up the old slot before overwriting it. A placed world light persists. The handheld lamp and following mode reset on load.

Use one writer per slot. Under `%LOCALAPPDATA%\SpatialEngine\Saves`, Terrain stores `Terrain\grid.srv` or `Terrain\mesh.srv`. F6 uses `Terrain\rock-grid.srv` or `Terrain\rock-mesh.srv`. For an isolated run set `SPATIAL_SAVE_DIR` to a different root. The paired labs generally use `grid.rot` or `mesh.rot` inside their lab directory, including `MillLabRolling`. Air Lab, Draft and WoodFire use `.air` inside their respective directories. Presets within a lab can share a slot. Save another copy before overwriting a trial you want to keep.

## Sculpted objects

Open [Tree in Microvoxel](../microvoxel/README.md) or [Tree in Traditional 3D](../traditional_3d/README.md). The [oak gallery](../../benchmarks/results/Sculpting_G3.md) compares the cuts. Choose **1** whole tree, **2** front, **3** roots, **4** knot, **5** rear, **6** bark or **7** crown. **8** shows nine trees. **9** visits the tree to the right. **4** returns to the original. Only the tree you carve changes.

Aim within 4 m. **X** scoops out a round hollow. **V** cuts a vertical channel with rounded ends. **T** cycles the radius from 12 to 20 to 5 cells. Try **4 T V** on a fresh oak and press **C** twice to see the curved surface normals. **Z** restores the entire selected tree when nearby. **B** switches between direct traversal and a mesh. Allow about a second for the first mesh. The removed volume includes partially cut cells. No detached stock enters the survey.

**Keep the shavings.** In Tree press **4 T V Y** on an untouched oak to carve a cove and pack 375 g. **Z** refuses to restore wood while a packet is out. Press **Y** to unpack, then **Z** to return the wood. The [stock](../../benchmarks/results/Oak_Stock.md) stays with that tree across restarts. There is one packet slot per oak. Switching to a mesh can pause while the [renderer changes its allocation](../../benchmarks/results/Oak_Allocation.md).

The [Microvoxel arch](../microvoxel/README.md), [Traditional 3D arch](../traditional_3d/README.md) and [previous trunk](../../benchmarks/results/Sculpting_G2.md) keep whole-cell cuts. Run `Play.cmd microvoxel sculpt-tree-g2` or `Play.cmd traditional_3d sculpt-tree-g2` to revisit that trunk. **4 X** cuts a pier or trunk. **Z** restores it. All three specimens use 7.8125 mm cells. Edits autosave separately under `Sculpt` (arch), `SculptTree2` (old trunk) or `SculptTree3` (oak), then `GridYard` or `MeshYard` in the [save directory](#save-slots).


## Natural Water Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). You arrive 20 seconds after filling the valley. The 280 m³ of water is finite. Press **6** for the [channel](#channel-and-gate) or **7** for the [float tank](#float-tank). Switching starts a fresh scene. Follow the stream from the upper lake on the left to the waterfall above the lower lake. Watch the total as you change the terrain. It includes water in the air.

![The two lakes and the winding channel between them](valley.png)

1. Press **4** for the dam and **F** for the strongest outgoing flow at each sample. Raise the dam with **D**. Let the water back up for 20 seconds, then pull the dam with **D**. Watch the surge and the delayed response downstream.
2. Press **5** and **B** to cut a second route. Try the dam again. **E** lowers the main outlet. Each terrain key toggles the change. **A** adds 20 m³ to the upper basin and **R** takes 20 m³ if available.
3. Press **3** and **T** for a slow view of the falls. **L** raises a ledge beneath the falling stream. Watch the first landing and follow the next spill. Pause with **P**, step with **.** and compare the in-flight volume before and after the edit.

![The main fall from the channel lip into the lower lake](falls.png)

**1** returns to the valley and **2** shows the map. **V** cycles views. Drag to orbit and use **W / S** to zoom. **H** hides the HUD and arrows. **Home** resets the valley. **F5 / F9** save and restore terrain choices, water and pending falls. Loading pauses. The default folder is `%LOCALAPPDATA%\SpatialEngine\Saves\NaturalWaterLab` with separate `grid.rot` and `mesh.rot` files.

The [experiment](../../benchmarks/results/Natural_Water.md) samples one bed height per square metre. Equal-height connected patches share a level. Water moves in finite steps between patches. The flow readout sums all outgoing edges at the main outlet even when arrows show just one direction. Bank relief, spray, trees and the projected tabletop scale are visual. This lab runs separately from the cabin.

### Drifting timber

Press **9** in Natural Water Lab. Press **F** for flow arrows and forces. The high pool on the right sends a current to the left. Watch the beam turn when one end hits the screen. **3** looks down at the turn and **4** watches the screen. **1** follows the beam.

![Timber caught broadside with the current flowing through the remaining opening](drift.png)

- Pause with **P** after four seconds. Save with **F5**. Press **X** to lift the screen and **P** to continue. **F9** restores the caught beam and pauses. Resume with the screen in place to compare discharge at the same time.
- **K** cycles through 600, 920 and 1,400 kg/m³ with the same dimensions and starting height. Watch the last one sink and slide along the bed. **R** restarts the selected density. **Home** resets to dry timber. The trial ends at 15 seconds. **P** runs it again.
- **Wet** is the mean immersed depth sampled for the last lift calculation. The displayed flow is positive toward the pool. **Blocked** measures the fraction of the section obstructed by the lodged beam. The [experiment](../../benchmarks/results/Drift_Log.md) allows forward and vertical motion and yaw. The water responds through the opening. Displaced volume and drag reaction in the water remain future work.

### Finite basin

Press **8**, then **F**. Watch the warm right-hand basin drain. Leave the gate open for about 19 seconds to see water start flowing back into the pool. **4** shows the gate and **5** looks into the basin.

![Warm water draining through the gate with the direction arrow in front of the cutaway](tailwater.png)

**D** opens or shuts the gate. Close it, use **R** to withdraw up to 12 m³ at a time, then reopen it. **B** adds 12 m³ of warm water to the basin. **A** adds 8 m³ of cold water at the opposite end of the reach. Excess basin water goes into the spill ledger. The [comparison against a longer channel](../../benchmarks/results/Basin_Channel.md) shows how much the settled pool damps returning waves.

**6–9** switch among the channel, tank, finite basin and drifting timber. Press the current mode key again for the valley. Switching starts a fresh trial. These trials share the Natural Water Lab save slot within each client. **F9** selects the saved trial and pauses it.

### Float tank

Press **7**, then **F** for the force arrows. Start with **2** for the side view. Mint shows lift and gold shows weight. Press **D** to push the timber down half a metre and let go. Watch the gauge rise as the solid pushes water out of its way. The tank still holds 36 m³.

![Timber afloat in a clear-sided tank with a graduated staff](float.png)

- **B** adds an iron plate. Let the timber settle after each one. With two plates the wood is underwater, but part of the iron is still above the surface. A third plate takes the assembly to the bed. Press **X** to remove one and watch it lift off. At the bed, the floor carries the weight left over after buoyancy.
- **A** pours in 4 m³. Excess goes over the rim. **R** drains up to 4 m³. Try filling the tank first, then pressing **D**. **F** shows the cumulative spill.
- **1–5** select the tank, profile, deck, gauge and plan views. **P** pauses, **.** steps and **T** slows time. **F5 / F9** save and restore the moving assembly and water. **Home** resets the tank. **6** starts a new channel and **7** returns to a fresh valley.

![Fully submerged assembly with a shorter upward force arrow than its weight](ballast.png)

The [experiment](../../benchmarks/results/Buoyancy.md) allows vertical motion only. The water settles instantly around the occupied material. Straps, edge bevels and fittings are visual. Adding or removing iron swaps prepared assemblies at the same height and speed. The player supplies that change.

### Channel and gate

In Natural Water Lab, press **6**, then promptly **D** to close the gate. Press **F** to show the last transfer across each section. Gold points downstream and coral points upstream. Watch the brass-capped gauge at **19 m**. At about **6 s** on the simulation clock the current still moves right while the water surface rises ahead of it. By **9 s** it flows back toward the inlet. Water behind the closed gate stays separate. **4** brings the gate and both depths into view.

![An incoming surge raises the water against the closed gate](channel.png)

| Control | Channel experiment |
|---|---|
| A / B | Add 8 m³ of warm water upstream or cold water at the far end when there is room. |
| R / D | Drain up to 8 m³ from the far end or toggle the gate. |
| 1–5 | View the whole flume, side profile, inlet, gate or tail. |
| P / . / T | Pause or resume, step once while paused or toggle slow motion. |
| Home / 6 | Reset this experiment while paused or switch to a fresh valley. |
| F5 / F9 | Save any of the three scenes to the same client slot or load the saved scene paused. Save before switching. |

The 36 m flume starts at 2 s with 66 m³. **Fall** is the difference between the two levels across the gauge, positive downhill to the right. **Flow** is the last step’s signed discharge. **Speed** samples the upstream cell and **Momentum** sums the whole reach. Gate force is a hydrostatic estimate. A solid front wall is cut away for the view. The staffs have 25 cm divisions with metre marks in gold. Water colour follows temperature. Glints follow local motion and restart their visual phase on load. The [channel](../../benchmarks/results/Channel.md) and [valley](../../benchmarks/results/Natural_Water.md) use separate experiments.

## Impact Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Press **5**, then **J**. Both rows received the same strike. Step with **.** or press **P** to see the top striker rebound while the bottom row passes the strike down the line. The only change between rows is 30 mm of space between successive targets.

![The upper striker rebounds while the end ball leaves the lower row](impact.png)

| Key | Experiment |
|---|---|
| 1 | Two opposing strikes reach the centre together. Watch the centre ball's velocity. |
| 2 | One strike reaches five touching targets. The six bodies share a simultaneous contact solve. |
| 3 | Small gaps separate the five targets into successive pair impacts. |
| 4 | The central ball pushes three neighbours along three different directions. Use **V** or drag to see depth. |
| 5 | Run 2 above 3 on the same clock. The rows remain physically independent. |
| 6 | Compare a supported pyramid under gravity with the same stack after removing its side rails. |
| 7 | Pull a base or drop an overhead striker and trace the load through the selected column. |
| 8 | Change the release distance and see which surface catches the gold ball. |
| 0 | Split an iron-tipped timber beam or withdraw the platform while it turns. |
| 9 | Release two identical spheres on parallel 12° slopes. Change the lower surface or give both balls spin. |

### Moving material

Press **0**, then **P** to start the 2.5 second run. The iron at one end shifts the centre of mass away from the midpoint. Press **B** during the turn. The cut pauses time. Press **P** again and watch the lighter piece move away faster. **Tab** switches the selected piece. **X** takes away the platform. Try cutting during the fall and saving with **F5**. **F9** restores the trial and pauses it.

![The split beam continues to turn as its separated pieces drift apart](moving.png)

**K** resets with zero spin, then reverse spin, then forward again. Split at rest and the two pieces stay together. The [motion test](../../benchmarks/results/Moving_Material.md) preserves the velocity each half already had. A cut adds no kick. The support is level and frictionless. The pieces cannot tip or collide with each other in this trial.

### Rolling and sliding

**Trial 9.** Press **9, P**. The gold ball slides freely. The teal one needs some of the energy of the descent to spin up. Follow the ivory mark and compare the signed **Slip** at the contact point. A reading of zero can mean the sphere is moving fast and rolling cleanly.

![The free slider and a spinning ball on graduated inclines](rolling.png)

- **K** cycles through rest, a 0.70 m/s push, backspin and topspin. Both spin launches include the same push. Press **P** after each change. With topspin the teal ball can finish ahead even while rotating faster. **E** cycles the lower surface through Grip, Slick and Free. The two coefficients are static and kinetic friction, in that order.
- **J** pauses on the first 60 Hz tick when either centre has travelled at least one metre. **T** slows time and **.** advances one tick when paused. **R** rewinds the chosen trial. **V** cycles views, including a follow camera where **Tab** switches balls. **F5 / F9** save and replay the settings and tick.
- The [race](../../benchmarks/results/Rolling.md) lasts one second. Each rail has 5 cm divisions and large triangles at metre intervals from the release. **Sliding work** counts energy dissipated by tangential impulses at the end of each substep. The panels and analytical spheres provide the contact geometry. The coloured inlays turn with the simulated pose.

**Trial 8.** Press **J** to pause just after the first landing. At 55 cm the ball catches the receiver’s edge. **P** continues to the tray. **K** changes the release distance and resets the rig. Repeat **K, J** for 100 cm, which clears the receiver, and 20 cm, which lands on its face. The dotted line records the path already taken.

![The gold ball catches the lip of the receiver after leaving the upper ramp](ramps.png)

Use **A / D** to move the starting position one centimetre down or up the launch ramp, measured from its lower lip. Try **86 cm** and **87 cm**. Pull the receiver with **X** before release or while sliding on it. **R** restores the receiver and rewinds at the selected distance. **T** slows time, **.** steps when paused and **V** cycles views, including a follow camera. **F5 / F9** save and replay the start and removal time in the shared Impact Lab slot.

The [six-second experiment](../../benchmarks/results/Finite_Contact.md) uses frictionless, inelastic sphere contacts. The balls slide. The end stops, deck and two ramps are positioned solids. The posts, scales, fasteners and inlays are decorative. The contact readout uses the first load from a fixed surface after leaving the launch ramp.

**Trial 7.** Select a column with **Tab**, press **X** and step once with **.** The support edit reaches the bottom sphere directly. The retained loads bring the other two into the solve. Nine bodies remain dormant. **P** runs the fall. Try **R** to rebuild, then **K** and **P** to drop the gold sphere onto an intact column. The base starts at 29.43 N and carries 39.24 N once all four balls are at rest.

![One removed plate wakes three spheres while the two neighbouring columns stay supported](support.png)

**Peak wake** reports the direct seeds and total at the largest solve since the last edit. **Solved** includes bodies checked even if their position stayed fixed. **Dormant** counts bodies able to skip the next unchanged step. **Links** counts loaded sphere pairs. The [solver comparison](../../benchmarks/results/Local_Support.md) includes a sideways load and a much larger bin. The 30 s trial saves a replay of the timed removals. Loading an earlier trial still uses its original recipe.

**Trials 1–6.**

In **1–5** the gold balls launch at 0.80 m/s. Every sphere weighs 1 kg and has radius 110 mm. At full bounce the last ball in the touching row reaches 0.267 m/s, compared with 0.800 m/s in the separated row. This is one rigid simultaneous impact model. Elastic deformation can produce different results. No gravity, friction, spin or support forces act in these 1.5 s trials. The graduated ruler and castings are visual references. Both clients use analytical spheres for contact and procedural faceted shells for display. The castings reuse the voxel bearing surface.

**Tab** selects the ball marked from below. Read its signed velocity components at the upper right. Arrows show direction and speed. **Impulses** counts contacts carrying an impulse. **Islands** counts connected groups solved across all impact events. **Peak** gives the largest group in bodies. **Motion** is kinetic energy and **Lost** accumulates impact dissipation.

**P** runs, pauses or replays after the end. **J** pauses after the next tick containing an impact or at the end. **.** advances one 1/60 s tick while paused. **T** toggles one-tenth speed. **E** cycles restitution through 1, 0.9 and 0.8, then rewinds. **R** rewinds with the same selection. **Home** resets the lab. **F5 / F9** save and restore a per-client replay recipe and tick in the ImpactLab slot. Restore pauses. **V** cycles five views including a close-up that follows the selected ball. Drag or use arrows to orbit, **W / S** to zoom, **H** to hide instruments and **Esc** to exit.

### Release the pyramid

Press **6, P** to see fourteen balls support each other against the rails. Press **X, P** to run from the same starting positions with the inner rails removed. The gold ball can balance on the centre ball. Press **K, P** to try the same release with a sideways impulse of 0.12 N·s on the gold ball. It now drops to the tray. **X** and **K** each toggle one starting condition and rewind. The outer rim remains in place. Use **V** three times to see the tray from above.

![Balls spreading as the upper layers lose support](pyramid.png)

The four-second gravity trial uses four frictionless, inelastic substeps per tick. **Contacts** counts the latest loaded constraints including walls. **Resting** means the full group reused its support result. **Lost** includes numerical dissipation. The highlighted band marks the selected ball. **J** and **E** apply to the flight trials only. Both clients use the same [engine solver](../../benchmarks/results/Impact.md). The [tray query](../../engine/simulation/motion/region_support.cpp) takes fixed supporting faces from placed geometry. Releasing the inner rails removes their domain. The visible trim is shorter than the full-height logical rails for visibility.

## Governor Lab

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). This is a separate experiment and save slot. The [original wheel](#waterwheel-lab) retains the short rack.

![Centrifugal governor on the wheel shaft](governor.png)

Press **P**, let the wheel pick up speed for three seconds and press **L** to disconnect the load. Watch the orange weights slide outward. The collar moves the gate down against a spring and the water already in the channel continues to arrive. Press **L** again after two seconds to put 9 Nm back on the shaft. Try **J** while spinning to jam the linkage, then **F** to brake the shaft. Release each independently. The spring and opening weight can reopen the gate as the rotor slows.

| Key | Experiment |
|---|---|
| 1 / 2 | Standard 9 Nm load or unloaded start |
| 3 / 4 | Increase total slider mass from 12 to 18 kg or cam slope from 1 to 1.25 |
| 5 / 6 | Rough guides or higher initial water head |
| 7 / 8 / 9 | Softer spring, linkage pinned open or reversed flow |
| A / D · L | Adjust load by 1 Nm or toggle between zero and 9 Nm |
| Space · F · J | Apply or release the manual closer, shaft brake or linkage clamp |
| C · G | Reset with the next transit time or inspect energy |
| V · drag · W / S | Cycle views, orbit and zoom |
| P · period · T | Pause or resume, step while paused and toggle slow motion |
| F5 / F9 · Home · H · Esc | Save or restore, reset, hide display and quit |

The wheel can rotate continuously through a finite gate stroke. Water and power eventually run down. The displayed radius is the distance of each weight centre from the shaft. The control name identifies the starting setup. The work counter measures a resisting load. [Equations, controls and results](../../benchmarks/results/Governor.md).

## Waterwheel Lab

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). The lab opens paused on **2** with a **0.75 s** channel. Press **P** to start. Watch the blue gauge fill from Gate to Wheel while the receiving tank stays at 300 L. Press **Space** after the wheel picks up speed. Water already in flight keeps driving it after the gate closes. Stored spin can keep it moving even after the channel drains.

**C** resets the current trial and cycles through 0, 0.25, 0.75 and 1.50 seconds of transit. Number keys keep that delay. Try **6, P** at 0.75 s and watch the gate close and reopen. Press **C** twice to reach 0 s, then **P** to compare. The same weight holds the blade partway open. **Home** restores the launch setup. [Channel tests](../../benchmarks/results/Wheel_Channel.md).

![Closed gate and water still driving the wheel](wheel-channel.png)

| Trial | What to try |
|---|---|
| 1 · Coast | Unloaded wheel. Compare speed and power with 2. |
| 2 · Load | Starts with 9 Nm resistance. Press **Space** to close the gate. The wheel can still drive the load from stored rotation. |
| 3 · Brake | Water flows past the stopped wheel. Compare torque and power, then press **F** to release it. |
| 4 · Reverse | Start with the higher water on the right. **R** exchanges the stores when the channel is empty. |
| 5 · Shut | Start sealed. **Space** opens the gate. |
| 6 / 7 · Linked | A 32 kg weight opens the blade while the current tries to close it. Start sealed or fully open. Compare the gaps after three seconds, then wait for the head to fall. |
| 8 / 9 · Linked | A 20 kg weight balances the blade, 25 kg favours opening. Compare how much water gets through. |

**A / D** remove or add 1 Nm of load in 1–5, or 1 kg of counterweight in 6–9. **F** toggles the brake. **G** switches to energy. **V** cycles views. Drag to orbit and use **W / S** to zoom. **T** slows time. Press **period** to step while paused. **F5 / F9** save and restore, **Home** resets, **H** hides controls and **Esc** exits.

In 6–9 the wheel is physically linked to a short rack stroke. It can turn only part of a revolution and can be driven backwards by the weight. Positive flow goes right. Negative shaft work means the rotor is returning energy to the stream. Output is signed rack work in linked trials. The trial name describes the starting setup. The gate head includes downstream space reserved for approaching water. The tank gauges show only water already present. The gauge always runs from gate to wheel, including in reverse. [Immediate controls and limitations](../../benchmarks/results/Waterwheel.md).

## Sluice Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Each number key starts a paused trial. The name at the top identifies the starting setup. Read the line below it for the blade's current motion.

![A raised gate transferring water between two columns](sluice.png)

- **2**, then **P**. A 27 kg weight pulls up against a 20 kg blade. Water pushes sideways on the blade, so friction at the guides can hold it shut. Press **D** once to add a kilogram and lift it.
- **3**, then **P**. Same weight as trial 2, this time with a 2 cm opening. Watch the water levels and static grip. After about 0.8 s, the lift force wins without any change in the weight.
- **4**, then **P**. A pin catches the falling blade at 10 cm. Water keeps flowing. Press **B** to remove the pin and watch the gate seal.
- **1** starts the ordinary lift. **5** reverses the high and low sides. **6** runs dry. Compare the water arrows, direction of the side load and time to reach the stop.

| Keys | Action |
|---|---|
| A / D, Space | Remove or add 1 kg, or switch between 10 and 28 kg |
| Q / E, X | Change sustained hand force by −20 or +20 N, or release it |
| B, R | Toggle the 10 cm stop pin when clear, or exchange the two water inventories |
| G | Toggle work, stored energy, losses and balance error |
| P, period, T | Pause or run, advance one tick while paused, toggle slow motion |
| V, drag, W / S | Cycle views, orbit, zoom |
| F5 / F9, Home, H, Esc | Save or restore paused, reset to trial 1, hide controls, exit |

The cutaway shows two finite water columns, a blade and a counterweight linked 1:1. The wheels and belt illustrate that constraint. The coloured bands and arrows show the measured levels and direction of transfer. Only the water above the blade edge loads the guides. [Measurements, model and limits](../../benchmarks/results/Sluice.md).

### Geared winch

[Sluice Lab for Microvoxel](../microvoxel/README.md) · [Traditional 3D](../traditional_3d/README.md) · [Measurements](../../benchmarks/results/Winch.md)

![A hand crank driving the sluice through a small pinion and a large gear](winch.png)

Select **7** and press **P**. With the two equal gears the crank stalls. Select **8** and press **P** to apply the same 6 Nm through a 3:1 reduction. The blade rises. Press **V** four times from the initial camera to inspect the crank. **Lift from rest** is the torque needed to begin lifting against gravity, guide friction and any brake at the current water levels.

- Switch to **9** and press **P**. The crank applies 5.7 Nm. The initial 2 cm opening gradually reduces the torque needed for lift. Compare with **8**, **Q** three times, **P** to try the same torque with a sealed blade.
- In trials **7–9**, **Q / E** adjust input by −0.1 / +0.1 Nm. **Z** reverses it. **X** removes drive torque and **F** toggles a 12 Nm brake. Try applying the brake halfway up. The opening keeps passing water.
- With the gate raised, press **B** to fit the pin, then **X** to let gravity drive the gears back to the stop. Press **B** again to reseal. Weight, tank and pause controls still apply.
- **G** shows crank work, returned energy, signed work reaching the rack, kinetic energy and losses. Positive flow goes right. A supported crank can exert torque without transferring energy. **F5 / F9** save and restore the coupled mechanism.

The crank uses a prescribed torque. The two gears stay engaged, and the rack links to the counterweight as in the earlier trials.

## Lever Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Press **0** for the water counterweight, then **P**. Each side carries 2 L of water on a 4 kg carriage. The beam starts slightly tilted and holds there. Press **Space** to connect the vessels. The higher surface sends water to the lower one. That side gets heavier and drops, increasing the difference in height.

![Water moving left through the line as the loaded beam tips](water-lever.png)

- Let the left vessel fill, then press **D**. Watch for the flow to reverse as the right end drops. Press **X** to remove the drive. **A** drives the other way. Both drives apply 40 N·m. Press **Space** during a transfer to trap unequal loads. Closing the valve leaves the lever free to move.
- **G** shows the energy accounts. In the water trial, potential includes the water columns and flow loss is separate from stop loss. The capacity of the filled pipe is additional to the 4 L shared by the vessels. The line is idealized and its own weight is externally supported.
- For dry trials **1–9**, **Tab** selects a carriage. **A / D** subtract or add 1 kg and **J / L** adjust by 0.1 kg. **R** exchanges the loads. **Q / E** adjust axle torque in 5 N·m steps in all trials. Use **X** to clear torque.
- Compare **3** to **4**. A 0.5 m arm carrying 6 kg and a 1 m arm carrying 3 kg would balance on a weightless beam. Here the beam weighs 7.2 kg. Try **4**, **P**, then one tap of **L** to disturb its balance.
- **1** lifts a load, **2** starts level, **5** limits travel, **6** applies torque, **7** starts with angular speed, **8** balances at a tilt and **9** starts against a stop. The last two views show the selected pin and the pivot. See [shared controls](#spill-lab).

## Pipe Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Press **P** to run. Blue is cold water and orange is hot water. The moving arrows show displacement. **Net** counts signed litres toward the right. **Total** counts litres moved in both directions.

![The warm front is partway down the pipe while the receiving tank still fills with cold water](pipe.png)

| Trial | What to try |
|---|---|
| 1 Balance | Watch the lower tank fill with cold water already in the pipe. The warm front arrives later. The flow slows as the levels approach 80 L each. |
| 2 Pulse | A warm band starts between two cold batches. Press **A** within the first second to reverse it. |
| 3 Regulated | The prescribed head stays constant as stock moves. Pressure is independent of the displayed fill heights here. The supply is finite. |
| 4 Pressure | Equal starting levels with added pressure. Remove it with **X** and watch the new level difference drive the return. |
| 5 Isolated | Press **B** to release 78.54 L into the tray. The two tanks stay at 80 L. The 10 m path is drawn at one fifth of its length. |

**Space** isolates both ends or fully opens them. **F** cycles quarter, half and full aperture. **A / D** apply a metre of pressure head toward the left or right. **X** clears it. **B** removes the sleeve only after isolation. The tray takes the pipe contents immediately. Choose a trial to refit. See [shared controls](#spill-lab).

## Spill Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Press **P** to release the water. Watch the tank level fall, the stream cross the gap and the two pools fill. The displayed litres include water in flight and in the overflow collector. The latter is off the table.

![A partly emptied tank feeds the divided tray and two pools](spill.png)

- **1** splits 48 L. **2** and **3** start with only the left or right path open. **5** tries a 9 L batch. **6** pours 96 L behind closed gates and catches the excess.
- Try **4**, then **P**. Wait for **Settled**. Open **A** for the left gate. A shallow pocket remains uphill on the right. Open **D** to drain it. Press **B** to lower the copper section in the divider and watch water work its way into the other pool. Press it again to separate them.
- **Space** toggles the valve. Close it during a run and follow the last drops. **F** moves the landing stone. Raising it through water already falling there is refused. Shut the valve and let those drops land first.
- The tank empties under gravity. The wet ground uses a local approximation on a stepped height field. **Settled** means no more transfers are pending under its local tolerance. A low link can take tens of seconds to finish exchanging water.

**Controls shared with Traction Lab.** Each trial starts paused. **P** runs or pauses, **.** steps once while paused and **T** toggles one-tenth speed. **V** cycles five views. Drag or use arrows to orbit, **W / S** to zoom and **H** to hide the instruments. **Home** resets to trial 1. **F5 / F9** save and restore per lab and client. Restore pauses. **Esc** exits.

## Traction Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Use the [shared controls](#spill-lab). Lane A is gold and B is teal. The face marks show rotation. The red arrow shows which way the bottom of the stone slips along the rail. The two grip numbers are the static and sliding coefficients.

![Backspin reverses the upper stone while the lower one still slides to the right](traction.png)

| Trial | What to watch |
|---|---|
| 1 Launch, 2 Spin | An unspun launch gains spin on a rough track. Starting with spin alone can propel the centre. |
| 3 Backspin | Press **P**. Both stones launch to the right. Greater grip reverses A first. |
| 4 Drop | Follow contact frame by frame with **.**. Landing can change rotation and translation together. |
| 5 Wide, 6 Drive | Compare the same pull on stones of different mass, then the same torque on different rails. |
| 7 Limit | A rolls under 70 N. B skids under 80 N. Both rails have the same finish. |
| 8 Balance, 9 Rest | Try a force opposed by a couple, then start from rest and build your own comparison. |

**Tab** switches the selected lane. **A / D** change axle force by 10 N, **Q / E** change the applied couple by 1.7 N·m, **F** cycles grip and **X** clears both drives. Motion continues under inertia and contact. The last two views follow the selected stone. Both tracks are independent. [Mill Lab](#mill-lab) keeps its ideal rolling constraint.

## Block Lab

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). **P** runs the selected trial. Use **T** for one-tenth speed or **.** to advance one tick while paused. A small triangle on the front marks the selected sample. **Tab** switches samples.

![The wooden block carries a stone on a retractable shelf](blocks.png)

| Trial | Try this |
|---|---|
| **1** Twin drop | Press **T**, then **P**. The oak and stone have the same dimensions. Compare falling speeds with **Tab**. |
| **2** Grip | Press **P**. A 20 N push holds against about 28 N of static grip. Press **D** once to start sliding, then **X** to remove the push. |
| **3** Push | Start with **P**. The lighter block hits the heavy one and continues pushing. Press **X** to coast or **A** repeatedly to pull back. |
| **4** Impact | Both slide together after impact on a frictionless surface. The end stops absorb motion. |
| **5** Stack | Press **P**, then **G** to withdraw the shelf. The oak carries the stone's weight before and after the drop. Compare the floor load. **G** extends the shelf again if clear. |
| **6** Wind | The oak board moves first. Watch it bump the stone. Try **R** to reverse the wind. |
| **7**, **8**, **9** | Compare pinned oak, a rough surface and release into wind above the track. Try the angled views with **V**. |

**A / D** change the selected push by −10 / +10 N, up to 250 N either way. **X** clears that push. **F** cycles frictionless, standard and rough tracks. **Space** toggles airflow, **R** reverses it. With the sample stationary, **K** changes its pin, **M** swaps oak and stone, **Y** changes width by a factor of 1.5. These are fixture edits. A blocked fit leaves the trial intact.

**V** cycles views. Drag or use arrows to orbit, **W / S** to zoom, **H** to hide diagnostics, **Home** to reset, **Esc** to exit. **F5 / F9** save and restore paused in the client's own BlockLab slot. Step once to refresh measurements after an edit or restore.

Forces are tick averages. Support acts from below, On top measures load coming from above, Side is signed horizontal contact and Floor reads the bench alone. The grip and slide coefficients apply to horizontal contacts. The stops are smooth. The blocks translate with fixed orientation. Prescribed wind reaches each broad face independently. [Model](../../engine/README.md#translating-blocks) · [Measurements](../../benchmarks/results/README.md#block-motion-and-rest)

## Mill Lab

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Press **P**. The rotor shaft drives a pair of wooden peg gears at right angles. The vertical shaft sweeps a radial axle around a stationary basin. The upright stone rolls on that axle. Watch the light stripe on the stone turn as it travels.

![Wind-driven machine with a tail, turning head, peg wheels, upright shaft and stone](mill.png)

**F** switches between detailed contact and [retained geometry](../../benchmarks/results/Mill_Retention.md) without resetting motion. Watch the pair count below the rotor speed. It counts the last completed tick. Lower the gear with **G** to see the detailed fallback. A successful re-engagement checks the geometry again. Trial selection and F9 keep the current preference. Home restores detailed mode. The lab keeps the same step policy in both modes. The faster interval experiments run headlessly.

**Press V twice for the basin.** Arm RPM measures laps around the basin. Roll RPM measures turns on the axle. The 320 mm track radius and 170 mm stone radius give about 1.88 rolls per lap. Try **T** for slow motion or **P** to pause and **.** to step. **H** hides the controls.

![Upright stone, radial axle and worn circular track in the heavy trial](mill-basin.png)

**Try steering with the rotor locked.** Press **3**, then **P**. The blades stay at zero RPM while the head swings and turns the stone. Wait for the stone to stop, then tap **Q** six times. Watch the direction of the stone and the cumulative joules as the head swings back. In **2** try disconnecting with **G** at speed. The stone can still deliver some work as it coasts.

| Keys | Experiment |
|---|---|
| **1**, **2**, **3** | Start aligned with the head locked, start free at 45°, or hold the rotor at 45° wind. Each number starts a fresh paused trial. |
| **4**, **5**, **6** | Start with brake on, transmission apart, or a wider and heavier stone. |
| **7**, **8**, **9** | Remove the tail, lengthen its arm or remove the useful load. |
| **J**, **K**, **B** | Lock or release the head, lock or release the rotor, toggle the 40 N·m output brake. |
| **L**, **G** | Cycle useful resistance through 0–12 N·m. Lower or raise the gear sleeve 65 mm while the stone stays on the track. If the pegs obstruct insertion, step and retry. |
| **Q / E**, **R**, **A / D**, **Space** | Turn the wind by 15°, reverse, adjust 1–24 m/s, toggle calm. |
| **P**, **.**, **T**, **X**, **Home** | Run or pause, step while paused, toggle slow motion, stop all axes and wind, reset. |
| **V**, drag or arrows, **W / S**, **H** | Cycle overview, gear view following the head, stone, overhead and front. Orbit, zoom, toggle diagnostics. |
| **F5**, **F9**, **Esc** | Save, restore paused, exit. Each client uses a new MillLabRolling slot. Older flat-stone saves remain separate and incompatible. |

“Gear on head” is the average contact torque on steering over the last tick. Red pegs mark the strongest push. Gaps between pushes are normal. “Out” shows accumulated work and last-tick average power against the useful load. Brake heat is separate. A pause holds the last reading. A restore retains cumulative work and clears the last tick's diagnostics.

The wind is prescribed. Bearings and rolling at the centre of the tread are ideal constraints. Skidding and grinding material are outside this experiment. Future production can use [the output measurements](../../docs/Industrial_Transport_and_Networks.md#mechanical-output). [Measured comparisons](../../benchmarks/results/README.md#rolling-grindstone)

## Yaw Lab

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). **P** runs a head that can turn on its post while the sails spin on a horizontal axle. Press **V** for an overhead view. The gold pointer marks the front of the head. The mint pointer marks where the wind comes from. The arrows travel with the air.

![A spinning rotor and offset vane on a vertical pivot](yaw.png)

Watch **Tail yaw** and **Rotor yaw**. Both show wind torque around the post, before bearing drag. The offset is the signed angle from the head to the incoming wind. Try **Q** six times to change wind direction by 90°. After the turn, the two moments can balance with a few degrees of offset remaining.

| Keys | Experiment |
|---|---|
| **2**, **3**, **4** | Compare standard, longer arm and wider tail. Each number starts a fresh paused trial. Press **P** to run. |
| **5**, **6** | Remove the tail or add ballast to the head. Give the bare rotor eight seconds and watch the RPM sign. |
| **1**, **7**, **8** | Isolate the vane with its centre on the pivot, behind it or ahead of it. The sails are absent. |
| **9**, **B** | Start with steering locked. **B** locks or releases steering in any trial. The rotor stays free. |
| **L**, **X** | Cycle steering drag through 1.45, 8 and 0.12 N·m·s/rad. **X** stops both axes and disables wind. |
| **Q / E**, **R**, **A / D**, **Space** | Turn wind by 15°, reverse, adjust 1–24 m/s, toggle calm. |
| **P**, **.**, **T**, **Home** | Run or pause, step while paused, slow motion, reset. |
| **V**, drag or arrows, **W / S**, **H** | Cycle five views, orbit, zoom, toggle diagnostics. |
| **F5**, **F9**, **Esc** | Save, restore paused or exit. Each client has its own Yaw Lab slot. |

The uniform wind is external. The surrounding shop is scenery. The vertical output stays disconnected while the head can turn. For the stone and transmission use [Sail Lab](#sail-lab). [Steering results](../../benchmarks/results/README.md#free-yaw)

## Sail Lab

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Press **P**. Wind pushes pitched wooden boards. The horizontal shaft pushes pegs on a vertical shaft carrying a stone wheel. Watch output work accumulate against the load. Red pegs show the strongest push in the last tick. A gap can open between pushes while the stone keeps turning.

![Sail Lab running the stone wheel with four pitched arms](sails.png)

Try **F** once to shelter half the rotor. Torque now changes as boards enter and leave the sheltered area. Press **F** again and wait for the wheel to stop. Leave the screen in place and press **R**. The wind now reaches the rotor first and drives the wheel backwards. **Space** cuts the wind while leaving the machine free to coast.

| Keys | Experiment |
|---|---|
| **1**, **2**, **3** | Start fresh with flat, +30° or −30° boards. Press **P** after choosing. |
| **4**, **5**, **6** | Remove one arm, remove the stone, or alternate opposite pitches. |
| **7**, **8**, **9** | Fit 16 output pegs, shorten the pegs to 12 mm, or give them 36 mm of reach. |
| **A / D**, **Q / E** | Adjust wind speed from 1 to 24 m/s and heading in 15° steps. The wind sign shows reversal. |
| **L**, **B**, **G**, **X** | Cycle load through 0–12 N·m, toggle the brake, slide the output away or back, or stop and disable wind. If the pegs obstruct return, step and retry. |
| **P**, **.**, **T**, **Home** | Run or pause, step while paused, toggle slow motion, reset to the four-arm trial. |
| **V**, drag or arrows, **W / S**, **H** | Cycle five views, orbit, zoom, hide or show diagnostics. |
| **F5**, **F9**, **Esc** | Save the trial, restore paused, exit. Each client has its own Sail Lab save. |

“At sails” is the area-weighted speed of the air at the boards. Rotor torque uses their motion relative to that air. The arrows sample the local wind near the rotor. This bench uses controlled external wind, a fixed head and a weighted shaft. The screen is the only wind obstacle. No wake, free steering or milling yet. See [measurements](../../benchmarks/results/README.md#wind-driven-rotation).

## Cross Lab

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Press **P** to start the horizontal shaft. Its upright wooden wheel pushes the dowels on a horizontal board below it. Watch the output turn on a vertical bearing.

![Cross Lab showing the pegs under load in red](cross.png)

**Compare reach.** Each number starts a fresh paused trial. Try **8**, **P** with 12 mm dowels. The shafts are close but the short pegs miss. Press **9**, **P** for 36 mm dowels. Their rims now catch each other. Press **2**, **P** to return to 55 mm dowels. Red highlights identify the pair with the strongest push in the last tick. **End push** means at least one impulse involved an end or rim that tick. Contact numbers are average signed torques on the input and output.

**Try a fault.** Select **5**, **P**. One fat dowel stops the assembly. Reverse with **R** to back out. In **4** two missing pegs interrupt the output. Try **B** to brake a running output, then release it. **G** slides the vertical support 90 mm along the bench. Reinsertion can be blocked. Pause and step with **.** to try a different alignment.

| Preset | What changes |
|---|---|
| 1 Smooth | Remove all pins. The board faces remain clear. |
| 2 Regular | Twelve 55 mm dowels on each wheel. |
| 3 Uneven | Shift the spacing on the output. |
| 4 Missing | Omit two adjacent output pegs. |
| 5 Oversize | Enlarge one output peg. |
| 6 Wide | Start with the output moved away. |
| 7 Larger | Drive sixteen pegs on a larger, heavier board. Compare accumulated turns. |
| 8 Short / 9 Tips | Change only the length of both sets of pegs. |

**V** cycles five views, including a close view of the crossing. **T** slows time, **H** hides the overlay and highlights. The remaining [Peg Lab controls](#peg-lab) apply. **F5 / F9** use a separate Cross Lab slot for each client. **Home** restores the regular perpendicular fixture.

[Contact model](../../engine/README.md#oriented-cylinders) · [Nine measured layouts](../../benchmarks/results/README.md#perpendicular-shafts)

## Peg Lab

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Press **P** to run. Watch the cream arrows on the wooden faces and the accumulated turns under each RPM reading. Both shafts start at rest. The input has 5 N·m of drive and the output has 2 N·m of resistance.

![Wooden peg wheels transmitting rotation in the Microvoxel client](pegs.png)

**Try 7, then P.** The 12 pegs on the input push 16 on the larger board. After several turns, the output has travelled about three quarters as far in the opposite direction. The instantaneous speeds fluctuate as the leverage changes and pegs pass each other. The contact solver only sees attached cylinders, supports and forces.

| Fresh paused trial | What to look for |
|---|---|
| 1 Smooth | The tangent rims touch. Without surface friction there is no driving torque. |
| 2 Regular | Equal boards with twelve dowels each. Compare the turn totals with 7. |
| 3 Uneven | Slight shifts around the output rim change the timing of each push. |
| 4 Missing | Two adjacent dowels are gone. With the starting load the output stops in the gap. |
| 5 Oversize | One thick dowel jams the assembly. Watch the reactions while both shafts are still. Press **R** to back out. |
| 6 Wide | Same parts as 2, with the supports 90 mm further apart. |
| 7 Larger | A larger output with four additional dowels changes both inertia and leverage. |

**G** moves the supports apart or together at the current angles. Try it while running. If the return path is blocked, pause, step with **.** and retry **G** until there is clearance. The fixture moves instantly and preserves angular momentum. The red indicator marks the strongest push of the last tick, projected onto the front of the pegs. Contact torques are tick averages. A touching rim alone can show **Touch only** between pushes.

- **P** pauses or resumes, **T** selects slow motion, **.** advances one paused tick. **Space** toggles drive, **A D** adjust torque and **R** reverses it. **X** stops both shafts and disconnects drive.
- **L** cycles output resistance, **B** toggles the brake. **V** cycles views. Drag or use arrows to orbit, **W S** to zoom. **H** hides the HUD and contact marker.
- **F5 / F9** save and restore the current trial in its own per-client slot. Restore pauses and clears the last tick's indicators. **Home** resets the lab. **Esc** exits.

[Contact model](../../engine/README.md#cylinder-contact) · [Measured trials](../../benchmarks/results/README.md#peg-wheels)

## Train Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Start paused with 18 teeth on the input A, 27 on the middle shaft B and 18 on output C. A has a 6 N·m drive and C has a 2 N·m load. Both contacts act on the same middle rotor. A and C normally turn the same way.

![Train Lab with two teeth cut on C, A-B retaining its ratio and B-C pushing through the remaining teeth](train.png)

**Make a jam.** Press **M** then **P**. Two teeth are missing from the middle wheel. Watch the signed torque contributions from A and C under B. When they balance at rest, the drive still pushes and no work crosses the teeth. Press **V** four times to inspect the contact on C. Press **R** to back out. Try **Home**, **1**, **M**, **P** to see how the smaller middle wheel behaves.

**Compare the two contacts.** Press **Home**, **C**, **I**, **P**. Only C has a gap. A–B can show **Retained** while B–C still tests the teeth. Press **G** to slide the output away. Its load slows C while the input and middle wheels speed up. Use **X**, **G**, **Space** to stop, reinstall and drive if reinsertion while moving is blocked.

| Keys | Action |
|---|---|
| **P**, **T**, **.** | Pause/resume, toggle 1/10 speed, advance one paused 60 Hz tick |
| **1 / 2 / 3** | At rest install an intact 18, 22 or 27 tooth middle wheel |
| **M**, **C** | At rest cut two adjacent teeth on B or C. Repeat that key to restore the wheel. Each change starts a fresh paused trial with default torque and load. |
| **Space**, **A D**, **R** | Toggle drive, change magnitude, reverse |
| **L**, **B**, **J K** | Cycle C load from 0 to 12 N·m, toggle full output brake, decrease/increase brake |
| **X**, **G** | Emergency stop all three and disconnect drive, slide C out or try to reinsert it |
| **I** | Toggle independent retention on intact interfaces. Full geometry is the default. |
| **V**, **Drag** or **arrows**, **W S** | Cycle five views, orbit, zoom |
| **F5**, **F9**, **Home** | Save or restore in a separate Train Lab slot per client, reset |
| **H**, **F3**, **F12**, **Esc** | Toggle HUD and contact marks, profiler, capture, exit |

The top row shows actual remaining teeth, signed RPM, inertia and kinetic energy. Each lower contact readout gives tick-mean power delivered to its right-hand rotor. **Mixed** means a single interface used both methods during the tick. Dots mark the strongest measured geometric impulses. No force marker is inferred from a retained ratio. Loss combines normal and numerical losses. Err is the energy balance residual. [Results and limitations](../../benchmarks/results/README.md#rotor-trains).

## Contact Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Both start paused. The same iron and brass-coloured wheels as [Gear Lab](#gear-lab) can now turn independently. Only a push between their actual tooth profiles transmits torque. Compare the ideal pair below.

**Try adaptive contact.** Press **I**, **L** twice and **P**. The solver starts with the tooth profiles. Watch for **Retained** and **Tooth tests 0** as the mechanism settles. The transmission still reports torque and power. Press **R** to reverse and watch geometric contact take over. **I** toggles the experiment without restarting. Home restores the full-contact default.

Try **Home**, **I**, **M** twice, **L** twice and **P**. After about two seconds the pair can hold its ratio along the intact part of the wheel. Use **T** to slow down as the red marks approach. Even a momentary release or a jam must be handled by actual tooth contact near the cuts.

![Contact Lab carrying a load on an intact arc of a gear with two missing teeth](retained-mesh.png)

**Adaptive / Geometry** uses the full solver. **Adaptive / Ratio held** advances both wheels analytically. The line and tooth IDs disappear on retained ticks because there was no individual impact measurement. Projection is the cumulative energy lost matching the two velocities. F5/F9 preserves the selected mode and contact evidence. Use full contact as the reference for impacts. [Comparison and limits](../../benchmarks/results/README.md#adaptive-gear-contact).

**Try to jam the gears.** Press **3**, **M** twice and **L** twice. This gives the large driver two adjacent missing teeth and puts a 2 N·m load on the smaller wheel. Press **V** four times for the close view, then **P**. Watch the next tooth push almost straight toward B's centre. Both wheels stop despite the 6 N·m drive. Press **R** to back out. Now try **Home**, **M** twice, **L** twice and **P**. The reduction pair coasts through the gap and resumes pushing.

![Two missing teeth on the large driver leave the next tooth pushing nearly radially against the small gear](tooth-contact.png)

| Keys | Experiment |
|---|---|
| **P**, **T**, **.** | Pause or resume, toggle one-tenth speed, step one 1/60 s tick while paused |
| **1 / 2 / 3** | At rest start fresh reduction, equal or overdrive trials |
| **I** | Enable or disable adaptive gear contact. The choice survives kit and cut changes. |
| **M**, **C** | At rest cycle 0/1/2 cut teeth on A or 0/3/50 mm extra centre spacing. Each starts a new paused trial with current controls. |
| **G** | Slide B out or try to reinsert it. Overlap blocks insertion while moving. At rest B can be indexed by hand. |
| **Space**, **A D**, **R** | Toggle drive, change torque magnitude, reverse |
| **U**, **L**, **J K**, **B** | Cycle A/B loads, decrease/increase B brake, cycle bearing resistance |
| **X** | Disconnect drive and brake both. Let time run until stopped. Press again to release, then **Space** to drive. |
| **V**, **Drag**, **W S** | Cycle five views, orbit, zoom |
| **F5**, **F9**, **Home** | Save, restore paused in a separate Contact Lab slot, reset to reduction |
| **H**, **F3**, **F12**, **Esc** | Toggle HUD and markers, profiler, capture, exit |

Red rim marks locate missing teeth. The dot and line mark the strongest impulse and its normal during the last tick. At speed the teeth can already have moved past the marker. **Peak** identifies those original tooth indices, starting at zero. Tick mean force, torque to B and mesh power average the whole tick. **Free** means no push during that tick. **Holding** means a reaction with both shafts stopped. A restore discards the last tick's diagnostics until you step again.

The rotating geometry uses analytical profiles with recomputed mass and inertia. The supports retain the sculpted cell and wedge construction. The solver accounts separately for normal work and numerical damping. See [results and limits](../../benchmarks/results/README.md#tooth-contact).

## Gear Lab

Launch [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). The standalone flywheel remains available below. Both start paused. Rebuild with `Build.ps1` once if the launchers find an older executable.

![The iron input turns the slower brass-coloured wheel under a 9 N·m load](gears.png)

**Try the reduction.** Press **P** to accelerate. Pause after a few seconds, tap **L** nine times, then resume. The 6 N·m drive sustains a 9 N·m load. Compare the signed RPM and the watts on each side. Raise the load once more to slow both wheels to a stall. At rest, torque can hold the mechanism with zero power.

**Separate the shafts.** While turning, press **G**. B slides back along its shaft. A can accelerate independently while B coasts or slows under load. Try to reconnect. Out-of-phase teeth refuse to mesh. Press **X** and let time run until both shafts stop. **G** then aligns B to the nearest gap and reconnects. **X** releases both brakes and **Space** reconnects the drive. Clear any unwanted load by cycling it back to zero.

| Keys | Action |
|---|---|
| **1 / 2 / 3** | With both shafts stopped, start a fresh paused run at 18→27, 22→22 or 27→18 teeth. Each resets time and energy. |
| **P**, **Home** | Pause or resume, reset to reduction |
| **Space**, **A D**, **R** | Connect or disconnect the drive, adjust magnitude, reverse |
| **U**, **L** | Cycle useful resistance on A and B independently, 0–12 N·m |
| **J K**, **B**, **X** | Adjust brake B, cycle both sets of bearings, disconnect the drive and brake both shafts or release both brakes |
| **G**, **V** | Slide B in or out, cycle perspective, front, side, top and tooth views |
| **Drag** or **arrows**, **W S** | Orbit, zoom |
| **F5**, **F9** | Save or restore to a paused Gear Lab slot per client |
| **H**, **F3**, **F12**, **Esc** | Hide readouts, profiler, capture, exit |

The HUD reports the tooth count ratio even when disconnected. Mesh torque is the signed reaction on B. Mesh power is the internal transfer to B. Useful output accumulates work exported to both loads. Coupling heat records speed mismatch at an aligned moving engagement. An arbitrary moving reconnection usually misses the narrow phase tolerance. The [headless controls](../../tests/README.md#external-gears) deliberately hit it.

### Modelling the rig

Both labs follow the [stove art reference](../../examples/VOXEL_ART_DIRECTION.md). The open bearing pedestals use material-coloured cells and rotated wedges at 1/128 m, meshed once with the existing greedy and partial-face path. Both clients share these castings and use different tessellation densities on turned parts. The gear profiles are analytical. Six sector openings in each gear remove real rotating mass. The silver and brass finishes distinguish the shafts. Both gear cores use the same iron density. Painted marks, collars, bolt heads and bevels are visual details. Neither a voxel gear asset nor a new MVX file is generated.

The mechanics model assumes fixed supports, parallel axes and an ideal mesh. Gear teeth have a little visible flank clearance. The solver has no simulated backlash, friction between teeth, breaking teeth or tooth-by-tooth contact.

## Mechanical Lab

Open [Microvoxel](../microvoxel/README.md) or [Traditional 3D](../traditional_3d/README.md). Rebuild once with `Build.ps1` if an older executable is installed. The shaft starts paused with the drive engaged at +4 N·m. The gold housing is the drive, the front housing turns red under braking, and the two green supports hold the bearings. The rail ticks are 2 cm apart.

![The signed RPM trace crosses zero after reversing the drive](flywheel.png)

| Keys | Action |
|---|---|
| **P** / **Home** | Pause or resume / reset everything to the paused iron setup |
| **Space**, **A D**, **R** | Connect or disconnect the drive, decrease or increase its setting (1–12 N·m), reverse its direction |
| **J K**, **X** | Decrease or increase the brake (0–20 N·m). X disconnects the drive and sets full braking. Press X again to release, then Space to drive. Time must run to slow down. |
| **B**, **L** | Cycle ideal, dry and viscous bearings. Cycle useful load from 0 through 6 N·m. |
| **1–4** | At rest fit stone, iron, larger diameter iron or two iron wheels. Pausing a moving shaft leaves it moving at that instant. |
| **F5**, **F9** | Save or restore this client's assembly. Loading pauses and starts a fresh trace. |
| **Drag** or **arrows**, **W S** | Orbit, zoom in or out |
| **H**, **F3**, **F12**, **Esc** | Hide controls, profiler, capture, exit |

**Try equal torque.** Reset, choose a wheel, run for a few seconds and disconnect the drive. With ideal bearings it coasts. Add the useful load or a brake and compare the destinations of the lost rotational energy. Repeat from reset for equal run times. At 4 N·m the single 500 mm iron wheel accelerates at about 1.65 rad/s². The 640 mm wheel manages only about 0.62 rad/s². Both are 50 mm thick. Mass includes the shaft.

The cream index starts along local +X. Positive RPM turns toward local +Y. Viewing from the other end reverses the apparent sense. The graph samples signed speed at 10 Hz, with zero in the middle. At high speeds the painted index can look stationary or reversed between frames. Trust the signed reading. Revolutions show net displacement. Drive shows the selected torque even when disconnected. Brake and load show maximum resistance, while net torque includes actual static reactions. Motion query reports smoothed CPU evaluation time excluding geometry and drawing.

Both presentations use [the same analytical assembly](../../engine/README.md#supported-shaft). These are selectable machined shapes with an illustrative finish. The bevels, bolts and trim have no independent mass. The brake and bearing heat counters record energy awaiting any future thermal receiver.

## Air Lab

Launch [Microvoxel AirLab.cmd](../microvoxel/README.md) or [Traditional 3D AirLab.cmd](../traditional_3d/README.md) after rebuilding. Each opens the same 6 m construction experiment with a lit fire and a sealed box. Three atmospheres advance together. **Q** cycles Series, Control and Experimental, even while paused. Press it twice from the starting view to see Experimental. Series tracks smoke on an independent grid. Control uses the original field. Experimental uses the newer [combustion solver](../../engine/README.md#three-playable-atmospheres). Each owns its fuel, oxygen, soot and panel heat. Changes in the amount burned are part of the comparison.

![Two-way flow through an opening in the Microvoxel Air Lab](air-lab.png)

1. Hold **Shift** for about 12 seconds of real time to build up heat and smoke. Release it and press **Space** to lift the highlighted upper panel. Press **E** to focus the camera. Wait for the initial rush to settle, or advance another second with **Shift**. Press **P** to freeze all histories.
2. **Tab** cycles heat, soot, oxygen and airflow. In the soot view the world tint amplifies optical depth to make thin plumes visible. The chart uses the measured concentration. **A** toggles the selected face arrows and the overlay on the scalar charts. The airflow chart always shows available flow. Teal indicates positive-axis travel and amber negative-axis travel. For the starting wall, +X goes into the box. Other openings can face either way. Arrow length and thickness indicate relative speed. The signed meters report volumes per second, including the net across both bands. Roof probes split along Z.
3. Compare with **Q**. The left table gives local gas temperature and oxygen at the source, gross fire power, current bundle mass and total soot still in the field. **All panels** includes parked panels in the selected history. The watts below it show net transfer over the last step. **Space** closes the hole. A geometry edit or a wind change invalidates arrows until the next step. Resume with **P**.
4. **Home** returns to the overview. Drag or use arrow keys to orbit, **W/S** to zoom. Use the [Draft editor](#draft) to build a different enclosure with up to 36 panels. **C** shows or hides the guide, **J/L**, **I/K** and **U/O** move it, **T** changes axis and **V** moves the fire on the floor. The cut follows the cursor and samples 0.25 m into the selected metre along Z or X. The gold marks locate the selected edge. A coarse face has only a whole-face reading. A missing interface has no resolved rate.
5. Try **5** with wind **G**, reverse it with **B**, then build a shaft with **6** and cap it with **7**. The [wood controls](#wood-fire) **F**, **M** and **R** apply to all histories. An empty stock cannot burn. **H** hides diagnostics and **Esc** exits.

**Save a comparison.** **F5** writes every history together in that game's AirLab slot. **F9** restores them. Camera, view choice, pause and diagnostic rates stay outside the save. After loading, advance a tick for fresh arrows. Older saves retain their two histories. Relaunch Air Lab to start a new three-way trial.

**Measure the cost.** Press **F3** and let time run. Compare microseconds per tick for each model with the total simulation time per frame. **F4** exports the selected view's counters and each model's elapsed milliseconds per frame. See the [chimney comparison](../../benchmarks/results/README.md#three-playable-atmospheres) for a repeatable experiment.

### Compare airflow schedules

Pause with **P**, press **F6** for a cold start, then press **F7** to cycle the Experimental run. F7 selects its view. The other two runs and the 20 Hz clock stay unchanged.

| F7 selection | Experimental behaviour |
|---|---|
| Original (launch default) | Fixed oxygen records and the existing transport path without extra interior mixing. |
| Mixed | Exact grouped oxygen and indexed heat and soot mixing. Recalculate thermal airflow every tick. |
| Guarded | Same as Mixed with up to 400 ms of regional movement reuse. A change above 1 K in a represented sample since projection, a changed opening or a change in wind can force an earlier refresh. |

Try **8** and press **]** four times for a 0.125 m² low opening. Start with **P**, hold **Shift** to accelerate and use **X** to flip the opening. In Guarded, the flow readout counts held and newly tracked regions for the last tick and shows the oldest held interval in milliseconds. Open the wall with **Space**, extinguish with **F**, let the panels cool, then refit and relight. For a matched comparison start cold again with the same opening and change only the F7 selection. Cold restarts and material changes keep the selected mode. F5/F9 preserve it in the three-run save. See [measured limits](../../benchmarks/results/README.md#independent-movement-scheduling).

### Adjustable openings

Press **8** for an open shaft or **9** for a capped shaft. Both select a closed shutter at the bottom of the west wall. Presets rearrange the existing stock and close shutters without resetting the air or fire. For a fresh comparison pause with **P**, press **F6**, then resume.

- **]** opens the selected panel and **[** closes it. From closed, four opening presses give 0.125 m². **X** moves the gap to the opposite edge at the same area. On a roof it switches between the −Z and +Z edges.
- **E** focuses the opening. Teal arrows indicate positive-axis flow, amber negative. On this wall +X goes inside. Opposing streams can cancel in the net. When they occur within one band the readout shows both signs. **Q** changes the observed model.
- Try **9** with the fire lit for 300 simulated seconds. Hold **Shift** for about 19 real seconds. Open the shutter fully and watch oxygen and power recover. Compare with **8**. The open shaft can exchange air even with the shutter closed.
- Any fitted panel can slide. A retracted panel stays assigned to its frame. **Space** removes it, and fitting it again closes it. **F5/F9** preserves travel and panel heat. **F6** preserves travel but starts new thermal histories.

![A low opening admitting air through the sliding timber shutter](air-shutter.png)

The pocket hides the retracted part and insulates it from air. The whole panel still shares a three-layer thermal profile. See the [ventilation measurements](../../benchmarks/results/README.md#adjustable-openings).

### Construction materials

![A copper panel above the inlet of a stone enclosure in Microvoxel Air Lab](air-materials.png)

1. Press **P** to pause. **F5** saves your current experiment if you want to come back to it. **F6** while paused starts a **new cold trial**. It clears the previous heat, smoke and elapsed time, restores fresh air and refills the bundles. It keeps the layout, materials, held panel, source location, wind, bundle choice, feed and ignition setting. It leaves the disk save alone.
2. Before the first tick, **Y** cycles all 36 panels through timber, stone, copper, iron and insulation. **N** cycles just the panel under the guide, or the held panel over an empty spot. From a fresh launch try **Y**, then **N** for one copper panel in a stone enclosure. **6** adds the shaft using available stock. **P** runs the trial.
3. Compare the selected panel's mass, heat capacity in kJ/K, stored heat, face temperatures and core. The extra decimal places reveal small simulated changes in metal. **Space** moves real panels during play. Each keeps its material and heat history. Changing the material itself requires cold setup.
4. For a [matched test](../../benchmarks/results/README.md#air-lab-materials), use the open shaft, dry wood, still air and the 4.5 kg/h feed. Burn for 200 simulated seconds. Turn off the fire with **F** and watch how long the updraft lasts. Check whether the walls keep absorbing heat. Relight after 300 s. Pause and use **F6** then **Y** to try the next material.

### Panel experiments

**Move a thermal gradient.** After heating, pause and note the panel number, stored energy, two faces and core. The starting +X face is inside. Lift with **Space**, press **J** once and **Space** again to move that panel one metre out. The number and temperatures follow it. Held and spare panels keep their temperatures fixed. Resume to exchange heat with the new surroundings.

**Watch the draft persist.** In a fresh sealed run, hold **Shift** until about 200 simulated seconds. Press **F** to extinguish the fire and **6** to fit a shaft. Return to the overview with **Home**. Advance about five more real seconds with **Shift**. Look for **Panels to air** and positive flow with zero fire power. Cap it with **7**. The shaft probe always measures resolved upward flow over X and Z from 3 to 4 m at Y = 3 m, even if the shaft is absent. Small rates can round to zero.

![Warm timber returning heat to the air through an open shaft in Traditional 3D](air-heat.png)

This is an orbit inspection tool for rectangular sheets, with no free walking or arbitrary mesh obstacles. The editor changes axes. Face reversal remains a [headless experiment](../../benchmarks/results/README.md#atmospheric-material-exchange).

## Wood fire

![Microvoxel fire seen through the inlet with heat, fuel and a section through the chimney](wood-fire.png)

Start [Microvoxel WoodFire.cmd](../microvoxel/README.md) or [Traditional 3D WoodFire.cmd](../traditional_3d/README.md). Rebuild first if you have older binaries. You start facing the inlet under a working shaft. The [Draft controls](#draft) still work.

1. Press **P** to pause. **M** moves between three 500 g bundles with 0%, 20% and 40% added water by total mass. At the same 4.5 kg/h feed limit and ample oxygen, compare the heat reaching the air. It falls from 12.60 to 9.69 to 6.78 kW as you swap. **R** cycles the feed limit through 1, 3 and 4.5 kg/h. Return to the first bundle and press **P** again.
2. Press **3** to seal the fire and hold **Shift** for about 14 seconds. Watch oxygen and fire power fall. **Tab** steps through heat, soot and oxygen. The soot reading samples the column above the fire at 1.75 m and estimates light through one metre of that air. The chart stays at z = 3.25 m.
3. Press **6** to open an inlet and shaft. Watch the flow arrows change direction and the smoke clear. **7** caps just the shaft. Compare a capped shaft with a completely sealed enclosure. Use **F** to extinguish or relight the fire.
4. A fresh dry bundle lasts 400 simulated seconds at full feed. On depletion the logs disappear. Press **M** to select a remaining bundle and **F** to relight. Switching away from a burning bundle preserves the unburned mass. If the replacement has fuel the fire keeps burning. **F5** saves and **F9** restores all three stocks, the selected bundle, feed setting, panels and air in a per-game `WoodFire` slot separate from Draft.

**Fire** shows gross release and **To air** shows the share entering the field. These rates use the current oxygen supply and remaining stock. The boundary readout measures the last completed step. Radiation, direct solid heating and drying are [accounted separately](../../docs/Environmental_and_Resource_Systems.md#emergent-world-scenarios). Only the air, oxygen and soot exchanges affect this experiment directly. Panels still exchange heat with air. The [large field benchmark](../../benchmarks/results/README.md#wood-fire-and-atmospheric-scale) tests a separate solver.

The [R9a headless comparison](../../benchmarks/results/README.md#adaptive-cabin-boundaries) uses the same installed sheets through [DraftSite::panelGeometry](../../game/terrain/draft_site.cpp) in grid and mesh form. Its pressure, smoke and burner state stay separate. Wood Fire and Draft continue to use AirField with material heat storage.

## Draft

![Air rising through a player-built shaft and a section through the air field](draft.png)

Run [Microvoxel Draft.cmd](../microvoxel/README.md) or [Traditional 3D Draft.cmd](../traditional_3d/README.md). Build the current previews first if you have older binaries. This separate 6 × 6 × 6 m experiment starts with a lit fire on the open foundation. Every configuration uses the same atmosphere, finite fuel and timber inventory. The [cabin](#removable-wall) remains available for comparison.

1. Press **1** for a windbreak, then **2** for four walls. Compare the rising heat column with the open fire. **3** adds the roof. Hold **Shift** for about eight seconds to advance two simulated minutes. Watch the oxygen fall and the fire start losing power.
2. **4** removes a low panel. **5** opens the opposite side. **G** switches wind on or off and **B** reverses it. The arrows on the section show signed face flow. Try changing the wind while watching the gaps.
3. With wind off, press **6**. One inlet remains and panels now form a vertical passage above the fire. The 3 m meter measures vertical flow through a fixed square at that height in every configuration. It shows up or down when the rounded flow is nonzero. **7** caps the shaft. Press **6** to reopen it, then **0** to remove everything. Old smoke takes time to clear.
4. Use **C** to edit individual faces. **J/L**, **I/K** and **U/O** adjust X, Y and Z on a metre grid. **T** cycles the normal axis. **Space** lifts the targeted panel or places one on an empty face. The last panel lifted goes back first, with its stored heat. **V** moves the fire to the floor in the cursor's X/Z column. The bright outline is an editing guide. The numbered shortcuts change geometry only.

The section is a fixed vertical cut at z = 3.25 m. **Tab** cycles air temperature, smoke concentration in tracer units per m³ and oxygen depletion. The colour scales saturate at their displayed endpoints. An off-section fire may be invisible in the cut. **At fire** samples local air in the source cell. This is neither a flame temperature nor the average temperature of the enclosure.

**Field heat** appears in the Heat view with profiling off. Stored kJ includes excess energy in air and panels, including removed panels. Net out measures the last completed step across the outer faces of the 6 m test field. Positive kW leaves the field. Top and Sides split that total by location. Flow and Mixing split the same total by mechanism. After loading, resume time for a fresh sample.

Try **6** with still air and watch the heat leave through the top. Press **7** and give the old plume time to clear. Then use **5** and **G** for a crosswind and check how much heat now leaves through the sides. A sealed room can still lose heat through its walls and the air already outside it.

The first O2 reading is the fraction of the air that is oxygen. The second divides that fraction by outdoor air's 20.90%. A reading of 20.87% means about 99.86% of the outdoor level. The cabin also uses 20.90% outdoors. It displays the first convention. Neither scene applies an altitude correction.

Drag or use the arrow keys to orbit, **W/S** to zoom and **Home** to reset the camera. **F** toggles ignition, **P** pauses time, **H** hides the overlay and **F3/F4** display and export profiling. **F5/F9** save and load this experiment separately for each client. The editor can still change the layout while paused. Panel edits clear the flow on newly opened faces until the next solve. Unaffected arrows keep the last calculated rates.

**Try a cooldown.** Start in the open with wind off. Press **Tab** to see smoke. After about 20 simulated seconds turn the fire off with **F**. Hold **Shift** for about 20 real seconds. You may see the cell count rise at first as the plume travels. As gradients fade it falls toward 216. Relight and watch the field refine again. **Tracers** counts stored smoke records. **Merges** counts groups of eight flow cells combined since startup or load. **Asleep** counts cells skipped in the last solve. It can stay at zero even after merging because tiny residuals still move.

**F4** adds prepared blocks at the last refinement check, sleeping cells, skipped flow faces, idle installed panels and cumulative merges to the profile CSV. These counters are diagnostic and reset on load. See the [propagation comparison](../../benchmarks/results/README.md#atmospheric-propagation-and-cooldown).

See [what the field simulates](../../docs/Environmental_and_Resource_Systems.md#adaptive-atmosphere) and [measured results](../../tests/README.md#adaptive-atmosphere).

## Removable wall

Open [Microvoxel Wall.cmd](../microvoxel/README.md) or [Traditional 3D Wall.cmd](../traditional_3d/README.md). You start **paused** beside the west wall of house 03. The upper air already contains warm smoke. The door is shut, the opposite window is open and wind is blowing toward the west wall. **F5/F9** save and load the entire village in a separate WallTrial slot. Save before starting to repeat the same experiment.

1. Press **Space**. Look through the opening at the range, then at the pool of light on the grass. **P** starts time. Watch the upper smoke layer and the signed gap flow. **B** reverses the wind. An inlet can draw air in without emitting smoke. **H** hides the displays.
2. Walk through the opening. Try reinstalling the panel with **Space** while standing in its way. Step clear to finish the move. **J** returns you to the west wall.
3. Leave the panel out. **K** moves you beside the rain bucket. Switch on rain with **R** and let time run. The panel rests on the trestles above the bucket. Press **Space** to reinstall it and watch the rising water reading. Move it back to shelter the bucket again.
4. **F1** opens the overview. Use **[ ]** to select another house and **Space** to move its panel. The selected house number appears beside the panel readings. **F1** returns to the player. **F3/F4** display and export performance measurements.

![Smoke spilling through the west wall opening](wall-smoke.png)

![The same wall panel sheltering the bucket on the front trestles](wall-shelter.png)

This is a placement experiment. Each house has one movable panel with two supported positions. A move is instantaneous and checks destination clearance for the player. Its timber and masonry weigh about 664 kg. Carrying, lifting machinery, structural failure, swept collisions and arbitrary placement are future work. See [placement verification](../../tests/README.md#removable-wall).

### Structural heat exchange

1. Leave the panel in place and press **P** to start time. Hold **Shift** for 4× simulation speed while walking or in the overview. The clock advances in the same fixed steps. Walking speed stays the same.
2. Watch **Inner** warm in the smoky room while **Outer** cools in the night air. The readings average the material closest to each broad face. **To panel** gives the current rate in watts. Positive means the indicated air is heating the panel. Negative means the panel is heating that air. A warming inner face can coincide with a net loss for the whole panel.
3. Press **Space**, then **K**. Inner becomes **Top**, outer becomes **Under**. Room power drops to zero. Both sides now face the weather. Try **G** to calm the wind, then switch it back on. **N** changes the outdoor temperature between 6 and 12 °C.
4. Press **Space** again and **J**. The panel returns at its actual temperatures. Observe how much power it draws from the room. Pause with **P** to compare placements at the same instant. The indicated watts are the rate if time were running.

**F3** and **F4** record and export the selected house's panel temperatures, power, cumulative heat inputs and stored joules. The CSV keeps the original inner and outer face names in either pose. A panel house number of zero means no panel was sampled. [Test results](../../tests/README.md#structural-heat-exchange) include a controlled three-minute cycle.

## Night village

![Firelight in the doorway and lanterns along the street](night-village.png)

Open [Microvoxel NightVillage.cmd](../microvoxel/README.md) or [Traditional 3D NightVillage.cmd](../traditional_3d/README.md). These start the modular village at night with full detail and 8 m regional visibility. They share its **F5/F9 save slot**. The original Village.cmd remains the earlier lighting control.

1. Press **Home** to face house 03. Switch its lamp off with **L**. Walk up to the door and turn around to look down at the path. **O** lets the firelight through or blocks it. **F** extinguishes the fire. Try it with the door behind you.
2. Press **F1** for the whole street grid. **F11** cycles **Tiles**, **All** and **Sky**. Tiles selects nearby sources from the regional index. All checks every source. Sky removes local spill on surfaces and smoke. The flames and lantern glass remain visible. All modes leave the simulation running unless you press **P**.
3. **F3** adds sampled surface counts for candidate tests, shadow rays and unblocked contributions. The sample takes one pixel per 16 × 16 block. A single pixel may receive several contributions. **F4** includes the counts, light uploads and region work in the CSV.

All 20 porch lamps and 20 fireplaces have persistent plot-based identities. Four fires start lit. Direct light follows open doors, the changing burn rate and nearby obstructions. Outdoor smoke samples local light. The visual model uses finite 12 m sources and coarse shadow geometry. Reflections, indirect lighting, accurate atmospheric transmission and heat feedback from these visual lights remain open. The [headless torch field](../../tests/README.md#direct-lighting) is a separate workload.

## Modular cabin and village

![House 03 with an open sliding door and a row of modular timber cabins](modular-porch.png)

| Scene | Microvoxel | Traditional 3D |
| --- | --- | --- |
| One cabin in the woodland clearing | [ModularCabin.cmd](../microvoxel/README.md) | [ModularCabin.cmd](../traditional_3d/README.md) |
| Four streets with twenty working houses | [ModularVillage.cmd](../microvoxel/README.md) | [ModularVillage.cmd](../traditional_3d/README.md) |

These variants share the regular scenarios' controls and **save slots** within each game. **F5 overwrites the corresponding regular save**. The original Play.cmd and Village.cmd still show the earlier buildings.

- At the cabin, try **O** to slide the door, **V** for the window, **Y** for the rain canopy and **L** for the lantern. Press **N** for night. Inspect the brass pull, star inlay and beam joints up close. **Home** returns you to the approach.
- In the [village](#walk-the-village), press **F1** while walking for an [overhead view](modular-overview.png). Use arrows or drag to look around. The player stays put and every house keeps running. **P** pauses time. Press **F1** again to return.
- **F6** cycles Full, CPU, GPU, GPU + LOD and four CPU region sizes (8, 16, 32 and 64 m). The regional paths reject groups before checking individual parts. GPU + LOD drops small details beyond 18 m. In the F1 overview this changes the whole village at once when cycling modes. Use **P** and **F11** to compare lighting at fixed detail. Devices without the required indirect draw features skip the two GPU selection modes. The panel counts pieces in the view frustum, including those behind walls. **F3** opens diagnostics, **F4** exports frames and **H** hides the walking HUD.

The [kit](../../game/gameplay/carpentry.cpp) assembles each building from voxel parts at 128 cells per metre, including rotated roof sections. This is a visual experiment. Picking, airflow, collision and shadows still use the existing coarse shapes. The working glass, removable boards, stove, bench, collector and landscape retain their existing representations. You can move the original construction pieces. The new shell has a fixed plan and cannot yet be dismantled. See [R5 evidence](../../tests/README.md#modular-village).

## Stove yard

Launch [Microvoxel Yard.cmd](../microvoxel/README.md) or [Traditional 3D Yard.cmd](../traditional_3d/README.md). The 100 stoves share the [cast iron model](../../examples/Cast_iron_stove.mvx). Cuts autosave separately for each game. **Z** restores the selected stove to its original condition and clears all of its cuts.

1. Start on stove 05. Press **B** once for Greedy and **X** to cut at the crosshair. Press **T** to enlarge the tool and **X** again. Look through the hole and watch the shadows as you turn the sun with **J** or **K**.
2. Press **]** to visit the next stove, then **[** to return. **8** shows the full yard. **9** moves to the far end, where the first row leaves the resident set. The private byte count drops when the damaged stove unloads.
3. Press **Home** to visit the selected stove. The HUD reports bytes read from its file. Press **B** to cycle Native, Greedy, Faces, Skip empty and Tree. Close and reopen the game to check persistence. **Home** selects a camera position and preserves your cuts.

| Keys | Action |
|---|---|
| WASD, Q / E, Shift | Walk, descend or ascend, hold for precision |
| Drag or arrow keys | Aim at a surface within 4 m |
| X / T | Remove cells around the first surface hit / cycle radius through 94, 156 and 39 mm |
| [ / ] | Visit the previous or next stove. Cutting also selects the hit stove |
| Z | Restore the selected stove within 4 m |
| C / L | Cycle visual diagnostics / toggle shadows |
| F3 / F4 / F12 | Show the profiler, export while open or capture |
| H / Esc | Show or hide controls / exit |

Saves live under `%LOCALAPPDATA%\SpatialEngine\Saves\GridYard` or `MeshYard`. `SPATIAL_SAVE_DIR` overrides the parent. Files use zero-based IDs, so stove 05 is `4.yard`. Run one writer per save directory. The HUD shows the latest page writes and file reads, current private bytes, blocks affected by the latest cut on a mesh path and cumulative evictions of edited stoves. F4 also separates placement writes. A switch to a mesh builds the shared surface and can briefly pause the viewer. If mesh space runs out, switch to Native.

This is a [geometry and streaming experiment](../../tests/README.md#stove-yard). The tool removes whole occupied cells. The player can fly through surfaces. There is no material recovery, falling debris or thermal state here. The [working range](#cast-iron-range) remains separate.

## Asset inspection

Launch [Microvoxel Assets.cmd](../microvoxel/README.md) or [Traditional 3D Assets.cmd](../traditional_3d/README.md). Both run the same Vulkan inspection scene. The [stove](../../examples/Cast_iron_stove.mvx) and [castle wall](../../docs/research/README.md#castle-wall-baseline) retain their 7.8125 mm pitch. The wall spans 2 m and the stove spans 1.6875 m. The camera can pass through the models. Use **Home** to reset.

![Native stove and castle wall viewed from the courtyard](assets.png)

| Keys | What to inspect |
|---|---|
| 1 / 2 / 4 | Stove, wall or both from above |
| 5 / 6 | Brass trim and sloped hood, or the rear and flue |
| 3 / 7 | Labelled shape gallery or enlarged view of rounded edges and corners |
| WASD, Q / E, Shift | Walk, lower or raise the camera, hold Shift for fine movement |
| Drag or arrow keys | Look around |
| B | Cycle Native → Skip empty → Faces → Greedy → Field Lab → Tree |
| C | Cycle lighting, chunk borders with highlighted shapes, normals and palette |
| J / K, L | Turn the sun, toggle directional shadows |
| R | Cycle 4, 12 and 1 pair of shared models with an overview |
| F3 / F4, H, F12, Esc | Toggle stats or export while open, hide controls, capture, exit |

Try **5**, then **C**. Amber cells form the hood and door arch. Turquoise lines mark boundaries of 16-cell chunks. Move slowly across a line and check that the surface continues. Press **C** again and look for sharp changes in normal direction at the rim. **3** resets the gallery and its labels. The samples use 10 cm cells for visibility.

![Fifteen rows of shapes with twenty-four orientations per row](shape-gallery.png)

Press **R** twice to fill the courtyard, then **B** to switch methods without changing the camera. Native walks individual cells. Skip empty jumps past missing chunks. Tree adds bounds around groups of placements. Faces draws exposed triangles. Greedy merges compatible full faces while retaining slopes and clipped boundaries. Field Lab substitutes the archived wall mesh into the Greedy scene. Switching to a mesh builds and uploads it once, which can pause movement briefly. **Home** retains the selected method.

The upper right shows the active path and the size of the whole surface library. **F3** and **F4** report GPU time including any raster pass. The CSV also separates raster time, submitted triangle count and surface bytes. See the [fixed-camera comparison](../../tests/README.md#surface-comparison).

This experiment uses a static palette, including the colours under the grate. It has no combustion, thermal assignments, collision, damage or save state. The [working range](#cast-iron-range) remains a separate physical experiment. See [measurement scope](../../tests/README.md#native-asset-inspection).

## Walk the village

![House 03, neighbouring cabins and the village profiler](village.png)

Run [Microvoxel Village.cmd](../microvoxel/README.md) or [Traditional 3D Village.cmd](../traditional_3d/README.md). The four streets have five houses each. You start by **03**. Houses 03, 08, 13 and 18 have open doors, full fuel and 250 g of water heating on the middle plate. The other sixteen start cold. Every house advances while you walk.

1. Press **M** to check house 03. **Tab** switches between the range and glass. Hold **X** in this view to advance the entire village at 10×. **M** returns to walking.
2. Follow the street to the right until the house number changes to 04. Press **Home** to face this house from its approach. **O** opens its door. Enter with **W**. In **M**, use **2** to move the skillet to the hot plate, **W** to pour, **U** to load more fuel and **F** to light the fire.
3. **V** opens the window. Try different draft settings in each house. The shortcuts operate the current plot. **E** needs a nearby target. **Q** opens construction. Use or return a carried log before leaving its plot. Weather and pause apply across the village.
4. **F5** saves all twenty cabins and your position together. **F9** restores that village in either the walking or range view. Each game has its own slot alongside its separate range save. **F3** shows house, fire and cloud counts. **F4** exports recent frames with the profiler open. Open the regular clearing for the lab and ridge experiments.

The [benchmark](../../tests/README.md#village-scale) distinguishes indoor state, shared smoke and presentation. Each house uses the selected geometry provider for simulation. Neighbours use compact box surfaces for display. Detailed lighting, sound, wet glass, picking and the hot pan follow the current plot. Distant props can lag until re-entry. All rooms exchange air with the same prescribed outdoor conditions. Outdoor humidity and temperature transport between homes remain future work.

The village uses a [shared inlet index](../../tests/README.md#shared-inlet-search) for smoke. Its [display pages](../../tests/README.md#village-publication) keep unchanged neighbours on the GPU. F4's geometry bytes count the written pages and their lookup tree. Local placement and optical writes are separate. Opening a window still prepares CPU geometry for the edited cabin.

## Local wind and sound

The active camera is the listener. In either clearing, leave the fire off and open the door (**O**) and window (**V**). Walk across the draft between them, then into a corner. Watch **Local wind** in m/s and listen for the change. Turn around to swap the upwind side in stereo. **B** reverses the actual wind. **G** toggles prevailing wind. Heat can still move air when the weather is calm.

**F8** mutes just the wind. Try it beside a lit fire to isolate the crackles. **F7** mutes all sound. Both controls last for this session and leave the simulation running. **P** pauses. Sound needs an active Windows game window and an output device. The lab and ridge are silent.

Outside, nearby upwind obstacles shelter you. Inside, the [local wind estimate](../../docs/Environmental_and_Resource_Systems.md#listener-wind-estimate) follows air moving between openings. The indoor mix also softens high frequencies. The hearth has its own sound that changes with burn intensity, distance and direction. In the close view the listener moves to the work surface with the camera.

## Cut and carry wood

![Four split pieces beside the shortened log](wood-split.png)

1. Walk to the workbench **left of the path**. Face the bench and press **E** to saw off a 25 cm section. Press **E** again to split it into four pieces.
2. Aim at a piece and press **E** to pick it up. Aiming at the bench selects the first available piece. Each has a number and weighs 375 g. Press **E** at the bench again to return the piece. Clear the block before sawing another section.
3. Open the cabin door and walk up to the fireplace. With the **Load wood** prompt visible, press **E** to put your piece on the grate. Press **F** to light the fire if needed. You can add pieces while it burns.
4. Press **M** to inspect total fuel, remaining cut wood and accumulated ash. A split adds five minutes at full power. Cut pieces burn first in piece-number order. **U** still adds a 75 g portion from the separate starter rack.

![A split on the grate before ignition](wood-grate.png)

The log yields twelve splits. Each stays full size until consumed. The carried view has no separate collision body. This first experiment uses fixed cuts, one hand and designated locations. Tree felling, loose placement and building with these pieces remain future work.

To save while carrying, press **M** and **F5**. Use **M** and **F9** after a restart. The hand contents, bench, grate and partially burned pieces persist. Your walking position stays live. Cabin saves from before the timber milestone start with a fresh log. Saving upgrades the slot, which older builds cannot read. The walking view still saves boards only.

## Cast-iron range

Launch [Microvoxel Range.cmd](../microvoxel/README.md) or [Traditional 3D Range.cmd](../traditional_3d/README.md). The fire starts lit with three 75 g portions, a cold skillet on the right and the door and window shut. The low wall intake and flue are open.

![The iron range with the brass slider open](range.png)

1. Drag the **brass slider** left until one mark remains open. Watch the flame shrink. Close it fully, then slide right to reopen. **[** and **]** move one notch. With ignition enabled, combustion resumes as draft returns. **C** closes or opens the flue.
2. Return to full draft. Hold **X** for about 12 seconds to run two simulated minutes. Click the fire to extinguish it or press **F**. Click the middle plate or press **2**. The centre iron can still heat the pan. Click either side plate or press **1** or **3** to move it off the centre.
3. Hide the readings with **H**. Press **F8** to isolate the fire while adjusting the slider. Press it again to hear the room draft. **U** adds wood. **M** switches between the close view and walking. Try the [wind comparison](#local-wind-and-sound).
4. Press **F5** in the range view. In a fresh range launch, **F9** restores the cabin, slider, wood and thermal state from the game's separate `RangeTrial` save. **F3** opens the profiler and **F4** exports recent history.

The three iron plates touch along their sides. The skillet's base is its thermal body. The rim, grip and casing are visual details. Heat transfer to the pan uses the same contact calculation as the [copper trial](#compare-copper-cooling). Review the [draft and heat assumptions](../../docs/Environmental_and_Resource_Systems.md#combustion-and-range-draft) and [measurements](../../tests/README.md#calibrated-combustion).

### Boil water

![Bubbles and mist over the pan after the flame goes out](range-mist.png)

1. Start either **Range.cmd**. **2** moves the skillet to the centre. **W** pours 250 g of water at 20 °C. The jug holds four measures. **W** still walks forward outside the close view.
2. Press **U** five times to load the remaining wood. Leave the inlet open. Hold **X** for about 18 seconds of real time to reach boiling from cold. The water warms, loses some mass before boiling, then holds near 100 °C as it boils. Compare the pan temperature with the water temperature.
3. At a steady boil, press **F** to extinguish the fire. Hide readings with **H**. Watch for bubbles and listen as the iron continues supplying heat. Move the skillet to a colder plate or add a second measure to quiet it.
4. For dry-out, leave a single measure over the lit centre for about 32 seconds total at 10×. Watch the temperature climb faster after the water runs out. Pour again to cool the hot pan. Listen for a brief sizzle as cold water meets the iron. Gentle warm-up is quiet and steady boiling produces bubbles. **I** toggles ideal versus resistive contact at the iron joints. New ranges start resistive.

**F5** and **F9** include the jug, pan, contact mode, room moisture and glass. The water travels with the pan. Its visible level follows its mass. The rising mist is a local visual cue. The [room](../../docs/Environmental_and_Resource_Systems.md#humidity-and-cold-surfaces) receives the actual vapour and energy.

### Fog the window

![A half-open window. Condensation stays on the left pane.](range-glass.png)

1. In a fresh range, press **2**, then **W** once. Add all five spare portions with **U**. Keep the door and window closed. Press **N** for a colder night.
2. **Tab** switches between the range and window. Hold **X** for about 29 real seconds at 10×. Watch the film build up on the glass. **H** hides the readings. **P** pauses. Try **F5** to save the experiment.
3. In the glass view press **]** twice to slide the sash halfway open, then **O** to open the door. Watch the wet half clear as you hold **X** for another 10–12 seconds. **[** closes one step. Click in this view or use **V** for a full toggle. Back at the range, brackets move the firebox slider.
4. Try **F9** and leave the room closed instead. Compare **Vapour** (grams currently in the air), **RH** (relative humidity), **Film** (grams on the glass) and **From pan** (cumulative mass released). Warm air can gain water while its relative humidity falls. Cold glass can still fog.

### Collect and reuse water

![Condensate dripping into two vessels, including one returned from the yard](runoff.png)

Try this in either **Range.cmd** or at a village range with **M**. Press **Tab** for the shelf. The teal vessel A starts under the left spout, the smaller copper-coloured B under the right. **Q** switches the selected vessel. The arrow marks it.

1. Follow [Fog the window](#fog-the-window) through step 2. Leave the cabin closed. Once enough water collects on the pane, watch **Drips** and both vessel masses. Move A to **2** in the middle. The left stream now increases **Missed** while B continues collecting.
2. Press **4** to move A to the yard stand. **R** toggles rain. **Y** adds or removes the canopy. Watch **Catch** fall to zero under cover. Hold **X** for about five seconds uncovered to fill A and see **Spill** increase. Switch to B with **Q** to check the shelf while A stays outdoors.
3. Select A and press **1** to return it to the left spout. **3** is the right spout. Occupied positions reject moves. **E** pours into the skillet from either close view. Excess stays in the vessel. **Tab** returns to the stove. Heat the collected water and compare the pan temperature with a fresh jug dose.

**F5** and **F9** include positions, water, heat, runoff in transit, missed drops and overflow. **F3** then **F4** exports the focused cabin's inventories and cumulative transfers. Weather affects every village house. The vessels stay on their own plot.

The [containment trial](../../tests/README.md#liquid-containment) uses upright vessels and five fixed placements, including the tap below. Moving and pouring are immediate. Beads illustrate grouped flow. Missed water and spills retain mass and energy in separate totals. There are no floor puddles, tipping, freezing or transfers from the existing rain barrel yet.

### Gravity-fed tank

![Water flowing into the smaller vessel while the other sits on the rain stand](header-tank.png)

Open [Microvoxel Range](../microvoxel/README.md) or [Traditional 3D Range](../traditional_3d/README.md). In a village, first use **M** to work at the current range.

1. Press **T** to inspect the outdoor tank and **5** to put the selected vessel below the tap. Press **]** once for a trickle and three more times for full flow. **[** closes one step. Watch the red handle and the level behind the graduations. Each mark is 6.25 cm.
2. Press **B** to slide a board into the stream. The tank keeps draining and **Missed** rises. Remove the board and listen to the change as water hits the vessel. Once the vessel fills, extra water counts toward **Spill**. These totals include other missed drops and overflow in this house.
3. Move the vessel to **4**, the adjacent rain stand. **Q** selects the other vessel. Move it to **5** while the first one collects rain with **R**. **Y** toggles cover. The tank itself has a lid.
4. Hold **X** to speed up time. The tap slows as the level falls. At zero head about 610 mL remains below the outlet. Select a filled vessel and press **D**. Water above the outlet starts flowing again if the valve is still open. **E** pours into the skillet instead. Both transfers retain any excess in the vessel.
5. **Tab** returns to the stove and **T** from the tank goes to the shelf. Brackets control the tap only in tank view. **F5** and **F9** save and restore the hydraulic state. You can leave the valve open and walk to another house.

Each new tank starts with 4 L at 12 °C. Earlier range saves receive this starter inventory once on migration. **Head** is the height of water above the outlet. **Usable** is the volume that can leave through it. See the [model](../../docs/Environmental_and_Resource_Systems.md#gravity-fed-discharge) and [test results](../../tests/README.md#hydraulic-head).

## Forge

Launch [Microvoxel Forge.cmd](../microvoxel/README.md) or [Traditional 3D Forge.cmd](../traditional_3d/README.md). Both start paused. Four portions of wood have heated the iron on the pad for 210 simulated seconds with the door and window open. The fire is now out. The iron is about 894 °C and the wax is solid. The glow now follows [three temperature-dependent spectral samples](../../docs/Environmental_and_Resource_Systems.md#reversible-melting-and-visible-heat) and fades towards red as the iron cools. The 6 kW pad still represents a prescribed transfer experiment.

![The hot iron illuminates the tray on the ledge](forge-rack.png)

1. Try **2 → 4** to move the iron onto the rack. Watch where the light falls. **4 → 2** puts it back on the pad. Try **H** to see the materials without the readout.
2. Use **3 → 2** to set the wax tray on the iron. **P** resumes the simulation. Watch the temperature rise to 56 °C and hold there as the amber pool grows. The iron cools while the wax melts.
3. **2 → 3** lifts the tray off the iron. Try this partway through melting. Watch the pool shrink as the wax releases energy and turns solid. Hold **X** while running in the Forge view for ten fixed steps per normal step. Release it to slow down.
4. Try **F5** during the transition. After restarting Forge, use **F9** to resume the saved material state. Each game has its own cabin file in the separate `ForgeTrial` folder. **M** returns to walking and the materials keep exchanging heat. **F** relights the fire while fuel remains.

![Partly melted wax on the iron](forge-melt.png)

The two stones start on 1, iron on 2 and the contained sample on 3. Each can move among the same four supports. The pool illustrates the liquid fraction of one uniform sample. Its shape, the tray rim and visible glow are presentation. There is no flowing liquid, tray heat capacity, wax ignition, vapour or change in the shape of the iron. See [measurements and controls](../../tests/README.md#forge).

## Afterheat

Launch [Microvoxel Afterheat.cmd](../microvoxel/README.md) or [Traditional 3D Afterheat.cmd](../traditional_3d/README.md). The game pauses with Stone C hot, the fire out and a gap of about 17 cm between the stone and copper.

![A hot stone warms copper after the fire goes out](afterheat.png)

1. Check **Net to copper**. About 11 W crosses the gap while the plate loses a little heat to air. **Contact** and the direct fire readings for copper are zero. The contact count at the top includes the two stones on the left.
2. Press **Y** to disable radiant exchange between solids. The copper rate changes sign. Press **Y** again to restore it. **I** controls direct radiation from the flame independently.
3. Try **4 → 1** to move the hot stone away, then **1 → 4** to bring it back. Try **4 → 3** for direct contact. For a second shield, move C from 4 to 2, move B from 1 to 4, then move C from 2 to 4.
4. **P** resumes time. The displayed rate is instantaneous. Air and stone temperatures continue changing. **F5** and **F9** use a separate `AfterheatTrial` save folder when launched this way.

To reproduce the start from a fresh clearing, press **M**, add wood with **U**, open the door and window with **O** and **V**, then move C **1 → 2**. Light the fire for 110 seconds, extinguish it and move C **2 → 4**. The shortcut runs those inputs and 6,600 simulation steps. Both radiation settings default on in new clearings. HOT6 and HOT7 save both. HOT2–5 resume with secondary exchange off.

## Shield the copper

![Stone C intercepts the fire above the plate in the grid cabin](radiant-shield.png)

1. Launch either game with Play.cmd. Press **M** and light the fire with **F**. Leave the plate on **3** and the centre pad empty. At full power, the **Fire rays** row shows about 110 W reaching copper. Check that **Contact** reads zero.
2. Press **P** to freeze temperatures, then **1 → 4** to place Stone C on the raised rack. Its underside is about 17 cm above the copper. The plate still has 54.5% exposure to air, but direct radiation drops to zero. Stone C absorbs about 375 W. The rack puts it closer to the fire and the stone absorbs a larger fraction of incident heat.
3. Resume with **P**. Watch both temperatures. The plate can still warm slowly as the cabin air heats up. Try **4 → 1** to uncover it or **4 → 3** to put the hot stone directly on it. Try moving copper to the rack as well.
4. **I** toggles direct radiation in this view. The cabin receives any unused power. **F5** saves the setting and placement. **F9** restores them. HOT2 through HOT4 cabins and the Copper.cmd trial start with radiation off for comparison.

All four pieces can use the rack. The fire acts as one compact source. The thin supports are decorative. With **Y** enabled, hot stones also exchange heat across gaps. See [matched trials and limitations](../../tests/README.md#radiant-heating).

## Stack the hearth

![A copper plate on Stone C above the centre heat pad](copper-open.png)

Press **M** in the clearing to look closely at the fireplace. This camera works from anywhere. Your character stays where you left them and continues breathing there. The same pieces remain visible and continue exchanging heat when you return to walking with **M**.

1. Press **1** to select the top stone on the left. Press **2** to move it to the centre pad. Picking the same stack twice cancels.
2. Press **3** then **2** to put the copper plate on that stone. Light the fire with **F**. Watch the stone warm first. After about 30 seconds try **2** then **3**. The copper keeps its heat while conduction across the gap stops.
3. Put the plate back with **3** then **2**, or try copper on the bottom. **P** pauses time while you rearrange the stacks. **C** controls the flue. **H** hides the readout.
4. Watch the signed copper rate in °C/s. Put a cool stone on top of the plate with **1 → 2**. The temperature can still be climbing while the rate falls. **V** opens the window and **O** opens the door. Check how the draft changes oxygen, fuel use and air temperature.
5. In **M**, **F5** saves the cabin and **F9** restores it. Each game uses its own `.hearth` file. The save includes fuel and ignition, solid state, boards, openings, room layers, wall temperature, smoke and pending emissions, weather switches and collected rain. The walking character, breathing and pause state stay live. Move clear of the saved construction before loading. Old piece-only saves still restore just the four solids.

The [hearth](../../game/gameplay/hearth.cpp) has three ledge locations and a raised rack. The piece resting directly on the centre pad draws up to 6 kW in addition to any radiation it absorbs. The room receives the remaining share of the 21 kW fire. Oxygen and fuel availability scale all three contributions together. The [contact solver](../../engine/README.md#contact-between-material-owners) measures adjoining material faces each tick. The readout sums absolute power across those contacts. Two pieces can touch at equal temperatures and exchange zero watts.

### Compare copper cooling

Launch [Microvoxel Copper.cmd](../microvoxel/README.md) or [Traditional 3D Copper.cmd](../traditional_3d/README.md). The game runs 108 seconds of simulation and pauses just before the final move. The trial uses its own `CopperTrial` save folder under the normal save root.

1. Check **Copper** at the top left. Its signed °C/s reading shows how quickly it would change at the current temperatures, even while paused. **Contact** is net heat conducted into copper. **To air** is heat leaving copper for air. A negative reading means heat flows in the opposite direction. Direct pad heating is separate.
2. Press **1 → 2**. The top stone is slightly cooler than the plate. It draws some heat, but covering the upper face saves even more heat. In this setup, copper warms faster.
3. Press **Tab** to compare the original fixed 14 W/K per piece. Press **2 → 1** to uncover the plate and compare again. Tab works in any hearth view. **P** resumes time. **F5** and **F9** preserve the selected model along with the cabin. Older HOT2 and HOT3 saves resume in fixed mode. New games default to exposed area.

![The plate between two stones with its edges still exposed](copper-covered.png)

To reproduce this setup from a fresh clearing, enter **M**, switch off both radiation paths with **I** and **Y**, add one portion with **U** and open the door and window with **O** and **V**. Move Stone C **1 → 2** and light the fire for 60 seconds. Move C onto the plate **2 → 3** and B onto the pad **1 → 2**. Heat for eight seconds. Extinguish the fire. Move B back **2 → 1**, then use **3 → 2** twice to put C on the pad and copper on C. Wait 40 seconds. Pause during moves to keep the timing close.

An especially cold top stone can reverse the result. [The matched trials](../../tests/README.md#surface-exposure-and-copper) include both outcomes.

### Fuel and stored heat

Start with 75 g of wood loaded and seven more portions on the rack. **U** adds one portion, even while burning. Each provides 1.26 MJ at the game's assumed usable yield of 16.8 MJ/kg. That lasts 60 seconds at full power and longer under oxygen restriction. **F** toggles ignition and preserves unused wood. At exhaustion the fire goes out. Add wood and press **F** to relight. The rack lasts for this session or until you load an earlier cabin save.

Each piece has a uniform temperature. Its uncovered faces exchange heat with the air touching them. **Pieces to air** is positive while the stack warms the room and negative while the room warms the pieces. The direction can change after opening a window. Ventilation can remove energy faster than a hot stone returns it, so the air may still cool. The displayed contact power measures a separate process, heat conducted between touching pieces.

![The stack returns stored heat after the last wood burns](after-fire.png)

The original stones and copper use constant heat capacity with no temperature cap. The Forge adds reversible melting for its wax sample. The centre pad, four stacks, constant heat transfer per exposed square metre and room boundaries are simplified. The supporting ledge covers the bottom of a stack. The hearth masonry has no separate thermal inventory. The image above shows the earlier fixed model. See [the measurements](../../tests/README.md#finite-fuel-and-cabin-heat).

## Build with the cabin boards

![A selected plank at the cabin, the side fence preview and the live profiler](board-preview.png)

Start in the clearing and press **Q**. The four horizontal oak planks to the right of the lantern can move between the wall and the two fence spans near the creek. Gold outlines the selected plank. A hatched outline previews its destination in mint or shows a blocked slot in red. The outlines are planning guides visible through intervening scenery.

1. Press **3**, then **E**. The board moves to the front fence, leaving a 0.253 m² opening. **E** again places the next board. Watch the opening area, signed flow and indoor smoke. **B** reverses wind. **C** closes the flue and **F** lights the hearth from the initial state.
2. Press **2** then **Tab** to turn that plank onto the side fence. Use **[** and **]** to cycle through the four rows, numbered upwards. **E** commits. Walk up to the fence and try placing through another plank or your body.
3. Select by **1–4** from anywhere or aim the reticle at a slot and press **Space**. A filled slot selects its board. An empty slot sets the destination. **Tab** cycles cabin, front fence and side fence. Changing the preview or leaving with **Q** costs no material.
4. **X** moves the whole set to the front fence if any boards remain in the wall. With the wall open, **X** fills it. Check the opening returns to zero, then walk through the cleared span. A blocked section move leaves every board in place.
5. Use **F5** in the clearing to save the four boards and **F9** to load, including after restarting. Each game has a separate `.bay` file in the [save folder](#save-and-resume). Restoring through the player is rejected. The weather, player, fire and other controls keep their current values.

The [workshop](../../game/gameplay/workshop.cpp) uses four independently placed material assemblies. Each owns one solid support, a stable ID, density, heat capacity, conductivity and thermal state. Their poses determine occupancy. Both games derive geometry from those poses. The grid host uses aligned boxes and the mesh host uses triangles. Movement keeps the same material and stored energy. Boards start at 12 °C and remain insulated in this slice. The separate room model still has its own lumped thermal shell.

The 12 predefined sockets accept compatible boards within 10 m of the player. Installed fence planks and posts block walking. The cabin sill stays in place, so the wall gap is too high to walk through. The [wall scan](../../game/presentation/scene.cpp) measures paths through the four existing walls after a successful edit. Installed boards obstruct smoke and direct light. Free placement, structural load, arbitrary enclosure discovery and geometry-derived chimney routing remain future experiments.

## Live profiler

The games try direct Vulkan presentation first. Set `$env:SPATIAL_PRESENT='cpu'` before launch in PowerShell to compare the original Windows bitmap path. Both use Vulkan compute. Use `'gpu'` to require direct presentation or `Remove-Item Env:SPATIAL_PRESENT` to restore automatic fallback on initialization failure. **F12** explicitly reads one composed frame back on the direct path. See the [paired replay](../../tests/README.md#renderer-foundation).

Press **F3** in either game, including the ridge, lab and heat array. **F2** moves the panel. **F4** writes the most recent 600 frames or fewer to `profile-grid-*.csv` or `profile-mesh-*.csv` beside the game executable. Closing and reopening the panel starts a new history. File export is synchronous and may affect the following interval.

- FPS and frame times use wall intervals between completed draws including pacing. Percentiles and maximum use up to 120 recent frames in the same view, refreshed every 12 frames or on a view change. Update Hz counts physical advances. Pause stops those advances while the 60 Hz input loop continues. The thermal lab advances every third step at 20 Hz.
- Debt reports the extra whole steps serviced this frame in milliseconds. Carry is the fraction saved for the next step. Sim includes input movement and fixed updates. GPU measures the most recently completed compute interval (−1 if unsupported). Wait is CPU time blocked on the frame fence or baseline queue. It can be near zero when the frame completes during pacing. The CSV draw time includes host preparation through presentation submission. Direct fence retirement usually occurs at the next loop entry.
- Flow and smoke timings cover the latest frame's atmosphere steps. Smoke includes collection and drift. Pick counts cover host targeting and slot selection. Last publish sums geometry and construction buffer writes. CSV separates `geometry_upload_B` from `placement_B` (including shared extents on initial upload). `edit_ms` covers CPU placement and timber work in the input handler. `contact_links` counts current hearth interfaces and `conducted_J` sums absolute inter-piece transfer over the frame's steps. The heat array updates a separate field buffer.
- During clearing and hearth play, `loaded_fuel_J` gives the remaining usable energy on the fire. `burned_J`, `solids_to_air_J` and `ventilation_loss_J` are frame totals. Positive ventilation loss means net heat left with the air. The copper columns record the cooling mode (1 for fixed), fraction of copper surface exposed, signed copper-to-air and stone-to-copper watts, and instantaneous copper °C/s. These are readings at frame end.
- RAM is the process working set. Private is private committed memory. Tracked covers selected scene arrays and the main obstacle index, lab material and scene storage, or the heat sample array. Vulkan counts explicit allocations including the resize image. The local allocation column is a subset. Swapchain images and hidden driver costs are excluded. Physical VRAM residency remains open.

See the [checks and sample exports](../../tests/README.md#construction-and-live-profiling).

## Try the cabin

1. Hold W until the door prompt appears. Press E and continue forward. Step clear of the threshold, turn to face the empty doorway and press E to close it.
2. Press C to block the flue and F to light the fire. After about 25 seconds, press P to pause and Z to crouch. Compare the view and the temperature at eye height. Press Z and P again to stand and resume. Reopen the flue with C.
3. Open the door with O. Tap `]` twice for a half-open window, then B to reverse the wind. Watch the signs of the door and window readings. Compare with calm conditions using G. Extinguish the fire and watch smoke clear.
4. Press Home to return outside. Use N for night and L to compare the lantern on and off. Press R to start rain. Look down into the bucket on the right. Walk farther right to the near bank of the stream.

| Input | Effect |
|---|---|
| WASD, left drag or arrow keys | Move, look |
| Z | Toggle crouch between eye heights of 1.57 m and 0.85 m |
| T | Alternate between opening the top and bottom half of the window. V or the brackets restore the sliding sash. |
| E | Cut, carry or load wood. Interact with the indicated doorway, window opening, hearth, flue or lantern within 3.8 m |
| O / V | Slide door / toggle side window. Move clear of the doorway to close it. |
| `[` / `]` | Slide the window shut / open in quarter steps |
| B | Reverse the wind direction |
| I | Show or hide incoming air trails independently of the HUD |
| K | Enter the two-cabin ridge trial or return to the clearing |
| Y | Add or remove the wooden canopy above the side window |
| Q / X | Build mode / transfer the four boards between cabin and fence |
| F2 / F3 / F4 | Change profiler side / toggle profiler / export recent frames |
| M / U | Inspect the hearth or return to walking / add 75 g wood |
| F / C / L | Toggle ignition / chimney damper / lantern |
| R / G / N | Toggle rain / wind / daylight |
| P / H | Pause simulation while walking / toggle overlay |
| Home / F12 / Esc | Return to starting viewpoint / save PPM beside executable / quit |

The shortcuts work remotely for experiments. E works through the empty space of an opening or on its trim. The bucket collects rain passively.

## Reading the draft

The HUD shows sash travel and measured clear area. The frame and grid rounding affect the area. Each signed reading in m³/s is the net flow at that opening. Positive means air enters the cabin. Negative means air leaves. **Air** counts all incoming air, including simultaneous inflow below and outflow above in a single opening. **Smoke** is a relative amount in the whole room.

## Oxygen and fire

**Low O2** on the range reports the lower layer to three decimals. Fresh air is set to 20.900%. With both openings fully open and wind on, a full fire consumes about 0.001226 m³/s of equivalent oxygen. Dividing by about 4.34 m³/s of ventilation predicts a deficit of 0.028 percentage points. A steady reading near **20.872%** is expected. The two layers can differ slightly. See the [recovery check](../../tests/README.md#village-scale).

Try this from a fresh launch. Enter the cabin, close the door and leave the flue open. Press **U** twice for the longer burn, then **F** and watch the top-right panel.

1. The fire starts at 21 kW. Look at the height of the flames and the light on the floor. **Low** and **High** give the oxygen percentages in the two air layers. **Mouth O2** follows the player, including when crouching.
2. Wait two simulated minutes. With a clear intake and flue the fire should still run at full power. Check the signed flue and intake flows and the oxygen reading.
3. Press **O** and **V** to open the door and window in the default wind. Compare the cross draft and temperature. Press **F** to extinguish the fire. The following older images show the accelerated regression mode.

| Accelerated test after two minutes | Same test after 25 seconds of cross ventilation |
|---|---|
| ![Dim fire and oxygen strain in clear air](rainy-hearth.png) | ![Fresh air restores flame height and movement](fresh-air.png) |

The hearth draws oxygen from the lower layer. At full power a 21 kW fire consumes about 1.23 L/s of oxygen. In the [closed-cabin replay](../../tests/README.md#calibrated-combustion), the wall intake and open chimney sustained full power. The response still falls linearly from full at 18% to zero at 14.5% in the simulation. The range also limits combustion to the oxygen delivered through its firebox. The thresholds, smoke tracer and player response remain experimental.

To repeat the [accelerated tests](../../tests/README.md#oxygen-and-combustion), append `--legacy-oxygen` to the executable command, for example `build\microvoxel.exe --forge --legacy-oxygen`. This restores the old 45 L/s assumption and uses a separate LegacyOxygen directory. Older cabin saves retain their stored history and resume with calibrated consumption.

## Smoke at eye height

**Low** and **High** give temperatures in the two air layers. **Layer** gives the elevation of their boundary above ground. **Eye** reports the local temperature and light transmitted through one horizontal metre of air. Each layer has its own smoke concentration. The renderer integrates through both layers along the visible ray.

| Standing after 25 seconds with the flue blocked | Crouched at the same instant |
|---|---|
| ![Standing view of the smoky hearth](standing.png) | ![Clearer view below the smoke](crouch.png) |

To compare window heights, start with a smoky cabin, turn off the fire, leave the flue blocked and open the door. Press T for the high opening. Repeat from the same initial state with two presses of T for the low opening. See the [controlled comparison](../../tests/README.md#layer-checks).

## Breathing and outdoor smoke

1. From a fresh launch enter the cabin, close the door, block the flue with C and light the fire with F. Wait about 30 seconds. Watch **Strain** at the top right and try Z as the smoke descends.
2. Press Home to return outdoors. Leave the flue blocked and fire burning. Press B to reverse the wind, then O and V to open the door and window. Look slightly up and watch the doorway for five seconds. H hides the overlay.
3. Press B again. The window now exhausts smoke. Walk right along the near stream bank and turn toward the side wall. Close the window and watch the existing clouds drift away.

| Reversed wind, front doorway | Default wind, side window |
|---|---|
| ![Smoke rising past the gable](door-cloud.png) | ![Window smoke turning around the eave](window-cloud.png) |

The player samples smoke and oxygen 7 cm below eye height every simulation step. Smoke exposure accumulates separately from two recoverable strain readings. Smoke can cause coughing and redden the edges of the view. Low oxygen darkens and desaturates the edges. The stronger strain controls movement, with up to 32% slowdown. Moving outside into a plume still counts as smoke exposure. Home moves the player and preserves both strains. P freezes the atmosphere and recovery while allowing inspection.

Each opening band exports tracer according to outward airflow and the smoke concentration at that height. The chimney also receives smoke captured directly at the hearth. Clouds start within the opening, rise beneath the roof and turn around the edge. The [plume model](../../engine/simulation/air/aerosol.cpp) probes the local structural geometry for clearance. It tracks local clouds for up to seven seconds. Dispersed smoke remains in the accounting totals and no longer affects exposure.

## Change the overhang

From a fresh start, press **C** to block the flue and **F** to light the fire. Wait about 30 seconds with the cabin closed. Press **O** and **V** to open the door and window in the original wind. Walk to the right toward the stream, look back at the side window and check that its airflow is negative.

Press **Y** and watch for four seconds. Smoke travels beneath the new boards before rising beyond them. Press **Y** again and watch the trapped smoke lift. Reverse the wind with **B** to turn the window into an inlet.

| Ordinary eave | Added canopy | After removal |
|---|---|---|
| ![Smoke turning up near the cabin](window-cloud.png) | ![Smoke spreading sideways under the canopy](canopy.png) | ![The previous plume lifting above the window](uncovered.png) |

The key changes only the geometry. The same estimator checks headroom and sideways clearance on each step. It steers cloud centres. Soft edges can overlap solids, and placing boards through an existing cloud does not push it out. This approximation does not calculate wind wakes or resolve turbulent flow.

## Wind trails and returning smoke

From outside with a smoky cabin, a blocked flue and both openings open, watch the front door and side window together.

1. With default wind, pale trails converge on the doorway and smoke escapes through the window. **I** toggles the trails. They show where the pressure calculation draws air in. Their paths are illustrative. Use **P** to freeze the flow and walk around it.
2. Press **B** while smoke is still near the window. Air now enters there and smoke leaves through the door. **Smoke back in** counts the cumulative tracer carried back indoors. Smoke returning to the room is deducted from the clouds.
3. Press **X**. Watch for a second plume beside the door. **Gaps** reports additional clear rectangles and their combined signed flow. Restore the boards with **X**. Already airborne smoke can linger.
4. Press **G** for calm air. With a warm enough cabin, the upper portions of both openings can vent smoke while cooler air enters below.

| Default wind | Reversed wind with missing boards |
|---|---|
| ![Air enters the doorway as smoke leaves the window](inlet.png) | ![Two plumes from the front and incoming air at the window](gap.png) |

## Two cabins on the ridge

Press **K** in either game. The clearing waits while you observe a separate experiment. The lower cabin starts with 30 seconds of smoke buildup. Its door and window open at trial time zero. Reversed wind carries the exhaust toward the upper cabin's open window. A wooden screen covers the outside of that window.

| Sealed screen | Seven boards removed |
|---|---|
| ![The plume outside the closed screen](ridge-closed.png) | ![Opening in the screen with measured intake](ridge-gap.png) |

1. Watch the **Screen** reading for about six seconds. With ambient temperatures and the screen sealed, the measured opening and throughflow are zero. The plume rises outside.
2. Press **X** to remove seven boards. Air and smoke can enter the small space behind the screen, labelled **Porch**, then the upper cabin. Press **X** again to remove the screen. A third press restores it. Editing keeps the clock, clouds and stored air.
3. Press **B** to reverse wind without resetting. Watch the signs of the flows, the direction of the pale trails and the smoke already in the porch. **R** restarts the current layout with uphill wind.
4. With the screen sealed, press **T** to restart with a warm, oxygen-poor cabin. Watch **Window Low** and **High**. Cool air can enter low and warm air can leave high even while the screen admits nothing. Open the screen with **X** and compare cooling and oxygen recovery. Press **T** again to restart at ambient conditions.
5. Press **I** to toggle the amber smoke highlight. **P** pauses the simulation. Use **WASD** to fly, drag or use arrows to look, and **Home** to reset the view. **H** hides the HUD. **K** returns to the previous clearing.

![Warm start with opposite flows through the sealed porch window](ridge-counterflow.png)

### Edit the screen

These controls apply inside the **K** ridge trial. The walking scene retains its separate window and fireplace controls.

1. Start with a sealed screen. Press **P** to pause, then **Y** to face the window toward you. **M** moves the terrace. Both controls keep the current edits.
2. Press **C** to toggle teal paint. **Rev** advances while the opening area, pressure, stored air and smoke stay the same.
3. Press `]` to remove one board. Watch the area and signed flow change immediately. Repeat to widen the opening, up to eleven boards. Press `[` to replace one. **X** still cycles between sealed, seven boards removed and the entire screen removed. From a custom gap, **X** removes the whole screen.
4. Return to the original pose and unpause to let the outdoor plume reach the gap. Reseal it and compare **Outside to porch** with the smoke already inside. **R** restarts the experiment with the current board count and finish.

| One board out, paused | Seven boards out, running |
|---|---|
| ![One missing board on the painted grid screen](ridge-board.png) | ![Open painted mesh screen and wind trails](ridge-local.png) |

The screen has its own stable ID and local index. Changing a board rebuilds that small part and measures its opening against the fixed surroundings. The connected rooms still respond together. Paint changes only the visible finish. **Rev** counts published changes, including moves and restarts. These edits last for the current trial. See [how the engine tracks changes](../../engine/README.md#change-journal).

### Move the uphill cabin

In the ridge trial, **M** toggles a 3 m shift toward negative world X. **Y** toggles a 30° turn about a vertical pivot near the front wall. They work independently, including while paused. **X** keeps the placement when editing the screen. **R** and **T** restart at the original placement.

1. Press **K**, then **X** twice to remove the screen. Press **T** for a warm start and let the lower cabin smoke reach the upper window for about ten seconds.
2. Press **B** so the uphill window starts exhausting. After about 1.5 seconds press **P** to freeze time. Look for amber smoke at the window.
3. Press **M** and **Y**. The terrace, cabin, stored air and porch move together. The outdoor plume stays where it was. The pressure readings and trails change with the wind relative to the walls.
4. Press **P** again. New exhaust joins the air outside the moved window. Use **I** to compare normal and highlighted smoke.

| Before moving | Same instant after shifting and turning |
|---|---|
| ![Smoke emerging from the original uphill window](ridge-before.png) | ![Turned cabin with the previous plume left in the air](ridge-moved.png) |

The preview keeps the valley, terrace and editable screen in separate GPU hierarchies. The terrace and screen receive the same pose as the [simulation](../../engine/README.md#air-and-moving-frames). Only the placement changes on M or Y. The experiment uses discrete moves and assumes the structure is stationary between them. It omits motion-induced wind, displacement of outdoor air and collisions during the move.

### Reading the ridge instruments

- Positive screen flow enters the porch from outside. Positive window flow enters the cabin from the porch. Both use m³/s. The two window bands sum to the screen flow apart from rounding. The pressure display uses pascals relative to ambient at the base of each volume with an assumed 1.2 kg/m³ air density.
- **Smoke** shows the current inventories in relative units. **Outside to porch** counts smoke drawn from outdoor clouds. **Cabin in** includes repeat crossings and **Last step** gives gross intake per second over the last step. Closing the screen stops new outdoor intake. Smoke already behind the boards can still circulate. Compare **First arrival** after fresh starts with **R**.
- The ambient start uses 12 °C and 20.9% oxygen. The warm test initializes the unlit uphill cabin at 28 °C and 16% oxygen so heat and gas exchange are easy to see without adding another fire. Its door and low intake remain open to the exterior.

The [scenario](../../game/terrain/ridge.cpp) supplies measured opening bands to the [pressure network](../../engine/README.md#connected-air-volumes). The porch is an effective 3.43 m³ volume. Its outside face stays in the model when all boards are removed. Sideways wind and flow through its roof are omitted. See the [controlled results](../../tests/README.md#connected-pressure-on-the-ridge).

## Thermal lab

Press **J** from the clearing in either game. The clearing waits while a separate 16 m solid receives a four-second, 30 kW pulse in its upper corner. Drag to orbit. The inset always follows the same 2 × 2 m patch of the top face in material coordinates.

![Grid solid after 120 kJ of heating, including a magnified temperature map of the corner](heat-hot.png)

1. Press **P** to pause. Use **M** to shift 3 m and **Y** to turn 30°. The hot corner travels with the solid. The stored energy and the inset stay fixed while paused.
2. Cycle **V** through temperature, largest region dimension and activity. The temperature scale uses a square root to show small changes and saturates at 140 °C. The size scale is logarithmic. Green in the activity view marks regions whose last step changed temperature by more than 0.0000001 K. The solver still checks all regions.
3. Resume with **P**. Use **C** for cooling in a prescribed 20 °C bath. Watch stored kJ decrease as exported kJ increase. The field can merge once the spread is at most 0.02 K. The HUD reports the spread lost. Press **C** again to insulate.
4. **F** starts another pulse or stops the current one. **R** starts a new cold experiment with a fresh ledger. **H** hides the readouts. **J** returns to the clearing.

![Triangle solid moved and turned, showing local thermal resolution](heat-detail.png)

Each game supplies [the same material and forcing](../../game/laboratories/heat_lab.cpp). The grid uses one filled box covering 2⁴² logical sites. The mesh uses 12 surface triangles and an explicit filled interior. The [engine](../../engine/README.md#independent-thermal-regions) owns the field and energy budget. This isolated test uses synthetic material constants and a distributed heat sink. The cabin fireplace and air model remain separate.

### Heat array

Press **J** then **A** in either game. Each insulated plate contains 16 × 16 heat stores. Neighbours on a plate conduct heat and each store exchanges heat with a prescribed 20 °C bath. A moving heater supplies 32 J per tick to each powered plate. The scale saturates at 68 °C. The [network](../../engine/README.md#selective-heat-network) keeps the actual energy.

![The heat array with 16 powered plates among 32 and live workload counters](heat-array.png)

1. Press **]** for 32,768 stores. Press **0** to turn off all heaters, then click on a plate. A 2 kJ pulse at the next step wakes the spot. Watch the heat spread within that plate. The others stay queryable.
2. Press **1** for one heater, **2** for one eighth, **3** for half or **4** for all plates. These presets, **[** and **]** (size) and **R** (restart) start a fresh array. **P** pauses or resumes.
3. Press **V** to compare selective work with a full sweep. Visited and Changed count stores on the last step. Step time includes heater setup and preparing display changes. **U** cycles automatic, changed-only and full uploads. Sent counts mapped field bytes this frame. It can drop to zero between steps. The first frame always initializes the entire field.
4. **A** discards the experiment and resumes the previous lab at the same instant. **J** there returns to the clearing. The lab save slot excludes the array.

The automatic mode uses a full copy above 1/64 of the display values changed. This is an experimental choice based on [local upload measurements](../../tests/README.md#represented-and-active-populations).

### Cut and return a hot piece

1. Enter with **J** and wait for the four-second pulse to finish. Press **P** to pause, then **X** to take out a 0.875 m cube. The camera frames the cut. The light outline in the top-face inset marks the original fit, even while the piece is elsewhere.
2. **M** and **Y** now move and rotate the detached piece. Drag to orbit. Read the energy of each part below the model. The right panel totals both owners, including bath export. Moving either object does not add heat.
3. Press **C** and resume with **P**. Only the piece cools in the prescribed bath. The solid still conducts internally. **F** can heat the piece independently. Cutting or reattaching stops the current heater or bath.
4. After about 3.5 seconds, pause and press **X** to snap the cooled piece back into place. Look for the blue patch in the inset. Resume to see heat flow across the join. **C** now cools the whole solid again.

![A hot corner separated from the grid solid with energy shown for both owners](cut-hot.png)

![The rotated mesh piece after cooling separately from the solid](cut-cooled.png)

The [transfer service](../../engine/README.md#material-transfer) preserves the current state of both parts. The displayed mass uses the experiment's synthetic density of 1 kg/m³. The bath acts throughout the selected material, independent of exposed area. Motion and reattachment are controlled by the host.

### Divide and rebuild

1. In **J**, press **P** to pause after heating. While the solid is whole, use **[** or **]** to set the corner edge from 0.5 to 1 m in 0.125 m steps. Press **X** to detach it.
2. Press **D** to split the selected piece near the middle of its longest axis, aligned to 0.125 m. Repeat for up to four loose pieces. The longest side must be at least 0.5 m.
3. **Tab** cycles through pieces. Gold corners mark the selection. Use **M** and **Y** to move and turn it. Press **C** for the bath or **F** for heat and resume with **P**. The other bodies continue conducting internally. The right panel includes all bodies. The inset shows the top surface in the original fit, so a buried piece may have no outline there.
4. Switch pieces and press **X** to return each one in any order. Selecting, cutting or returning a piece ends the current bath or pulse. Watch the solid box count drop to one after the last return. The hot and cool areas survive. Try cutting a different size through those areas.

![Four detached grid pieces, with gold corners around the selected cooling piece](fragments.png)

### Save and resume

1. Open **J**, wait for heat to build, press **X** to cut and use **M** and **Y** to move and turn the piece. Start cooling with **C**.
2. Press **F5**. Check for “Lab saved” next to the energy residual. This replaces the previous save in this game's single lab slot. **P** before saving makes it easier to compare temperatures at the same instant.
3. Exit with **Esc**, relaunch the same game and press **J**, then **F9**. Check for “Lab restored”. A running save continues immediately. A paused save waits for **P**. Time away adds no heat or cooling.
4. Press **X** again to reattach. The piece keeps its current heat. **R** resets the live experiment and leaves the file alone. A missing or incompatible save leaves the running lab intact.

Slots live in `%LOCALAPPDATA%\SpatialEngine\Saves` as `microvoxel.spmt` and `traditional_3d.spmt`. Set `SPATIAL_SAVE_DIR` to a separate directory for isolated tests. A new survey saves as SRV5 with district recipe 2. **F5** keeps a cut's shape and **F9** restores it. A preview is temporary. Earlier SRV5 surveys retain the first basin and its fixed opening. Start fresh for an adjustable crossing. SRV4 keeps Stone gates and its original lake, without Red Basin. Loading an older SRV1–3 file preserves its original GEO1 landscape, including the unmodified lake at **9**. Start a fresh session to explore the new geology. Back up the old slot before overwriting it. A placed world light persists. The handheld lamp and following mode reset on load.

Use one writer per slot. A sibling `.pending` file belongs to the writer and is never a load candidate. The [format](../../engine/README.md#material-checkpoints) preserves the experiment, controls, orbit and timing. Version 2 also stores the selected piece, size and individual movement controls. Both games can open version 1 slots. Saving upgrades the slot and older builds cannot reopen it. The slot excludes woodland state, window preferences and other games.

## Scope

The [scene](../../game/presentation/scene.cpp) scans four defined wall panels up to 2.4 m high through the [shared engine](../../engine/README.md). A clear ray must pass through the full wall depth. The window pane blocks air even though it transmits light. Named regions identify the door, window and intake. Up to four additional clear rectangles receive flow bands automatically. Removing boards only changes geometry. The chimney has its own vertical search channel, physical damper and authored outlet elevation. Arbitrary buildings, roof holes and player-sized breaches need further work.

The [clearing](../../game/gameplay/clearing.cpp) configures the [environment module](../../engine/README.md#environmental-module) to advance a 75 m³ room at 60 Hz with two internally mixed air layers. Wind pressure and buoyancy drive exchange through individual opening bands. The simulation uses an effective 24 m² floor area and a 6 m³ minimum per layer. The camera samples a 24 cm transition across the interface. A single wall temperature stores heat during the fire and releases it during cooldown.

Balanced air volume can carry different amounts of smoke and oxygen in and out. At full power, 0.24 m³/s outward flue flow captures all new open-hearth smoke. The enclosed range has a separate capture threshold. Required flow scales with power. Weaker draft lets the balance spill into the upper layer. Smoke already in the room still needs ventilation. The walking scene has one cabin. The ridge trial and a separate [headless comparison](../../tests/README.md#smoke-re-entry) connect two cabins outdoors. Exterior oxygen stays at 20.9% even inside smoke parcels. Tree harvesting, player oxygen consumption, local eddies, breathing injury, fire spread, tree shelter and downstream water flow remain open.

Rain is a prescribed external supply at 1 mm/s for demonstration. A 0.125 m² collector receives 0.125 L/s and fills its 12 L capacity in 96 simulation seconds. Overflow accumulates separately. The water surface is a visual fill indicator. The cabin checkpoint, board-only layout and thermal lab use separate slots. Multiplayer and terrain editing in the cabin scene remain open. Try excavation in [Terrain](#terrain).

The [Vulkan compute renderer](../../client/renderer/vulkan/preview.cpp) traces a temporary hierarchy over the display geometry into a 1920 × 1080 buffer. Direct mode composites the CPU-generated HUD in compute and transfers the result to the swapchain. The fallback combines the readback and HUD into a retained bitmap. Both scale to fit with bars on resize. The lighting and collision proxies are local to this demonstration. The clearing uses a separate placement buffer for boards, hearth pieces and harvested wood. Other scene changes such as an opening door or rising bucket water still rebuild the fixed hierarchy. The internal view size remains fixed. The presentation shader does not decide gameplay hits.

See [test instructions](../../tests/README.md) for scripted playthroughs and [build instructions](../../README.md#build-and-play) for a clean checkout.
