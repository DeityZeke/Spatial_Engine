# Western ranges and the Dry Fork floodplain

30 December 2026 · WQ4 · [Controls](../../games/clearing/README.md#terrain) · [Geology](Territories_CPU.md) · [Water](Delta_CPU.md) · [Live saves](Delta_Replay.md) · [Combined state](World_Replay.md)

**The first cubic metre reached the receiving bowl in 40.20 seconds.** Lowering a natural saddle by half a metre let the first cubic metre reach the floodplain at 126.00 s instead of 176.08 s. Meanwhile, across the map, a player can excavate the floor of a new limestone chamber, save and return to the advancing water.

| Microvoxel · 160 s after release, crest lowered at 120 s | Traditional 3D · downstream supply produces backwater |
|---|---|
| ![Upper reach, narrow side channel, bowl and shallow spill](world/grid-record160.jpg) | ![Standing at the spill crest with water flowing back through the branch](world/mesh-spill40.jpg) |

## Read the world

Open **Terrain** in either game. Press **Backtick** and cycle **Tab**. The first map samples broad relief every eight metres. The second labels the regional plan. The third shows which provider currently generates each area. The small gold square follows the observer. The atlas can stay open during a flood. Press **P** to pause time.

![Landforms and numbered western route](world/grid-mapRelief.jpg)

| Planned territories | Current terrain coverage |
|---|---|
| ![Sixteen territories with overlapping margins](world/grid-mapPlan.jpg) | ![Western terrain, eastern sheet and earlier providers](world/grid-mapSupport.jpg) |

| Area | km² | How to interpret it |
|---|---:|---|
| Logical world and complete plan | 16.000000 | Sixteen stable slots, each centred on a different nominal square kilometre |
| Eastern Ranges | 2.359296 | Nine districts. 385 × 385 stations at 4 m pitch. Two triangles per horizontal cell. |
| New western region | 5.963136 | 1,500 × 4,000 m less a 192 m square around the existing moving reach. Procedural metre cells including buried voids and transition bands. |
| Combined regional footprint | **8.322432** | **52.0152%** of the reference world. Only the eastern part uses the regional triangular sheet. |
| Earlier providers | 7.677568 | Existing geology, local charts and prior test areas remain in place. |

The [scale policy](../../docs/Terrain_Scales.md#regional-scale) sets a 1 km nominal territory. The measured dominant widths span 948–1,034 m by area and 910–1,090 m along central crossings, with about 21–22% of the world in transition. A territory label alone gives no information about which rock the player hits, whether a cavern is open or how water will drain. The warmth and moisture tendencies on the plan describe initial generation. There is no new weather solver.

### Repeatable variation

Set `SPATIAL_REGION_SEED` to a positive 32-bit integer before launching. The default is 3701. The shared template fixes the rough order. Independently keyed displacement, bedding, channels and karst change the result. In the two alternatives around 92% of sampled western top elevations changed from seed 3701. [Raw transects, terrain and passage measurements](Territories_CPU.md) include the sampling method. The reference east, active drainage and earlier experiments use fixed keys. Drainage discovery across different seeds remains open.

| Seed 3701 · Microvoxel | Seed 7793 · Traditional 3D | Seed 9187 · Microvoxel |
|---|---|---|
| ![Default atlas](world/grid-mapRelief.jpg) | ![Alternate atlas](world/mesh-map7793.jpg) | ![Third atlas](world/grid-map9187.jpg) |
| ![Ice Gate](world/grid-west0.jpg) | ![Ice Gate second seed](world/mesh-ice7793.jpg) | ![Ice Gate third seed](world/grid-ice9187.jpg) |
| ![Default shaft](world/grid-west7.jpg) | ![Second shaft](world/mesh-hall7793.jpg) | ![Third shaft](world/grid-hall9187.jpg) |

### Tour the terrain

Choose a number on the map. **Shift + Page Up** also starts the route. Use **,** and **.** to visit neighbouring views. In a first walkthrough the dry oxbow closed into a ring and the shaft view looked into a dark wall. The revised channel tapers toward an open neck. The shaft camera now looks up through the opening. The western shader reads the highest occluder above each local column to admit diffuse daylight.

| 2 · Folded Hills | 3 · Great Bend | 4 · Old Channel |
|---|---|---|
| ![Tilted beds](world/grid-west1.jpg) | ![Dry incised river](world/grid-west2.jpg) | ![Abandoned channel in clay](world/grid-west3.jpg) |
| **5 · Doline Field** | **6 · Limestone Gate** | **7 · North Arch** |
| ![Dolines](world/grid-west4.jpg) | ![Limestone massif](world/grid-west5.jpg) | ![Northern portal](world/grid-west6.jpg) |
| **9 · South Arch** | **Traditional 3D · inside** | **Eastern control · Amber Sands** |
| ![South exit](world/grid-west8.jpg) | ![Facing the ridge from inside the arch](world/mesh-southHud.jpg) | ![Staggered crests and unequal slip faces](world/grid-amber4.jpg) |

The west uses continuous fields for the glacial trough, gravel margins, cuestas, dry river and karst. One abandoned bend and one connected gallery with two portals and a shaft occur per tested seed. Local depressions can merge. There is no independent occurrence census for continuous ridges and hollows. The east retains 675 addressed placements in 12 families. Staggering seven dune crests changes 4,772 elevation samples including shared tile edges in the tested sand tiles. The [tile test](../../tests/delta.cpp) compares 24 tiles around the diversion and dunes to evaluating every placement. The earlier [WQ3 omissions](Regional_CPU.md) apply to their original version only.

The [132-entry catalogue](../../docs/research/Formation_Coverage.md) now credits **51** forms, 33 trials and 18 verified within their documented limits. Fifty appear in Terrain. Four have active water evidence and one has air evidence. WQ4 advances MT-12, FL-08, FL-11, PL-01, IC-01, IC-05, KA-07 and KA-11. The western abandoned channel is dry. Active floodplain evidence comes from the east.

## Repeat the diversion

1. From a fresh survey press **Page Up**, **P**, **Space**, **X**, **V**, **F**. The main gate closes, the side path opens and water enters from the upper feed. Each **O** runs 5 s of ordinary ticks for all sites.
2. At 30 s save with **F5**. The side channel is wet and the bowl is dry. At 120 s compare a run with the bank intact to one where you press **B**. Repeat **Space** to see the junction, branch, bowl, crest and overhead route.
3. At 180 s compare the water already on the plain. **B** again restores the material where it fits. **F9** resumes the earlier pulse. Use **K** to collect all water, then **U** twice to fill the destination and produce reverse flow.

| Experiment | First m³ into bowl | First m³ into plain | On plain at 180 s |
|---|---:|---:|---:|
| Intact | 40.20 s | 176.08 s | 1.237 m³ |
| Lowered at 120 s | 40.20 s | 126.00 s | 19.584 m³ |

| Branch at 120 s | Wet divide in section | Restored crest |
|---|---|---|
| ![Branch from the junction](world/grid-branch120.jpg) | ![Two different water levels](world/grid-cutSection.jpg) | ![Replaced material with water on both sides](world/mesh-repaired40.jpg) |

For matched views compare the [Traditional 3D overview at 160 s](world/mesh-record160.jpg) with the [Microvoxel crest at 160 s](world/grid-cut160.jpg). The reverse experiment shows the [upstream current](world/mesh-reverse40.jpg) together with [overflow at the other end](world/grid-spill40.jpg). [Reloading the pulse](world/mesh-loaded30.jpg) restores water in transit.

[Hydraulic controls](Delta_CPU.md) exercise 684,000 steps, including two hour-long histories. The wash and branch carry axial momentum over 128 and 64 m respectively. The two pools have settled surfaces. A single station controls an 8 m³ soil transfer between the six incident triangles and stock. Repair recalculates both stages at their existing inventories. The model checks mass and sensible heat, with maximum observed discrepancies below 1.40 × 10⁻⁷ kg and 0.00254 J. It dissipates motion on mixing. Candidate corridors, finite supply and the main exit are prescribed. Gate markers have no player collision. A two-dimensional inundation field, general bank excavation, erosion and catchment discovery remain open.

### State and persistence

The earlier GEO1 recipe keeps its encoding. The new recipe adds a four-byte regional key. The SRV9 envelope binds that recipe to the connected eastern variant. It includes both water sites, stock and edits. Local pages, sky visibility and map pixels are derived. The western working cache covers 128 × 128 × 192 m. The field atlas temporarily holds three 500 × 500 colour buffers (3,000,000 bytes) plus 1,000,000 bytes of height samples during creation. The branch adds 292 bytes to the existing GPU publication. A change of seed on load rebuilds the far horizon.

The [combined test](World_Replay.md) checks western excavation while the eastern working sheet is retired. The [live replay](Delta_Replay.md) checks two 1,668-byte client saves across eight checkpoints each. During the walkthroughs both clients loaded the default key from an alternate seed. Microvoxel also reopened [SRV8](world/grid-prior8.jpg) and SRV7 saves. Earlier surveys retain the earlier recipes. A saved location does not retain the current map layer or inspection lighting.

## Rendering and regression

Windows Release · Ryzen 7 7800X3D · RTX 4070 Ti SUPER · Vulkan FIFO · 1920 × 1080. Two warm passes of 75 simulation ticks per scene. Values below average the two pass means. Frame caps differ, so these numbers cannot rank clients by renderer speed. The [grid](world/world-east-basin-pace-grid-fifo-60.csv) and [mesh](world/world-east-basin-pace-mesh-fifo-120.csv) end checksums match across both passes and clients at every stop. The renderer reported 40,766,192 allocated bytes. Full cold admission, atlas generation and movement hitches fall outside these static means.

| Scene | Grid GPU ms | Mesh GPU ms | Grid FPS, cap 60 | Mesh FPS, cap 120 |
|---|---:|---:|---:|---:|
| Ice Gate | 5.27 | 5.20 | 58.5 | 112.6 |
| Great Bend | 6.46 | 6.64 | 58.7 | 114.5 |
| Limestone Gate | 5.73 | 5.67 | 59.1 | 115.8 |
| North Arch | 12.21 | 11.67 | 58.7 | 81.1 |
| Skylight | 10.93 | 10.58 | 59.1 | 89.1 |
| South Arch | 9.54 | 9.32 | 59.0 | 100.6 |
| Bowl | 4.02 | 3.12 | 59.1 | 112.7 |
| Spill with HUD | 5.65 | 3.57 | 58.9 | 115.8 |

The [long cave study](Caves.md) uses eight fixed headings, 120 frames per pass, two passes, no application cap. Each column below is the worst individual pass. The last two rows use the same current Microvoxel executable on the earlier terrain with the respective shaders. This separates the shader comparison from the cost of the new world.

| Client and terrain | Largest mean GPU ms | Largest frame p95 ms | Worst interval ms |
|---|---:|---:|---:|
| [Microvoxel WQ4](world/measure-regions-grid.csv) | 12.22 | 13.40 | 50.32 |
| [Traditional 3D WQ4](world/measure-regions-mesh.csv) | 11.89 | 13.34 | 32.95 |
| [WQ3 control with b8d3262 shader](world/measure-older-grid.csv) | 11.66 | 13.21 | 34.89 |
| [WQ3 control with current shader](world/measure-matched-grid.csv) | 11.88 | 13.07 | 35.41 |

The current shader increased the worst matched mean by 0.22 ms in this run. The 95th percentile stayed under 16.67 ms, with occasional longer frames. The new sky threshold fits in a spare byte of the existing corner packet. It helps with a vertical opening and cannot model lateral bounce. The [same terrain comparison](world/control.csv) matched all 16,588,800 RGB pixels of the archived Microvoxel cave views. On the [default world](world/pixels.csv) 4,019 pixels changed in the distant western skyline through one opening. The other seven views matched exactly.

### Reproduce

Use fresh environment variables in a Release build. For the long cave test unset `SPATIAL_WORLD_STUDY`, set `SPATIAL_CAVE_STUDY=long` and `SPATIAL_FPS=0`, keep `SPATIAL_RANGE_STUDY=1` and repeat. Use `SPATIAL_WQ3_TERRAIN=1` to select the historical terrain. The matched control compiled the terrain shader and its includes from b8d3262 with the same glslang options in a separate build directory.

```powershell
$env:SPATIAL_RANGE_STUDY='1'
$env:SPATIAL_WORLD_STUDY='1'
$env:SPATIAL_FPS='60'
.\build\microvoxel.exe --basin-study
$env:SPATIAL_FPS='120'
.\build\traditional_3d.exe --basin-study
```

Next, test whether a second outlet and its adjacent storage can be identified from accepted terrain with no hand-labelled hydraulic sections. Keep this controlled diversion as a reference for direction, delay and recovery.
