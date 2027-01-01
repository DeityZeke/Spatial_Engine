# A Simple Little World

*What will you make of it?*

Run [Play.cmd](../Play.cmd). Single Player enters Riverlands with a private server. Multiplayer connects to a trusted session on this computer. [Hosting and ordinary controls](../docs/Shared_Riverlands.md) / [Laboratory catalogue](../docs/C3_Migration.md#shared-stations)

Press **F10** for World Laboratory. Shared stations operate on the authority. Local comparisons run the original independent worlds and readers. Leave a session before entering a local comparison. The commands below launch those comparisons directly. Use `--traditional` as the first argument to check the alternative geometry profile. The [grid](microvoxel/README.md) and [traditional](traditional_3d/README.md) tables translate historical shortcut names.

**Explore the west.** Open either [Terrain survey](clearing/README.md#terrain). Press **Backtick** for the atlas. **Tab** changes maps. Press **1** for the glacial valley or **8** for the underground skylight. **,** and **.** tour the west. [Gallery](../benchmarks/results/World.md)

**Visit Crown Massif.** In fresh Terrain press **Backtick**, then **M**. Compare atlas layers 02 and 07. [Profiles and controls](clearing/README.md#terrain)

**Divert the spring.** In a fresh Terrain survey, use **J** for Reed Hollow. See the [controls and comparison](clearing/README.md#reed-hollow) and [screenshots](../benchmarks/results/Watershed.md).

**Flood the side channel.** Press **Page Up** and **Space** for Dry Fork. **X** closes the gate, **V** opens the branch and **F** feeds the wash. Cycle the eight views with **Space**. Watch water cross the bank into a second hollow. Try **B** to lower the crest and **K** to recover the water.

**Connect two mountain lakes.** The Terrain comparison starts over the [Eastern Ranges](../benchmarks/results/Landscape.md). Use **,** and **.** to tour, **Tab** to reach High Tarns and **X** to lower the pass. Look down and grade the hills outside the lake district. [Controls](clearing/README.md#terrain) · [Save checks](../benchmarks/results/Eastern_Replay.md)

**Flood a buried chamber.** Launch `Play.cmd --terrain`. Press **Page Down**, **F**, **X**. Compare a small triangular opening with a rectangular one using **T**, **Y**, **X**. Watch the two levels with **T** or step inside with **C**. [All keys](clearing/README.md#terrain) · [Wet experiment](../benchmarks/results/Wet.md) · [Dry control](../benchmarks/results/Space.md)

**Carve an incline.** In a fresh `Play.cmd --terrain` survey use **Delete I Y X**. Add a 250 mm box with **[ Y X**. **C** shows a section through the step and ramp. See [both orders](../benchmarks/results/Wedge.md).

**Enlarge a recess.** Open `Play.cmd --terrain`. In a fresh survey press **Delete I**, then **[ X ] X** to take a small chip and widen it. **T X** extends the cut partway into the next cell. **C** shows a side section. **R** restores one stroke. [Controls](clearing/README.md#terrain) · [Gallery](../benchmarks/results/Union.md)

**Build up a shape.** In `Play.cmd --geography`, try **6 F Tab** to change the diagonal and bend, **7** for neighbours or **8** for two outcrops. In a fresh `Play.cmd --terrain` survey, press **Insert** for the tower foot and **I X** for an excavation. [Side-by-side views](../benchmarks/results/Tower.md)

**Try the joined slopes.** Open `Play.cmd --geography`. Use **4 End** for the tower, **5 End** for the crest and **Tab** for the two earlier grid choices. [Gallery](../benchmarks/results/Joint.md) · [Lab controls](clearing/README.md#geography)

**Explore the eastern mesa.** In a fresh `Play.cmd --terrain` survey, **End** cycles through the fractures, the west lip and the plateau. Try **X I** on the third view, then **F5**, **F9** and **R**. [Comparison](../benchmarks/results/Fit.md) · [Controls](clearing/README.md#terrain)

**Inspect a ridge.** Open Geography in `Play.cmd --geography`. Try **F Tab Tab** to compare three ways to build the same crest. Use **J X X I** to cut through a layer across the centre seam. **2**, **3** and **4** visit dunes, meadow and mesa. [Controls](clearing/README.md#geography) · [Gallery](../benchmarks/results/Geography.md)

**Shape the crossing.** Press **Enter Tab** in a new `Play.cmd --terrain` survey. Aim to move the outline. Try **Y T T T** for a rounded passage with a sloping floor, **X** to cut through, **I** to inspect the rock and **G W** to walk. **Enter** then **Comma** visits a dry hollow. [Gallery](../benchmarks/results/Seam.md) · [Controls](clearing/README.md#terrain)

**Red Basin** · In a fresh `Play.cmd --terrain` survey press **Enter G** and hold **W**. A second passage runs across the ceiling. Press **Enter Tab X** to cut the thin wall on that level. [Controls](clearing/README.md#terrain) · [Views and tests](../benchmarks/results/Red_Basin.md)

**Stone gates** · Open `Play.cmd --terrain`. Press **9 G** and hold **W** under both arches. Press **9**, then **Period** twice and **X** to cut the path. Press **R** to replace the material. [GEO2 gallery](../benchmarks/results/Gorge.md)

In either [Terrain client](clearing/README.md#terrain), try **Z F Space K G** to walk up the waterfall, **F8 X F11** to open the roof of a gully, or **F6 2 X** to cut the lip of a separate limestone pool. [See the results](../benchmarks/results/Terrain_Integration.md).

[Microvoxel](microvoxel/README.md) and [Traditional 3D](traditional_3d/README.md) exercise one engine. Both start in the [woodland clearing](clearing/README.md). Use the same experiment in each client to compare results. Some asset studies and lab fixtures deliberately share geometry. Each launcher below opens a separate preset or trial. The [common-world checks](../docs/Capability_Inventory.md) track what still needs integration.

See [build and play](../README.md#build-and-play) for setup. In a local Windows checkout, open a linked `.cmd` under the desired client. The experiment names lead to the [controls and save rules](clearing/README.md). Changes to launchers belong in this index and their instructions in that guide.

**Before saving**, check which slot the experiment uses. [ModularCabin and ModularVillage](clearing/README.md#modular-cabin-and-village) share saves with the corresponding cabin or village in the same client. **F5** can replace that save. Use a separate `SPATIAL_SAVE_DIR` for isolated experiments.

## Opening the world

| Experiment and controls | Command | Try this |
|---|---|---|
| [Woodland clearing](clearing/README.md#try-the-cabin) | `Play.cmd --clearing` | Walk up to the door and press **E**. Try **K** for the ridge, **M** for the hearth or **J** for the thermal lab. |
| [Terrain](clearing/README.md#terrain) | `Play.cmd --terrain` | **Z F Space** opens the cascade. **K** frames the fall. **Tab** toggles the dam. **V** diverts. **T** recovers water before **J F X** or **7 F X**. |
| [Sculpted stone arch](clearing/README.md#sculpted-objects) | `Play.cmd --sculpt` | **3** frames the keystone. **4 X** cuts the pier. **Z** restores it. |
| [Sculpted tree trunk](clearing/README.md#sculpted-objects) | `Play.cmd --sculpt-tree` | **4 T V** cuts a cove. **Y** packs or unpacks shavings. **Z** returns the wood. **8** shows the grove. |
| [Village](clearing/README.md#walk-the-village) | `Play.cmd --village` | Compare the four heated houses with their sixteen cold neighbours. |
| [Modular cabin](clearing/README.md#modular-cabin-and-village) | `Play.cmd --modular-cabin` | Visit the cabin beside the stream. |
| [Modular village](clearing/README.md#modular-cabin-and-village) | `Play.cmd --modular-village` | Inspect shared building components. **F1** frames the village. |
| [Night village](clearing/README.md#night-village) | `Play.cmd --night-village` | Inspect lights after dark. |
| [Removable wall](clearing/README.md#removable-wall) | `Play.cmd --wall-trial` | Move one panel, then compare the opening and airflow. |
| [Asset inspection](clearing/README.md#asset-inspection) | `Play.cmd --assets` | Study the cast iron stove, wedge orientations and six drawing paths. |
| [Stove yard](clearing/README.md#stove-yard) | `Play.cmd --yard` | Cut one of 100 instances and revisit the damage. |

## Shelter, fire and heat

| Experiment and controls | Command | Try this |
|---|---|---|
| [Air Lab](clearing/README.md#air-lab) | `Play.cmd --air-lab` | Compare three air models. Try a breach, sliding shutter or change of material. |
| [Draft](clearing/README.md#draft) | `Play.cmd --draft` | Enclose an outdoor fire and add a vented shaft. |
| [Wood fire](clearing/README.md#wood-fire) | `Play.cmd --wood-fire` | Compare dry and damp fuel. |
| [Cast-iron range](clearing/README.md#cast-iron-range) | `Play.cmd --range` | Boil water, collect condensate and fill a vessel from a tank. |
| [Forge](clearing/README.md#forge) | `Play.cmd --forge` | Use glowing iron to melt wax with the fire out. |
| [Afterheat](clearing/README.md#afterheat) | `Play.cmd --afterheat` | Trace radiation from hot stone to copper. |
| [Copper](clearing/README.md#compare-copper-cooling) | `Play.cmd --copper` | Compare exposed and covered surfaces during heating. |

## Water and mechanical loads

| Experiment and controls | Command | Try this |
|---|---|---|
| [Natural Water Lab](clearing/README.md#natural-water-lab) | `Play.cmd --natural-water-lab` | Dam the stream or change the waterfall landing. **6** channel, **7** float tank, **8** basin, **9** drifting timber. |
| [Spill Lab](clearing/README.md#spill-lab) | `Play.cmd --spill-lab` | Catch a falling stream and reconnect the pools. |
| [Pipe Lab](clearing/README.md#pipe-lab) | `Play.cmd --pipe-lab` | Reverse a warm pulse or isolate and break a pipe. |
| [Lever Lab](clearing/README.md#lever-lab) | `Play.cmd --lever-lab` | Vary guided loads or use water as a counterweight. |
| [Sluice Lab](clearing/README.md#sluice-lab) | `Play.cmd --sluice-lab` | Compare tight and leaking gates and try a geared winch. |
| [Waterwheel Lab](clearing/README.md#waterwheel-lab) | `Play.cmd --waterwheel-lab` | Watch water in flight drive the wheel after gate closure. |
| [Governor Lab](clearing/README.md#governor-lab) | `Play.cmd --governor-lab` | Change a continuous load and watch a centrifugal regulator throttle the supply. |

## Contact, transmission and wind

| Experiment and controls | Command | Try this |
|---|---|---|
| [Impact Lab](clearing/README.md#impact-lab) | `Play.cmd --impact-lab` | Compare shared impacts and finite supports. **9** rolling, **0** split a spinning beam. |
| [Block Lab](clearing/README.md#block-lab) | `Play.cmd --block-lab` | Try dropping a loaded shelf, pinning a block and applying wind. |
| [Traction Lab](clearing/README.md#traction-lab) | `Play.cmd --traction-lab` | Give the stones backspin and compare when they reverse. |
| [Mechanical Lab](clearing/README.md#mechanical-lab) | `Play.cmd --mechanical-lab` | Spin, coast, brake and compare four flywheel setups on a supported shaft. |
| [Gear Lab](clearing/README.md#gear-lab) | `Play.cmd --gear-lab` | Compare reduction, equal gearing and overdrive. |
| [Contact Lab](clearing/README.md#contact-lab) | `Play.cmd --contact-lab` | Cut teeth and vary shaft spacing on a loaded pair. |
| [Train Lab](clearing/README.md#train-lab) | `Play.cmd --train-lab` | Jam and release a chain of three supported shafts. |
| [Peg Lab](clearing/README.md#peg-lab) | `Play.cmd --peg-lab` | Try seven layouts with wooden pegs on parallel shafts. |
| [Cross Lab](clearing/README.md#cross-lab) | `Play.cmd --cross-lab` | Turn the drive through 90 degrees. |
| [Sail Lab](clearing/README.md#sail-lab) | `Play.cmd --sail-lab` | Shelter the pitched planks and inspect the load. |
| [Yaw Lab](clearing/README.md#yaw-lab) | `Play.cmd --yaw-lab` | Observe steering with and without a tail vane. |
| [Mill Lab](clearing/README.md#mill-lab) | `Play.cmd --mill-lab` | Follow the rotor through a peg drive to an upright rolling grindstone. |

## Shared checks

Keep the [opening](../docs/Reference_Game_Design.md#two-reference-games), ventilation, thermal exchange and rain collection as common integration tests. Include the hybrid opening variant. Keep the two comparison profiles under one application. Put shared acceptance checks in [tests](../tests/README.md), measured workloads in [benchmarks](../benchmarks/README.md) and standalone demonstrations in [examples](../examples/README.md).
