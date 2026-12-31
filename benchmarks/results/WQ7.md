# WQ7 · A walk from Willow Reach to the high pass

30–31 December 2026 · [Play controls](../../games/clearing/README.md#terrain) · [Geographical catalogue](../../docs/research/Formation_Coverage.md) · [Capability matrix](../../docs/Capability_Progress.md)

![Willows in an open valley, default seed](wq7/willow.jpg)

Open Terrain in either game. On seed 3701 the first view is [Willow Reach](wq7/reach.jpg). Press **'** to follow the [old river bends](wq7/oxbow.jpg) and enter [Lost Ice Pass](wq7/pass.jpg). Continue over the [volcanic district](wq7/basalt.jpg), past [eroded pillars](wq7/hoodoos.jpg) and into [wind-shaped dunes](wq7/dune.jpg). On seed 1 the end of the same journey exposes a former coastline with [remnant stacks](wq7/stacks.jpg) and [branching inlets](wq7/inlets.jpg). The shoreline is dry. The landforms can be explored without running a sea simulation.

The 4 km square world retains its size. The [new generator](WQ7_Landforms.md) alters about 1.235 km² of existing ground on seed 3701. Districts have broad authored locations. The seed varies relief and drainage details and selects between inland and coastal geography. The [formation survey](../../docs/research/Formation_Coverage.md) includes 132 proposals with bounded examples, 102 represented in Terrain and 30 with checks marked Verified. The [16 geological sections](Sections.md) supply the final 29 as separate headless profiles. Loaded worlds keep their earlier recipe.

## From sculpture to the forest

Press **semicolon** repeatedly. Each stop shows one species in its generated surroundings. Temperature, moisture, elevation, slope, available surface and seeded patches guide initial placement. Low wetlands favour willow and sedge, cooler slopes carry conifers, and warm dry sites favour acacia. These are illustrative habitat rules.

| Broadleaf | Conifer | Other stands |
|---|---|---|
| ![Oak](wq7/oak.jpg) | ![Redwood](wq7/redwood.jpg) | ![Acacia](wq7/acacia.jpg) |
| Oak | Redwood | Acacia |
| ![Ash](wq7/ash.jpg) | ![Pine](wq7/pine.jpg) | ![Birch](wq7/birch.jpg) |
| Ash | Pine | Birch |
| ![Willow](wq7/willow.jpg) | ![Fir](wq7/fir.jpg) | ![Sedge](wq7/sedge.jpg) |
| Willow | Fir | Sedge |

The source models use continuous tapered branches, buttresses and overlapping foliage sprays. The builder samples them into sparse 8³ bricks. A boundary cell carries an oriented and translated plane from the shared shape library, with a curvature correction. Tree and shadow rays use those same clipped cells. Sedge, heather and scree retain the rounded template. The [matched plates](wq7/README.md) show the source, the reconstructed model and missing or extra silhouettes at four samples per axis.

All 24 **tree** comparisons score 99.30–99.89% intersection over union. This measures three orthographic silhouettes per species. It excludes colouring, lighting, hidden internal differences and arbitrary viewing directions. The increased accuracy raised median CPU library creation from 380 to 636 ms and packed size from 24.46 to 26.31 MB. The shared library uses one model per species, with instance variation in scale, angle and colouring. Each specimen uses a 160 × 224 × 160 cell envelope. Its physical pitch varies with the instance. It does not demonstrate an entire forest at 8 mm.

[Stand replay](Stand_Replay.md) checks 2,691 trees at seed 3701 plus 15,283 sedge, heather and scree instances. The 1,000,620-byte packet is reproducible after travel, retirement and wet edits. This is scenery. Movement, wind shelter, harvesting and combustion do not yet see these models.

## Two experiments

| Crown before the edit | Raised | Lowered |
|---|---|---|
| ![Spring](wq7/spring.jpg) | ![Fill across pass](wq7/dam.jpg) | ![Cut pass](wq7/cut.jpg) |

**0** visits Crown spill. These successive pictures have different elapsed times. For the equal-time [water comparison](Crown_Water.md), closing the pass before starting the spring left 40.01 m³ near the upstream pocket after 30 s versus 24.24 m³ on unmodified ground. The regional representation used less retained storage and took more CPU than the joined control. Both use the same transfer law.

**Shift+0** visits [Skylight Hall](wq7/gallery.jpg). An independently discovered network of connected dry cells carries a finite tracer. [Geometry and sensitivity checks](Gallery_Air.md) show that net flow at one shaft can change sign with resolution. The cyan clouds show selected samples. The shutters control pressure boundaries. This experiment has no reacting fire or water in the air domain.

The [two-client replay](WQ7_Replay.md) covers live water edits, the closed pulse, reversing flow, travel and a combined restart. Earlier sites, including the original waterfall at **Ctrl+0**, remain available.

## Visual review and corrections

The independent reviewer judged the environments against a high production bar. The team inspected running Vulkan builds in both clients and repeated camera routes. The screenshots here are reduced from game captures. Early and late cameras can differ because the tour itself was corrected.

| Pass | What failed the review | Change checked on the next pass |
|---|---|---|
| 1 · Earlier survey | Featureless green ground, black rock slopes and flat water made distances difficult to judge. | Add layered stands, sun shelter, directional sky, depth-dependent shallow banks and atmospheric separation. |
| 2 · First stands | The [redwood stop](wq7/early-redwood.jpg) looked into a trunk. [Willow](wq7/early-willow.jpg) fronds looked rigid. Conifers merged into one dark mass. | Score gaps from eight approach angles, open gaps in branch whorls, taper and sweep hanging sprays and add sky light to bark. |
| 3 · Stone and scale | [Rock bands](wq7/early-sandstone.jpg) showed a repeating grid. Dark staining and uniform stands hid the relief. | Warp joints, limit darkening, vary scale and density, add low cover and refine nearby shadow sampling. |
| 4 · Banks | [Sedge](wq7/early-sedge.jpg) repeated at uniform spacing. Shrubs grew on gravel. The water failed to pick up the bank. | Use clusters, surface material and individual ground heights. Add broken talus, flower variation and reflected relief. |
| 5 · Repeat tours | Overlapping shrubs inherited a different ground height. Skyline coverage could erase branches. Water separated at wet edges. | Use each instance's own bed, preserve plant hits during edge filtering, join accepted wet edges and move the pass camera downstream. |
| 6 · Close silhouettes | Rounded cells missed thin fronds and clipped the largest oak and ash. Tips of redwood roots floated over a cliff. | Correct the specimen envelopes, fit individual cuts and require initial ground contact at root tips. |
| 7 · Seed 1 and cave return | A narrow pass fell into almost black shade. The cave light was lost on reload. | Estimate visible sky above sloping horizons, lift diffuse shadows on open eastern ground and retain the inspection light with the gallery. |

The paired outdoor runs matched byte for byte across 23 fixed 1920 × 1080 frames on seed 3701 and seven on seed 1. That comparison covers the eastern tour and water scene. The original ore and gallery runs differed between clients and are excluded. [Window and presentation tests](Survey_Resize.md) use a separate fixed site. Small repeated foliage lobes, sparse undergrowth on some slopes, sharp tree shadows and dry coastal channels still stand out. No production-quality verdict or frame-rate guarantee follows from these checks.

## Additional world evidence

The following trials start from saved terrain. A headless reader can establish a particular relationship while the playable client has no corresponding editing tool.

- [Signed picks and cached seams](Seam_Replay.md), [address comparisons](Address_Replay.md) and [derived observations after edits](Evidence_Replay.md). Ordinary casts now cross the eastern boundary. Whole-world address storage is unchanged.
- [Pocket discovery](Pocket_Replay.md), [material and water receipts](Land_Replay.md), [Red Basin](Basin_Replay.md), [outcrop cuts](Outcrop_Replay.md) and [habitat persistence](Habitat_Replay.md).
- [Waterfall landing and channel controls](Ridge_Control_Replay.md) check physical changes during flight and after a diversion.
- [Signed granite core](Core_Replay.md) and [survey ridge](Survey_Ridge.md) use separate local files bound to frozen surveys. They have no general gameplay writeback. The former checks sparse heat during repair. The latter applies inclined materials and a bent tile across an actual cropped two-owner ridge.
- [Delivery across 2 km](Supply_Replay.md), [discovery and cargo bounds](Discovery_Replay.md) and [exact local beam vertices](Vertex_Replay.md) check moving frames at generated anchors. [Physical time](Time_Replay.md) couples motion to a gallery pulse across a calendar boundary.
- [Shared stoves](Stove_Replay.md) checks damage, incomplete sight lines and allocation lifetime. [GPU surface masks](Surface_Masks.md) checks exposed areas on the western metre grid before, during and after a cut.
- [The pocket shutters](Aperture_Replay.md) compare moving screens, actual door area, ventilation and sight. [Cabin transfer](Cabin_Transfer.md) tests a hot panel and a door in a pair of anchored cabin worlds.
- [Excavating an inclined outcrop](Shaped_Cut.md) compares the accepted surfaces, recovered mass and a finite release. [Hot seam](Hot_Seam.md) checks transfer and reassembly of 3,300 kg of copper ore. [The flue cut](Stove_Surface.md) checks four named colours and compares a partial update to complete raster and native voxel paths.
- [Workshops](Workshop_Replay.md) exchange stock, rebuild a temporary shelter and measure wall flux. [Timber and iron](Weigh_Replay.md) compares mass properties with quadrature. [Receipts](Receipt_Replay.md) checks custody and retained heat on return.
- [Interrupting a waterfall save](Survey_Commit.md) includes a due excavation and falling water. The process exits at five publication boundaries. The continuous reference has no observers.
- [First visit to F6](Limestone_Replay.md) adds the two limestone pools and stone receipt to the main save. They retain a separate water inventory. [Falling inventory](Participant_Replay.md) checks retirement during flight. [Catchment](Water_Replay.md), [pipes](Hydro_Replay.md) and [backflow](Reach_Replay.md) use temporary fixtures.
- [Thermal contact](Heat_Replay.md), [hearth and wax](Hearth_Replay.md), [light and smoke signals](Survey_Optics.md) and [sound](Audio_Replay.md) collect separate evidence for the same kind of interaction. [Damper pulses](Smoke_Replay.md) retain gaps in the exhaust. [Outdoor parcels](Plume_Replay.md) test attribution across lots.
- [Matched fires](Burn_Replay.md), [valley](Valley_Replay.md), [shutters](Panel_Replay.md), [draft](Draft_Replay.md), [time steps](Cadence_Replay.md) and [renewal](Renewal_Replay.md). Arrival was 23.75 s early in the long draft comparison. The valley pressure comparison missed its exploratory density target. Keep those discrepancies visible.
- [Mechanical mounts](Rig_Replay.md), [rail and support](Support_Replay.md), [removing a tooth](Gear_Replay.md), [sliding a loaded peg](Mill_Replay.md) and [engaging a gate](Gate_Replay.md) compare motion, work and interruptions. The rigs are temporary. The gallery, water and machines have separate state.
- [Active work](Activity_Replay.md) and [settlement](Survey_Settlement.md) distinguish costs with and without an observer. [Four pitches](Pitch_Replay.md), [irregular uploads](Survey_Raster.md) and [seven levels of relief](Seam_Window.md) compare geometric errors and costs. The 16 mm lantern loses its loop. Blending levels reduced the worst local transition but left the maximum skyline error unchanged.
- [Cave light and moving skylines](Survey_Light.md) compare dense shadow queries and subpixel coverage against the western view. [Two Vulkan adapters](Survey_Devices.md) ran the same physical route. The Radeon took 286 ms of GPU time in the chamber on pass two. The RTX took 9.5 ms.

LAND-23, AIR-21, WATER-29 and VIEW-18 brought coverage to 202. The twelve goals below bring the [inventory](../../docs/Capability_Inventory.md) to 214 behaviours. Of these, 45 run in Terrain and 169 have saved-site trials only. The [matrix](../../docs/Capability_Progress.md) rates 36 locally Ready and 178 Trial.

## Broader tracker trials

Each of these eleven drivers also ran with [saves from both games](WQ7_Replay.md). They exercise twelve goals on bounded fixtures. The experiments do not add these systems to the playable world.

- **RIG-11–13 and DRIVE-16.** A [loaded frame](Frame_Replay.md) required 519 N of tie tension. The trial also checks tipping and spinning contact. A [cloth and cord](Fabric_Replay.md) test compares equilibrium under a granular load and after release. After 600 simulated seconds the [two clocks](Clock_Replay.md) showed 600 and 598.5 seconds.
- **AIR-22 and LAND-24.** An imposed [cold front](Weather_Replay.md) left 10,820.54 m³ of runoff after 42 hours. With finite irrigation and seeds, a [cleared plot](Ecology_Replay.md) achieved woodland cover on day 38. Dry, cold and seedless controls did not. The trial leaves the rendered grove unchanged.
- **WATER-30–31.** The High Tarns section tests [wind waves and return flow](Swell_Replay.md). A [pitching timber](Float_Replay.md) in a planar Dry Fork stream changed the downstream level by up to 6.403 mm against an empty control.
- **RUN-10–12.** [Three unloads and returns](Stream_Replay.md) reproduced the full 56,908-byte checkpoint after 360 ticks with air and water active. Sharing selections for [eight readers](Observer_Replay.md) reduced plan builds from 113 to 47. A [loopback subscriber](Socket_Replay.md) recovered 131 samples after controlled packet loss and reordering. Only the host can select the subscription.
- **RUN-13.** The [combined run](Combined_Replay.md) exposed a distant roof edit that forced the gallery to rediscover 1,462,272 cells. Checking the actual cuts in the gallery footprint, including overhead columns, reduced the median peak CPU tick from **45.13 to 11.58 ms** with 16 observers. Mean tick cost fell from 0.628 to 0.408 ms and p95 moved from 0.864 to 0.858 ms. The [48 runs](wq7/combined.csv) measure three seconds of simulation per run, excluding rendering and network traffic.
