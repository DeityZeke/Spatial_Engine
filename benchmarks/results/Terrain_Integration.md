# Walk the falls, cut a spillway and ventilate a cave

29 December 2026 · [Controls](../../games/clearing/README.md#terrain) · [Pacing](Terrain_Pacing.md) · [Shaped geometry](Rock_Site.md) · [Terrain wind](Terrain_Air.md) · [Checks](../../tests/terrain_view.cpp)

Both **Terrain** clients now let you use the same excavation tool on the cascade and on a cave roof. Their water and wind occupy different locations on one persistent geological map. A second experiment accessible through **F6** uses a shaped limestone boundary in a separate local frame.

## Following terrain

From a fresh survey press **Z F Space K G**. Walk forward up the fall, then back down. The eye used to inherit an entire change of bed height at the cell edge. Now it follows a bilinear estimate from the four nearby column centres. The camera approaches its target over successive 60 Hz steps. At steep faces it climbs before crossing. Large separations when switching on follow from the air allow faster descent. Frames between ticks interpolate the two camera positions if the intermediate position is clear. Neither the water nor the excavation ray uses interpolated ground.

[The walking test](../../tests/terrain_view.cpp) traverses the three-metre drop at 6 m/s in both directions. It checks a limit of 0.095 m per step on this route, intermediate positions, solid exclusion and settled eye heights of 50.4 and 47.4 m. This remains a surface survey camera. **G** follows the upper surface and **Q / E** return to flight. It does not simulate a body climbing or swimming.

| Above the cut | Back inside the cut |
|---|---|
| ![Near upper pool](terrain-air/rise.jpg) | ![Looking up the fall](terrain-air/drop.jpg) |

## Why a flowing waterfall could vanish

[Reproduction](../../client/diagnostics/terrain_study.inl) · [Selected ticks](2026-12-29-falls.csv) · [Display packing](../../game/presentation/water_view.hpp) · [Hydraulics](Ridge.md)

Run either client with `--falls-study`. The camera stays at K. Fill with 19 m³, open the cut, raise the dam before tick 241, save and restore at 300 and reopen before 1,761. Observe the face from (−881,17) to (−881,18) every tick for 150 simulated seconds. The client writes the full 9,000 rows to `falls-grid/face.csv` or `falls-mesh/face.csv` beside the executable. The final column marks drawn frames. The two drawing schedules agree on every other logged column at output precision.

| Tick | Receiving level, m | Accepted L/s | Packets | In flight, L | Old signal | New signal |
|---:|---:|---:|---:|---:|---:|---:|
| 90 | 45.507 | 1,464.42 | 43 | 1,007 | 255 | 251 |
| 526 | 47.445 | 676.00 | 1 | 11.667 | 175 | 209 |
| 527 | 47.448 | 674.83 | 0 | 0 | 0 | 209 |
| 600 | 47.418 | 596.30 | 0 | 0 | 0 | 202 |
| 1,670 | 47.245 | 148.37 | 24 | 60.064 | 255 | 143 |
| 8,460 | 46.011 | 3.93 | 39 | 2.571 | 0 | 58 |

Two display failures were reproducible.

1. As the landing rises, the solver starts exchanging directly. The last packet landed at 527. The lip was still 0.552 m above the receiving surface. The old display saw zero particles and hid the spill. It now uses the positive accepted rate between a wet donor and lower wet receiver, joining their exposed step. Airborne launches resume at tick 1,619.
2. During drainage the old display truncated each small packet before accumulation. At 8,460 every contribution rounded down to zero. The new packing measures each uninterrupted run before converting its mean rate to an eight-bit fourth-root scale. Thin streams narrow and fade. Missing launches separate runs. Only one interval per face fits, so a weaker disconnected run can still be omitted.

The pictures on the left replay the old **zero signal for the measured face** under the same shader, clock, pose and water state. They isolate the failure without rerunning an old executable.

| Previous visibility | Current visibility |
|---|---|
| ![Short spill missing](terrain-air/hidden-527.jpg) | ![Short spill across a raised landing](terrain-air/527.jpg) |
| ![Late flow missing](terrain-air/hidden-8460.jpg) | ![Late thin stream](terrain-air/8460.jpg) |

No hydraulic coefficient, launch, mass, momentum or energy transfer changed for this fix. **T** still returns water to supply. Replaying `--terrain-water-study`, `--twin-pools-study` and `--reach-study` gave matching water checksums on 60, 60 and 80 common ticks respectively. Those counts cover matching times, not every physical tick. Keep the [dry-front and refill regression](Ridge.md#rapid-refill-and-slow-drainage--29-december-2026).

## I2d · Limestone

![Folded limestone around two vented pools](terrain-air/archlight.jpg)

**F6 2 X** lowers the lip from 1 to 0.5 m and puts 0.25 m³ of limestone in stock. **R** returns it. [**U X**](terrain-air/reversed.jpg) starts a fresh high-tail trial and reverses the flow through the same cut. [Independent geometry and inventory measurements](Rock_Site.md) cover 766 oriented faces, one uniform interior and a five-face edit. The receiver and bowl use the same spill geometry as the surface and query paths. The largest absolute water integration discrepancy was 0.024 kg over six sampled states.

| Intact | Cut | Returned | High receiver |
|---|---|---|---|
| ![High sill](terrain-air/beforecut.jpg) | ![Notch](terrain-air/sheet.jpg) | ![Repaired](terrain-air/repaired.jpg) | ![Reverse in Traditional 3D](terrain-air/upward.jpg) |

The [Vulkan view](../../client/presentation/rock_view.inl) packs the existing spatial median tree and shared faces on admission, reset, edit or load. The [shader](../../client/renderer/shaders/rock_view.glsl) traverses skip links, intersects local float triangles and shades the two clipped wet surfaces. A forward spill below the sill gets a short display sheet down the receiver wall while discharge is positive. That sheet owns no liquid and adds no travel delay. The player's survey and the limestone test keep separate inventories, clocks and save slots. General solids under overhangs still need a contract for partially occupied wet volumes and receiving paths before arbitrary shaped excavation can join GEO1.

## I3a · AIR-20 world check

**F7** starts the wind over a gully. **F8 X** removes one cubic metre from its roof. **F11** looks up through that opening. After settling, a +4 m/s drive along Z produced 4.027 m/s at the exposed probe and 0.243 m/s at the sheltered probe under the intact roof. The cut changed the upward flux from zero to −8.879 m³/s. **Comma** reverses the drive and the settled sign. **R** returns the piece and stops the through-flow. Local circulation beside a closed roof can persist. The [numerical controls](Terrain_Air.md) include sealed and open ducts, unavailable support, wider openings, journal retirement and reconstruction.

| Looking up | F1 at the viewer | After reversal | After return |
|---|---|---|---|
| ![Vent to sky](terrain-air/caveopen.jpg) | ![Warm light](terrain-air/litvent.jpg) | ![Flow upward](terrain-air/updraft.jpg) | ![No roof flux](terrain-air/closed.jpg) |

[Traditional 3D crosswind](terrain-air/airturn.jpg) · [Engine](../../game/terrain/terrain_air.cpp) · [Joint edits and save](../../game/terrain/terrain.cpp)

The [client test](../../tests/terrain_view.cpp) first cuts a flowing channel, then opens the distant roof and saves with water in flight and a light occupying the cut. Replacement there is rejected. One observer moves to high altitude while a restored observer stays at the gully. After 300 ticks of reversal both air and water checkpoints match byte for byte. Remove the light and return the piece in both histories. Air and water still match and all 22 channel cuts remain. The test also checks pause, a lamp-only restart and targeting from above and below. Both live clients exercised the vent, save, reversal, reload and return. Their wall-clock captures show different moments in the 0.8 s wind response.

SRV3 encloses the original dry survey, optional light, optional TRA1 wind state and optional water checkpoint. SRV1 and SRV2 remain readable. Water owners, geology and wind synchronize on an accepted edit. A far edit can reuse the atmospheric solution. A roof change rebuilds this entire bounded projection. The two wind responses assume dry, constant-density, quasi-steady flow. No advection, smoke or wet area is inferred.

## REN-L1 · Light in the seam

| Dark | Low survey beam | Stationary source | After backing away |
|---|---|---|---|
| ![Dark seam](terrain-air/darkrock.jpg) | ![Inspection](terrain-air/lowbeam.jpg) | ![Warm source](terrain-air/copper.jpg) | ![Source remains](terrain-air/retreat.jpg) |

Press **4**. Cycle **L** twice for the two inspection powers, then once more for off. **F1** places one light at the eye, **Backspace** removes it. The world source uses cosine response, softened inverse-square falloff and an 8 m cutoff. In cell mode the shader walks each intervening cell. In relief it samples the reconstructed density. Using cell shadows on a smooth face produced [square patches](terrain-air/rejected.jpg) where the face lay inside its own shadowing cell. The replacement follows that visible surface. These shadows are display estimates.

Cell mode checks five local sky directions and the nearby sun segment under cover. There is still a dim ambient floor. The coarse distant cave interval, horizon and selective skyline sampling retain the [earlier limitations](Terrain_Light.md). The light changes no thermal inventory. There is no retained indirect-light solution.

## Cost and remaining work

[Original pacing matrix](Terrain_Pacing.md) · [Expanded trials](2026-12-29-terrain-expanded.csv) · [Driver](../../client/diagnostics/pacing_study.inl)

The independent application cap resolved the ridge ceiling. For the expanded Microvoxel run use `SPATIAL_PRESENT=immediate`, `SPATIAL_FPS=0`, `--pacing-study`. Each of the two passes per view spans 75 scheduled ticks. Columns below use the second pass. All rates measure completed loops. GPU execution and waiting for the preceding frame overlap.

| 1920 × 1080 | Loops/s | p99 ms | GPU compute ms | Prior fence ms |
|---|---:|---:|---:|---:|
| Ridge | 511.6 | 2.47 | 1.40 | 1.56 |
| Deep chamber | 106.2 | 10.26 | 8.77 | 9.00 |
| Ore, no source | 214.4 | 5.46 | 3.99 | 4.24 |
| Same pose, source 1.5 m ahead | 170.4 | 6.50 | 5.25 | 5.45 |
| Arch, paused | 480.6 | 2.63 | 1.52 | 1.68 |
| Notch, paused after one step | 431.3 | 2.83 | 1.72 | 1.90 |
| Active cascade | 537.2 | 2.41 | 1.30 | 1.46 |
| Roof, active wind and distant water | 562.5 | 2.31 | 1.23 | 1.38 |

The source adds about 1.26 ms of compute in the second seam pair. First-pass values were 4.10 and 5.21 ms. The source uses existing camera fields. Terrain reserves 45,040 extra bytes for the specimen in both views. The renderer reported 35,441,200 B allocated. This is a fixed reservation even before F6, a candidate for later demand allocation. The steady camera trials exclude initial reconstruction, edits and disk access. Typical atmospheric rebuilding was about 10 ms on this machine. See [air costs](Terrain_Air.md) and [CPU surface costs](Rock_Site.md) separately.

**Verification.** Release suites passed in all three builds, Vulkan 97/97, CPU 97/97 and engine only 75/75. Both games were opened, played and captured, including camera travel, repeat fill, wind controls, lamps, cut, return, reverse flow and both saves. GPU frames received visual checks. Exact pixel equality, input latency and display scanout were outside these tests.

**Next experiment.** First place the wind region over one existing water site. Compare exposed and sheltered velocities at the actual water surface, including shoreline movement and wet occlusion. Require matching restart, calm and reversed controls before applying wind stress and measuring momentum and energy exchange. Current dry wind and water can run together without sharing a moving boundary.
