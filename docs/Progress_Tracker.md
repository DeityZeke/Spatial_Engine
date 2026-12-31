# Capability progress

**[Complete capability matrix](Capability_Progress.md)** · [Research experiments](research/Comparative_Research_Register.md#experiment-status) · [Current work](todo/Consolidation_and_Integration_Plan.md) · [Play](../games/README.md) · [Audit](Documentation_Audit.md)

31 December 2026 · The overview groups related behaviours and future goals. The matrix links each implementation, local check and world result separately. Its [source rows](Capability_Inventory.md#reading-the-register) include the remaining integrated tests.

**Ready** means the stated capability is implemented within its limits. **Trial** means experimental or partial. **Planned** and **Deferred** have no implementation in the scope named. **✓** links to a separate correctness check of the stated behaviour. A dash leaves the verification claim open. **Live** marks use in the persistent survey, with a player-facing path. **Replay** marks a bounded test using real saved terrain or site state. Some trials attach temporary owners and extra records for that run. The [WQ7 field guide](../benchmarks/results/WQ7.md) distinguishes those from normal gameplay. The survey supports [Crown spill and Skylight Hall](../benchmarks/results/WQ7_Replay.md), one of three earlier surface water sites at a time, the independent [Dry Fork](../benchmarks/results/Dry_Fork.md) and [High Tarns](../benchmarks/results/Landscape.md), a [wet chamber](../benchmarks/results/Wet_Replay.md) with its own water supply and a [dry wind region](../benchmarks/results/Terrain_Air.md) that runs alongside water elsewhere. The [chamber](../benchmarks/results/Space_Replay.md) checks geometry through a save from each client. The [hill spill](../benchmarks/results/Terrain_Water_Replay.md), [twin pools](../benchmarks/results/Twin_Replay.md) and [cascade](../benchmarks/results/Ridge_Replay.md) have independent world checks. An isolated lab or benchmark stays **Pending** even if playable and tested.

The [inventory](Capability_Inventory.md) owns stable behaviour IDs and world checks. The [acceptance register](Implementation_Status.md) owns maturity against the 64 broader criteria. An ID here points to related evidence. A check in one row does not certify the whole criterion. Update the row when the evidence changes.

## Space and matter

| Capability and limits | State | Verified | World | Evidence |
|---|---|:---:|:---:|---|
| Spatial addressing, signed bounds and half-open cells | Ready | ✓ | Live | [SP-01](Capability_Inventory.md#spatial-representation-and-discovery) · [F-03](Implementation_Status.md#foundation) · [checks](../tests/foundation.cpp) |
| Checked signed and directed cell conversions | Ready | ✓ | Replay | [SP-10](Capability_Inventory.md#spatial-representation-and-discovery) · [measurements](../benchmarks/results/SX_Address.md) · [checks](../tests/sx_address.cpp) |
| On-demand water and wind evidence (headless) | Trial | ✓ | Replay | [SP-11](Capability_Inventory.md#spatial-representation-and-discovery) · [limits](../benchmarks/results/SX1.md#when-to-rebuild) · [checks](../tests/sx_evidence.cpp) |
| Edited stove ray packets in a saved survey (headless) | Trial | ✓ | Replay | [SP-12](Capability_Inventory.md#spatial-representation-and-discovery) · [checks](../tests/stove_replay.cpp) |
| Bit-parallel coverage | Trial | ✓ | Replay | [SP-13](Capability_Inventory.md#spatial-representation-and-discovery) · [checks](../benchmarks/surface_masks.cpp) · [masks](../benchmarks/results/SX_Bits.md) |
| Reuse placement pages while moving cargo (headless) | Ready | ✓ | Replay | [SP-04](Capability_Inventory.md#spatial-representation-and-discovery) · [checks](../tests/supply_replay.cpp) |
| Regional visibility and cargo bounds (headless) | Ready | ✓ | Replay | [SP-07 and SP-08](Capability_Inventory.md#spatial-representation-and-discovery) · [checks](../tests/discovery_replay.cpp) |
| Compare signed edit indexes on saved terrain (headless) | Trial | ✓ | Replay | [SP-09](Capability_Inventory.md#spatial-representation-and-discovery) · [checks](../tests/address_replay.cpp) |
| Summarize and retire sparse heat inside a survey block (headless) | Ready | ✓ | Replay | [SP-06](Capability_Inventory.md#spatial-representation-and-discovery) · [checks](../tests/core_replay.cpp) |
| Reuse exact metre cells for survey picks | Ready | ✓ | Live | [SP-14](Capability_Inventory.md#spatial-representation-and-discovery) · [paired probes](../benchmarks/results/SX1.md#survey-picking) · [checks](../tests/sx_pick.cpp) |
| Nested rigid frames and retained placement pages | Ready | ✓ | Replay | [SP-02](Capability_Inventory.md#spatial-representation-and-discovery) · [S-01](Implementation_Status.md#subsystems) · [checks](../tests/domains.cpp) |
| Localized changes and journal retirement | Ready | ✓ | Replay | [SP-03](Capability_Inventory.md#spatial-representation-and-discovery) · [F-34](Implementation_Status.md#foundation) · [checks](../tests/changes.cpp) |
| Granite core and exact material refinement (headless) | Ready | ✓ | Replay | [SP-05](Capability_Inventory.md#spatial-representation-and-discovery) · [S-03](Implementation_Status.md#subsystems) · [checks](../tests/regions.cpp) |
| Nearest hits on boxes, aligned cells and triangles | Ready | ✓ | Replay | [GEO-01](Capability_Inventory.md#geometry-and-editable-assets) · [F-15](Implementation_Status.md#foundation) · [checks](../tests/foundation.cpp) |
| Pocket shutter area and ventilation (headless) | Ready | ✓ | Replay | [GEO-02](Capability_Inventory.md#geometry-and-editable-assets) · [checks](../tests/aperture_replay.cpp) |
| Screened puff visibility (headless) | Ready | ✓ | Replay | [GEO-03](Capability_Inventory.md#geometry-and-editable-assets) · [checks](../tests/aperture_replay.cpp) |
| Opening and resealing a rock pocket (headless) | Ready | ✓ | Replay | [GEO-04](Capability_Inventory.md#geometry-and-editable-assets) · [checks](../tests/aperture_replay.cpp) |
| Carried grid endpoints on two poses (headless) | Ready | ✓ | Replay | [GEO-05](Capability_Inventory.md#geometry-and-editable-assets) · [checks](../tests/vertex_replay.cpp) |
| Sliding door in a vacated cabin wall (headless) | Trial | ✓ | Replay | [GEO-09](Capability_Inventory.md#geometry-and-editable-assets) · [checks](../tests/cabin_transfer.cpp) |
| Shaped assets and editable shared instances | Trial | ✓ | Replay | [GEO-08](Capability_Inventory.md#geometry-and-editable-assets) · [F-21](Implementation_Status.md#foundation) · [checks](../tests/yard.cpp) |
| Sculpted partial cells and cut surfaces | Trial | ✓ | Replay | [GEO-11](Capability_Inventory.md#geometry-and-editable-assets) · [checks](../tests/shaped_cut.cpp) · [plates](../benchmarks/results/Sculpting.md) |
| Survey outcrop replay and lab cuts on an arch and trunk, curved carving on nine shared oaks in the yard | Trial | ✓ | Replay | [GEO-12](Capability_Inventory.md#geometry-and-editable-assets) · [G2](../tests/sculpt_arch.cpp) · [checks](../tests/sculpt_oak.cpp) · [views](../benchmarks/results/Sculpting_G3.md) · [storage](../benchmarks/results/Oak_Allocation.md) |
| Reheated copper return to a survey socket | Trial | ✓ | Replay | [MAT-09](Capability_Inventory.md#material-ownership-and-construction) · [checks](../tests/receipt_replay.cpp) |
| Rain shelter construction from finite cabin stock | Trial | ✓ | Replay | [MAT-05](Capability_Inventory.md#material-ownership-and-construction) · [checks](../tests/workshop_replay.cpp) |
| Timber exchange and burn restart | Trial | ✓ | Replay | [MAT-06](Capability_Inventory.md#material-ownership-and-construction) · [checks](../tests/workshop_replay.cpp) |
| Outdoor rack and exposed wall flux | Trial | ✓ | Replay | [MAT-07](Capability_Inventory.md#material-ownership-and-construction) · [checks](../tests/workshop_replay.cpp) |
| Mixed timber and iron inertia across a cut | Ready | ✓ | Replay | [MAT-08](Capability_Inventory.md#material-ownership-and-construction) · [checks](../tests/weigh_replay.cpp) |
| Oak shavings in single-use custody | Trial | ✓ | Replay | [MAT-10](Capability_Inventory.md#material-ownership-and-construction) · [checks](../tests/receipt_replay.cpp) |
| Seeded relief in signed 1 m cells | Ready | ✓ | Live | [LAND-01](Capability_Inventory.md#terrain-and-geology) · [F-10](Implementation_Status.md#foundation) · [checks](../tests/geology.cpp) |
| Formations, ore and connected cave fixture | Trial | ✓ | Live | [LAND-02](Capability_Inventory.md#terrain-and-geology) · [F-18](Implementation_Status.md#foundation) · [checks](../tests/geology.cpp) |
| Persistent excavation of intact cubic metres | Trial | ✓ | Live | [LAND-03](Capability_Inventory.md#terrain-and-geology) · [F-31](Implementation_Status.md#foundation) · [checks](../tests/geology.cpp) |
| Terrain paging, sections and stock replay in both games | Trial | ✓ | Live | [LAND-04](Capability_Inventory.md#terrain-and-geology) · [S-24](Implementation_Status.md#subsystems) · [checks](../tests/terrain_view.cpp) |
| Shaped dry gorge with overlapping paths and recoverable cuts | Trial | ✓ | Live | [LAND-05](Capability_Inventory.md#terrain-and-geology) · [F-18](Implementation_Status.md#foundation) · [checks](../tests/strata.cpp) · [play](../benchmarks/results/Gorge.md) |
| Stacked passages and one reversible shared wall across independently edited regions | Trial | ✓ | Live | [LAND-06](Capability_Inventory.md#terrain-and-geology) · [F-18](Implementation_Status.md#foundation) · [checks](../tests/passage.cpp) · [play](../benchmarks/results/Red_Basin.md) |
| Player-shaped upper opening, dry hollow and paired chart retirement | Trial | ✓ | Live | [LAND-07](Capability_Inventory.md#terrain-and-geology) · [F-18](Implementation_Status.md#foundation) · [checks](../tests/opening.cpp) · [play](../benchmarks/results/Seam.md) |
| Inclined layers and paired floor edits on a saved ridge (headless) | Trial | ✓ | Replay | [LAND-08](Capability_Inventory.md#terrain-and-geology) · [F-18](Implementation_Status.md#foundation) · [checks](../tests/inclined.cpp) · [play](../benchmarks/results/Geography.md) |
| Locally aligned mesa fractures, edits and earlier save recipes | Trial | ✓ | Live | [LAND-09](Capability_Inventory.md#terrain-and-geology) · [F-18](Implementation_Status.md#foundation) · [checks](../tests/stations.cpp) · [play](../benchmarks/results/Fit.md) |
| Intersecting slopes and cuts on a saved ridge (headless) | Trial | ✓ | Replay | [LAND-10](Capability_Inventory.md#terrain-and-geology) · [F-18](Implementation_Status.md#foundation) · [checks](../tests/folds.cpp) · [play](../benchmarks/results/Joint.md) |
| Red Basin tower foot alongside cave and fitted ridges | Trial | ✓ | Live | [LAND-11](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/basin_quality.cpp) · [comparison](../benchmarks/results/Tower.md) |
| Bent corner profile on a saved ridge (headless) | Trial | ✓ | Replay | [LAND-12](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/geography.cpp) · [vertical cells](../benchmarks/results/Stack_Fit.md) |
| Persistent outcrop carving from 500 to 7.8125 mm | Trial | ✓ | Live | [LAND-13](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/chisel.cpp) · [play](../benchmarks/results/Chisel.md) |
| Overlapping cuts, condensed voids and stroke receipts | Trial | ✓ | Live | [LAND-14](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/union_cuts.cpp) · [survey](../benchmarks/results/Union.md) · [scale](../benchmarks/results/Union_CPU.md) |
| Wedge and box through a shared incline | Trial | ✓ | Live | [LAND-15](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/wedge_cuts.cpp) · [orders](../benchmarks/results/Wedge_CPU.md) · [motion, sections and rays](../benchmarks/results/Wedge.md) |
| Chamber, free space and geometric spill after edits | Trial | ✓ | Live | [LAND-16](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/space_read.cpp) · [cost](../benchmarks/results/Space_CPU.md) · [play](../benchmarks/results/Space.md) · [replay](../benchmarks/results/Space_Replay.md) |
| Six eastern landscapes, shared slopes, grading and recovery | Trial | ✓ | Live | [LAND-17](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/landscape.cpp) · [results](../benchmarks/results/Landscape.md) · [replay](../benchmarks/results/Eastern_Replay.md) |
| Three more districts, station retention and older recipes | Trial | ✓ | Live | [LAND-18](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/landscape.cpp) · [results](../benchmarks/results/Regional_CPU.md) · [replay](../benchmarks/results/Fork_Replay.md) |
| Western geology and the 16-territory plan | Trial | ✓ | Live | [LAND-19](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/territories.cpp) · [results](../benchmarks/results/Territories_CPU.md) · [replay](../benchmarks/results/World_Replay.md) |
| Limestone arches, gallery and skylight | Trial | ✓ | Live | [LAND-20](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/world_replay.cpp) · [replay](../benchmarks/results/World_Replay.md) |
| Eastern river bends, dry volcanics, glacial valleys and exposed coast | Trial | ✓ | Live | [LAND-23](Capability_Inventory.md#terrain-and-geology) · [checks](../tests/landforms.cpp) · [tour](../benchmarks/results/WQ7_Landforms.md) |
| Skylight Hall pressure, tracer and shutters | Trial | ✓ | Live | [AIR-21](Capability_Inventory.md#atmospheric-representations-and-transport) · [checks](../tests/gallery_replay.cpp) |
| Organic relief and habitat atlas | Trial | ✓ | Live | [LAND-21](Capability_Inventory.md#terrain-and-geology) · [three seeds](../benchmarks/results/Watershed.md) · [checks](../tests/habitat_replay.cpp) |
| Crown Massif and major biome comparison | Trial | ✓ | Live | [LAND-22](Capability_Inventory.md#terrain-and-geology) · [results](../benchmarks/results/Regions.md) · [checks](../tests/habitat_replay.cpp) |
| Material ownership, cuts and fragment identity | Ready | ✓ | Replay | [MAT-02](Capability_Inventory.md#material-ownership-and-construction) · [F-32](Implementation_Status.md#foundation) · [checks](../benchmarks/results/Moving_Material.md) |
| Hot seam excavation (headless) | Ready | ✓ | Replay | [MAT-01](Capability_Inventory.md#material-ownership-and-construction) · [checks](../tests/hot_seam.cpp) |
| Rejected stale and over-budget cuts (headless) | Ready | ✓ | Replay | [MAT-03](Capability_Inventory.md#material-ownership-and-construction) · [checks](../tests/hot_seam.cpp) |
| Retained survey material snapshots (headless) | Ready | ✓ | Replay | [MAT-04](Capability_Inventory.md#material-ownership-and-construction) · [checks](../tests/hot_seam.cpp) |
| Construction with removable panels and finite stock | Trial | ✓ | Replay | [GEO-10](Capability_Inventory.md#geometry-and-editable-assets) · [S-01](Implementation_Status.md#subsystems) · [checks](../tests/cabin_transfer.cpp) |
| General load-bearing failure and structural collapse | Planned | — | Pending | [Plan](todo/Consolidation_and_Integration_Plan.md#integration-order) |

## Environment

| Capability and limits | State | Verified | World | Evidence |
|---|---|:---:|:---:|---|
| Independent thermal regions, exchange and latent heat | Ready | ✓ | Pending | [HEAT-08](Capability_Inventory.md#thermal-exchange-and-phase) · [F-06](Implementation_Status.md#foundation) · [checks](../tests/thermal.cpp) |
| Finite combustion, air supply and soot transport | Trial | ✓ | Pending | [AIR-16](Capability_Inventory.md#atmospheric-representations-and-transport) · [S-19](Implementation_Status.md#subsystems) · [checks](../tests/combustion_air.cpp) |
| Airflow through placed openings in bounded air fields | Trial | ✓ | Pending | [AIR-01](Capability_Inventory.md#atmospheric-representations-and-transport) · [S-19](Implementation_Status.md#subsystems) · [checks](../tests/air_field.cpp) |
| Wind through a gully and excavated cave roof | Trial | ✓ | Live | [AIR-20](Capability_Inventory.md#atmospheric-representations-and-transport) · [checks](../benchmarks/results/Terrain_Integration.md) · [results](../benchmarks/results/Terrain_Air.md) |
| Rain collection and wind shelter in the clearing | Trial | ✓ | Pending | [WATER-01](Capability_Inventory.md#water-inventory-phases-and-transport) · [S-11](Implementation_Status.md#subsystems) · [checks](../tests/clearing.cpp) |
| Regional weather, snow and ice inventories | Planned | — | Pending | [Plan](todo/Consolidation_and_Integration_Plan.md#integration-order) |
| Water storage, level and connected basins | Ready | ✓ | Pending | [WATER-06](Capability_Inventory.md#water-inventory-phases-and-transport) · [S-07](Implementation_Status.md#subsystems) · [checks](../tests/basin.cpp) |
| Channel current, momentum and a finite terminal pool | Trial | ✓ | Pending | [WATER-15](Capability_Inventory.md#water-inventory-phases-and-transport) · [S-10](Implementation_Status.md#subsystems) · [checks](../tests/basin_channel.cpp) |
| Wind waves and depth-dependent circulation | Planned | — | Pending | [Plan](todo/Consolidation_and_Integration_Plan.md#integration-order) |
| Excavated terrain, finite release and bypass | Trial | ✓ | Live | [WATER-11](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/terrain_water.cpp) |
| Waterfalls with accountable arrivals | Trial | ✓ | Live | [WATER-12](Capability_Inventory.md#water-inventory-phases-and-transport) · [S-08](Implementation_Status.md#subsystems) · [checks](../tests/natural_water.cpp) |
| Wet restart under different camera schedules | Trial | ✓ | Live | [WATER-17](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../benchmarks/results/Terrain_Water_Replay.md) |
| Reversible flow through an excavated divide and a second opening | Trial | ✓ | Live | [WATER-18](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../benchmarks/results/Twin_Replay.md) |
| Ordered and reverse hydraulic region reloads during a fall | Trial | ✓ | Pending | [WATER-19](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/twin_pools.cpp) |
| Finite exchange through a V-shaped notch | Trial | ✓ | Pending | [WATER-20](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/cap_water.cpp) · [results](../benchmarks/results/Cap_Water.md) |
| Three terraces, falling current, backwater, natural overflow and diversion | Trial | ✓ | Live | [WATER-21](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../benchmarks/results/Ridge_Replay.md) · [results](../benchmarks/results/Ridge.md) |
| Reachable water, wedge and rectangular openings, reverse flow and wet repairs | Trial | ✓ | Live | [WATER-23](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/wet_replay.cpp) · [results](../benchmarks/results/Wet.md) |
| Generated tarns, pass excavation, backwater and isolation | Trial | ✓ | Live | [WATER-24](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/lakes.cpp) · [results](../benchmarks/results/Lakes_CPU.md) · [replay](../benchmarks/results/Eastern_Replay.md) |
| Sloping wash, finite pulse, closure and diversion | Trial | ✓ | Live | [WATER-25](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/dry_fork.cpp) · [results](../benchmarks/results/Fork_CPU.md) · [replay](../benchmarks/results/Fork_Replay.md) |
| Side channel, backwater and editable spill crest | Trial | ✓ | Live | [WATER-26](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/delta.cpp) · [results](../benchmarks/results/Delta_CPU.md) · [replay](../benchmarks/results/Delta_Replay.md) |
| Discovered passes and finite spring diversion | Trial | ✓ | Live | [WATER-27](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/watershed.cpp) · [replay](../benchmarks/results/Watershed_Replay.md) |
| Sparse cross-region exchange | Trial | ✓ | Live | [WATER-28](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/watershed.cpp) · [replay](../benchmarks/results/Regions_Replay.md) |
| Crown spring, editable saddle and regional sheet recovery | Trial | ✓ | Live | [WATER-29](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/crown_replay.cpp) |
| Limestone notch, partial stock and two-way water exchange in an isolated frame | Trial | ✓ | Pending | [WATER-22](Capability_Inventory.md#water-inventory-phases-and-transport) · [checks](../tests/rock_site.cpp) · [results](../benchmarks/results/Rock_Site.md) |
| Guided vertical flotation and overflow | Ready | ✓ | Pending | [WATER-14](Capability_Inventory.md#water-inventory-phases-and-transport) · [S-02](Implementation_Status.md#subsystems) · [checks](../tests/buoyancy.cpp) |
| Guided timber turning and restricting a current | Trial | ✓ | Pending | [WATER-16](Capability_Inventory.md#water-inventory-phases-and-transport) · [S-10](Implementation_Status.md#subsystems) · [checks](../tests/drift_log.cpp) |
| Free rotation and two-way displacement in a river | Planned | — | Pending | [S-12](Implementation_Status.md#subsystems) |
| Ecology, soil moisture and climate-driven biomes | Planned | — | Pending | [S-25](Implementation_Status.md#subsystems) |

## Physics and engineering

| Capability and limits | State | Verified | World | Evidence |
|---|---|:---:|:---:|---|
| Rigid free motion, plane and pair response | Ready | ✓ | Pending | [RIG-03](Capability_Inventory.md#rigid-motion-support-and-contact) · [F-02](Implementation_Status.md#foundation) · [checks](../tests/rigid_body.cpp) |
| Swept spheres and finite support contact | Trial | ✓ | Pending | [RIG-08](Capability_Inventory.md#rigid-motion-support-and-contact) · [F-16](Implementation_Status.md#foundation) · [checks](../tests/finite.cpp) |
| Localized wake through supporting neighbours | Trial | ✓ | Pending | [RIG-07](Capability_Inventory.md#rigid-motion-support-and-contact) · [F-29](Implementation_Status.md#foundation) · [checks](../tests/local_support.cpp) |
| Moving material, yaw and cuts in flight | Trial | ✓ | Pending | [RIG-10](Capability_Inventory.md#rigid-motion-support-and-contact) · [S-01](Implementation_Status.md#subsystems) · [checks](../tests/moving_material.cpp) |
| Arbitrary rotating solid collision and tipping | Planned | — | Pending | [Plan](todo/Consolidation_and_Integration_Plan.md#integration-order) |
| Shaft, tooth and perpendicular peg transmission | Trial | — | Pending | [DRIVE-07](Capability_Inventory.md#transmission-and-mechanical-power) · [F-02](Implementation_Status.md#foundation) |
| Windmill, load and retained motion | Trial | — | Pending | [DRIVE-13](Capability_Inventory.md#transmission-and-mechanical-power) · [F-27](Implementation_Status.md#foundation) |
| Hydraulic gate, wheel and governor feedback | Trial | ✓ | Pending | [HYD-06](Capability_Inventory.md#hydraulic-machinery) · [S-10](Implementation_Status.md#subsystems) · [checks](../benchmarks/results/Governor.md) |
| Flexible connections, cloth and granular solids | Deferred | — | Pending | [Plan](todo/Consolidation_and_Integration_Plan.md#integration-order) |
| Physical clock with 10× and 24× calendar profiles | Ready | ✓ | Replay | [TIME-01](Capability_Inventory.md#physical-and-calendar-time) · [F-25](Implementation_Status.md#foundation) · [checks](../tests/calendar.cpp) |
| Pendulum dynamics | Trial | ✓ | Replay | [TIME-02](Capability_Inventory.md#physical-and-calendar-time) · [F-02](Implementation_Status.md#foundation) · [checks](../tests/calendar.cpp) |
| Escapement, working clock tower and grandfather clock | Planned | — | Pending | [Plan](todo/Consolidation_and_Integration_Plan.md#integration-order) |

## Runtime and games

| Capability and limits | State | Verified | World | Evidence |
|---|---|:---:|:---:|---|
| Area of Simulation under a known edit schedule | Trial | ✓ | Pending | [RUN-08](Capability_Inventory.md#publication-replay-and-measurement) · [F-29](Implementation_Status.md#foundation) · [checks](../benchmarks/results/Activity.md) |
| Uninterrupted and reloaded hot ore joins | Ready | ✓ | Replay | [RUN-01](Capability_Inventory.md#publication-replay-and-measurement) · [checks](../tests/hot_seam.cpp) |
| Waterfall save interruptions | Ready | ✓ | Replay | [RUN-02](Capability_Inventory.md#publication-replay-and-measurement) · [checks](../tests/survey_commit.cpp) |
| Change-driven wake and physical time for supported beams | Trial | ✓ | Pending | [RUN-09](Capability_Inventory.md#publication-replay-and-measurement) · [F-29](Implementation_Status.md#foundation) · [checks](../tests/activation.cpp) |
| Independent atmospheric cadence and fidelity | Trial | — | Pending | [STEP-11](Capability_Inventory.md#atmospheric-scheduling-and-workload-controls) · [F-27](Implementation_Status.md#foundation) |
| Residency and eviction of private asset edits | Trial | ✓ | Replay | [VIEW-05](Capability_Inventory.md#rendering-and-visual-comparison) · [F-21](Implementation_Status.md#foundation) · [checks](../tests/yard.cpp) |
| Surface extraction for Vulkan asset views | Trial | ✓ | Replay | [VIEW-04](Capability_Inventory.md#rendering-and-visual-comparison) · [F-20](Implementation_Status.md#foundation) · [checks](../tests/meshing.cpp) |
| Named stove surface hits in anchored assets | Trial | ✓ | Replay | [GEO-06](Capability_Inventory.md#geometry-and-editable-assets) · [checks](../tests/stove_surface.cpp) |
| Patched and rebuilt flue edge coverage | Trial | ✓ | Replay | [GEO-07](Capability_Inventory.md#geometry-and-editable-assets) · [checks](../tests/stove_surface.cpp) |
| Compact raster inputs and nested terrain residency | Trial | — | Pending | [VIEW-11](Capability_Inventory.md#rendering-and-visual-comparison) · [VIEW-12](Capability_Inventory.md#rendering-and-visual-comparison) · [comparisons](../benchmarks/results/Renderer_Comparison.md) |
| Terrain shelter, cave reconstruction and antialiased skylines | Trial | — | Live | [VIEW-13](Capability_Inventory.md#rendering-and-visual-comparison) · [views](../benchmarks/results/Terrain_Light.md) |
| Stationary light and local cell occlusion | Trial | — | Live | [VIEW-14](Capability_Inventory.md#rendering-and-visual-comparison) · [views](../benchmarks/results/Terrain_Integration.md) |
| Presentation mode, application cap and measured physical time | Trial | ✓ | Live | [VIEW-15](Capability_Inventory.md#rendering-and-visual-comparison) · [checks](../tests/pacing.cpp) · [results](../benchmarks/results/Terrain_Pacing.md) |
| Local cave occupancy and occluded sky samples | Trial | ✓ | Live | [VIEW-16](Capability_Inventory.md#rendering-and-visual-comparison) · [checks](../tests/terrain_corners.cpp) · [results](../benchmarks/results/Caves.md) |
| Retained sky opening above a western chamber | Trial | ✓ | Live | [VIEW-17](Capability_Inventory.md#rendering-and-visual-comparison) · [checks](../tests/terrain_corners.cpp) · [results](../benchmarks/results/World.md) |
| Temperature and habitat dependent stands with shaped boundary cells | Trial | ✓ | Live | [VIEW-18](Capability_Inventory.md#rendering-and-visual-comparison) · [checks](../benchmarks/forest_compare.cpp) · [pairs](../benchmarks/results/wq7/README.md) |
| Fixed Vulkan survey frame through resize and restore | Trial | ✓ | Live | [VIEW-02](Capability_Inventory.md#rendering-and-visual-comparison) · [checks](../tests/SurveyResize.ps1) |
| Direct lights, regional selection and shadows | Trial | — | Pending | [VIEW-07](Capability_Inventory.md#rendering-and-visual-comparison) · [S-20](Implementation_Status.md#subsystems) |
| Listener wind, fire, boiling and liquid impact audio | Trial | — | Pending | [SND-02](Capability_Inventory.md#sound-as-observation) · [S-20](Implementation_Status.md#subsystems) |
| Pending cut, falling water and recipe rejection | Ready | ✓ | Replay | [RUN-03](Capability_Inventory.md#publication-replay-and-measurement) · [checks](../tests/survey_commit.cpp) |
| Streaming a persistent multi-system world | Planned | — | Pending | [S-24](Implementation_Status.md#subsystems) |
| In-process observer sharing and recovery of replaceable state | Trial | ✓ | Pending | [C3](../benchmarks/results/Observation.md) · [checks](../tests/observation.cpp) · [trace](../benchmarks/results/2026-12-28-observation.csv) |
| Networking, live subscriptions and transport recovery | Deferred | — | Pending | [Plan](todo/Consolidation_and_Integration_Plan.md#integration-order) |
| Client surveys with passive probes in either order | Trial | ✓ | Replay | [RUN-04](Capability_Inventory.md#publication-replay-and-measurement) · [checks](../tests/survey_commit.cpp) |
| Performance controls for sparse and clustered activity | Trial | — | Pending | [RUN-07](Capability_Inventory.md#publication-replay-and-measurement) · [F-37](Implementation_Status.md#foundation) |
| Full combined world workload and optimization | Planned | — | Pending | [F-37](Implementation_Status.md#foundation) |
