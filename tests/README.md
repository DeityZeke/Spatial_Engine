# Acceptance tests

## G1i household

Use a separate Release build with Maker and the graphical client. Run desktop replays serially. The [private catalogue test](WorkshopLibrary.ps1) uses a disposable package under the build and copies the handle to distinct filenames. It checks registration, idle residency, high-index placement, serialization, sharing, release and rejection of a missing binding. Override `-Count` for smaller trials above the installed count.

```powershell
$items='linen,cushion,sack,hamper,cot,chest,hutch,chisel'
.\tests\MakerDesktop.ps1 -Build $b -Design $items -Destination "$b/house-drafts" -CheckExamples
& "$b/voxel_preview_tests.exe" --house "$b/house-drafts"
ctest --test-dir $b -R '^(household|material_scene|shared_history|organic|stones)$' --output-on-failure
.\tests\WorkshopLibrary.ps1 -Build $b -Count 10000
.\tests\RiverMills.ps1 -Build $b -Mode Studio -Objects -House
.\tests\RiverMills.ps1 -Build $b -Mode Studio -Objects -House -Profile
```

[Household checks](house.inl) compare occupied volume with a single vertical layer over a known footprint and probe both sides of shared faces. [Material checks](material_scene.cpp) exercise fabric claims and check the eight placements against structural parts. [Studio](HouseStudio.ps1) covers isolation, free flight, return, editable import and ROOM1 reconstruction. [Report](../benchmarks/results/g1i/README.md)

## G1h stones

Use a separate Release build with the client and voxel_object. Run graphical replays one at a time. The Maker replay writes a new set of drafts. Preserve reviewed originals.

```powershell
$designs='crag,basalt,mossrock,redbed,flagstone,obsidian,marble,quartz,mudrock,ironore,pail,pickaxe'
.\tests\MakerDesktop.ps1 -Build $b -Design $designs -Destination "$b/stone-drafts"
& "$b/voxel_preview_tests.exe" --stones "$b/stone-drafts"
ctest --test-dir $b -R '^(stones|material_scene|shared_history)$' --output-on-failure
.\tests\WorkshopLibrary.ps1 -Build $b
.\tests\RiverMills.ps1 -Build $b -Mode Studio -Objects -Stones
.\tests\RiverMills.ps1 -Build $b -Mode Studio -Objects -Stones -Profile
```

[Stone controls](stones.inl) check six families at paired parameter extremes, occupied volumes, face connectivity, finish separation, replay, rejected edits and a regenerated granite against saved cells. [History](shared_history.cpp) includes the 440-byte MAT1 record from a pre-G1h embedded workshop run, starting 36 bytes into its v6 save. [Studio](StoneStudio.ps1) exercises the six displays, all individual pieces and sizes, F7/F8, flight and return. [Results](../benchmarks/results/g1h/README.md)

## Garden camera

Run `.\tests\RiverMills.ps1 -Build $build -Mode Studio -Objects -Camera` with the desktop available. [Replay](GardenCamera.ps1) checks the initial stand, controls panel, mouse drag, wheel, flight, framing, three selections and return to editing. It compares captured pixels for pose retention and Home recovery and checks that the saved garden bytes survive navigation unchanged.

## G1g replay

Use an independent Release build with the optional Maker and installed objects. Run the desktop scripts serially. The last two runs each print a distinct evidence directory. Supply the first run's studio subdirectory for coverage.

```powershell
ctest --test-dir $build -R '^(branch|botanical|orchard|material_scene)$' --output-on-failure
.\tests\MakerDesktop.ps1 -Build $build -Design dish
.\tests\RiverMills.ps1 -Build $build -Mode Studio -Objects -Crown
.\tests\CrownCoverage.ps1 -Directory "$review/studio"
.\tests\RiverMills.ps1 -Build $build -Mode Studio -Objects -Crown -Profile
```

[CrownStudio](CrownStudio.ps1) starts from S, inspects the fork, records three rotations and tests all seven dials, F7/F8 and a supported serving dish. The profile pass repeats matched stand orbits and samples three separate close views. [Results and limitations](../benchmarks/results/g1g/README.md) include the colour threshold and filtering. Retain the G1f recall check below.

## G1f replay

Run a Release build with the optional voxel_object target. Use ctest with the branch, limb_sections, botanical, orchard, vessels and material_scene tests. [Results](../benchmarks/results/g1f/README.md) include the full run. For the following desktop exercises, use a fresh test build directory and run one at a time. Example paths assume PowerShell at the repository root.

```powershell
.\tests\MakerDesktop.ps1 -Build build-f -Design 'bottle,shelf,tack,lobed' -CheckExamples
.\tests\RiverMills.ps1 -Build build-f -Objects -Mode Studio -Branch
.\tests\RiverMills.ps1 -Build build-f -Objects -Mode Studio -Branch -Recall
.\tests\RiverMills.ps1 -Build build-f -Objects -Mode Studio -Branch -Profile
```

[BranchStudio](BranchStudio.ps1) builds from P, saves the revised layout, switches to attached trees, reopens a changed branch and captures all four modes. Recall opens S and checks both installed plans. Profile repeats the same timed orbit and restores the stand camera after clearing. Filter compute samples to positive GPU timestamps with scene_reused equal to zero.

## G1e replay

Use a Release test build with the Maker and interactive Windows desktop. Keep graphical exercises serial. Use the same build directory throughout. Run [MakerDesktop.ps1](MakerDesktop.ps1) with `-Design 'lobed,serrate,quill,cupped,rush,porcelain,pinched,bench,cultivator' -CheckExamples` and a fresh destination. The [input driver](OrchardMaker.ps1) edits the actual models. Run [RiverMills.ps1](RiverMills.ps1) with `-Mode Studio -Objects -Orchard -Profile` to reconstruct both installed plans. Add `-Recall` for the shorter packaged comparison and repeat the framing from the porch and stand. [Studio actions](OrchardStudio.ps1) use both save modes. Run `ctest -R "vessels|orchard|botanical|material_scene"` in the build for the headless controls. [G1e evidence](../benchmarks/results/g1e/README.md).

## G1d replay

Use [MakerDesktop.ps1](MakerDesktop.ps1) with `-Design 'chair,crate,mallet,caddy,shale,spire,cobble' -CheckExamples`. Then run [RiverMills.ps1](RiverMills.ps1) with `-Objects -Mode Studio -Garden -Profile`. The [driver](GardenStudio.ps1) checks saved furniture and recipes against both packaged files. Run `ctest -R "botanical|joinery"` from a test build for the headless controls. [Evidence](../benchmarks/results/g1d/README.md).

## G1c replay

Use a built Release package with the optional Maker. Run `ctest --test-dir build-unified -R "organic|shaping|material_scene"` where those tests were built. Run the [Maker desktop driver](MakerDesktop.ps1) with `-Design turned,urn,wax,slate,granite,pebble,shoot,sprig,corolla,daisy,aster,meadow,grain -CheckExamples`. Keep the listed order for component dependencies. In a separate run use `RiverMills.ps1 -Mode Studio -Objects -Room -Profile` for the [porch sequence](RoomStudy.ps1). Use **-Entry** instead of **-Room -Profile** for the stairs. Supply **-Build** for another build directory. Keep graphical exercises serial. [G1c report](../benchmarks/results/g1c/README.md) explains the physical boundaries and captured measurements.

[G1b checks and reproduction](../benchmarks/results/g1b/README.md) cover successive clips, selective side finish, [graphical assembly](ShapeMaker.ps1) and the Studio B layouts. Run `voxel_preview_tests --shaping objects` and `voxel_preview_tests --finish-profile objects` inside the test build for correctness and timings. The latter emits timings on stdout and geometry sizes on stderr.

Run [Build.ps1](../Build.ps1) then `ctest --test-dir build-unified --output-on-failure` for the unified Release build. Replace the older build name in historical commands when using the new tree. [Source boundaries](boundaries.cmake), [prepared models](forest_pack.cpp), [pre-C3 saves](shared_history.cpp), [station authority](shared_stations.cpp), [bounded replay](replay_station.cpp), [geometry](geometry_sites.cpp), [land](land_sites.cpp), [air and drive](air_drive_sites.cpp) and [stereo output](station_sound.cpp) complement the original controls. On an interactive Windows desktop run [Menu.ps1](Menu.ps1), then [Multiplayer.ps1](Multiplayer.ps1) with and without -Listen. Use the [report](../docs/Consolidation_Report.md) for tested commands, test counts and gaps.

[P1 sessions](../benchmarks/results/P1_Sessions.md) use [causal_schedule](causal_schedule.cpp), [peer_transport](peer_transport.cpp), [world_image](world_image.cpp) and [shared_session](shared_session.cpp). The last test starts a real ephemeral loopback listener and reconnects around a live world. P1i adds [record_delta](record_delta.cpp) and travel with omitted water and leaves. P1j exercises socket wakeups, coalescing and shutdown. Run all five with `ctest --test-dir build -R "^(causal_schedule|record_delta|peer_transport|world_image|shared_session)$" --output-on-failure`.

## Riverlands

[WQ11](../benchmarks/results/Physical_Vegetation.md) compares [timber contacts](timber_contact.cpp) against a brute-force candidate list and a terrain-only control, checks both support orders, recuts and restart from rest. [Leaf fall](leaf_fall.cpp) counts source cells separately for eight species, reverses the wind, replays flight and ground, lowers a litter support, rejects malformed ownership records and covers a save over 1 MiB. [Litter projection](litter_view.cpp) checks screen bins, bounded output and retirement. The [shader audit](../benchmarks/results/Shader_Audit.md) compares two other rendering workloads.

[WQ10](../benchmarks/results/Felling.md) compares **land_skin** with independent barycentric heights and bisected rays, including old low flights, edit restoration and remote east grades. **harvest** checks wood ownership, moving save replay, support loss and recovery. **harvest_view** checks the actual approach, tool, HUD and probe on all eight species. **log_packet** applies partial writes to an independent mirror, including previously empty tiles and removal.

WQ9 [tree edits](harvest.cpp) check all eight species, four approach sides, repeated cuts, regeneration and rejection of invalid saves. [Tool tests](harvest_view.cpp) cover reach, targeting, the one-stem shelter reading and localized publication. [Ground cover](ground_cover.cpp) checks the three compact projections against independent rays. Run `forest_compare --sprays` for the [six spacing variants](../benchmarks/forest_compare.cpp) and a separate integer check of every sampled plane mask. See [WQ9 results](../benchmarks/results/Vegetation.md).

Run `ground_cover_tests` for all 26 plant model decodes, four seeds, both terrain providers, warmed versus fresh pages, excavation, restore and undo. Run `forest_compare --density` for a CSV comparing branch densities to the former crowns. The [habitat study](../benchmarks/results/Habitats.md) describes the six ground cameras and four timed rendering controls in both clients.

For [tree detail](../benchmarks/results/Tree_Relief.md) run `ctest --test-dir build -R '^(forest|forest_silhouettes|stand_replay)$' --output-on-failure`. The silhouette comparison targets the current source and decoded crown envelopes. The forest test also decodes the live microcell payload, checks blade layers and verifies tree bounds. Each desktop client's `--terrain-study` records the tree tour after the atlas checks.

Run `riverlands_tests` to check four regional seeds, channel and lake clearances, marsh, eastern edge, gallery entry, stand publication and reload. Supply paths to previous WQ7 Terrain archives as extra arguments to also check byte-for-byte restoration. See the [field report](../benchmarks/results/Riverlands.md).

## WQ7 world checks

To repeat the [twelve broader trials](../benchmarks/results/WQ7.md#broader-tracker-trials), use the first command below. The second repeats the combined workload with the [saved client pair](../benchmarks/results/WQ7_Replay.md).

```powershell
ctest --test-dir build -R '^(frame|fabric|clock|weather|ecology|swell|float|stream|observer|socket|combined)_replay$' --output-on-failure
.\build\combined_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

Run `ctest --test-dir build --output-on-failure` for the configured suite. Use `-R "replay|seam_window|forest|gallery_air|crown"` for a subset. The [world evidence guide](../benchmarks/results/WQ7.md#additional-world-evidence) lists the independent controls and the limits of each check. Most replay tests generate a fixture with no arguments. Some also accept the [Crown saves](../benchmarks/results/WQ7_Replay.md) from both clients. Keep the [limestone](../benchmarks/results/Limestone_Replay.md) and gallery saves in separate directories.

For example, after copying the two paused Crown saves into `build/wq7final/Terrain` and building the desktop targets, run the following from the repository root.

```powershell
$grid = 'build/wq7final/Terrain/grid.srv'
$mesh = 'build/wq7final/Terrain/mesh.srv'
.\build\gear_replay_tests.exe $grid $mesh
.\build\mill_replay_tests.exe $grid $mesh
.\build\gate_replay_tests.exe $grid $mesh
.\build\cadence_replay_tests.exe $grid $mesh
.\build\renewal_replay_tests.exe --hour $grid $mesh
```

GPU comparisons and interactive studies run separately. See [surface masks](../benchmarks/results/Surface_Masks.md), [raster stripes](../benchmarks/results/Survey_Raster.md), [glow and smoke](../benchmarks/results/Survey_Optics.md) [moving shade](../benchmarks/results/Survey_Light.md), [pacing on two GPUs](../benchmarks/results/Survey_Devices.md) and [settlement](../benchmarks/results/Survey_Settlement.md).

## Post-SX1 regression checks

Run CTest with `-R "^(foundation|watershed|watershed_allocation|sx_ray|sx_pick)$"`. [Decimal mesh panels](foundation.cpp) cover seam hits and real slits. [Watershed recovery](watershed.cpp) covers suspended pages and restore. [Allocation failures](watershed_allocation.cpp) run in an isolated executable with injection restricted to advancement. Packet and pick tests include rounded owner changes, paired digest collisions and failed terrain replacement. [Review measurements](../benchmarks/results/Review_SX1.md) include benchmark-only index limit checks.

## SX1 spatial services

Run CTest with `-R "^sx_"` for [address limits](sx_address.cpp), [material and coverage masks](sx_bits.cpp), [nearest shaped hits](sx_ray.cpp), [evidence lifetime and wet edges](sx_evidence.cpp) and, when Clearing is built, [resident and direct terrain picks](sx_pick.cpp). The [comparison report](../benchmarks/results/SX1.md) separates CPU tests from explicit Vulkan runs and live save replays.

## Regional terrain

[Watershed](watershed.cpp) compares the original bed, tuned profiles and sparse pages with the contiguous reference. [Regional views](region_views.cpp) checks coarse fallback and arch wind reversal. [Replay](watershed_replay.cpp) accepts two default SRVB saves together. [Procedure](../benchmarks/results/Regions_Replay.md).

## Reed Hollow

[watershed](watershed.cpp) checks first spill against a submerged triangle connectivity sweep, local cuts against full recomputation, wet volume inversion, inventory and damaged records. [watershed_replay](watershed_replay.cpp) accepts two optional client files together. See the [save point](../benchmarks/results/Watershed_Replay.md). [territories](territories.cpp) covers both geological recipes.

## Regional terrain and connected water

- [territories](territories.cpp) checks the full plan, regional order, ground and void queries, older sites, the gallery floor and three-seed reproducibility. [Measurements](../benchmarks/results/Territories_CPU.md)
- [delta](delta.cpp) checks shared diversion, wet geometry, downstream pressure, crest changes and inventory. [Hydraulic comparison](../benchmarks/results/Delta_CPU.md)
- [delta_replay](delta_replay.cpp) repeats the [two-client intervention](../benchmarks/results/Delta_Replay.md). Optional paths are two fresh SRV9 saves after **P Space X V F**, six **O** steps and **F5**.
- [world_replay](world_replay.cpp) resumes an underground edit during a moving pulse, with different regional residency. [Records](../benchmarks/results/World_Replay.md) · [terrain_corners](terrain_corners.cpp) checks the packed sky threshold as well as the neighbourhood masks.

For the older SRV8 and SRV7 live controls below launch fresh with `SPATIAL_WQ3_TERRAIN=1` and `SPATIAL_WQ2_TERRAIN=1` respectively.


## Dry Fork and cave views

- [dry_fork](dry_fork.cpp) checks sloping sections, finite inventory, timing, flow controls and restart. [Measured histories](../benchmarks/results/Fork_CPU.md)
- [fork_replay](fork_replay.cpp) accepts two optional SRV8 files saved after **P Space F** and six **O** steps on fresh terrain. It checks continued state while distant, section return, published faces and earlier saves. [Replay](../benchmarks/results/Fork_Replay.md)
- [landscape](landscape.cpp) checks the new districts against the earlier recipe and full evaluation. [Regional measurements](../benchmarks/results/Regional_CPU.md)
- [terrain_corners](terrain_corners.cpp) decodes each sampled bit independently from the metre pages. It checks edits, returns, horizontal seams, vertical shifts, chart exclusions and fresh reconstruction. [CPU and GPU checks](../benchmarks/results/Caves.md)

## Eastern Ranges

[Landscape](landscape.cpp) checks two seeds, material integrals, seams, locality, a descending dry route and population selection. [Lakes](lakes.cpp) compares a four-part space graph, blocked pass and direct triangle integration with the wet owner. [Range replay](range_replay.cpp) checks the projection of each triangle, tour and walking, grades, sections, corruption, repeated retirement, mixed sites and full restart. Run without arguments for CTest or with both [real saves](../benchmarks/results/Eastern_Replay.md) for the paired check. The optional `--profile` reports nine complete terrain cycles.

## Wet chamber

[Reachability](reachable.cpp) checks the lower of two passes, disconnected pockets, oblique shapes and subdivision. [Discharge](space_flow.cpp) checks analytic and integrated flow, fine openings and bounded transfer. [Wet edits](chamber_water.cpp) verify stock, displacement, backwater and rejection. [Survey replay](wet_replay.cpp) checks seven complete snapshots across district retirement, restoration and undo. It optionally accepts the [two real client saves](../benchmarks/results/Wet_Replay.md) as arguments.

## Sloped excavations

[Convex clipping](space_poly.cpp), [routes and apertures](space_graph.cpp), [chart stacks and shared passage](strata_space.cpp) and [excavated chamber](space_read.cpp) run engine-only. [Chisel](chisel.cpp) also tests the chamber camera, pinned cut, protected undo and restart. [World replay](chamber_replay.cpp) also accepts saves from both clients. See [measurements](../benchmarks/results/Space_CPU.md) and [play](../benchmarks/results/Space.md).

[Bed clipping](strata_band.cpp) tests the space between parallel inclines. [Wedge cuts](wedge_cuts.cpp) compare the journal against half-cell masks, analytical intersections and independent vertical samples. [Chisel](chisel.cpp) repeats both interactive orders and tests movement, lantern clearance, inclined ground, save, retirement and V6 compatibility. See the [ray and frame study](../benchmarks/results/Wedge.md#reproduction) and [headless benchmark](../benchmarks/results/Wedge_CPU.md#reproduction).

## Overlapping excavations

[Union checks](union_cuts.cpp) compare stroke receipts and current geometry against a separate Cartesian partition, numerical integration of a slope and an eight-to-one merge. [Survey replay](chisel.cpp) checks the same final projection for two histories, overlap-aware player and lantern exclusion, sections and a restored V5 survey. [Run the Vulkan comparison and headless scale tests](../benchmarks/results/Union.md#reproduction).

## Local terrain excavation

[Cell checks](strata_cell.cpp) integrate known planes, partition parents, exercise clipped profiles and reject unsupported geometry. [Survey checks](chisel.cpp) verify the fixed rim, partial recovery from two beds, failure atomicity, shared faces, occupied return guards, incremental uploads, original surveys and regional restart. [GEO2h measurements](../benchmarks/results/Chisel.md) include the optional Vulkan comparison.

## Intersecting slopes

[Folds](folds.cpp) integrates analytic plane pairs across 64 placements, checks oriented closed surfaces, first hits, hidden extrema, dipping beds, failed cuts and replay. [Geography](geography.cpp) compares the sparse payload with both complete input surfaces at interior probes, then checks local and paired edits against a fresh publication. [Profiles](profiles.cpp) checks corner orientation, native shape equivalences, edge compatibility, volumes and 259,200 independent rays. [GEO2f results](../benchmarks/results/Joint.md)

## Fitted terrain

[Stations](stations.cpp) checks 210 skew triangles under three diagonal policies, oblique and vertical picks, inclined rock, local cuts, malformed patches, pocket connectivity and replay. [Basin quality](basin_quality.cpp) checks six tracks, the outer join and old signatures. [Terrain survey](terrain_view.cpp) exercises three versions with a breached wall and a lip edit through retirement, reload, blocked undo and restoration. [Vulkan comparison and results](../benchmarks/results/Fit.md)

## Geography

`ridge` measures crest shape and checks the local frame against authored planes. `inclined` independently integrates bed and passage volumes. `geography` exercises paired and single-region edits, rejected transactions, replay, earlier snapshots and partial GPU data against complete packing. [Scope and evidence](../benchmarks/results/Geography.md)

## Shaped crossing

[opening](opening.cpp) checks the two bed ledgers against independent interval integration and sweeps 15,210 player settings. It also replays an original district and rejects stale and malformed proposals. [basin_quality](basin_quality.cpp) measures unintended wedges, closed shells, seam crossings, the protected gallery band and two disconnected synthetic pits. [terrain_view](terrain_view.cpp) checks both packed seam rows, a sloped crossing, a dry hollow, retirement and return. [Results and client checks](../benchmarks/results/Seam.md)

## Connected dry regions

Run `ctest --test-dir build -R "^(rock_beds|passage|strata|terrain_view)$" --output-on-failure`. [Beds](rock_beds.cpp) checks clipped volumes against a separate integration and preserves original records. [Passage](passage.cpp) checks native shoulder planes, real voids, sloping cuts, regional stocks, independent admission, retained readers and malformed edits. [Terrain](terrain_view.cpp) walks both paths, checks partial publication against full regeneration and restores into the opening. See [Red Basin](../benchmarks/results/Red_Basin.md).

## Shaped geology and cave travel

Run `ctest --test-dir build -R "^(strata|terrain_view)$" --output-on-failure`. [Strata](strata.cpp) checks a closed shell against inventories, openings, capacity, edits, stale commands and restart failures. [Survey](terrain_view.cpp) walks in and out of the GEO1 cave, enters a cut one-cell passage, checks upper and lower travel at the same coordinates on GEO2, and compares local publication with full regeneration. Includes recovery beside a separate active water site. Only the first test requires no game. [Evidence](../benchmarks/results/Gorge.md)

## Terrain wind, shaped water and presentation

P2 [pacing](pacing.cpp) tests the exact terrain key, interrupted submission and changed markers. [Forest](forest.cpp) checks serial qualification against production brick ordering. [Terrain view](terrain_view.cpp) compares cold admissions and retained slides. The [desktop route](../benchmarks/results/P2_Riverlands.md#repeat-the-test) compares complete frames and measurements separately from CTest.

`ctest --test-dir build -R "^(terrain_view|terrain_air|rock_site|pacing)$" --output-on-failure` runs the targeted checks. The engine-only build omits the client survey test.

- [Survey](terrain_view.cpp) checks camera clearance and midpoint sampling across a three-metre bed change, two waterfall visibility regressions, lamp occupancy and matching air and water histories through restart and observation changes.
- [Dry wind](terrain_air.cpp) checks the same projection on open air, ducts and a real gully, including journal retirement and released storage.
- [Local formation](rock_site.cpp) checks orientation, closure, point queries, wedge stock, energy, water volume from independent intersections, both flow directions and restart.
- [Frame timing](pacing.cpp) checks application budgets, mode parsing and fallback. [Hardware evidence](../benchmarks/results/Terrain_Pacing.md) and [client checks](../benchmarks/results/Terrain_Integration.md) are separate.

## Three terraces and sculpted timber

Run `ctest --test-dir build -C Release -R "^(channel|reach|terrain_view|sculpt_oak|yard)$" --output-on-failure`. [Channel](channel.cpp) checks receding dry fronts in both directions. [Reach](reach.cpp) covers the dry face, arrival delay, dam response, reversal, diversion, sparse residence, failed edits, [rapid refill after recovery](../benchmarks/results/Ridge.md), slow drainage and three 600 s histories. [Survey](terrain_view.cpp) checks the client state. [Oak](sculpt_oak.cpp) also checks [timber and packet ownership](../benchmarks/results/Oak_Stock.md). Repeat [Vulkan water replay](../benchmarks/results/Ridge_Replay.md) and [oak publication](../benchmarks/results/Oak_Allocation.md) separately.


## Sculpted oak

Run `ctest --test-dir build -C Release -R "^(sculpt_oak|sculpt_arch|yard|meshing)$" --output-on-failure`. [Oak](sculpt_oak.cpp) checks compact decoding on four fixtures, a spherical cavity, intersecting cuts, persisted records, isolation and every indexed vertex of the patched surface against a fresh rebuild. [In-game checks](../benchmarks/results/Sculpting_G3.md) cover the two display paths and relaunch.

## I2b and G2

Run `ctest --test-dir build -C Release -R "^(twin_pools|terrain_view|cap_water|sculpt_arch|yard|meshing)$" --output-on-failure`. [Hydraulic regions](twin_pools.cpp) check joint and separate levels, drops, edits and both unload and return orders. [Survey](terrain_view.cpp) and [observed playback](../benchmarks/results/Twin_Replay.md) check the actual clients' commands, saves and camera changes. [Shaped dish](cap_water.cpp) tests a separate capacity and discharge control. [Editable solids](sculpt_arch.cpp) compares analytic and extracted volumes, exact addresses, ray depths and changed pages against a full rebuild. The arch and tree need the clearing library. [Lighting checks](../benchmarks/results/Terrain_Light.md) need Vulkan.

## I2a, G1 and material transitions

Run `ctest --test-dir build -C Release -R "^(terrain_water|terrain_view|sculpt|mutable_stock)$" --output-on-failure`. Engine-only builds omit the survey host check. [Terrain water](terrain_water.cpp) reconciles finite stores, head, falls, changed beds, blocked returns and 900 steps after restart. [Terrain view](terrain_view.cpp) covers SRV1, SRV2, mixed states, failed publication, pause, terrain paging and a changed landing. [Sculpt](sculpt.cpp) checks intersections, volume, edits and spill capacity. [Mutable stock](mutable_stock.cpp) checks detached ownership and localized heating. [Full world replay](../benchmarks/results/Terrain_Water_Replay.md) uses the two Vulkan clients separately.

## Refinement and publication

Run `ctest --test-dir build --output-on-failure -R "^(activation|observation|terrain_boundary|terrain_storage|geology|terrain_view)$"`. Only the last requires clearing.

- [Terrain boundaries](terrain_boundary.cpp) checks cap integrals, scene rays, seams and a generated one-layer basin against settled water, including the route after excavation and replay.
- [Terrain view](terrain_view.cpp) replays partial writes against fresh admission, checks dirty reads and restores the dry route. [Matching captures](../benchmarks/results/Terrain_Views.md) cover both renderer revisions separately.
- [Terrain storage](terrain_storage.cpp) compares packed material, face coverage and immutable excavation receipts. See [scope](../benchmarks/results/Terrain_Storage.md) for limits.
- [Activation](activation.cpp) and [observation](observation.cpp) cover joint wake causes, failed motion, retired evidence, delivery and recovery. [C3](../benchmarks/results/Observation.md) compares every delivered view with a producer scan and replays C2 with different reader counts.

## Activity and terrain

- [activation](activation.cpp) compares advancing all owners with selective wake on support changes, arriving motion, loads and lost history. It checks rollback, held reactions, split physical intervals, calendar changes, dormant and active restart and observer independence with a moving water control. A second fixture removes one real geological support beneath two sleeping blocks, reloads mid-fall and rejects a conflicting return.
- [geology](geology.cpp) compares procedural, cached and materialized queries across signed boundaries and different orders. Follow the entrance to the lower cave, open and refill a route to a sealed pocket, exercise mineral transfer, capacity and corrupt saves.
- [terrain_view](terrain_view.cpp) needs clearing. It checks local cache admission, alias rejection, exact picks, camera clearance, cuts, returns and SRV1 restart. See [the visual route](../benchmarks/results/Terrain.md) for the separate tests of the Vulkan clients.

Run `ctest --test-dir build --output-on-failure -R "^(activation|geology|terrain_view)$"`. Engine-only builds include the first two.

## Water and guided motion

- [basin_spill](basin_spill.cpp) compares a compact owner with a detailed control through repeated qualification, idle time, rejection, wake, donor transfer, edits and SPL1 restart. Check exact tile amounts and reject apparently quiet beds whose accumulated slope exceeds the projection budget.
- [water_line](water_line.cpp) checks bore capacity, rejected rupture, hydrostatic equalization, regulated transfer, a marked pulse after reversal, receipt order, depletion and capacity. [pipe_lab](pipe_lab.cpp) checks five layouts, both displays and 20,000 steps with seeded interventions.
- [lever](lever.cpp) checks angle-dependent inertia, mean reactions, stop events, rest and partition controls. [lever_lab](lever_lab.cpp) checks nine dry fixtures plus water coupling, rejected steps, save/replay, reversal and the combined energy account. A further 12,000 steps mix controls and restores.
- [Basin evidence](../benchmarks/results/Basin_Spill.md) · [Guided lever](../benchmarks/results/Guided_Lever.md) · [Pipe and water counterweight](../benchmarks/results/Water_Line.md)

## Finite spill

- [spill](spill.cpp) checks falling head through exact exhaustion, ballistic flight, altered bed and wet landing, valve and target changes, simultaneous transfers, two pools below and above a crest, barriers, wake, failed edits, mass and sensible energy. Compare every tick to a full sweep with four restarts. [Results](../benchmarks/results/Finite_Spill.md)
- [spill_lab](spill_lab.cpp) checks six playable layouts, both render styles, restart during flight, blocked and opened routes, a lowered divider, overflow, an interrupted stream and final rest. A further 24 seeded runs mix valve, gate, link and stone changes with restart.

## Disc traction

- [traction](traction.cpp) checks impulses, spin, energy, static balance, contact events, rejection and retained rest. Compare 1,000 seeded intervals with smaller steps and match ideal mill phase on the common rolling case. [Results](../benchmarks/results/Disc_Traction.md)
- [traction_lab](traction_lab.cpp) exercises nine pairs, both scene styles, lane selection, individual wake, drive removal, deterministic restart and rejection of damaged saves.

## Block motion

- [block_motion](block_motion.cpp) checks volume, inertia, free fall, support removal, stack loads, friction, sliding distance, momentum transfer, initial and swept impacts, wind, slow motion under 10⁻⁹ N, wake, restart and rejection without partial advancement. For the frictionless 4 kg to 16 kg collision at 20 m/s the oracle is 4 m/s and 640 J lost. With 10 m/s² gravity and 0.5/0.25 friction, a 4 kg block holds 19 N and accelerates at 3 m/s² under 22 N.
- [mechanical_lab](mechanical_lab.cpp) runs nine [Block Lab](../games/clearing/README.md#block-lab) sequences. Replays include withdrawal of a loaded shelf, both visual styles, rest under friction, an oak board knocking a stationary stone into motion, the pinned comparison and corruption rejection. [Results](../benchmarks/results/README.md#block-motion-and-rest)
- [M1s](../benchmarks/results/Mechanical_Scale.md) compares population advancement to isolated replay with extra reads. Retain the [M1k](../benchmarks/results/README.md#rolling-grindstone) crossing as the mechanical regression fixture.

## Settled basin

[settled_basin](basin.cpp) compares levels and pressure to independent lattice counts, checks separate owners on opposite sides of a crest and rejects unsupported geometry. Fill, drain, displacement and repeated edit controls reconcile liquid kg and sensible joules. [Evidence](../benchmarks/results/Settled_Basin.md)

## Moving material and flowing water

- [moving_material](moving_material.cpp) compares centre motion, compound inertia, cut inheritance, joint placement, full support, reactivation, held snapshots, rejection and restart. [impact_lab](impact_lab.cpp) verifies the playable sequence and IMP5. [Measurements](../benchmarks/results/Moving_Material.md).
- [basin_channel](basin_channel.cpp) checks a signed terminal transfer, thermal accounting, donor limits, gate changes, return flow, overflow, rejection, restart and a staged transfer with the original valley. [Comparison](../benchmarks/results/Basin_Channel.md).
- [drift_log](drift_log.cpp) compares three densities through the same sampled flow with and without screen feedback. It audits contact, work, momentum and replay. [natural_lab](natural_lab.cpp) checks the selectable trials, geometry budget and camera independence. [Measurements](../benchmarks/results/Drift_Log.md).
- [activity_control_bench](../benchmarks/activity_control.cpp) includes assertions against a polled trajectory with passive readers. It runs separately from CTest. [Protocol](../benchmarks/results/Activity.md).

## Rolling and displacement

- [rolling](rolling.cpp) checks the onset of slip on a rotated incline, a skid ending in rolling, edge and corner impulses, a sphere pair across a gap, a loaded wedge, dormancy, tilt and removal via the journal. Compare with the plane and pair references and check rejection before acceptance. [impact_lab](impact_lab.cpp) runs all twelve pairs of surface and launch settings, energy closure and IMP4 replay including malformed recipes. [Rate sweep](../benchmarks/results/Rolling.md).
- [buoyancy](buoyancy.cpp) checks displaced volume by direct clipping, free fall, damped recovery, neutral and grounded cases, external ballast, retained poses, fill and overflow, heat and restart. [natural_lab](natural_lab.cpp) checks sight lines through the tank, the geometry and draw budget, interventions and switching between FLT1, RCH1 and VLY1. [Tank results](../benchmarks/results/Buoyancy.md).
- Build the targets and run `ctest --test-dir build --output-on-failure -R "rolling|buoyancy|impact_lab|natural_lab"`. The last two need the game library. The engine cases also run with the games excluded.

## Finite contact and dynamic channels

- [finite](finite.cpp) checks analytical chord impacts, randomized segment clearance, seam traversal, two-edge support and wake, a second hit after deflection and rejected placements. [impact_lab](impact_lab.cpp) sweeps 96 starts and five receiver histories, checks the 43/44 cm and 86/87 cm transitions and replays IMP3. [M3c measurements](../benchmarks/results/Finite_Contact.md) include an independent trajectory and the M3s rerun.
- [channel](channel.cpp) checks stepped beds, equal-head motion, a dry crest, wave speed, partial gates, mass, heat, impulse, restart and 6,000 intervention ticks. [natural_lab](natural_lab.cpp) checks backwater, flow reversal, edits, sight lines, passive arrows and VLY1/RCH1. [W6b measurements](../benchmarks/results/Channel.md) compare against the flat and graded W6a controls.
- Run `ctest --test-dir build --output-on-failure -R "finite|channel|impact_lab|natural_lab"` after building. The two lab tests require clearing.

## Local support and terrain water

- [local_support](local_support.cpp) compares a stock edit, a loaded arch and an arriving sphere against eager support, including changed reaction on a stationary footing. [spatial_contact](spatial_contact.cpp) also exercises small accelerations and failed updates. [impact_lab](impact_lab.cpp) checks the playable three-column trial and replay of timed edits.
- [compound_mass](compound_mass.cpp) compares the complete inertia tensor against independent integration over transformed fragments. Cut a cavity, separate dense stock, refine heat, reattach and repeat with grid, mesh and box providers.
- [natural_water](natural_water.cpp) checks capacity, sill crossing, split and merged pools, cascades, altered landings, mass, sensible heat and invalid records. [natural_lab](natural_lab.cpp) checks both views, passive diagnostics, geometry bounds and continuation after save.
- After building the test targets run `ctest --test-dir build --output-on-failure -R "local_support|spatial_contact|compound_mass|impact_lab|natural_water|natural_lab"`. The two lab tests require the clearing target. [Mechanical trials](../benchmarks/results/Local_Support.md) and [valley trials](../benchmarks/results/Natural_Water.md) include separate timing commands.

## Governor and mechanical foundations

- [governor](governor.cpp) tests changing inertia, radial work, jet bounds, forward and reverse flow, stall, rest, wake and checkpoint continuity. [wheel_lab](wheel_lab.cpp) adds all nine governor arrangements, both rendering styles and control replay.
- [spatial_contact](spatial_contact.cpp) checks all four searches against an exhaustive box oracle, nested and paged domains, condensed occupancy, absent versus unavailable coverage, unsupported faces and atomic rejection. It cuts and moves a load-bearing plate in both material providers and checks the existing change journal. [impact_lab](impact_lab.cpp) compares every pyramid step to the plane control for all rail and tap combinations. [Scope by experiment](../docs/Physics_and_Spatial_Services.md).
- [rigid_body](rigid_body.cpp) checks free 3D motion, spin, pair impulses, first rebound, fast sweeps, rolling, friction, opposing strikes, touching chains and atomic rejection of unsupported shared friction. [Initial comparison](../benchmarks/results/Rigid_Body.md).
- [impact](impact.cpp) exhausts feasible contact subsets in two 3D fixtures. [settling](settling.cpp) checks support, a falling column, wall removal, cache invalidation, grazing and secondary contacts. [impact_lab](impact_lab.cpp) checks the shared client scenarios, a symmetric collapse with and without a tap, energy and recipe replay. [Scale data and commands](../benchmarks/results/Impact.md).
- [shaft_network](shaft_network.cpp) tests qualified loops, reaction and delivered work, topology edits, rejection and SHN1 restart. [Evidence](../docs/research/Mechanical_Networks.md).
- [calendar](calendar.cpp) checks integer day boundaries, profile switching, cadence and pause, analytical and quadrature period controls, bearing loss, impulses and restart. [Long runs](../benchmarks/results/Calendar_Pendulum.md) use --measure.

## Waterwheel channel

[W5e](waterwheel.cpp) checks analytical levels at separate admission and receipt times, heat, jet work, reverse flow, closure, empty storage, rejected changes and a forged packet. [Wheel Lab](wheel_lab.cpp) compares the steady and oscillating gate, renders both styles and resumes live channels. [Run and results](../benchmarks/results/Wheel_Channel.md).

## Waterwheel and shared profiles

[waterwheel](waterwheel.cpp) verifies falling head, torque at stall, reverse travel and work, signed flow, feedback, dry behaviour, rejected changes and coupled restart. [wheel_lab](wheel_lab.cpp) audits the whole machine after edits, all nine trials, both scene styles and persistence. [mill_phase](mill_phase.cpp) checks sharing across different loads, independent lifetimes, invalidation, rejected geometry and deterministic advancement.

## Winch and shaft handover

[sluice](sluice.cpp) solves the smooth-guide acceleration independently at the input shaft. Check rack work, reflected inertia, dry brake, negative input work, impacts, rejection and 2,400 randomized coupled restarts. [sluice_lab](sluice_lab.cpp) exercises all nine presets and checks the crank, brake and pin. [mill_phase](mill_phase.cpp) includes the rim fallback and short-flight options in both directions and repeated restore checks. The [M1v harness](../benchmarks/results/Mill_Matched.md) measures event differences separately from cumulative drift.

## Windmill phase and gate pressure

- [mill_phase](mill_phase.cpp) checks the two directions of first rim contact against an independent section, then changes wind, brakes, loads and locks. Restore through ordinary cylinder validation every 13 ticks. Check deterministic replay, invalid policy combinations, cache lifetime on support edits and detailed fallback for a missing peg. [Long-run comparison](../benchmarks/results/Mill_Phase.md) measures differences without asserting identical trajectories.
- [sluice](sluice.cpp) checks static breakaway, a prescribed accelerating aperture, finite transfer, stop and pressure reactions, recovery, rejected changes and seeded replay. [sluice_lab](sluice_lab.cpp) checks all six playable fixtures, both scene styles, persistence, pin edits, tank swaps and 3,000 further randomized steps. [Gate results](../benchmarks/results/Sluice.md).

## Retained peg crossing

[Mechanical retention tests](mill_retention.cpp) check the first input angle against a circle and rim calculation in both directions. The neighbouring peg reaches the output rim before the bottom peg reaches the side. Compare forces via impulses, strongest witnesses, spin, yaw, output, contact work, losses and checkpoints on the nine [Mill Lab](../games/clearing/README.md#mill-lab) kits. Test an interrupted ring, oversized peg and offset peg away from startup contact. Include accepted and rejected separation edits, rejected steps and repeated restoration. Local intervals use separate work, conservation, retry and detailed pose checks. [Measurements](../benchmarks/results/Mill_Retention.md)

## Moving head transmission

- [Rolling grindstone](cylinders.cpp) compares reflected kinetic energy with translation and two perpendicular rotations. Follow a material point through bottom contact by central differences at three angles in both directions. Reject invalid dimensions, a wheel on the input and a changed load on restore. [Mill Lab](mechanical_lab.cpp) disconnects a running machine, checks continued work without peg impulses and compares uninterrupted coasting to restart.

- [cylinder_contact](cylinders.cpp) isolates one crossing with signed arms (0.1, −0.1, −0.1) m and the existing 2 µm clearance. Compare the first impulse with the inverse-inertia projection. Hold the rotor and check opposing yaw and output motion plus vertical angular momentum. Check energy after stopping, incompatible mass, rejected locking, work-limit rollback and carrier mismatch on restore.
- [mechanical_lab](mechanical_lab.cpp) rebases the fixed Sail Lab onto the pivot and compares 240 ticks with steering held to within 10⁻⁷ rad of accumulated angle. All nine [Mill Lab](../games/clearing/README.md#mill-lab) fixtures run across a wind turn. Reconcile per-axis work, output travel, useful work and contact losses at each tick. Exercise braking, two-way travel with spin locked, free output, blocked re-engagement, both scene budgets, restart and corrupt data. [Sensitivity runs](../benchmarks/results/README.md#rolling-grindstone) halve the angular cap.

## Nested bearings

- [bearing_pair](bearing_pair.cpp) runs without either client. A unit sheet 2 m behind a pivot gives 16 N·m in a 4 m/s crosswind. Check its inertia, initial speed and angular travel. Then turn four tangential sheets in still air at simultaneous yaw and spin rates of 2 and 3 rad/s. Normal speed magnitudes 3, 3, 1 and 5 m/s imply −24 N·m on the carrier and −44 N·m on the child, drawing 180 W together. Repeat in a moved and rotated frame. Check locking, rejection of asymmetric inertia, failed sampling and failed second-axis advancement without partial publication.
- [mechanical_lab](mechanical_lab.cpp) checks all nine [Yaw Lab](../games/clearing/README.md#yaw-lab) arrangements, both rendering budgets, moment scaling, ballast, overshoot, absent or reversed steering, work closure, corrupt saves and replay after a wind change. [Time-step comparison](../benchmarks/results/README.md#free-yaw) covers the same fixtures plus two drag variants.

## Surface pressure

- [cylinder_contact](cylinders.cpp) checks a 1 m² sheet at a 2 m arm in a 4 m/s stream at unit density and coefficient. Expect 8 N, −16 N·m and 32 W of relative dissipation. Check reversed winding, translated and rotated frames, matching translation or rotation, still-air drag, rectangular inertia and invalid inputs.
- [mechanical_lab](mechanical_lab.cpp) checks still air, opposing and flat boards, pitch reversal, quadratic starting torque, partial and reversed shelter, removed mass, game scene bounds, braking, changed-geometry rejection and continuation after restore. Compare signed external work with starting torque times actual travel at each tick. The [step comparison](../benchmarks/results/README.md#wind-driven-rotation) probes time discretization. No aerodynamic calibration is implied.

## Oriented cylinders

Run CTest `cylinder_contact` and `mechanical_lab`. The [engine controls](cylinders.cpp) rotate the entire fixture and vary the angle between bearings through 0.49, π/2 and 2.35 radians. Check the point, normal and equal-arm impulse against the analytical two-mass control, including separation. Check a flat end touching a side and a rim pair with known 10 µm clearance. Reject an invalid frame and a mismatched checkpoint.

[Lab checks](mechanical_lab.cpp) advance the nine [Cross Lab](../games/clearing/README.md#cross-lab) fixtures from rest for 360 ticks, reverse across restore, check both render styles and repeat with increased torque, zero useful load and braking. Check that a brake arrests the input, removing resistance releases it, separation preserves angular speed, and blocked reinsertion leaves the saved assembly unchanged. [Travel cap comparison](../benchmarks/results/README.md#perpendicular-shafts).

## Cylinder contact

Run CTest `cylinder_contact` and, with clearing enabled, `mechanical_lab`. The [headless control](cylinders.cpp) uses two one-kilogram eccentric cylinders. Equal arms split a closing impulse equally. Reversing the drive from rest separates them. Test axial separation, a static brake, an unrelated intervening owner, invalid assemblies, checkpoint binding, a blocked sweep with a clear endpoint and atomic failure after exhausting the substep budget.

[Lab tests](mechanical_lab.cpp) exercise all seven [fixtures](../games/clearing/README.md#peg-lab) and both presentation styles. Compare accumulated turns against equal and 3/4 magnitudes, tangent and separated controls, a missing pair and reversible interference. Check energy, depth, replay, corruption, clamp, sliding while moving, blocked insertion and subsequent engagement. [Step sensitivity](../benchmarks/results/README.md#peg-wheels) is measured separately.

## Rotor trains

Run CTest `gear_train` and, with clearing enabled, `mechanical_lab`. [Engine tests](train.cpp) use independently specified normals and momenta, including unequal arms, static hold, a separating contact, a gap and invalid inputs. Check each supported train against the reflected inertia control. Reverse the order of A–B and B–C constraints every tick in a second run and require identical serialized state. Check unwrapped angle relations, middle angular momentum, energy, braking, reverse, separation, stop, restoration and rejected operations.

[Client tests](mechanical_lab.cpp) check both scene styles within their allocation, rejected moving refits, restored input and topology changes, retained A–B alongside geometric B–C on a cut output, and equal opposing reactions on the jammed middle shaft. Reverse must restart all three in the expected directions in both modes. [Benchmark](../benchmarks/results/README.md#rotor-trains).

## Adaptive gear contact

The [engine tests](tooth_contact.cpp) require two distinct pushing teeth before retention and independently check projected momentum, acceleration, signed B work and impulse, projection loss, unwrapped phase, shrunken-outline clearance and energy balance. Exercise reverse, load, brake, disconnect, offsets, switches, checkpoint replay, discarded queries, STC1 import and inconsistent readiness. A cut reduction pair must enter and exit retained operation repeatedly. A one-second proposed arc exceeding a full revolution must fall back even with clear endpoints.

The [client tests](mechanical_lab.cpp) continue a retained save across reversal, compare control modes and check interrupted drive. The nine combinations of time/travel refinement and profile detail must jam the damaged overdrive pair, avoid analytical takeover and release under reverse drive. [Recorded comparison](../benchmarks/results/README.md#adaptive-gear-contact).

## Tooth contact

[Engine control](tooth_contact.cpp) · [Game control](mechanical_lab.cpp) · [Protocol](../benchmarks/README.md#tooth-contact). Run CTest `tooth_contact`, `gears`, `mechanics` and, with clients enabled, `mechanical_lab`.

Compare every accepted checkpoint with exhaustive tooth pairs for three loaded ratios and reduction trials with offsets and cut teeth. Check opposing angular momentum changes from one measured normal, a nonnegative loss ledger, first-tick slack, reversal, stall, separated coasting, refused insertion, stopped indexing, moving insertion without synchronization and checkpoint continuation. Wrong inputs and corrupt records must fail.

The independent fixtures use 25 mm module. Check intact **unwrapped** phase to 0.009 rad even when one 60 Hz tick crosses a whole tooth pitch. Also compare final B travel to the ideal drive within 4% over three seconds and the signed speed ratio within 0.04. These regression bounds apply to these fixtures only. Check sampled depth below 30 μm for intact runs and independently test for edge crossings after shrinking both outlines radially by 0.025%. This catches gross overlap while allowing numerical contact error. Neither test certifies continuous clearance.

Both lab styles build the cut profiles under the item limit. Check resistance to moving refits, separate saves with true contact continuation, slide state, brakes, spacing resets and diagnostic visibility.

## External gears

`ctest --test-dir build -R "gears|mechanic" --output-on-failure` covers the [pair](gears.cpp), [lab](mechanical_lab.cpp) and the original shaft control. The [benchmark](../benchmarks/results/README.md#external-gears) uses the game dimensions. The headless tests use different supports, thickness and module.

- Sweep 128 phases per tooth pitch for 18→27, 22→22 and 27→18. Check for proper polygon edge crossings. This sampled test does not certify every possible contact. Reject mismatched pitch, spacing, axes, axial offset and obstructed or insufficient stroke.
- Verify phase, signed speed, reflected inertia and loads, torque under acceleration and steady motion, cancelling mesh power, dry and viscous reversal, stall, free rotation and work. Compare uninterrupted and restored states on both sides of separation. Reject out-of-phase engagement, invalid input, stale time and damaged records without changing accepted state.
- Drive the free input exactly one tooth in one second. Engage a stationary output at that instant. Compare projected speed and heat against the change in kinetic energy. Exercise stopped indexing separately.
- Exercise the playable controls and both mesh budgets, including original wheel marker rays. Played both clients at 1920 × 1080, inspected perspective, front, side, top and tooth views, pulled B out under power, tried a mismatched reconnection, stopped, reconnected, changed ratios, stalled, reversed and restored. Also checked the updated flywheel and the stove in its native viewer.

Related F-02, F-08, F-27 and S-24 evidence. General gearing and the rest of M09 remain open.

## Supported shaft

Run `ctest --test-dir build -R mechan --output-on-failure`. [Mechanics](mechanics.cpp) is engine-only. [Mechanical Lab](mechanical_lab.cpp) also uses the shared game scenario. [Population results](../benchmarks/results/README.md#supported-shaft) · [controls and capture](../games/clearing/README.md#mechanical-lab).

- Permanent reference from rest, I = 2 kg·m². Apply ±4 N·m for 3 seconds and check ±6 rad/s, ±9 rad and 36 J. Disconnect and brake at 2 N·m. Check rest at 9 seconds, ±27 rad total, 36 J brake heat and no subsequent reversal. Repeat with steps from 1 ms to 20 s clipped at the drive change. Confirm static holding and breakaway, equal and unequal loads, free coasting, reverse work, dry friction and the exponential viscous solution including a finite stop.
- Derive shaft and annulus inertia independently. Exercise thin disjoint parts sharing a bit, overlap, bearing intrusion, duplicate identities, refits at speed, corrupt records, backwards time and nonfinite settings. Check that rejected changes preserve the checkpoint. Compare retained copies and resumed interventions through acceleration, coast, braking, near stop, rest and reversal.
- Exercise all four kits. Cast through the predicted cream index location on both presentations. Compare a restored history with an extensively sampled history including future reads and a subsequent refit. Require identical state and receipts.
- Interactive checks on both 1920 × 1080 Vulkan clients included spin-up, refusal to refit while moving, braking, swapping wheels, reverse drive through zero, dry and viscous resistance, load, pause, orbit, hide, capture and F5/F9. The trace restarted on restore and physical readings survived. Both clients coasted at 28.80 RPM with 11.06 J through two observations about 1.4 s apart. After connecting a 1 N·m load, separate pause times gave 7.61 J stored plus 3.45 J exported in Microvoxel and 7.65 J plus 3.41 J in Traditional 3D. The manual pause times differed by 0.05 s.

This extends F-02 and F-08 and supplies related evidence for F-27 and S-24. Belt blockage and transport-network restart remain separate tests.

## Independent movement scheduling

- [Combustion tests](combustion_air.cpp) reconstruct six donor faces by hand through a 27 ms refresh, 23 ms hold and subsequent regular advances. Check heat, smoke, oxygen, expiry, wind reversal, reader isolation, source changes, chimney cap between deadlines, reopening, rejected fuel injection and retry. Editing a local slab preserves the distant hold. Joining and separating supports rebuilds the affected movement. A weak 64-record fixture checks deferred-plan precedence and settlement.
- [Restart tests](combustion_checkpoint.cpp) accumulate several individually sub-threshold changes. Verify a refresh against the original forcing. Save a held projection at 20, 12 and 10 Hz, compare the regenerated faces and pressure history bytes, cap the shaft and reload again. Check cold physical-only restoration separately.
- [Air Lab](air_lab.cpp) cycles cold settings, changes material, runs the shutter and resumes a paused edit in the opposite geometry style. Verify the guarded run actually holds movement, the mixed control does not and the selected profile survives restart. Both Vulkan clients were also exercised with F7, preset 8, a low and high shutter, F5/F9, removing and fitting a panel, cooling, relighting and wind. See [results](../benchmarks/results/README.md#independent-movement-scheduling).

## Spatial prefix checks

The [standalone benchmark](../benchmarks/spatial_prefix.cpp) checks signed masking against floor division including the two extreme signed values and cells on either side of zero. It checks overflow rejection, shuffled probes, six neighbours, lower-corner probes, ID preservation on moves, removed keys and reconstruction after serialization. The separate sparse hierarchy compares each count with a floor-indexed map for the tested levels. These are checked inside the [benchmark runs](../benchmarks/results/README.md#spatial-prefix-experiment), outside CTest.

## Block-owned atmospheric scheduling

[Shared air](shared_air.cpp) exercises an empty queue, signed heat and opposite soot transfers, both owner widths, frozen arrivals, wind reversal, reader isolation, a dormant face woken from its neighbour, a linear column carrying heat with zero interior change, and changes of owner width. Independent two-half-step calculations check both directions across a fast/slow interface, including counterflow, one-step soot and conserved inventories.

[Coupled combustion](combustion_air.cpp) runs events and hybrid against indexed mixing on Experimental with exact grouped oxygen. Compare gross transfers and exports each advance and physical checkpoint bytes periodically across a weak pulse, enclosure changes, wind, restoration with pressure history, relocation, failed hot injection and retry. Check that the hybrid exercised both routes. These are bounded numerical checks. [Longer benchmark comparisons](../benchmarks/results/README.md#block-owned-atmospheric-scheduling) sample phase endpoints. Independent public deadlines and in-flight checkpoint receipts remain open.

## Configurable atmospheric advancement

R11h [checkpoint tests](combustion_checkpoint.cpp) exercise the 20, 12 and 10 Hz schedules. Ignite at 37 ms and check 0.963 s of fuel use by one second for fixed and grouped oxygen. Check a retained pre-ignition reader, mid-interval restore, pressure restart, strong wind rejection and retry, invalid rate and deadline rejection, a 100 s quiet clock and legacy 20 Hz equivalence. Compare deferred cooling restart with and without pressure bases, then apply wind and relight.

At both slower rates, high diffusivity forces two steps. Compare the complete transaction with separate half intervals and force overheating on the second half to check atomic rollback. [Matched benchmark histories](../benchmarks/README.md#configurable-atmospheric-advancement) include panel heat, partial openings, ignition timing, reversing wind and an isolated pulse.

## Independent oxygen storage

R11g [combustion tests](combustion_air.cpp) create eight known deficits with exhausted charges. Check the exact parent amount and half-open sampling, a split under a relocated burner, an incomplete front, a distant ignition and a sub-4 KiB oxygen buffer footprint for two isolated addresses in a 512 m cube. Contrast two known 0.4 ppm gradients with different absolute deficits. Verify the expected 0.2 ppm reconstruction error and 0.1 mL redistribution when accepted.

Compare exact grouping with fixed transport through cooling, deferred increments, pressure restart, opening changes and wind reversal. Check retained copies, non-mutating census, a rejected overheat and retry. [Longer workloads](../benchmarks/README.md#independent-oxygen-storage) measure accumulated differences independently of ledger closure.

## Sparse atmospheric transport

R11f [combustion tests](combustion_air.cpp) compare indexed mixing and the R11e lookup for 240 steps with soot-only, combined and heat-only intervals, shutter edits, negative wind, extinguishing, a one-sided checkpoint restart and relocated fire. Check identical transfers, exports, new keys and sampled checkpoints. Verify census totals without mutation. A weak fixed point skips staging and later advances, then wakes when the deadbands shrink.

[SharedAir tests](shared_air.cpp) keep the open boundary distant, compare rebuilding and packed adaptive neighbour checks through still air and wind, verify heat and soot totals and compare calm smoke centre, spread and source heat against fixed storage. See [longer experiments](../benchmarks/results/README.md#sparse-atmospheric-transport) for plume drift, timing and approximation limits.

## Local atmospheric mixing

R11e [SharedAir tests](shared_air.cpp) cover a signed cold anomaly, unequal independent gradients, passive neighbours, a single simultaneous step into ambient, a 1/64 m slit from either side, a sealed barrier and opening it after adaptive updates. Compare one and two metre faces with the integrated transfer to adjacent half-metre cells. Exercise rebuilding, packed and compact storage. Reject unsafe coefficients without changing inventories.

[Combustion tests](combustion_air.cpp) check waking a quiet subthreshold source, unchanged oxygen in still unprojected air, resuming with supplied coefficients and pressure history, invalid input rollback and settlement of a deferred sparse window against the immediate equivalent. [Measurements](../benchmarks/results/README.md#local-atmospheric-mixing) include conservation checks for heat, soot and oxygen deficit.

## Atmospheric boundaries

R11d [Air Lab](air_lab.cpp) compares a single face's signed carried and mixed energy with the independent inventory gained in the initially cold cell above a source. Check step reset, flow against the published faces and identical saves with and without observation. Exercise Control, Series, heat mixing suppressed internally and all explicit mixing disabled. [SharedAir](shared_air.cpp) checks localized and whole-world support, invalid queries and a single hot donor at the ceiling against its volume flux and remaining energy. [CombustionAir](combustion_air.cpp) follows a ceiling pulse through immediate transport and repeated sparse plan use.

The [suite](../benchmarks/README.md#atmospheric-boundaries) rejects sampled energy errors of 0.001 J or more, soot errors of 1e−8 g or more and inconsistent export partitions. It rejects planned transfers in the panel fixture because reconstructing cut heat from the previous donor requires eager transport. [Evidence](../benchmarks/results/README.md#atmospheric-boundaries).

## Adjustable openings

R11c [field checks](air_field.cpp) sum open area and each side's contact area independently on fine and adaptive grids before and after stepping. The first heated tile under a 1/8 m gap has exactly 0.1875 m² of contact. Check the analytical film transfer, retention at full retraction, save/load and rejection of invalid offsets without mutation.

[Air Lab tests](air_lab.cpp) compare all three histories against the geometric opening for both wall travel directions, including 1/64 m, 63/64 m, full travel and closure. Check arrow positions, unchanged stored heat at movement, parked heat, a roof opening under wind, a cleared scene, cold restart and a paused edit resumed across providers. [Longer experiment](../benchmarks/README.md#adjustable-openings).

## Air Lab materials

R11b [field test](air_field.cpp) introduces three conductivities side by side. Compare the second tick's stored heat against a single 0.25 m² hot tile and the analytical series resistance of air film and half a skin. Check the outer layer's heat capacity from volume, density and specific heat. Reject invalid and repeated stock issuance and unrecognized material profiles. Compare continuation after loading, including energy and gas budgets.

[Client tests](air_lab.cpp) mix stone, copper, iron and insulation in both geometry providers. Cover hot edit rejection, lift, save, cross-provider recovery, parking and movement across all histories. Compare a cold restart to the original checkpoint and exercise retained fire settings, wind and cursor. Reject mismatched material definitions across histories with a valid file checksum. See the [longer comparisons](../benchmarks/README.md#air-lab-materials).

## Three playable atmospheres

R11a [Air Lab tests](air_lab.cpp) run grid and mesh through the [playable adapter](../engine/README.md#three-playable-atmospheres). Compare the original pair and standalone R10z branch for 280 ticks through a breach while cycling views. Check matching clocks, observed versus unobserved saves, face coverage, pressure probe, oxygen deficit, gas and timber budgets, and separate timing counters.

Move a warm panel, change wind, fire position, bundle and feed while paused. Load across geometry providers, require stale arrows to disappear, then compare after wet combustion, shaft, extinction, relight and wind reversal. Reject corruption and an older third history with a valid checksum. Force the last solver to fail and compare the pre-step save after restoring its missing material bindings. Loading a legacy pair still gives two views. The [shaft sweep](../benchmarks/README.md#three-playable-atmospheres) is a separate measurement.

## Matched Air Lab replay

R10z [checkpoint tests](combustion_checkpoint.cpp) cover named profiles, charge and feed continuity, empty and rejected steps, truncation, corruption, an invalid profile with repaired checksum, mismatched apertures, equivalent mesh rebinding and 100 steps after pressure reconstruction. A separate 5 mg pulse checkpoints during a deferred hold. Compare every half-metre quantity at load, then measure differences through calm, wind and reignition. The physical inventory audit detects replayed increments or exports.

[Air Lab tests](air_lab.cpp) exercise a shortened [four-model script](air_lab_fixture.hpp) in grid and mesh form, with exact cross-style observations and restart forks during a breach, wind and purge. The [full replay](../benchmarks/README.md#matched-air-lab-replay) checks the uninterrupted and repeatedly restored branches over 620 s. Run `ctest --test-dir build -R "combustion_checkpoint|air_lab|draft_site" --output-on-failure`. The checkpoint test is engine-only compatible. The matched tests require the clearing library.

## Local shelter and remote activity

R10y [shelter tests](shelter.cpp) use the [benchmark sequence](shelter_fixture.hpp). For 640 ticks compare a grid shelter plus six remote sources against an isolated triangle shelter and a separate remote field. Check exact heat, tracer, oxygen and positive-face flows at six shaft-column and eighteen remote samples each tick, inlet flux, wall heat, fuel, separate supports and counts of builds, shared projections, holds and deferred and settled tiles. Verify closed and open shaft response, remote reuse in calm conditions and wakeup under wind. Audit inventories on all three runs.

A second fixture recompiles identical geometry, then changes the open fraction of one of two screens. Only the changed operator should rebuild. Put a film on a pending support, reject excess heat, retry and compare to a clean publication while a second support keeps its interval. [Combustion tests](combustion_air.cpp) exercise the stock budget through the default constructor. Run `ctest --test-dir build -R "shelter|lining|combustion_air" --output-on-failure`.

## Atmospheric optimization consolidation

R10x [combustion tests](combustion_air.cpp) run equivalent pressure with both retention and shared fractions. Compare translated faces, quantities and fuel with predicted, including changes in forcing, wind, panel insertion, snapshot and rejection. Check actual replay on shared results and absence of replay for divergent movement. Compare retained and rediscovered inputs through insertion, joining supports, interrupted periods, relight, wind and failure, for dense and sparse coverage. Verify synchronous renewal timing separately.

The [matrix replay](../benchmarks/README.md#atmospheric-optimization-consolidation) compares the combined options with the R10v candidate. Require exact local quantities and incident flows before and after joining. Keep movement-resolution and cadence comparisons separate because they change numerical inputs.

## Sparse atmospheric evolution

R10w [partialCoverage](combustion_air.cpp) compares immediate and deferred application of identical sparse plans. Cover 8 and 32 steps, clean and smoky pulses, new receivers, ordered point and inventory reads, expiry, stored copies and interruption by another fire, wind, panels and a rejected burn followed by retry. A heated plate leaves gas without oxygen demand. A nearby burn tests unequal channel membership. Require exact publication agreement and independently audit fuel-derived quantities.

[Replay](../benchmarks/README.md#sparse-atmospheric-evolution) also measures local differences from R10v and indexed movement. These two controls can transport newly received quantities sooner. Keep this approximation separate from tests for deferral or conservation errors.

## Connected pressure solves

R10v [thermal flow tests](thermal_flow.cpp) construct known fine solutions for four box shapes and all 64 combinations of open and sealed sides. Compare differences across edges so the arbitrary constant in sealed boxes cancels. Include singleton dimensions, permutations, odd lengths and vector tails. Changing the operator after setup must reject the correction without changing the starting potential. Exercise wind reversal, panel insertion and removal, comparison with CG and rollback after failed deposition on a 12,288-cell support.

The separate [connected replay](../benchmarks/README.md#connected-pressure-solves) compares the full field through joining and continued combustion. See [measurements](../benchmarks/results/README.md#connected-pressure-solves) for limits. The playable Air Labs remain regression checks for Series and Control.

## Equivalent pressure regions

[Combustion air](combustion_air.cpp) compares R10u with independent predicted projections. Check all three face axes in translated neighbourhoods, temperatures, soot, oxygen, exports, fuel and true region membership. The fixture includes unequal fuel stocks, equal local forcing with an open exterior face, wind, a temporary slab, extinction and relight. Check actual plus skipped builds, solves and rows against the control. Compare 36 unique strengths with a 32-entry batch and verify the coarse fallback. Force a rejected deposit after projection, retry, and inspect a retained reader. Run distributed renewal and a deferred join with the new policy. See [scale and profile evidence](../benchmarks/results/README.md#equivalent-pressure-regions).

## Fire scale and distribution

[Combustion air](combustion_air.cpp) rejects zero and oversized budgets. A 10 × 10 array at 3 m spacing activates one region of 14,400 tiles. Verify the default rejection preserves gas, oxygen and fuel. Compare a cap of exactly 14,400 with an expanded predicted run for equal inventories. The [full workload](../benchmarks/README.md#fire-scale-and-distribution) covers successful and rejected populations, local and world limits, gap and burner probes, cooling, relighting and per-step conservation. Check the 144-fire, 6 m merge especially. Its exterior balance failed the original convergence setting when first allowed to grow above the default cap.

## Deferred atmospheric evolution

[R10t implementation](../engine/README.md#deferred-atmospheric-evolution) · [Measurements](../benchmarks/results/README.md#deferred-atmospheric-evolution). In [combustion_air](combustion_air.cpp), compare predicted windows at periods 8 and 32 with eager distributed incremental evolution and an unobserved twin. Check a changing hot count during a held interval with zero temperature gathers, gas or oxygen donors, publication writes and settlements. Compare exports, appointments, totals, full-domain queries, profiles, cell-centre observations and a retained age-three reader. Reject a hot source after settling, then retry through renewal. Exercise wind, sealed geometry, relight and a bridge insertion that shifts packed addresses before joining two deferred supports. Cadence tests also run the variant with recurring guard reads.

[lining](lining.cpp) introduces timber contacts at age four and then vents the chamber. Compare the first interruption and later receipts, stored heat, gas, oxygen and exports exactly against eager stepping. Existing heat-only wake and changing-boundary tests exercise both variants. These tests establish local equivalence to the existing interval model on these inputs. The original full-cadence approximation gap remains open.

## Incremental atmospheric routing

[Combustion air](combustion_air.cpp) compares incremental transport against full scan through expansion, relocation, joins, wind changes, interleaved quiet addresses, and exact first-arrival reductions. Growth must exercise ordered insertion without redoing transport. In a second fixture a bridge joins two supports beside a populated distant region. Check retained membership, new oxygen rows and unchanged physical probes against both indexed and distributed interval controls. Reject a new high-energy deposit after staging, check the retained reader and retry. [Lining](lining.cpp) includes both new paths in hot-wall wake, closure and reversal.

The [R10s benchmark](../benchmarks/README.md#incremental-atmospheric-routing) additionally varies unrelated history. Compare identical physical inputs and expiry policies. Count retries, occupancy lookups and adjacency work separately from times. Existing selective retry tests continue to require the fallback on their original controls.

## Distributed regional renewal

[Combustion air](combustion_air.cpp) exercises both distributed modes with eight equal pulses. After the first simultaneous evaluation one expires each tick. Reverse source insertion, enable diagnostic clocks in one world and query retained state. Compare physical probes and expiry counts. Reject a remote deposit and retry from the same phase. Require simultaneous invalidation in a gust and independent response to a local ignition. A bridge deposit joins two scheduled supports. Both old appointments must disappear and the merged region must handle repeated heating and cooling. Reuse the [single-window checks](#regional-atmospheric-cadence) and [lining](lining.cpp) wake and reversal tests.

The [benchmark](../benchmarks/README.md#distributed-regional-renewal) separately measures per-tick distributions, pressure work, long histories and a paired relight. Every tested sealed shaft must have zero flow, and opening must restore positive flow on the first tick.

## Regional atmospheric cadence

[Combustion air](combustion_air.cpp) checks invalid periods, a soot-free pulse that cannot use planned transport, exact single-tick execution against indexed, retained quantities plus crossings, changing local heat on a held step, equal increments in the interval experiment and expiry. A copied mid-window state sees relight, wind and new panels on the next tick. Reject a high-energy deposit, retry and compare age and inventories to an untouched branch. Compare a further 600 cooling ticks with indexed at the source and across the box. [Lining](lining.cpp) includes both experiments in warm-wall wake and changing-boundary comparisons against scan.

The [R10q cadence replay](../benchmarks/README.md#regional-atmospheric-cadence) separately measures local differences and threshold timing after disturbances. Its observed restart differences are experimental results, outside the exact single-tick contract.

## Prepared atmospheric transfers

Run CTest `combustion_air` and `lining`. Compare direct receiver rows and optional fraction replay to scan. See [transport](combustion_air.cpp), [coupled walls](lining.cpp) and the [benchmark protocol](../benchmarks/README.md#prepared-atmospheric-transfers).

- Require exact exports, totals and transfer counts every tick and periodic equality of all point readings. Cover fine and mixed pressure, growing and joining supports, wind, reversal and calm. Check prepared donor counts against covered gas slots and fraction reuse against accepted oxygen donors and prepared weights.
- Apply the existing interleaved quiet-address, late failure, copied-reader and retry test to both candidates. Verify that reactivation adds to the old deposit. Exercise warm lining beside a quiet gas history with distinct gas and oxygen support.
- While burning, open a capped chamber, apply wind, reverse and reseal. Shut down and reopen. Compare shaft flux, wall energy and transfer receipts against scan each tick. Require no flow at a closed shaft. Verify that a live address cache and shared replay were exercised.
- Independently count positive outgoing faces for the last step of each benchmark chamber phase. Include world exports and check against solver transfers. Report distinct interior receiving addresses separately.

## Selective atmospheric publication

Run CTest `combustion_air` and `lining`. [Differential checks](combustion_air.cpp) · [Contact](lining.cpp) · [Workloads](../benchmarks/README.md#selective-atmospheric-publication).

- Compare cached full traversal, selective traversal and the gas column layout to scan. Change support, relocate, join, reverse wind and return to calm. Compare totals and exports each tick and periodically check every address in fine and mixed pressure modes.
- Place weak deposits before and after a strong fire in arrival order. Exercise both a skipped population and oxygen replay. Require staged and published counts to equal moving donors on stable partial steps. Compare point, profile and bounded inventory reads across layouts.
- Hold a reader and force a final temperature rejection. Retry successfully against scan, then relocate to a quiet address and require retained heat plus the deposit. Check pressure activation on the next tick and subsequent wind changes. Reuse material rollback and wake tests. Long history, allocation and timing checks remain separate.

## Localized atmospheric execution

Run CTest `combustion_air` and `lining`. [Source routing](combustion_air.cpp) · [Material wake](lining.cpp) · [Protocol](../benchmarks/README.md#localized-atmospheric-execution).

- Compare the local path with the original scan in fine and mixed modes. Include separated fires, a weak deposit outside movement support, relocation, joining supports, wind and reversal. Require identical totals, exports, source use and oxygen deficit each tick. Periodically compare every half-metre address exactly. Check that repeated bindings are reused and gathering visits at most the represented population.
- After a weak pulse, require one ordinary quiet tick and 1,199 idle returns. Wake with wind, ignition, geometry and a hot contact. Force invalid wind and mismatched material geometry while idle. Preserve held branches. Check newly occupied heat-only addresses before transport can carry oxygen into them.
- Keep the previous post-staging failure and retry checks. Run the long benchmark separately to test exact minute observations and pressure decisions over historical workloads.

## Coupled atmospheric histories

Run CTest `combustion_air` and `lining`. [Burners](combustion_air.cpp) · [Observation](lining.cpp) · [Long runs](../benchmarks/README.md#coupled-atmospheric-histories).

- Reject invalid source indices and out-of-world placement. Move a disabled source, check unchanged stock and prior receipt, sample both addresses and relight. Confirm that the old gas and oxygen deficit remain, the new site gains the next burn and both supports become active. Distinguish a new deposit from the previous pressure solve.
- Retain a subthreshold burn through 1,200 calm ticks. A 1 m/s wind must advect a tenth of each inventory to the next tile in one tick while a held snapshot stays unchanged.
- Advance matched timber enclosures with and without phase timing and census reads. Compare gas inventories, deficit, fuel, solid heat and draft through 120 ticks. Verify measured copies and a silent untimed path.
- Run long histories separately. Fail on ledger violations and check changes in thermal support, pressure and retained records independently. A speed improvement with greater boundary export requires physical comparison.

## Two-way wall heat in shared air

Run CTest `lining` or build `lining_tests`. [Source](lining.cpp) · [Chamber](lining_fixture.hpp) · [Protocol](../benchmarks/README.md#two-way-wall-heat-in-shared-air).

- Compare hot and cold slab exchange with the analytic area and resistance calculation on complete and half-covered tiles, for both grid and conventional mesh panels. Cross-check the first stationary step with Series. Two opposing surfaces sharing an air tile must cancel there while keeping both gross receipts.
- Follow a one-joule pulse into a newly reached tile. Use measured projected face flow to predict the incoming energy and compute the film debit independently. Test that combustion deposits are delayed relative to sampling and that direct material and radiant shares remain separate.
- Heat one face, retain a read snapshot, park the assembly, translate it three metres and reinstall it. Check every local layer, total energy and the side emitting heat. Reject a mismatched panel snapshot, excessive conductance and an over-temperature candidate after staging wall exchange. Retry from the retained branch.
- For fine and mixed pressure, branch from the same heated gas and walls at shutdown. Verify the world energy ledger at each coupled step and require at least 0.01 m³/s additional upward flow at 120 s compared with isolated walls in this still-air fixture.

## Combustion feedback in shared air

Build `combustion_air_tests` or use CTest `combustion_air`. [Tests](combustion_air.cpp) and [fixture](combustion_fixture.hpp) check the following contracts.

- An ambient 512 × 4 × 512 m domain has no oxygen records. A half-step stock at its far corner releases 315 J to air. Exhaustion stops all three sources. A soot-free, low-air-heat charge retains its oxygen deficit after pressure retirement. The first 0.75 m/s sweep carries exactly 7.5% into the next cell, then reversal and export close the ledger.
- Stock-limited demands of 10 and 30 g in the same tile share the oxygen cap 1:3 in either insertion order. After that draw the next reaction sees oxygen below cutoff. Extra water consumes the declared drying energy. An oversized thermal input fails after staging the new airflow, oxygen and burns. Compare the retry against a retained branch. Reject a fuel stock whose debit rounds away.
- For fine, mixed and core pressure, burn 90 s behind sealed geometry. Check zero exports, independent oxygen and energy totals and undisturbed exterior air. Branch from identical state into half and full inlets with zero wind. Require stronger upward flow through the full opening, equal inlet and flue rates, and agreement with conventional mesh panels. Compare local oxygen deficit with co-transported soot through ventilation, then cap the flue.

The [longer replay](../benchmarks/README.md#combustion-feedback-in-shared-air) compares recovery, competition and the separate Series model. No acceptance maturity change.

## Independent movement resolution

Run `movement_tests` or CTest `movement`. [Source](movement.cpp) checks exact pressure counts in an 8 × 4 × 4 m support, the signed 16 m² through-flow integral under reversal, and divergence below 10⁻¹⁰ m³/s on every transfer tile, including clipped supports with negative heat. The pressure solver's residual alone cannot check this reconstruction.

One half-metre hole must pass the inventory predicted by its measured volume rate. Replace it with a closed panel, check all tile rates, retain the previous observation and independently run a sealed tracer and heat control. A cap at x = 26 m must stop flow measured at x = 6 m in a connected duct. Hot repartition must reject an invalid deposit atomically, rebuild without stale responses, agree with fresh projection and later reuse fits. Repeated moving releases must close the world ledger. These are bounded [headless checks](../engine/README.md#independent-movement-resolution). [Dynamic benchmarks](../benchmarks/README.md#independent-movement-resolution) measure the separate risk of physically poor answers despite exact balance.

## Analytical smoke transport

Run `ctest --test-dir build -R "drift_air|shared_air" --output-on-failure`. The [analytical suite](drift_air.cpp) checks all 20,480 translated positions against an independent rational displacement oracle. Verify X width, density, half-box mass, one moving support and zero numerical work. Exercise overlapping contributions, arbitrary fractional queries, different speeds, both export directions, reversal without recovering lost mass and invalid input.

Check a 5% crossing into four receiver tiles in either direction. Repeat until the last of twenty equal slices enters, counting grid exports. Compare a suddenly covered pair of overlapping parcels and an existing donor against explicit numerical initialization at every half-metre address. Check rollback before and after movement, rejection of an oversized crossing and a thermal region taking 27 g from a 125 g box while leaving six moving pieces. Repeat with a solid wall and a 1 m² aperture. See [benchmark protocol](../benchmarks/README.md#analytical-smoke-transport).

## Compact atmospheric storage

Run `ctest --test-dir build -R shared_air --output-on-failure`. The [shared-air suite](shared_air.cpp) compares packed and compact direct execution against their own reference on both fixed and adaptive grids. Repeat with first-order and limited transport. Across eight 220-step comparisons, require exact per-address pitch and contents, total inventory, exports, cross-resolution transfers and pressure work after wind changes, wall edits and rejected deposits. Compact runs must perform zero packed rebinds.

Insert and retire children out of lane order before a distant record in XYZ order, three times for each resolution policy. Check the distant slot number, the single/partial/full populations, one local change per step, contiguous occupied slots in lane order, signed heat, snapshot isolation and cold recovery after late rejection. Reject compact storage without direct routing. See [the six-way comparison](../benchmarks/README.md#compact-atmospheric-storage).

## Persistent atmospheric addressing

Run `ctest --test-dir build -R shared_air --output-on-failure`. The [suite](shared_air.cpp) runs the R10f adaptive checks with both policies. Verify no repeated summaries or layout rebuild on a stable idle step, one dirty parent after one edit, reuse across unrelated insertion, independent snapshot advancement and retirement through export. Reject persistent mode without adaptive addressing.

Compare with full rebuilding after **every step** of two 220-step trajectories with and without limited reconstruction. Exercise a pinned region, separated signed sources, wind changes, geometry insertion and removal, delayed contraction and late invalid deposits. Require exact cell pitches and contents at every half-metre address in the 16 × 4 × 4 m domain. Compare transfer counts, exports, pitch crossings, region sizes, solves and builds. Inspect state immediately after rejection and continue both histories. See the separate [timing protocol](../benchmarks/README.md#persistent-atmospheric-addressing).

## Adaptive atmospheric inventory

Run `ctest --test-dir build -R shared_air --output-on-failure`. The [same suite](shared_air.cpp) checks a weak 1 µg tracer under exact half-metre translation for 384 m and back without pinned boxes. Verify the centre, width, concentration, occupied records and absence of pressure work each step. Check 32 alternating injections and condensations, partial-volume queries, splitting ahead of movement, uniform warm interiors with active pressure and conservation of a trace below both detail floors. Advect ±0.1 J into different children of one parent. Require both signed subtotals to survive ten stationary steps.

Exercise a wall bisecting a coarse parent, open one 0.25 m² tile and require positive through-flow and tracer delivery. Check wall removal, bounded operator retention on contraction, unsupported pitch and rollback of an excessive deposit after a proposed geometry and resolution change. The [fractional-step benchmark](../benchmarks/README.md#adaptive-atmospheric-inventory) measures dispersion separately.

## Shared exterior atmosphere

Run `ctest --test-dir build -R "shared_air|thermal_flow|implicit_flow" --output-on-failure`. [Shared inventory tests](shared_air.cpp) check complete transfers into coarse cells followed by equal-area return to four or sixteen children, including signed heat. Advance a pulse exactly one half-metre cell per step over 384 m and back. Require one occupied cell, no pressure work and no exports. Check a linear slope against its integrated outgoing slice, then reverse repeatedly and independently close the budget without negative smoke.

Use actual slabs to test zero penetration, removal while retaining inventory, and the effect of a plug 20 m downstream in a continuous duct. Reject a donor overspend, a wall inside coarse storage and a late excessive deposit while preserving the last committed solution. Compare the extended half-metre grid with [R10d](thermal_flow.cpp) over 100 heating, cooling and reversing steps. Require energy and smoke balance, matching integrated flux and matching exports. Test heat entering coarse exterior air and inducing upward flow.

The [longer driver](../benchmarks/shared_air.cpp) checks the same accounting on every tick, including a one-way tracer isolation experiment. It requires smoke to return from the receiving chamber and requires the sealed control to remain clear.

## Continuous thermal feedback

Run `ctest --test-dir build -R "thermal_flow|implicit_flow" --output-on-failure`. [Feedback checks](thermal_flow.cpp) use one heated cell on an impermeable floor as an independent oracle. With four lateral returns and a top outlet of equal area, four fifths of the unconstrained upward rate leaves through the top. Verify heat and tracer spend exactly the corresponding fraction. Check that cooling reduces the next outflow. Compare fixed outer flux with [R10c](implicit_flow.cpp) and require zero exported excess during the still-air control.

Check signed wind, reversed heating, a second heat source, geometry replacement, equal driving energy at two inventory pitches and exact blockage across a complete slab. Over 160 steps compare retained, warm, split and fitted responses against fresh projections from the same starting inventory on each step. Sum exterior air flux independently and close the heat budget. Reject a late excessive deposit, a perimeter slab and an unstable donor spend. Compare retained operator identity, flux, inventory and subsequent advancement with an untouched copy.

The [driver](../benchmarks/thermal_flow.cpp) also compares independently evolving histories. Each fit threshold is a relative forcing residual. Physical errors and resource discrepancies are measured separately.

## Independent atmospheric movement

Run `ctest --test-dir build -R implicit_flow --output-on-failure`. [Headless checks](implicit_flow.cpp) exercise the opt-in [provider and passive inventories](../engine/README.md#independent-atmospheric-movement). The reference clients retain Series.

- Check analytical calm, wind and reversal at 512 m and 10 km. Verify zero cells after queries. Compare a compact grid wall with eight conventional mesh panels and require shared solution identity. Check shelter, bypass, odd symmetry and wind rescaling. Insert a second wall 384 m away, warm only the first region and preserve the second allocation and velocity.
- Integrate six sampled face velocities independently around each test cell, including the boundary back to background, at 0.5, 0.25 and 0.125 m. Require a signed speed sum below 1e−9 m/s. Compare through-flow along a 24 m duct with a closed end, a quarter-metre slit, both ends open and a downstream plug. Test a sealed compartment with smoke.
- Check one-step upwind fractions analytically and independently sum exported and retained smoke and signed energy. Test a fully blocked tile with finer inventory, retirement with remaining tracer and failed overspending. Reject incompatible geometry, invalid temperature, insufficient horizontal margins and excess workspace with the old solution intact.
- Compare equal warm and cold departures. Sample actual air heated by a 72 °C material with no combustion. Verify upward motion, repeated-input reuse and unchanged source checkpoint bytes. This is a one-way handoff.

The [experiment](../benchmarks/results/README.md#independent-atmospheric-movement) treats finite padding and tile-averaged openings as approximations. It does not test long-term coupled fire behaviour.

## Regional pressure invalidation

Run `ctest --test-dir build -R "regional_pressure|pressure_reuse|air_material" --output-on-failure`. [Regional tests](regional_pressure.cpp) compare all three forcing paths with the original full Series step across 180 ticks of boundary changes, wind, regrids, source motion, restart and eviction. Require equal face fluxes and inventories every tick and identical checkpoint bytes at intervals. Check pressure work saved and wake propagation. Retain the remote trace during a source insertion 384 m away, heating and panel insertion. Verify that a fully closed patch seam blocks wakeups even across a neighbouring regrid. Removing the wall reconnects both heat and pressure.

Compare approximate regional steps against fresh solves from their own starting state. Tighten the tolerance during the sequence and check the [internal face bound](../engine/README.md#reusing-atmospheric-pressure) on the gentle, uncapped transfers. Reject incompatible policies. [Receiver tests](pressure_reuse.cpp) force a late material failure after staged pressure work and require the earlier cache, gas, materials and diagnostic sample to survive. [Population and numerical experiments](../benchmarks/results/README.md#regional-pressure-invalidation) measure complete costs separately.

## Atmospheric pressure reuse

Run `ctest --test-dir build -R "pressure_reuse|draft_site" --output-on-failure`. The [engine-only checks](pressure_reuse.cpp) cover implicit air, cold solves, expiry, drift, topology, weather, source changes, eviction, restart and incompatible policies. Compare every step with a full solve from the same state. Check the internal face error bound under gentle forcing, boundary heat, zero sweep counts on hits, unchanged default results on misses and independence from observations. Require continuing fuel, smoke, oxygen and solid transfer on hits. Reject an unstable film after preparing pressure without publishing the attempted change.

The [lab test](draft_site.cpp) forks the sealed R9c history. Check opposing flow at the breach, positive shaft flow, return of stored heat after shutdown, both timber accounts and nonzero cache use. Compare source temperatures within 0.05 °C and shaft rates within 0.002 m³/s over this sequence at tolerance 0.0001. [Separate measurements](../benchmarks/results/README.md#atmospheric-pressure-reuse) enable reuse from ignition.

## Atmospheric material exchange

Run `ctest --test-dir build -R "air_material|draft_site" --output-on-failure`. The engine-only [contact tests](air_materials.cpp) compare a full face with a fractional tile and an analytic first-step energy. Check one, sixteen and one solid regions against the same gas spacing. Reverse a hot face, remove the constraint, check coarsening while the hot owner stays parked and reject duplicate identities, stale geometry and an unstable gas update. Five one-sided heating trials check energy over 1,200 ticks each.

The [paired tests](draft_site.cpp) retain every layer through a lift, parked interval, cross-provider restart and translation. They check LAB1 migration, reject a valid material from the wrong tick under a repaired checksum and force a failed control step after staging the adaptive materials. Repeat a sealed burn with insulated panels. After shutdown compare a continuous run with fresh air heated only by the same solids and a cold control. See the [results](../benchmarks/results/README.md#atmospheric-material-exchange).

## Air Lab

Run `ctest --test-dir build -R "draft_site|cabin_air|independent_smoke" --output-on-failure`. [Paired tests](draft_site.cpp) advance the same initial sheets and charges through separate standalone oracles. Switch the inspected history every tick, query the selected face and save repeatedly. Both air histories must match their standalone bytes after heating and breaching. Compare the sum of resolved transfers to each solver's own aperture query. Check opposing signs, reclosure, panel holding, relocation, feed changes, wind, rebuilding after cross-provider load and continued simulation. Reject a mismatched mode, corrupted bytes, a malformed second fuel account with repaired checksum and a control failure after the series step was staged.

On Windows play [both clients](../games/clearing/README.md#air-lab). Focus the opening, compare views while paused, inspect heat, soot, oxygen and airflow, disable the arrows, save and restore, reverse wind and change arbitrary wall and roof panels. Pending data must never draw stale arrows. See [paired measurements](../benchmarks/results/README.md#air-lab).

## Adaptive cabin boundaries

Run `ctest --test-dir build -R "cabin_air|independent_smoke|draft_site" --output-on-failure`. Engine-only builds omit the client check.

- [Cabin](cabin_air.cpp) branches a sealed burn into continued closure, cap removal, cap plus inlet, a wall breach and a doorway with wind reversal. Require opposite signs across the two halves of a single hole and increasing flow through 1/8, 1/2 and full windows. Validate fuel, oxygen, soot, field energy, air and the independently accumulated outer heat flux. The existing AirField control owns solid heat and accepts whole panels.
- Remove a roof panel between adaptation ticks, then replace it with smoke already outside. Integrate the trapped gas over the known fixture volume using half-metre samples after extinguishing. Require unchanged inventories during windy cooldown and exact ISM1 continuation with resupplied mesh geometry. Also test a divider on an 8 m patch seam, snapshots, invalid requests and an idle field.
- [Tracer only](independent_smoke.cpp) starts with a 1 g/m³ concentration difference. Overlapping grid and mesh blockers leave a 0.5 × 0.125 m strip. Check the first receiver against the analytical mixing cap and require zero transfer behind the adjacent covered tile.
- [Construction](draft_site.cpp) passes identical physical placements through both game providers, removes and restores an ordinary wall panel, then installs a shaft. Compare independent saves byte for byte and require an unchanged host checkpoint. This also guards against spending playable fuel during comparison.

[Recorded measurements](../benchmarks/results/README.md#adaptive-cabin-boundaries) include the limits of the behavioural control.

## Atmospheric patch storage and activity

[Independent smoke tests](independent_smoke.cpp) check empty support, sparse gas and soot, immutable dense heat pages, early pressure settlement and reactivation, new sources between adaptation passes, and current-tick boundary accounting. Compare local projection against direct traversal including two cold restarts, checking full motion samples and canonical bytes. Reject invalid tolerances before publication. Existing clipped domains, tracer-only transfers, checkpoint failures, inventory and mapping controls remain in place.

[Longer experiments](../benchmarks/README.md#atmospheric-patch-storage-and-activity) check R8n restart bytes for the exact path and measure inventory and probe differences separately for the optional approximation. [Results](../benchmarks/results/README.md#atmospheric-patch-storage-and-activity).

## Wood fire and atmospheric scale

- [Draft site tests](draft_site.cpp) start with the shaft already installed, debit all three bundles and verify added water, reference mass, gross heat, drying and heat destinations. Change feed, cycle partially used stock, load and continue byte identically. Reject saves from the wrong scenario in both directions and reject invalid selection, feed and stock with a recomputed checksum. Check that rejection leaves the live state intact.
- Compare 360 seconds of sealed and vented burning, follow the open branch through depletion, revisit the spent bundle, then ventilate the sealed branch and check oxygen recovery. [Play both versions](../games/clearing/README.md#wood-fire) to check the flame, section, fuel indicators, panel editing and save feedback.
- The longer [benchmark commands](../benchmarks/README.md#wood-fire-and-atmospheric-scale) check inventory residuals, production and cold restart under the series policy. [Measurements](../benchmarks/results/README.md#wood-fire-and-atmospheric-scale) separate overlap and cooling accuracy from the observed cost.

## Boundary heat and recovery

- [Independent smoke](independent_smoke.cpp) solves the single-cell pressure recurrence analytically. Check roof drive, pressure, lateral transfer and mixing on hot and cold gas. Verify one-metre interior and exterior tracer transfers with no carrier disturbance. Check insulation, open-face refinement, empty fields, invalid policy rollback, diagnostics parity and restart through regridding.
- [Air field](air_field.cpp) seals a timber enclosure with a capped shaft and a low panel. Use a finite reference charge for six minutes. Remove both panels and continue for one minute against the unchanged branch from the same save. Check oxygen recovery, combustion, upward draft, smoke containment and clearance, per-step conservation and measured exports. Run `build/air_field_tests.exe --fuel-room` for [readings](../benchmarks/results/2026-12-25-r8m-room.csv).
- [Draft](draft_site.cpp) compares observed steps against exhaustive unobserved solves. Verify export increments, identical state and a cleared reading on load. Played both [clients](../games/clearing/README.md#draft) through open, sealed, shaft, cap, paused load, cooldown, relighting, reversed crossflow, smoke display and fire relocation.
- [Longer runs](../benchmarks/README.md#boundary-heat-and-recovery) enforce inventory checks independently of local temperature, optical and recovery measurements. The historical plume isolation and relocation checks retain the R8k limits.

## Fuel mass and thermal refinement

[Independent smoke tests](independent_smoke.cpp) cover the 75 g reference charge, added water, reduced oxygen, oxygen supply limits, depletion partway through a tick and restart with the caller retaining the fuel conversion. Check separate receipts against analytical totals. Verify nonnegative inputs, valid shares, positive usable heat, optical path length and rejection of invalid refinement controls without publication. Compare carrier masses and every signed flux with and without soot. A clean source needs no smoke grid.

[Forge checks](clearing.cpp) bound the red, green and blue response at the existing hot start and retain the energy, move, cooling, melting and save checks. Both clients were played through rack transfer, partial melt, cooling and reload. The [screenshots](../games/clearing/README.md#forge) show the new response. Draft still uses the earlier air implementation.

Run the [longer comparisons](../benchmarks/README.md#fuel-mass-and-thermal-refinement) separately. The reference burner retains its original [limits](#variation-driven-condensation). Do not translate the old tracer limits to grams. The new studies report disagreements and conservation independently. They do not certify physical accuracy.

## Plume accuracy and transfer maps

The default [independent smoke checks](independent_smoke.cpp) compare direct, cached and locally rebound transfers through clipped boundaries, near depletion, changing sources and cold reconstruction. Require identical checkpoint bytes across mapping methods, both reused and rebuilt ranges in a single change, and shared topology alongside different cell counts. Compare all carrier masses and face transfers with smoke enabled and disabled. Reject bad scales and stale replay input without changing the field.

The longer [isolation and relocation checks](../benchmarks/README.md#plume-accuracy-and-transfer-maps) run separately. With a prescribed coupled layout check temperature, oxygen and heat export parity. With matching tracer cells also check smoke probes and export within 10⁻¹². Require exactly equal mass and flow vectors for each aligned and independent pair. Compare the calibrated independent variant against the five existing [R8h limits](#variation-driven-condensation). The separate clipped relocation checks four numerical limits and repeated eleven-step reloads. The minute-60 return uses a different reference and reports discrepancies independently.

## Independent smoke transport

Run CTest `independent_smoke` or [independent_smoke_tests](independent_smoke.cpp). Hand-built ISM1 fixtures use a positive uniform air departure and a known unit of tracer. A sealed floor leaves five equal outward faces on a single carrier cell. Check the expected bottom, top, lateral and exported tracer amounts, including the halfway vertical interpolation. Clipping a nominal 4 m cube to 3 m gives area fractions 4/9, 2/9, 2/9 and 1/9. Reverse the grid mismatch to check cancellation inside one tracer support. Remove all carrier departures to isolate diffusion. In a nearly evacuated cube, check the reconstructed demand exceeds the upper donor inventory and only that inventory transfers.

- A negligible heat pulse with smoke in a sealed domain leaves one air cell while smoke remains resolved and spreads. A clean source never allocates a tracer grid.
- In a clipped 29 × 7 × 29 m domain, move and remove sources. Compare carrier levels, inventory and point readings exactly against otherwise identical fires with zero smoke production. Hold old snapshots and check byte continuation through regrids, invalid sources, corrupted records and a valid checksum with an invalid tracer index.
- Split an existing coupled control, compare inventories and sample smoke before stepping, then compare transport while both partitions are still identical. Later changes in spatial approximation require [separate accuracy measurements](../benchmarks/results/README.md#independent-smoke-transport). These checks establish conservation and the specified interpolation on the fixtures. The separate [R8g diagnostic](../benchmarks/results/README.md#independent-smoke-transport) misses the existing R8h limits. They do not certify the physical velocity inside a coarse cell.

## Atmospheric history and local graphs

The default [condensed tests](condensed.cpp) exercise both scalar and gas owners. A local addition precedes a distant source in traversal order. Hold the old snapshot and check actual patch and interface identity at the distant boundary. Check a different allocation at the addition, compare against fresh reconstruction across movement and shutdown, and verify the held bytes. Include clipped domains smaller than a patch.

The diagnostic fixtures isolate temperature, oxygen and smoke and combine heat with smoke. With two independently sufficient channels neither should be necessary. A tiny positive burner power below the change in the ambient temperature reading permits tracer isolation. Check source priority, deeper sibling holds even at ambient, release hysteresis, empty fields and observation without mutation. The [long runs](../benchmarks/results/README.md#atmospheric-history-and-local-graphs) additionally check conservation every tick and compare minute checkpoints. Restart parity tests implementation consistency. They cannot establish long-term physical accuracy.

## Variation driven condensation

Run `ctest --test-dir build -R condensed --output-on-failure`. The [R8h test](condensed.cpp) checks a 100 m insulated cube at 30 °C. Its 125,000 initial 2 m heat records merge into one with exactly 21.6 GJ above ambient. Inject heat locally and compare the far corner with a held snapshot. A separate uniform air cube condenses eight 32 m records into one. An empty field needs no mesh. A single heat pulse creates one record and then six. Check the five unobstructed faces against the analytical two-step result. Preserve a 10⁻²¹ J pulse through 80 steps, and exercise conservation and exact restart with unequal supports, clipped boundaries, opposite corners and source movement. Reject invalid positions, corrupt and incompatible checkpoints and over-budget construction.

The [longer checks](../benchmarks/README.md#variation-driven-condensation) require air, oxygen departure and smoke residuals below 10⁻⁶, 10⁻⁶ and 10⁻⁷ respectively and heat residual below 10⁻⁴ J. The paired fixtures use the R8g experiment limits of 0.1 K, 10⁻⁵ oxygen fraction, 100 J heat export and 0.001 smoke export differences. Require the wide pair to cross 0.001 cumulative smoke export within one tick of the control. Checkpoints must reproduce every subsequent byte for eleven steps at each sampled restart. The tests cover bounded cases and a finite set of probes.

## Local pressure scheduling

Run `ctest --test-dir build -R regional_air --output-on-failure`. [Scheduling checks](regional_air.cpp) cover zero work in empty air, a 10⁻⁸ W pulse that retains heat through quiet ticks and subdivision changes, scheduled wake on tick index 16, immediate relighting, observer-independent probes and full fallback under wind reversal. Compare a moved source, shutdown and relight across partial edge pages. Require exact restart under the same schedule and check pressure rows ≤ scratch rows ≤ resident rows.

For [longer paired runs](../benchmarks/README.md#local-pressure-scheduling), compare the local policy with the full regional control every tick. The local policy deliberately changes the pressure boundary and update cadence. Require absolute residuals below 10⁻⁶ for air and oxygen, 10⁻⁷ for smoke and 10⁻⁴ J for heat. Track peak differences in sampled temperature, oxygen, density and smoke, integrated smoke export, stored heat and energy export. The fixtures check temperature below 0.1 K difference, oxygen fraction below 10⁻⁵, stored heat below 100 J and exported smoke below 0.001 difference. At one-millionth power also require less than 0.002 K and 10⁻⁶ oxygen difference and less than 1% of cumulative production for differences in retained heat and exported smoke. These are experiment gates inherited from earlier tail comparisons. They establish no general pointwise error bound.

## Independent air pages

Run `ctest --test-dir build -R regional_air --output-on-failure`. The [test](regional_air.cpp) checks sparse batch replacement and removal against an ordered map, including both extreme keys. Duplicate and descending keys must fail. Keep old readers through complete retirement and check final release with a weak pointer.

Compare 270 steps against packed multiscale air, including partial edge pages, source changes, wind reversal from calm to negative flow and cold restart. Check AIR v2 bytes, full heat aggregates and clipped queries each step. Split a heated 2 m support, hold the previous reader, reload the edited field into the reference and compare eleven further steps. Verify the same-page logical address after earlier offsets shift, distant allocation identity, neighbour gas sharing and return to empty. Reject malformed data, other modes, parked sheet slots, invalid edits and an over-budget pressure expansion without partial publication.

[Workload switches](../benchmarks/README.md#independent-air-pages) run longer paired cases separately. This checks equivalent discrete evolution on the covered inputs. Both paths share policy and source physics. Physical accuracy still depends on the [multiscale controls](#multiscale-air).

## Local air topology

Run `ctest --test-dir build -R air_field --output-on-failure`. The [field test](air_field.cpp) compares local reconstruction with the full reference, including ordered face endpoints, axes, areas, distances, rates, thermal aggregates and serialized state. Exercise source movement, partial edge pages, wind, a cold restart and retirement of the last pages. Reject duplicate panel placement and compare the next step. With distant inhibited sources, splitting a single metre block must shift later offsets by seven while preserving the remote topology generation. A cold page with no heat must add no heat summary. Uniform gas must round-trip exactly through both sizes of merge. An isolated 10⁻²¹ J contribution must survive summation. After the last inhibited source is removed the field must return to zero pages, cells and faces.

The [fixed edit](../benchmarks/README.md#local-air-topology) checks that the same five pages rebuild as more unaffected pages are added. Count rebuilt and retained faces and rows together and compare with the published population. Report the complete step alongside local timings. Retain the [multiscale checks](#multiscale-air) for arrival, mixed interfaces and accumulated error.

## Multiscale air

Run `ctest --test-dir build -R air_field --output-on-failure`. The [field tests](air_field.cpp) compare both sparse modes with exhaustive adaptive transport through all eight layouts. The R8c tolerances remain in force wherever 2 m cells are disabled. For the approximate open fixture, require cumulative smoke export within 0.001 at each tick. Final maximum temperature, tracer, oxygen fraction and lift differences must stay below 0.1 K, 0.0001, 0.00001 and 0.001 m³/s respectively. Against uniform 0.5 m cells, retain the R8b open gates for arrival (0.5 s), peak export difference (0.001) and final relative export error (3%).

- In a 36 m field check fewer flow cells, pressure face distances, complete face area on each side, thermal totals, departure bounds at the burner and ledger closure. Move the burner onto an aggregate between maintenance ticks. Try wind, a rejected duplicate panel and a valid panel independently.
- Compare checkpoint bytes after reload and a subsequent step with cached gather and exhaustive face loops. Exercise an empty field, two distant fires on disk, mixed sizes and panel contacts. Reject truncated data, invalid keys, duplicate keys and incompatible format tags. Recompute checksums when testing structural errors.
- The separate [duration trial](../benchmarks/README.md#multiscale-air) checks conservation every tick, compares the next step after restart every simulated minute and tracks peak differences against R8c. The four-fire limits are 0.001 cumulative smoke export, 100 J stored heat, 0.1 K source temperature and 0.00001 source oxygen fraction. The weak perturbation variant additionally requires 2 m cells at each minute, temperature and oxygen differences below 0.002 K and 0.000001, and peak energy and smoke discrepancies below 1% of the respective full-burn production. These are fixture-specific comparisons.

## Sparse atmosphere and summaries

Run `ctest --test-dir build -R "summaries|air_field|draft_site" --output-on-failure`. See the [measurements](../benchmarks/results/README.md#sparse-atmosphere-and-summaries) for reproduction commands.

- [Scalar and index checks](summaries.cpp) exercise a 2 × 2 floor with one corner present, snapshot retention, movement, a stored zero, missing detail, pruning, repeated split and merge, clipping across negative coordinates and extrema replacement. Compare arbitrary queries with exhaustive intersection for 1, 4, 8 and 16 m base pitches. Reject duplicate and overlapping edits before publication.
- [Air checks](air_field.cpp) start in a 512 m cube with prescribed wind and no flow records. One step at 21 kW deposits exactly 1,050 J into 0.125 m³. A half-cell query accounts for 525 J. Move the fire, extinguish it and relight in reverse wind while the first disturbance continues. Place and remove a panel in equilibrium. Compare a growing 36 m patch against exhaustive transport through edits and reversal. Check the sparse restart with an explicit large file budget.
- Compare 400 steps in all eight Draft layouts against the exhaustive adaptive control. Check net smoke export every step, then cell temperature, smoke, oxygen, lift and thermal totals. The original fine-grid arrival and export gates remain active on the adaptive reference. The large extent sweep changes horizontal extent only for its first four rows. It is a finite propagation experiment.

## Open fire scaling

The [field test](air_field.cpp) checks the 72 × 72 × 6 m calm patch, clear record counts, extent and volume rejection, and full-power ignition at 144 distinct sites in a smaller checkpointable field. It compares the next step after restart with exhaustive transport. A 145th burner must fail both advancement and encoding without changing prior state. Run the [separate benchmark](../benchmarks/README.md#open-fire-scaling) to measure interaction between sources and the cost of different spacing.

## Atmospheric propagation and cooldown

Run the two [atmosphere tests](#adaptive-atmosphere) and `build/air_field_tests.exe --front` for the [R8b measurements](../benchmarks/results/README.md#atmospheric-propagation-and-cooldown). The fine run, old reactive policy and new adaptive policy use the same burner, transport and time step. Compare cumulative net export at every tick for 20 s. Arrival means the first 0.001 tracer units across the entire outer boundary. In calm open air require arrival within 0.5 s of fine, a peak absolute discrepancy below 0.001 units, final relative discrepancy below 3% and improvement over reactive on both timing and peak error. These are regression limits for this fixture.

- Turn the open source off and continue for five minutes. Check all four balances every tick, recovery of all 216 coarse flow cells, lower retained bytes and residual smoke. Restart and relight. Compare with an exhaustive solve. The benchmark also repeats the three resolutions for the shaft, +0.6 m/s wind in the open and a sealed enclosure.
- Start a calm 12 × 6 × 12 m patch with two panels and 18 clear tracer records. Compare saved bytes against exhaustive steps at rest, on ignition away from the maintenance cadence, through propagation from a corner, a panel swap and forced wind. Require actual face skipping and wake-up.
- The [construction test](draft_site.cpp) compares layout edits with canonical adjacency reconstructed from a checkpoint and subsequent exhaustive evolution. Verify both face ordering and rates. A single lifted square on refined support touches four face keys. Regridding can still rebuild the graph.

## Adaptive atmosphere

Run `ctest --test-dir build -R "air_field|draft_site" --output-on-failure`. The [engine test](air_field.cpp) supplies boxes and a burner directly. The [client test](draft_site.cpp) builds through the two hosts' common [construction interface](../game/terrain/draft_site.cpp). [Play it](../games/clearing/README.md#draft) to inspect the maps and move the source.

The table and reversal figures below record the original R8 run. For R8b timing and smoke results see [propagation and cooldown](#atmospheric-propagation-and-cooldown).

Start each separate 20 s test at 12 °C, 20.90% oxygen with 18 MJ available, a 21 kW nominal fire and zero imposed wind. The floor is sealed. Use the low west opening as makeup air for both shaft cases. All temperatures here are **source-cell air**. Real-world temperatures, ignition and exhaust rates are uncalibrated.

| Geometry | Air °C | Oxygen % | Local smoke units/m³ | Signed upward flow at 3 m, m³/s |
| --- | ---: | ---: | ---: | ---: |
| Open | 101.45 | 20.24 | 0.334 | 0.348 |
| One wall | 102.54 | 20.23 | 0.336 | 0.342 |
| Four walls | 140.53 | 19.94 | 0.415 | 0.325 |
| Roof fitted | 171.95 | 19.68 | 0.584 | 0.000 |
| One gap | 161.08 | 19.76 | 0.571 | 0.001 |
| Opposing gaps | 147.20 | 19.87 | 0.519 | 0.012 |
| Open shaft | 110.48 | 20.17 | 0.330 | 0.483 |
| Capped shaft | 155.19 | 19.81 | 0.546 | 0.006 |

- In the two-gap case apply +0.6 then −0.6 m/s imposed drift for 10 s each. West opening flow changed from +0.900 to −0.938 m³/s on the X axis. The fixed 3 m probe integrates a 1 m² horizontal patch halfway up the shaft when present. A capped passage still permits redistribution.
- Five sealed minutes reduced the source reading to 16.22% oxygen. Air just beyond the timber reached 12.0022 °C with zero tracer. Removing all panels left the inventories unchanged. After 50 s open with the fire still enabled the source read 20.23%. Check combined heat including timber, air quantity, oxygen consumption and tracer production against net exports with tolerances of 0.0001 J and 0.0000001 quantity units.
- Match four 0.125 m³/s transfers against a uniform 0.5 m/s flow over a square metre split four ways. Check coarsening after removing barriers from an unperturbed field. Reject unsupported and duplicate sheets atomically. Compare saved bytes and the next step in all eight layouts.
- Reconfigure one evolving field while another receives extra passive queries. Use grid and mesh presentation in the two runs. Check identical checkpoints, moving a heated panel, recovery with the panel held, corrupt input rejection and continuation. The cabin and R7b retain their previous controls.
- Run `build/air_field_tests.exe --bench` for the [fixed and adaptive comparison](../benchmarks/results/README.md#adaptive-atmosphere). The independent reference here is a finer partition of the same numerical model. It tests discretization differences. The uniform-flow calculation and conservation checks supply separate analytical checks.

## Structural heat exchange

Run `ctest --test-dir build -R "^(thermal|wall_trial)$" --output-on-failure`. Launch the [wall exercise](../games/clearing/README.md#structural-heat-exchange) to inspect the readings. [Boundary assumptions](../docs/Environmental_and_Resource_Systems.md#structural-heat-exchange) define the scope.

- [Thermal test](thermal.cpp) splits a 1 m cube into 0.25, 0.50 and 0.25 m layers. Check 6 m² exposed, three signed film transfers of −50, +25 and +50 J and the subsequent conductive step against 80 W/K contacts and the original uncached solver. Reject stale support, invalid films and unstable steps without publishing.
- [Village test](wall_trial.cpp) uses one closed cooking cabin in daylight, then switches to night at removal. Run each stage for 3,600 steps at 60 Hz. Check both broad areas against 219 × 338 cells at 1/128 m, mask the indoor floor strip, retire the shell share throughout, and compare both placements without advancing time. Check the wind response and zero room transfer on the trestles. An extra synthetic heat pulse in a copy reverses the flow on return. Compare room temperature with an otherwise identical unheated control.
- With 20 lots, reject a late invalid opening count before the first panel changes. Verify the previous snapshot, signed totals, exact region state and byte-identical next step after a smoky save and reload. Reject a mismatched heat account even with valid file checksums. A fresh wall village checkpoint was 353,252 bytes. Both clients also loaded original HOT v11 saves during manual play.

Both providers produced the following rounded readings on the development desktop. The original inner face points up on the trestles.

| End of stage | Original inner °C | Original outer °C | Cumulative room to panel kJ | Cumulative panel to outside kJ |
| --- | ---: | ---: | ---: | ---: |
| 60 s installed by day | 12.064 | 12.000 | 2.90 | 0.00 |
| 60 s outdoors at night | 11.626 | 11.584 | 2.90 | 41.05 |
| 60 s reinstalled at night | 11.944 | 11.239 | 15.65 | 60.13 |

Mass stayed at 664.07 kg. The combined energy residual at the three checkpoints was below 0.000001 J in both clients against a 0.0001 J tolerance. This checks accounting. The film coefficients and gradient approximation have no experimental calibration.

A local headless timing with 20 mixed lots, 30 warmup ticks and 600 measured ticks took 0.229 ms/tick with the original shell and 0.345 ms/tick with panels on grid. Mesh took 0.226 and 0.354 ms/tick. These are single-run averages for simulation, excluding startup, edits and drawing. All panels still update every tick. The shared stencil avoids repeated contact discovery but each lot stages an owner and visits the exposed regions.

## Removable wall

Run `ctest --test-dir build -R wall_trial --output-on-failure` and `cmake --build build --target wall_check`. [Play it](../games/clearing/README.md#removable-wall) in both clients.

- [Headless trial](wall_trial.cpp) compares all 2,220,660 cells of the west panel's bounding box against the original stamp lookup. Material classification coalesces timber and masonry independently of colour detail. Inject 10 J locally, then compare identity, mass, volume and every heat region across placement, restoration and checkpoint reload. Reject repeated moves, an occupied destination, mismatched owner IDs on load and loading into the ordinary village. Confirm the old owner and unrelated plots remain readable.
- Check a walk and a ray through the bay. The projected west collision barrier splits into two occupied spans and condenses to one after restoration. Check the aperture, signed flow, local and remote edits, rain obstruction, airborne smoke checkpoint and furnished scene capacities. Compare two copies over 90 steps at 60 Hz. Only one has the opening. Both start with 40 m³ at 16 °C below 35 m³ at 36 °C and 1.6 units of tracer in the upper layer.
- [Vulkan check](../client/diagnostics/wall_check.inl) looks down at the grass with the fireplace and panel behind the camera. Measure mean red code in a central 64 × 64 patch. Check the open image against exhaustive lights and compare the entire reinstated image against the initial frame. Repeat an edit and restoration in the overview on a neighbouring plot. Require a single instance write for each edit.

On the development desktop, grid and mesh measured 3.846 and 3.843 m² clear area in the existing 2.4 m wall scan. The small difference comes from surrounding snapped and continuous trim. Initial exhaust was 4.76 and 4.75 m³/s. Both produced westward smoke. Mean air temperature after 1.5 s was about 23.82 °C open versus 25.16 °C closed. The sheltered bucket gained no water. Reinstallation resumed capture.

The grass patch rose from 23.43 to 38.38 in both games and returned to 23.43. Local scene uploads were 13,440 B grid and 115,520 B mesh, plus one 112 B instance. The remote edit uploaded 179,200 B of scene data in each client. These counts cover geometry publication in the paused check. The fixed plot is still rebuilt on CPU, regional selection rebuilds its index and the placement pass still visits all components. No sustained edit throughput claim follows.

## Regional fields and visibility

[Region tests](regions.cpp) cover two independent services.

- Paint a single corner of a solid 16 m cube at 8/1024 m pitch. Demand exactly 8,589,934,592 occupied positions before the cut, one fewer after it and a return from four leaves to one after repair. An independent thermal slab at 1/1024 m pitch must leave the original material untouched. Check mixed solids, opaque rule and unavailable tokens, invalid edits, retained snapshots and 150 overlapping edits against a small dense array. [Carpentry](carpentry.cpp) compares a reconstructed flue course against its source cells.
- Query groups with 8, 16, 32 and 64 m base sizes. Check an object spanning a boundary from outside its home bucket, whole-root rejection, duplicate IDs and exact candidate lists against direct light distribution.

Run `cmake --build build --target module_check` on Windows for R5b. This extends the [original control](#modular-village) to eight paths. Sample a paused camera every 16 frames during 320 warm-up frames. For each pose, require the first path to repeat exactly after the others. Compare all four regional images and both flat cullers pixel for pixel to Full. Only GPU + LOD intentionally changes detail. The window title identifies each pass. Report group and part tests, retained index payload, first construction time and CPU selection plus draw recording separately. Compare the lane, whole village and rejected view before drawing conclusions about group size.

## Direct lighting

[Headless tests](lighting.cpp) exercise source ordering, attenuation, blocked paths, candidate selection and invalid inputs. Run `build\torch_bench.exe` for the [CPU stress test](../benchmarks/torches.cpp). Compare exact RGB, ray and contribution counts at 64 receivers across a wall with a doorway. Alternate the order of exhaustive and cached queries over five batches. Measure generation and index construction separately. Include 3 m spacing at full and tenth activity, then cluster weak sources together. The stress test distributes sources directly to tiles. Payload omits scratch storage, capacity overhead and allocator costs.

Run `cmake --build build --target light_check` for R6. Both clients advance 180 ticks and pause. At fixed 16 m regional visibility, alternate Tiles and All across nine views, allowing five warm-up frames and timing 20 direct frames per method. Check the full capture outside timing, unchanged encoded state, zero repeated source writes and identical sampled shadow and contribution counts. Compare mean red code in the central 64 × 64 pixels with the door open, shut and fire out, then with a lamp behind the observer before and after crossing into the next plot. This tests relative spill and obstruction. The patch value is display-encoded and has no photometric calibration. See [measurements](../benchmarks/results/README.md#regional-visibility-and-lighting).

## Modular village

The [carpentry test](carpentry.cpp) runs without Vulkan. It checks retained stock against exposed quad centre samples, floor volume and inclusive edges, the vertical chimney passage, transformed bounds of both tiers, conservative edge contact, sliding door and lamp isolation, optional canopy placement, remote proxy tagging and the village record in both games.

On a Windows Vulkan desktop run `cmake --build build --target module_check`. The [R5 runner](../client/diagnostics/module_check.inl) needs multi-draw indirect, first instance support, timestamps and direct presentation. Each client starts a fresh paused 20-house village. The seven views exercise the porch, closed door, inside with the door and window open, extended canopy, lane at night, overhead and facing away. Full issues one direct draw per part. CPU tests the transformed bounds and draws survivors directly. GPU emits one command per candidate in order with zero indices for rejected parts. GPU + LOD also chooses the simplified range if the nearest point on the bounding box exceeds 18 m.

- Compare CPU and GPU selection counts and triangle counts. Compare **every pixel** with the complete full-detail image in each client. Check encoded village bytes before and after each mode. Reject invalid index counts before publication. Repeating the placement list must write zero records.
- Log the separate LOD differences as changed pixels and as pixels with an RGB channel differing by more than four code values. The latter is a diagnostic. Turning culling on at equal detail has zero tolerance.
- Rotate the starting path by view. Warm up five frames, then record 20 frames at 1920 × 1080 without HUD, stepping or image readback. The subsequent image capture is untimed. GPU timestamps include selection, raster and world shading. Total measures draw through retirement including FIFO pacing. Separate publication covers the scene update once per view.

### R5 results

2026-12-24 on RTX 4070 Ti SUPER, Windows, direct Vulkan FIFO, three images. See [grid](../benchmarks/results/2026-12-24-r5-grid.csv) and [mesh](../benchmarks/results/2026-12-24-r5-mesh.csv). Full-detail culling matched every image. Every path preserved the village bytes. The door change wrote one 112-byte part record. Other world geometry and construction updates have their own costs.

| View | Accepted / supplied | Full triangles | Culled triangles | Culled with LOD | Grid raster ms, Full to LOD | Mesh raster ms, Full to LOD |
| --- | --- | --- | --- | --- | --- | --- |
| Porch | 1,649 / 2,300 | 1,337,120 | 959,188 | 412,252 | 0.178 to 0.122 | 0.169 to 0.123 |
| Lane | 330 / 2,301 | 1,337,302 | 195,304 | 112,828 | 0.173 to 0.110 | 0.173 to 0.110 |
| Overview | 2,301 / 2,301 | 1,337,302 | 1,337,302 | 497,302 | 0.160 to 0.114 | 0.162 to 0.115 |

The library took 12.48 / 12.67 ms to build and upload once. Both levels together occupy 3,074,008 indexed bytes within 78,824,816 tracked Vulkan allocation bytes. The porch used 257,600 bytes of live instance records. Resident CPU recipes and driver overhead are outside those figures. The overview changed 229,847 pixels in each game with distant simplification. A near closed door filling the view hid all such differences. Facing away accepted zero pieces.

Submission savings varied by view. Direct CPU selection beat indirect raster time in the lane. Full and GPU + LOD median porch GPU time was 3.53 and 2.96 ms for grid, 3.81 and 3.77 ms for mesh. Paced medians stayed near 6.95 ms. These short runs establish no consistent frame-rate gain. Frustum tests still submit hidden rooms. Abrupt LOD transitions, visibility of individually damaged parts, occlusion culling, physical shadow fidelity and larger unique asset sets need further checks.

## Stove yard

Run `cmake --build build --target yard_check` on a Windows Vulkan desktop. The [runner](../client/diagnostics/yard_check.inl) uses a disposable save directory in the build tree for each client. The [grid](../benchmarks/results/2026-12-24-r4-grid.csv) and [mesh](../benchmarks/results/2026-12-24-r4-mesh.csv) results replicate one experiment on the RTX 4070 Ti SUPER. [Controls and save locations](../games/clearing/README.md#stove-yard) cover ordinary play.

### R4 correctness

- [Headless coverage](yard.cpp) decodes every packed source cell, checks edited masks and compares both indexed patch streams with complete regeneration from edited source copies. It checks positions, normals and colours in index order, including float escapes. It also requests 1,000 unchanged draw descriptions, edits two placements independently, verifies a disjoint second cut preserves prior patch addresses, cycles eviction ten times, then restores shared storage. Reject the wrong ID, a truncated record, checksum damage and a constrained allocator.
- The desktop test starts with 100 stoves. Reject a GPU write to the immutable prefix. Capture stove 05 and its neighbour. Switch to Greedy, cut at the reticle, enlarge the radius and cut again. Each cut must change over 500 pixels and publish less than half the current mesh size. Count a difference if any RGB channel differs by more than four levels.
- Visit the overview and far end. The edited placement leaves the resident set. Require zero live private bytes and reject an over-budget save that would ignore the evicted record. Return and require a file read, identical masks and byte-identical Greedy pixels. Compare the edited image across the four other paths with fewer than 5,000 differing pixels per 1080p frame. Faces differed by 232 and the traversal methods by 315 each. Require the Native neighbour capture and the restored Native target to equal their initial images exactly.
- Additional live checks in both games used private save roots, closed and relaunched each process, and matched the edited Native captures across restart. Greedy return captures matched across both games and both presentation paths. Exercise the profiler, movement, shape diagnostics, resize and maximize separately from timing.

### R4 costs and limits

The [stove loader](../game/presentation/inspection.cpp) reads one complete MVX and keeps its decoded CPU words. GPU cells use two 16-bit values per word, including palette, template and rotation. The immutable prefix occupies 4,094,360 bytes. A pose costs 16 bytes. Tree appends 3,168 bytes at 100 placements. [Surface packing](../game/gameplay/yard.cpp) tests each local boundary for exact representation on the 1/128 m lattice within signed nine-bit coordinates. Axis normals fit a three-bit code. Colour and shape metadata occupy another word. The fallback retains all six floats and the colour after an escape word. Positions and normals remain independently selectable for other providers.

| Stove library | Grid vertices | Float escapes | Original indexed bytes | Packed indexed bytes |
|---|---:|---:|---:|---:|
| Faces | 674,592 | 38,550 | 24,219,408 | 10,881,768 |
| Greedy | 89,716 | 38,550 | 4,333,624 | 2,693,504 |

The first fit allocator uses a 16 MiB mapped tail. Steady explicit Vulkan allocations totalled 90,838,800 bytes, including the reserved tail and the R3 visibility and depth targets. Excludes swapchain images, driver overhead and host memory. `private_B` includes edited volume directories, removal masks and private surface replacements. `mesh_B` includes shared and private surfaces, so these columns overlap. Eviction returns ranges for reuse inside the reservation. Shadow and occlusion queries retain the packed source across all methods.

| Greedy operation | Removed cells in resident copies | Page writes B | Pose writes B | Edit file read / write B | Publication ms, grid / mesh |
|---|---:|---:|---:|---:|---:|
| Build | 0 | 2,693,504 | 1,600 | 0 / 0 | 25.54 / 24.28 |
| First cut | 2,975 | 85,472 | 4 | 0 / 4,148 | 2.05 / 9.64 |
| Deeper cut | 18,987 | 219,444 | 4 | 0 / 10,856 | 3.03 / 2.97 |
| Far end | 0 | 0 | 1,216 | 0 / 0 | 0.07 / 0.06 |
| Return | 18,987 | 219,444 | 1,600 | 10,856 / 0 | 2.77 / 2.73 |

The cuts rebuilt eight and 21 blocks respectively, including necessary face neighbours. Each edit rewrites the edited stove's private directory and masks. Only affected surface ranges change. Switching methods rebuilds the selected representation. Publishing Faces after damage took 55.89 / 56.88 ms. Publication measures one synchronous update including any picking, file work, CPU rebuild, scheduling and mapped copies. Initial load includes decoding and packing once per game and excludes device creation. Each subsequent draw sample uses five warmups and 20 measured frames, FIFO with retirement, HUD hidden, shadows on and zero scene readback during timing. Captures are separate. These short ordered runs leave clock and filesystem cache effects uncontrolled.

[Residency policy](../client/presentation/yard_view.inl) admits placements within 31 horizontal metres and retains them until 33 m. Each file contains a version, source fingerprint, placement ID, count, block indices, 512-byte masks and checksum. Restoring writes an empty 20-byte record. File columns measure actual file payload transferred through the OS. The cache can satisfy reads. There is no physical device traffic measurement. Only saved edits page in independently. Base geometry stays resident and private surfaces regenerate from the masks. The single-writer desktop experiment leaves independent property streaming, asynchronous IO, crash recovery guarantees, allocator compaction and material accounting open.

## Surface comparison

Run `cmake --build build --target surface_check` on the Windows desktop with Vulkan timestamps and direct presentation. The [runner](../client/diagnostics/surface_check.inl) opens both games. It writes `surface-grid.csv` and `surface-mesh.csv` beside the executables. See [viewer controls](../games/clearing/README.md#asset-inspection) and the [recorded runs](../benchmarks/results/README.md#surface-comparison).

- Use the same 1920 × 1080 rays, light, sun shadows and poses within each view. The stove, trim, wall, rear, gallery and close curves use presets 1, 5, 2, 6, 3 and 7. The last three views keep the same high camera across one, four and twelve pairs. Interactive **R** reframes the overview.
- Each view gets eight warmups and 40 timed draws with the HUD hidden. No scene readbacks during timing. GPU p50 includes rasterization and compute, with raster p50 reported separately. Total includes FIFO presentation and retirement. Timings exclude camera publication and the three extra diagnostic captures.
- Use Native as the per-view reference, backed by the [independent check](#independent-surface-check). Compare object coverage, normals and ray distance on shared hits and lit colour over the entire frame. A miss has zero depth. These cameras fit in 24 bits at 10 µm per count. Count normal differences over one 8-bit level per channel, distance over 0.25 mm and colour over four levels in any channel. Fail above 0.2% coverage disagreement, 0.5% normal or depth disagreement, or 1% lighting disagreement, each relative to the reference hit count. Require at least 1,000 reference hits.
- [CPU tests](meshing.cpp) check indices, non-degenerate triangles, alignment with face normals up to sign, and total area within 0.000001 m² per asset across Faces, Greedy and Field Lab. The two-sided pass accepts either winding. The [builder](../game/presentation/meshing.cpp) drops near-coincident template slivers below a squared cross-product magnitude of 10⁻¹² in cell units. These checks leave subpixel gaps and untested angles open.

### R3 measurements

Windows x64 release, RTX 4070 Ti SUPER, direct FIFO. Times in ms. Values separated by a slash give the two clients, grid then mesh. The scene and shader are shared.

| Path | Build | Upload | Trim GPU p50 | 12 pairs GPU p50 | 12 pairs GPU p95 |
|---|---:|---:|---:|---:|---:|
| Native | — | — | 1.50 / 1.50 | 1.73 / 1.77 | 1.75 / 1.77 |
| Skip empty | — | — | 1.25 / 1.25 | 3.20 / 3.12 | 3.20 / 3.13 |
| Tree | — | — | 1.88 / 1.97 | 2.00 / 2.43 | 2.80 / 2.49 |
| Faces | 65.73 / 67.41 | 15.34 / 14.88 | 0.68 / 0.68 | 3.55 / 3.68 | 4.02 / 3.91 |
| Greedy | 41.76 / 42.08 | 9.14 / 8.06 | 0.76 / 0.85 | 2.55 / 2.71 | 2.55 / 2.71 |
| Field Lab | 59.72 / 61.08 | 9.48 / 9.70 | 1.75 / 1.75 | 3.00 / 3.28 | 3.01 / 3.29 |

Shared load and preparation took 51.68 / 48.87 ms once per client. Build includes archived data decoding where used. Upload covers validation, allocation, mapped copy and release of the previous mesh once per switch. Device creation and the initial volume upload are excluded. Fixed method order, short samples and uncontrolled clocks limit timing comparisons. Faces on the initial stove varied from 7.35 to 3.45 ms between clients. Twelve-pair total medians were all near 6.95 ms under FIFO pacing.

| Path | Library triangles | Submitted for 12 pairs | Added mesh bytes | Steady Vulkan allocation bytes |
|---|---:|---:|---:|---:|
| Traversal methods | 0 | 0 | 0 | 98,817,824 |
| Faces | 953,226 | 11,371,320 | 64,963,932 | 163,781,760 |
| Greedy | 250,662 | 2,940,552 | 17,189,580 | 116,007,408 |
| Field Lab | 250,992 | 2,944,512 | 16,523,220 | 115,341,056 |

Greedy merges 463,774 complete cube faces into 112,492 rectangles. Both extractors also handle partial contacts and sloping faces. Field Lab uses the archived wall with Greedy stove and gallery. Library totals include the gallery even when only walls and stoves are drawn. Vertices use 28 bytes and indices four. Each copy adds 16 pose bytes. Tree uses another 736 bytes at 24 placements within the existing sample buffer.

All paths keep 28,850,608 native bytes for volume queries including shadows, plus a host copy for construction. R3 reserves 44,236,800 additional bytes over the R2 control for visibility and depth even during native draws. Reported allocation excludes swapchain images, driver overhead, CPU scratch and transient overlap during replacement. No mesh-only memory claim.

All 108 rows passed. Across the comparisons the largest counts were 122 coverage, 268 normal, 183 depth and 428 lit differences. The highest lighting disagreement was 0.203% rounded up. Skip empty and Tree each differed by at most one normal and one lit pixel with identical coverage and no depth failures. Reconstructing the surface point from the winning triangle's plane reduced shadow errors at grazing angles. Raster results remain approximate.

### Local surface cuts

CTest exercises the central cut. Run `build/meshing_tests.exe . build/edits.csv` from the root for the [12-position sweep](../benchmarks/results/2026-12-24-r3-edits.csv). Each trial starts from a fresh stove. Time an 8 × 8 × 30 cell removal, marking changed blocks and face neighbours and extracting only their surfaces. Outside the timer, compare the patch to full regeneration with index offsets reconciled, and check all untouched blocks against their originals.

All cuts passed for both methods. They removed 256–1,440 occupied cells and rebuilt 4–12 blocks. At the central seam, 464 removals across eight affected blocks produced 320,032 bytes for Faces and 80,128 for Greedy. Single CPU observations ranged from 0.41–0.92 ms and 0.14–0.66 ms respectively. Copying the source, GPU publication, simultaneous private instances and interactive damage remain outside this measurement.

## Native asset inspection

Run `cmake --build build --target asset_check` in the configured Windows release tree. The [runner](../benchmarks/asset_check.cmake) opens both clients with `--asset-check`, forces direct presentation and compares eight lit captures and two diagnostic captures byte for byte. Both clients use the same [native tracer](../client/renderer/shaders/inspection.comp). This controls for integration differences. The independent geometric comparison follows below.

The [reader](../game/presentation/inspection.cpp) accepts the pinned stove and archived wall export layouts. Validate pitch, shape library, orientation IDs, bounds, chunk keys, raw or run lengths, material references and counts before publishing. The optional scene alone reads both fixtures at launch. Keep the HTML archive and the stove in their original repository locations. Repeat the [CPU checks](#detailed-asset-checks) for layered and cache comparisons.

### R2 measurements

On the RTX 4070 Ti SUPER, Windows x64 release, 1920 × 1080, single sample, shadows enabled, the [grid](../benchmarks/results/2026-12-23-r2-grid.csv) and [mesh](../benchmarks/results/2026-12-23-r2-mesh.csv) clients matched on all ten images. Fixed cameras, no HUD, 10 warmups and 60 measured draws per view. Time placement publication once before warmup. Each measured draw includes the empty HUD scan and waits for its own submission. Captures are separate. The two clients prepared all models in 48.28 and 48.43 ms including file reads, decoding, synthetic generation and packing, excluding device creation and GPU upload.

| View | Grid compute p50 / p95 ms | Mesh compute p50 / p95 ms | Placement bytes |
|---|---:|---:|---:|
| Stove | 0.53 / 0.53 | 0.53 / 0.53 | 32 |
| Wall | 0.53 / 0.54 | 0.53 / 0.54 | 32 |
| Sloped hood and trim | 1.88 / 1.90 | 1.66 / 1.90 | 32 |
| Gallery | 0.30 / 0.41 | 0.40 / 0.43 | 16 |
| Rounded samples | 0.55 / 0.59 | 0.58 / 0.60 | 16 |
| One pair | 0.47 / 0.50 | 0.49 / 0.52 | 32 |
| Four pairs | 1.05 / 1.13 | 1.06 / 1.15 | 128 |
| Twelve pairs | 2.93 / 3.04 | 3.04 / 3.16 | 384 |

The last three use one camera. Interactive **R** reframes each arrangement. Every case keeps all three volumes and the plane library in a shared 28,850,608 byte buffer, including when the gallery is hidden. Total explicit Vulkan allocations stay at 54,581,024 bytes including reserved placement storage. Placement traffic counts actual writes. No scene readback during timing. FIFO total p50 was 6.87–6.96 ms. Frame costs include a linear pass over placements per ray. These are static display tests with no concurrent physics or edits. No conclusion about full villages, actual residency or competing geometry methods follows.

### Independent surface check

The existing [renderer replay](#renderer-foundation) still matched all six image and village state pairs. Both ordinary tours passed. Repeated `village_bench 1000` and `village_bench 1000 vessels` matched the [R1 baseline](../benchmarks/results/README.md#renderer-foundation) on all 396 village rows and 48 vessel rows for populations, steps, search work and collection. Timing and process memory were excluded from equality checks.

After `asset_check`, run `powershell.exe -NoProfile -File benchmarks/Compare-FieldLab.ps1` from the repository root. This optional Windows check requires Edge with WebGL. The [script](../benchmarks/Compare-FieldLab.ps1) checks the archive hash and opens temporary local copies in an isolated profile in the build directory. It supplies the original stove and an independently encoded 360-cell gallery to Field Lab's LOD 0 mesh builder. Compare normal colours over magenta clear at 58° vertical field of view with the ground removed, matching cameras, antialiasing off. The stove comparison accounts for the 5-cell difference between the native pivot and the surface viewer's auto-centred depth.

| Object | Native pixels | Field Lab pixels | In both | Coverage differences | Differences beyond adjacent pixels | Normal differences on shared pixels |
|---|---:|---:|---:|---:|---:|---:|
| Stove | 184,911 | 184,915 | 184,911 | 4 | 0 | 46 |
| Gallery | 241,813 | 241,827 | 241,759 | 122 | 0 | 55 |

The check counts normal differences above one byte level on any channel. Its local regression thresholds require at least 100,000 common pixels, coverage differences at most 0.2% of overlap, none outside the immediate native edge neighbourhood, and normal differences at most 0.5% of overlap. Different rasterization and ray boundary conventions can change individual edge pixels. Two projections cannot verify every hidden interface or prove watertightness. Repeat with [live views](../games/clearing/README.md#asset-inspection), especially trim and chunk seams under moving light.

## Renderer foundation

From the repository root with a configured release preview build, run `cmake --build build --target renderer_check` on a Windows desktop. It opens four windows in sequence. [The runner](../benchmarks/renderer_check.cmake) pairs the retained CPU bitmap and direct FIFO paths in both games, checks trace lengths, and compares PPM and VIL1 files byte for byte beside the executables. The [workload](../client/application/windows.cpp) advances one tick per draw with 20 resident houses, four initial fires, muted output, no live sleep and the HUD on. Sweep the street, enter the range, then open the tank over a vessel. Toggle the window or stream blocker at measured frames 40 and 80. Each view has 20 warmups, 120 timed frames and one separate HUD-free capture. Compare the composed scene before OS scaling, plus the saved state after the same inputs. This checks six endpoints, not every event, HUD pixel or display scanout.

On the RTX 4070 Ti SUPER, 1920 × 1080, 64 valid timestamp bits, all six pairs matched for both image and state. [Raw traces](../benchmarks/results/README.md#renderer-foundation) give the following nearest-rank times in ms. Both paths compute the scene on Vulkan. Direct additionally composites the HUD.

| Game and view | Bitmap GPU compute p50 | Direct GPU compute p50 | Bitmap total p50 / p95 | Direct total p50 / p95 |
|---|---:|---:|---:|---:|
| Grid street | 2.00 | 1.95 | 4.04 / 4.81 | 6.93 / 7.08 |
| Grid range | 3.70 | 3.51 | 5.64 / 6.44 | 6.94 / 7.16 |
| Grid tank | 3.73 | 3.27 | 5.49 / 6.01 | 6.94 / 7.12 |
| Mesh street | 2.56 | 2.45 | 4.53 / 5.53 | 6.92 / 13.93 |
| Mesh range | 7.04 | 6.27 | 8.79 / 9.82 | 7.70 / 8.06 |
| Mesh tank | 6.01 | 5.67 | 7.84 / 9.26 | 6.93 / 7.43 |

- Total starts at scene update and ends after retiring the submission. It excludes trace I/O and message pumping. Direct waits immediately here for attribution. In play it retires after pacing. Fence or queue waits overlap GPU work. Three FIFO images bring display pacing into direct results. The bitmap paint call can finish ahead of display. Keep the mesh street tail visible and avoid inferring an FPS gain.
- GPU queries bracket dispatch and the remainder of the command buffer. The tail includes transfer synchronization and image copy. Median direct tail was about 0.137 ms. Host acquisition, submission and present calls took about 0.003, 0.022 and 0.036–0.040 ms respectively. Present measures return from the API. These intervals cannot determine input-to-display latency. Draw nests CPU copy, HUD work and finish. Finish nests HUD packing and direct API calls or synchronous bitmap paint. Do not sum overlapping columns.
- Every timed direct frame read back zero scene bytes. Bitmap frames read 8,294,400 bytes each. Direct HUD staging still wrote median 1.62–2.88 MB depending on view, including a span directory. Explicit allocations rose from 13,701,936 to 30,973,296 bytes including the resize image and HUD/capture storage. Device-local bytes overlap this count. Swapchain memory, allocator overhead, physical residency and bandwidth across the bus are outside these measurements.
- Street scene nodes used 3,464,240 grid or 4,295,760 mesh bytes within a 4,957,920 byte page span. The two window edits during the measured street pass wrote 12,800 or 65,600 geometry bytes respectively. These are mapped writes, separate from optics, HUD, camera and effect inputs. Compare with the [headless village workloads](#village-scale).
- Also run both existing `--tour` paths. In live windows use **T**, **5**, **]**, **B** at the range, maximize, stretch, minimize and restore, try **F3**, **F4**, **F12**, return to the stove and walk. Inspect both the actual window and capture. Tours keep the original bitmap path.

### Detailed asset checks

Run `cmake --build build --target wall_bench`, then `build\wall_bench.exe` and `build\wall_bench.exe --stove`. The [fixture reader](../benchmarks/wall.cpp) targets the two pinned files and rejects unexpected layouts. It runs outside the games. Times exclude file I/O. These are single CPU samples. Do not infer GPU or resident memory costs from them.

The [wall](../docs/research/README.md#castle-wall-baseline) took 23.66 ms for base64 and native block expansion with counting, 21.80 ms to decode and compare disjoint shell and core against every cell, and 30.07 ms to decode and validate cache channels and indices. All 342,456 cached positions lie on the minimum grid. The 20,578,304 bytes of decoded block payload stay shared for 1, 4, 12, 100 and 1,000 placements with 48 bytes of pose each. Changing one cell in one private 16,384 byte block leaves the shared original intact. Counts exclude pointers, containers, transient data and cache copies. No instanced draws or damage remeshing yet.

The [stove](../examples/Cast_iron_stove.mvx) expands to 8,142,848 bytes across 497 chunks. A separate run-length count agreed with the native reader on 833,909 cubes, 9,061 wedges, 237 corners and 34 beveled corners. Count each occupied pair along positive X, Y and Z once if either cell is shaped. Of 27,930 candidate interfaces, 1,867 cross chunk boundaries. These counts indicate where a cube-only occlusion rule needs review. They do not establish exposed area.

## Test targets

Run the [build and test commands](../README.md#build-and-play). The following are early checks against parts of the [catalog](../docs/Verification_and_Benchmarking.md). Passing them does not qualify an entire phase.

| Target | Scope and controls |
|---|---|
| [village_tests](village.cpp) | [Village scale](#village-scale). F-09, F-37, S-19 and S-24 subsets. Independent state, smoke conservation, indexed collection, checkpoint continuation and oxygen recovery. |
| [population_tests](population.cpp) | F-12, F-25 and F-37 subsets. Check [localized transactions](#localized-material-transactions) and allocation failure recovery. Compare [indexed placements and selective heat](#represented-and-active-populations) with direct queries and independent numerical controls. |
| [checkpoint_tests](checkpoint.cpp) | F-12 and F-25 subsets. Check [interrupted publication and restart](#checkpoint-recovery), invalid inputs, derived geometry and continued thermal evolution. |
| [fragment_tests](fragments.cpp) | Parts of F-12, F-14, F-21 and F-25. Compare [fragmentation and recovery](#fragmentation-and-recovery) with a dense reference and measure varied cuts. |
| [transfer_tests](transfer.cpp) | Parts of F-14, F-21 and F-25. Verify [heated material transfer](#heated-material-transfer) against dense occupancy and force a failed join. |
| [thermal_tests](thermal.cpp) | Parts of F-06, F-07, F-23 and S-04. Compare [independent heat storage](#independent-thermal-field) to a dense stencil, check movement and measure recovery. |
| [foundation_tests](foundation.cpp) | F-01 to F-04, F-15, F-17, F-34 and S-11 subsets. Signed boundaries and rejections, one-cell cut from a 10 m cube, 729 small cuts against explicit cell membership, analytical heat and rain controls, and [opening](../docs/Verification_and_Benchmarking.md#shared-opening-fixture) with grid, triangle and mixed geometry. Verify hit identity, distances, a retained closed copy, negative translations and a gap before a known hit. |
| [domain_tests](domains.cpp) | Parts of F-04, F-25 and S-01. Compare transformed mixed-geometry queries with baked triangles, retain old snapshots and measure placement separately from construction. |
| [change_tests](changes.cpp) | Parts of F-01, F-11, F-13, F-25, F-32 and F-34. Check typed dependencies, old and new extents, invalid revisions, bounded history and compact drill/restore cycles. |
| [environment_tests](environment.cpp) | Standalone reaction, chamber, transfer, rollback and obstacle checks with no game dependency. |
| [clearing_tests](clearing.cpp) | F-08, S-11 and S-19 subsets. Both host styles exercise the doorway, collision, repeated scene observation, foliage clearance and 100 seconds of fixed inputs. Compare flow, smoke and temperature order under wind and ventilation changes. Check 12 L stored and 0.5 L spilled from 12.5 L supplied. |
| [Window tours](../client/application/windows.cpp) | Optional Windows Vulkan inspection. Use `Build.ps1 -Tours` or run each executable with `--tour output-directory`. Drive the shared window keyboard handler, verify interactions, capture the composed frames and exit. Inspect doorway, hearth, flue, ventilation, lamp, collector and creek visually. No image equality or performance claim. |

Keep raw numerical conservation tests separate from reconciliation fault tests. There is no global ledger or automatic repair in these experiments.

## Calibrated combustion

Run [environment_tests](environment.cpp) and [clearing_tests](clearing.cpp). The independent 900 W fixture caps oxygen at one quarter of nominal supply. Check the 225 J debit for one second, a 90 J final burn, zero flow and rejection of a negative limit. A 2 kW wall input raises an isolated 10 kJ/K lining by 0.2 K in one second. An invalid subsequent withdrawal must leave the room and counters unchanged.

For Nathan's closed-cabin observation, start a **cold** Forge kit, move the tray to the rack, stack both stones on the right, load eight portions and light the fire for 240 simulated seconds. Use default wind, a clear wall intake and open flue with door and window shut. This controls the layout and duration independently of the player's earlier heating history.

| Release, 2026-12-23 | Oxygen low | Fire | Intake m³/s | O₂ used m³ | Iron °C | Wax °C |
|---|---:|---:|---:|---:|---:|---:|
| Grid | 20.660% | 100% | 0.3664 | 0.2941 | 972.69 | 49.78 |
| Mesh | 20.661% | 100% | 0.3673 | 0.2941 | 972.68 | 49.77 |
| Grid accelerated | 15.799% | 37.12% | 0.2876 | 6.6291 | 550.83 | 31.46 |
| Mesh accelerated | 15.802% | 37.19% | 0.2884 | 6.6337 | 551.29 | 31.47 |

The [normal calibration](../docs/Environmental_and_Resource_Systems.md#combustion-and-range-draft) sustains combustion while the rack sample stays below 56 °C in this interval. Check the 5.04 MJ fuel debit and approximately 0.07354 m³ of oxygen per 75 g portion. In both modes require initial oxygen plus imports minus exports and use to match the remaining room inventory within 10⁻⁸ m³. Compare the historical [oxygen test](#oxygen-and-combustion) separately. The old throughput assumption explains the premature drop in power. These runs do not establish physical accuracy of the surface temperatures.

### Cast-iron range

The [range](../games/clearing/README.md#cast-iron-range) uses the same two geometry providers. Check every detent against the rectangular opening area of n/1024 m². At cold ignition with wind, one notch gave 2.60 L/s through the firebox and 24.66% power. Two gave 5.21 L/s and 49.32%. Full opening gave 20.75 L/s and 100%. Flow increased after the fire reached its fuel limit. Removing wind changed flow at fixed opening. Blocking the room inlet or the chimney with the other room openings shut removed the draft. Closing the shutter prevented any fuel or oxygen debit.

In the original ideal-contact trial, after a 120 s burn, the centre reached 143.77 °C and the pan on the right reached 16.01 °C. After extinction, ten seconds of contact raised the pan to 90.23 °C in both hosts. Moving it left preserved its temperature. Restore a partial shutter setting and repeat 600 steps to byte-identical saves. Require a residual below 0.0001 J across the loaded fuel, iron, air, wall and exported energy. Observed absolute residuals were 9.31 × 10⁻⁹ J (grid) and 1.21 × 10⁻⁸ J (mesh). Compare total consumed oxygen against the fuel debit even while the pad supplies the iron. Exercise HOT2 through HOT6 migration and HOT7 restart. Sound tests check silent, flow-only and two burning conditions with bounded PCM amplitude.

### Open water

[thermal_tests](thermal.cpp) checks two half-body resistances in series with a contact interface. The 2 m² analytical pair conducts 4 W/K with perfect contact and 2 W/K with an extra 0.5 m² K/W. A 250 g charge at 20 °C takes 83,600 J to reach 100 °C and another 564,250 J to leave as vapour. Check half-boil, excess heat on the final transfer, cooling by surface evaporation without applied power, empty state and rejection of invalid inputs.

[clearing_tests](clearing.cpp) checks the [playable range](../games/clearing/README.md#boil-water) in both hosts. In the dry-pan comparison after 120 s preheat and extinction, the new resistive contacts raised the pan from 16.45 to 54.90 °C in ten seconds. Compare the 90.23 °C ideal result above. The contact coefficient is experimental.

For the historical dry-air baseline (bac4cfe), from a cold start use all eight portions of wood, one 250 g pour, full draft, centre plate, closed door and window. Compare a separate open-room evaporation step at the same initial temperature. Restart a copy at 210 s, switch off the fire and check continued boiling five simulated seconds later. Require identical save bytes with and without restart and listener queries. Move the pan, mix another pour and reject a fifth. On the uninterrupted path compare the pan's instantaneous slope at 300 s with the first ten seconds after dry-out. Pour again and compare against an empty control.

| Host | Boiling (s) | Dry (s) | Wet → dry pan (°C/s) | Export (J) | Absolute energy residual (J) |
|---|---:|---:|---:|---:|---:|
| Grid | 173.233 | 317.200 | 0.082 → 1.548 | 667,309 | 3.73 × 10⁻⁹ |
| Mesh | 173.233 | 317.217 | 0.082 → 1.548 | 667,310 | 3.17 × 10⁻⁸ |

The balance includes remaining fuel, air, wall, losses, iron, jug, liquid and vapour export. Require residual below 0.0001 J and check the liquid plus exported mass within 10⁻¹⁰ kg of the pour on each step. Export is slightly below the 668,750 J saturated benchmark because some mass leaves below 100 °C. The isolated water model has no incoming heat from humidity or condensation.

Windows x64 Release, RTX 4070 Ti SUPER, 1920 × 1080. Load paused during residual boiling in a fresh process. Resume with the fire out, relight, hold X briefly, pour again, export with F4. These short F3 traces group frames by actual advances. They include drawing and presentation costs and cannot isolate the cost of water.

| Trace | Frames | One advance, count | Mean simulation / draw (ms) | Ten advances, count | Mean simulation / draw (ms) |
|---|---:|---:|---:|---:|---:|
| [Grid](../benchmarks/results/2026-12-23-water-grid.csv) | 127 | 90 | 0.068 / 6.168 | 30 | 0.487 / 7.109 |
| [Mesh](../benchmarks/results/2026-12-23-water-mesh.csv) | 128 | 92 | 0.067 / 8.993 | 31 | 0.548 / 9.494 |

Check rain separately with **R** while walking. Approach the open door, cross the threshold, turn back and inspect through both openings. Streaks should stay visible outdoors without drawing over indoor surfaces. The shader checks depth and approximates roof cover. This tests presentation only.

### Hydraulic head

See the [model](../docs/Environmental_and_Resource_Systems.md#gravity-fed-discharge) and [play guide](../games/clearing/README.md#gravity-fed-tank). These checks cover F-02 and portions of S-10, S-20 and S-24. A primed pipe with finite contents remains open.

- [Standalone](thermal.cpp) checks 192.92 mL over one second at fixed 0.8 m head through a 10 mm circular opening with coefficient 0.62. Compare negative, equal, closed and zero-gravity cases. Two mathematical sections of 1 and 2 m² initially at 3 and 0 m settle monotonically at 1 m. Under 2 m/s² a 1 m² donor with 1 m of head and 0.002 m² combined effective area reaches 0.25 m of head in 250 s. The ports receive 187.5 and 562.5 kg. Compare 250 smaller steps and one long step. Invalid outlet input leaves the donor and previous releases intact.
- [Both hosts](clearing.cpp) check all four nonzero clear areas, a shut tap, rejected negative area with byte-identical rollback, falling head, overflow, board interception, removal, refill and a blocked HOT10 restart. Starting from 4 L, the first 1/60 s averages 98.7406 mL/s and the tap stops at 610.3515625 mL. Check moisture mass within 10⁻⁹ kg and the coupled sensible and thermal balance within 0.0001 J. Extra level samples preserve replay. A synthesized HOT9 record migrates to the same initial tank. [Village tests](village.cpp) also exercise a remote house collecting rain and tap water concurrently.
- Both Vulkan tours capture open, blocked and drained states. Live play at 1920 × 1080 in both clients checked partial opening, moving receivers, F5/F9 during flow, overflow, restarting by refilling, F4 and a pour to the pan. PCM checks exercise audible output, impact classification, attenuation and cutoff. Sound quality is subjective.

Run `village_bench 1000` and `village_bench 1000 vessels`. [Full sweep](../benchmarks/results/2026-12-23-hydraulics-village.csv) and [vessel sweep](../benchmarks/results/2026-12-23-hydraulics.csv) completed 132 and 16 cases respectively, each with identical final cabin records across the three search methods. Windows x64 Release, shared search mean milliseconds per tick. The closed and running cases place A under each tap with no fire or rain, warm up one step and time 30 ticks. Rain instead places A on each open stand. Each benchmark checks collection at every site.

| Houses | Grid shut | Grid running | Grid rain | Mesh shut | Mesh running | Mesh rain |
|---:|---:|---:|---:|---:|---:|---:|
| 20 | 0.146 | 0.149 | 0.155 | 0.128 | 0.134 | 0.157 |
| 1,000 | 6.572 | 6.830 | 7.481 | 6.510 | 6.761 | 7.802 |

The 1,000-tap difference includes receiving and evaporating water. It excludes geometry setup, rendering and audio. Twenty established fires across 1,000 houses measured 7.055 ms grid and 7.076 ms mesh over 120 ticks, previously [7.072 and 7.057](#village-cost-with-vessels). Synthetic front ticks still took 63.3 and 83.9 ms over only three steps. Rebuilding all 1,000 houses took 1.51 s and 9.47 s with 163 and 785 MiB process private at sampling. These single runs include allocator history. Each HOT10 range adds 32 checkpoint bytes and the focused GPU sample buffer grows by 48 bytes. Neighbour slots reserve 1,120 items each, up from 1,080.

### Liquid containment

Run `thermal_tests`, `clearing_tests`, `village_tests` and both Vulkan tours. See [play instructions](../games/clearing/README.md#collect-and-reuse-water) and the [balance convention](../docs/Environmental_and_Resource_Systems.md#runoff-and-containment).

- [Standalone](thermal.cpp) tests derive capacity and level from interior dimensions, route a falling batch to the highest eligible opening, break equal-height ties by stable ID and check rim boundaries. A full upper vessel intercepts the stream and returns excess. Invalid transfers and repeated identities leave inventories unchanged. Film drainage preserves temperature and accounts for the released heat.
- [Both hosts](clearing.cpp) start with the 250 g daytime trial below. At dry-out plus ten seconds, each vessel held about 0.090 g. Move A aside for one second. It evaporates while B collects. Test rejection at an occupied spot, then move A to the yard. The canopy blocks rain. Fifty uncovered seconds at 1 mm/s deliver 976.56 g to a 915.53 g vessel. Overflow is about 61.13 g. Pour into the hot skillet and continue for two seconds with more rain. Combined residuals stay below 10⁻⁹ kg and 0.0001 J. A separate partially full pan test keeps rejected liquid and heat in the donor.
- A HOT9 save carries both placements, liquid inventories and export counters, transit, rain, miss and spill totals and last rates. The skillet uses RNG3 after its first vessel transfer. Extra saves, level and humidity queries on one trajectory leave the continued bytes equal after restart. [Village tests](village.cpp) check a remote vessel during rain, exhaustive smoke agreement, page reuse and VIL1 restart. Both games also loaded previous HOT8 night saves during live play.
- The Vulkan tours move a vessel away, collect rain, deploy the canopy and pour both condensate and rain. Live 1920 × 1080 play in both games exercised occupied positions, selection, reload, pan cooling and F4 export. The shader reads water levels and discharge. It cannot feed the solver.

#### Village cost with vessels

Run `village_bench 1000` for the unchanged [shared inlet sweep](#shared-inlet-search) and `village_bench 1000 vessels` for the added [stand comparison](../benchmarks/results/2026-12-23-vessels.csv). Both use the same exhaustive, indexed and shared search checks. Equality compares final serialized records across search modes within each run. Wet state and record formats intentionally differ across revisions.

In the added trial every house has one yard vessel and one under the roof, with no fires. After one warm-up step, measure 30 ticks and require water only in the yard vessels during rain. Shared search mean ms per tick on this machine follows. The rain difference includes changed atmospheric conditions, visibility queries, rain and evaporation work. It does not isolate a single routine.

| Houses | Grid dry | Grid rain | Mesh dry | Mesh rain |
|---:|---:|---:|---:|---:|
| 20 | 0.149 | 0.165 | 0.129 | 0.158 |
| 1,000 | 7.250 | 7.482 | 6.910 | 8.179 |

Each range checkpoint adds 152 bytes for the kit and another 16 after the first vessel pour. Each range scene adds 34 analytical boxes and the construction sample buffer grows by 64 bytes. The live F4 columns end in `cup_a_kg,cup_b_kg,runoff_kg,missed_kg,overflow_kg,rain_in_kg,to_pan_kg`. The final four are cumulative.

Shared search mean milliseconds per tick from [before](../benchmarks/results/2026-12-23-containment-before.csv) and [after](../benchmarks/results/2026-12-23-containment-after.csv). Each run completed 132 three-way comparisons. The established fire cases measure 120 ticks after 480 warm-up ticks. The other 1,000-house cases measure only three ticks. Treat these single-run differences as observations, especially the synthetic front.

| Workload | Grid before | Grid after | Mesh before | Mesh after |
|---|---:|---:|---:|---:|
| 20 houses, 20 established fires | 0.668 | 0.694 | 0.686 | 0.658 |
| 1,000 houses, 20 established fires | 7.166 | 7.072 | 7.191 | 7.057 |
| 1,000 idle | 6.568 | 6.453 | 6.542 | 6.488 |
| 1,000 newly cooking | 11.760 | 11.843 | 11.692 | 11.389 |
| 1,000 synthetic smoke front | 75.34 | 63.94 | 79.00 | 79.22 |

With 20 established fires across 1,000 houses, private process memory changed from 23.30 to 23.98 MiB grid and 27.59 to 29.17 MiB mesh. Rebuilding all 1,000 cabins took 1.51 s grid and 9.72 s mesh after the change, with 150.6 and 780.8 MiB private respectively. These samples include allocator history and retained reference records. They cannot attribute memory differences to the vessels alone.

### Window condensation

[thermal_tests](thermal.cpp) checks saturation near 20 °C, declining RH at fixed water mass under warming, a 10% air replacement (75% to 72.5% RH with 50% outdoors), deposition onto a 5 °C surface against a dry control, transferred latent and sensible heat, re-evaporation and failure without publication. [clearing_tests](clearing.cpp) compares pan evaporation in saturated and moving air. The [range](../games/clearing/README.md#fog-the-window) now credits each gram leaving the liquid to the room. Never sum the pan’s cumulative emission with current vapour inventory.

Repeat the cold 250 g [open-water trial](#open-water) in daytime. Boiling began at 172.77 s (grid) and 172.75 s (mesh). Both pans dried at 317.35 s. Ten seconds later the absolute combined energy residual was below 0.0001 J and the moisture residual was below 10⁻⁹ kg. Include dry room and wall, ventilation losses, iron, fuel, jug, liquid, vapour, wet surface and signed net moisture-system boundary energy. Check the entire mass history, an invalid film rollback, HOT7 migration with earlier emissions assigned outside, HOT9 restart and byte-identical continued boiling after ignition is disabled with extra listener queries.

Branch the same wet state for 50 s. Keep the door and window shut in one copy. In the other, open the door and slide the window halfway. Grid results below. Mesh ended with 704.1 g airborne and a clear pane in the ventilated copy.

| Daytime state | Vapour (g) | RH | Glass (°C) | Film (g) |
|---|---:|---:|---:|---:|
| Before branching | 903.3 | 17.6% | 14.1 | 0.90 |
| Shut | 896.7 | 15.1% | 14.6 | 0.87 |
| Ventilated | 703.6 | 43.4% | 13.8 | 0 |

With runoff, film alone can decline while total collected water increases. The ventilated room is cooler, so RH rises even as water leaves. Film depends on saturation at the surface. The Vulkan tours check the wet pane, an unobscured half opening and subsequent clearing.

Historical profile before runoff, Windows x64 Release, RTX 4070 Ti SUPER, 1920 × 1080. Restart paused from a closed night trial at 288 s with a 4.33 g film. Open Tab, enable F3, resume, open the sash twice with **]**, open the door, hold X briefly and export F4. The camera is looking at glass. Times are end-to-end frame components grouped by actual steps, without isolating the moisture solver.

| Trace | Frames | Single advances | Mean sim / draw (ms) | Ten advances | Mean sim / draw (ms) |
|---|---:|---:|---:|---:|---:|
| [Grid](../benchmarks/results/2026-12-23-moisture-grid.csv) | 121 | 56 | 0.074 / 6.322 | 59 | 0.579 / 6.406 |
| [Mesh](../benchmarks/results/2026-12-23-moisture-mesh.csv) | 118 | 52 | 0.077 / 8.228 | 58 | 0.648 / 7.886 |

### Shared inlet search

Run `build\village_bench.exe 1000` for the [three-way comparison](../benchmarks/results/2026-12-23-inlets.csv). The [original village protocol](#village-scale) defines the workloads and units. All 132 cases matched the exhaustive final cabin records in both alternatives. This includes pending emissions, cumulative receipts and the state of the other physical systems. The comparison starts from one common warmed state. It checks the timed interval.

The new **twenty** case lights the same first 20 houses at the same positions. It adds 980 cold but fully simulated houses for the larger world. Both runs warm for 480 steps and measure another 120. Every house still advances at 60 Hz of simulation time. No camera, graphics or parallel scheduling is involved. The **front** case instead lights all houses and injects overlapping parcels. Its 1,000-house run measures only three steps.

| Geometry and workload | Exhaustive ms/tick | Per-pool filter | Shared index | Shared collection alone |
|---|---:|---:|---:|---:|
| Grid, 20 fires in 20 houses | 1.73 | 0.84 | 0.71 | 0.026 |
| Mesh, 20 fires in 20 houses | 1.76 | 0.86 | 0.67 | 0.025 |
| Grid, 20 fires in 1,000 houses | 88.95 | 12.18 | 7.19 | 0.137 |
| Mesh, 20 fires in 1,000 houses | 88.54 | 12.46 | 7.24 | 0.138 |
| Grid, 1,000-house smoke front | 1,502.75 | 415.75 | 80.39 | 32.71 |
| Mesh, 1,000-house smoke front | 1,508.27 | 406.24 | 79.35 | 32.20 |

In the twenty-fire runs the rising plumes have no inlet candidates. These runs measure rejection cost and the cost of stepping all those rooms. At 1,000 houses host work averages about 4.4 ms and the network flow solve about 1.6 ms. During the front both filters retain 96,000 of 288 million possible pairs per step. The shared path spends about as much time moving the smoke as collecting it. Dense overlap still exceeds a 16.67 ms tick.

[Engine checks](environment.cpp) compare individual parcel amounts and inlet receipts after several translated pools, with a barrier, scrambled sample order, inactive inlets, oversubscribed demand and a distant origin. [Village checks](village.cpp) retain a separate smoke balance and checkpoint continuation check.

### Village publication

The [Vulkan tour](../client/application/windows.cpp) in both games now visits the village after the clearing tests. Run each executable with `--tour` and an output directory. It opens the window, walks across a plot boundary and compares each incremental frame with a complete rebuild of the same pages. With overlays hidden and time paused, both comparisons matched every pixel. An unchanged publication returned zero bytes. A later page exceeding capacity after staging another replacement left both the pixels and the cached identities unchanged. The [headless test](village.cpp) checks placement, capacity and retained neighbour identity.

| Scripted geometry bytes | Initial | Window | Cross to 04 |
|---|---:|---:|---:|
| Grid | 3,278,640 | 6,080 | 277,520 |
| Mesh | 4,110,160 | 28,960 | 720,080 |

For the live comparison, repeat the [original 1080p walk](#village-scale) on the same Ryzen 7 7800X3D and RTX 4070 Ti SUPER. Save before starting the profiler, leave 03 for 04, open the window, light the stove and export. All 20 lots advance with four then five fires. The initial publication falls outside the recorded walk.

| Live trace | Frames | Mean fps / Hz | Frame p95 / p99 / max ms | Crossing bytes | Window bytes |
|---|---:|---:|---:|---:|---:|
| [Grid](../benchmarks/results/2026-12-23-pages-grid.csv) | 476 | 58.67 / 60.02 | 18.48 / 19.16 / 20.38 | 278,160 | 6,080 |
| [Mesh](../benchmarks/results/2026-12-23-pages-mesh.csv) | 476 | 58.66 / 60.02 | 18.44 / 19.31 / 29.18 | 720,720 | 28,960 |

The original street walk wrote up to 3.28 / 4.11 MB of geometry in one frame. The new crossing updates the previous house's display proxy, changed parts of the incoming house and the placement tree. Dynamic kit and optical writes are counted separately. The GPU hierarchy remains bounded by 65,536 nodes. Vulkan buffer allocations remained at 13,701,920 bytes. Mesh CPU preparation still took around 10 ms on edits. A short trace is insufficient to establish tail latency.

Private process memory varied between runs. Peaks in the first two traces were 246 and 252 MiB, up from 128 and 130 MiB in the original captures. Repeating the same route gave peaks of 238 and 133 MiB in [grid](../benchmarks/results/2026-12-23-pages-repeat-grid.csv) and [mesh](../benchmarks/results/2026-12-23-pages-repeat-mesh.csv), with maximum frames of 21.29 and 28.81 ms. A separate 40-second stationary grid observation without profiling settled near 129 MiB. The cause of the higher peaks remains unresolved. The four mapped buffer sizes exclude driver and application allocations.

### Village scale

The following measurements describe the original two-path baseline at `232ecb7`. See [shared inlet search](#shared-inlet-search) for the current comparison and [village publication](#village-publication) for updated rendering.

Build `village_tests` and `village_bench` with SPATIAL_CLEARING on. Run `build\village_bench.exe 1000` for the full [paired sweep](../benchmarks/results/2026-12-23-village.csv), or omit the argument to stop at 250. Windows x64 Release, 2026-12-23. Each row counts fully represented, resident and advancing cabins. All tick at 1/60 s in stable site order even with no fire. Headless visibility is zero. Each cabin owns its evolving air, solids, fuel, water, moisture and outdoor parcels. Identical initial designs share immutable geometry.

The comparison holds thermal work and pressure solves fixed. Both paths share one immutable exterior field per step. Scan tests all inlet pairs and walks placements directly. Index builds a placement hierarchy, skips empty pools and rejects distant groups of six inlet points. The benchmark rejects any difference in final serialized cabin bytes, including pending smoke and emission timing. All 128 comparisons matched. Separate [tests](village.cpp) inject a parcel from one lot at another site's inlet and check positive receipt, total indoor plus retained plus dispersed smoke, independence, crossing, exact resumed bytes after 35 steps and rejection of damaged data.

- Counts are 1, 5, 10, 15, 20, 50, 100, 250 and 1,000. Idle means cold ranges, mixed means every fifth house lit, cooking means all lit with water. Wide multiplies lot spacing by ten. Front injects 16 synthetic puffs per house at another lot's inlet samples after one step, wrapping around to the same lot for one house. This measures actual collection under forced overlap. It does not establish natural smoke arrival over a street.
- One and all open one or all windows before timing the steps. Edit time includes preparing replacement CPU geometry. At 20 houses the indexed run took 1.46 / 27.12 ms for grid and 9.25 / 187.55 ms for mesh. These edits rebuild each affected cabin. Setup and edits exclude GPU uploads.
- Most runs warm for one tick. Steady warms for 480 ticks with 20 fires, long enough for a seven-second outdoor cloud lifetime. Samples per row are 60 through 20 houses, 24 at 50–100, 10 at 250 and only 3 at 1,000. High-count rows are short stress probes. Use the steady trial to judge developed plumes. Times are milliseconds, with nearest-rank percentiles. Host time is the residual including heat, water, moisture, combustion preparation, repeated pressure solves and publication. Counts of clouds, samples, pairs and candidates are sums across steps. Private bytes describe the whole process including benchmark controls and allocator retention.

| Workload | Grid scan / index mean ms | Mesh scan / index mean ms |
|---|---:|---:|
| 20 mixed | 0.211 / 0.190 | 0.223 / 0.194 |
| 20 steady fires | 1.707 / 0.833 | 1.784 / 0.873 |
| 20 smoke front | 1.787 / 1.497 | 2.346 / 2.063 |
| 1,000 idle | 50.43 / 6.49 | 51.39 / 6.76 |
| 1,000 cooking, before first plume | 145.63 / 12.38 | 149.23 / 12.04 |
| 1,000 smoke front | 1507.42 / 399.12 | 1503.03 / 408.40 |

At 20 houses the front leaves 40,080 of 7,387,200 candidate pairs. At 1,000 the indexed collector still spends 356–361 ms per tick on the front. Each nonempty pool still processes the entire inlet list. Duplicate atmosphere checks remain pairwise. Next compare shared spatial inlet discovery with this oracle, preserving request order and proportional sharing. There is no simulation sleeping, analytical catch-up or claim of sustained real-time execution at 1,000.

**Oxygen check.** Each geometry provider runs a full fire with door, window and flue open for 120 seconds, then another 120 seconds unlit. The lower layer agrees with the outdoor fraction minus oxygen demand divided by air exchange within 0.00001 fraction. Grid and mesh respectively measured 20.87168% and 20.87157% while lit and 20.89993% after recovery. The outdoor reservoir is prescribed at 20.900%.

**Live walk.** Windows x64 Release on Ryzen 7 7800X3D and RTX 4070 Ti SUPER, 1920 × 1080. Start [Village.cmd](../games/clearing/README.md#walk-the-village), press F3, turn toward the end of the street, walk from 03 to 04, open its window and light its fire, then F4. The two 477-frame traces include a plot change and edits. The display loop synchronizes presentation. This is a short interactive sample. No hard 60 fps guarantee.

| Trace | Mean fps / simulation Hz | Frame p95 / p99 / max ms | Largest geometry upload | Peak private memory |
|---|---:|---:|---:|---:|
| [Grid](../benchmarks/results/2026-12-23-village-grid.csv) | 58.79 / 60.02 | 18.26 / 19.13 / 26.45 | 3,276,560 B | 128.4 MiB |
| [Mesh](../benchmarks/results/2026-12-23-village-mesh.csv) | 59.03 / 60.02 | 18.45 / 19.58 / 35.07 | 4,108,080 B | 129.6 MiB |

Both reported 13,701,920 B of Vulkan allocations and a maximum extra step of 16.67 ms. That revision republished the complete fixed scene on a plot change. A rebuild during walking is charged to simulation, and GPU staging during draw is charged to draw. `frustum_houses` counts bounding spheres touching the view before occlusion. Submitted clouds are frustum-filtered and limited to the nearest 1,024. Live clouds and collected smoke have no camera cutoff. The profiler's per-material columns and tracked CPU storage cover the focused house. Process private memory and simulation timings include the village. F5, edit another house, then F9 to check that the original house number, water and fire count return.

### Range sound

The latest hot-pour accent follows the difference between a fast and slow envelope on the spray bands. In isolated 24 kHz stereo PCM, the first 350 ms after pouring onto 152 °C iron rose from 747 to 798 peak and 154 to 178 RMS in signed 16-bit units. The next 1.65 s measured 173 to 177 RMS. The rolling boil remained at 965 peak and 117 RMS. These are digital samples before physical playback.

The [range](../games/clearing/README.md#boil-water) uses independent random sequences for bubbles and hot-water contact. The sizzle is an audio approximation of rapid heating. It needs liquid, iron above 100 °C, a temperature gap above 45 °C and no active bulk boiling. These tuning thresholds do not affect evaporation or energy flow. A normal cold start, a rolling boil and a hot empty pan produce no sizzle. After dry-out, add one measure. Check for an immediate response that falls after one second and vanishes within eleven seconds in this trial. Compare a second of bubbling sample for sample after a previous sizzle versus silence. The revised hot pour combines a soft rush with much quieter intermittent impacts. For the fixed full-sizzle seed, require a peak between two and six times RMS. No grease simulation is involved.

The [mixer](../client/audio/woodland_sound.hpp) renders stereo signed 16-bit PCM at 24 kHz for both clearings. The [Windows player](../client/audio/windows_audio.hpp) queues four 600-frame buffers. [Fire](../client/audio/fire_sound.hpp) follows burn intensity, range to the listener and direction. Independent wind synthesis follows estimated air velocity at the camera. Try the [listening comparison](../games/clearing/README.md#local-wind-and-sound).

Run [clearing_tests](clearing.cpp). With a cold, unlit range, measure at (1.4, 1.57, 1.25) m with door and window closed, then open both and compare with (−2, 1.57, 3.5) m. Grid and mesh both gave approximately 0.006 m/s closed, 2.48 m/s in the draft and 0.12 m/s in the corner. The shared outdoor test read 4.24 m/s in the clearing and 1.85 m/s behind an added upwind wall. Check the analytical single path, calm, wind reversal, listener rotation and unchanged saved state. These check the estimator's behaviour, without validating a physical velocity field.

Compare one continuous second with forty 25 ms refills. Require identical PCM, bounded peaks, silence after fade, increased RMS from quarter to full fire and ember peaks over six times full-fire RMS. After the wind fades, combined sound must match the independently rendered fire bit for bit. At 4 m/s, outdoor wind must exceed twice the indoor RMS. As a brightness proxy, compare summed squared differences of successive samples with total squared amplitude. The outdoor ratio must exceed twice the indoor ratio and stay below 0.16.

The local optimized Windows probe took about 19–20 µs per 25 ms stereo buffer for synthesis alone. A five-second waveOut check submitted 120,600 stereo frames with no failed writes or observed queue starvation. Signal checks cannot establish acoustic realism or speaker quality.

### Live range measurements

Windows x64 Release, RTX 4070 Ti SUPER, 1920 × 1080. In each game drag from full draft to the first notch, click the centre plate, pause with the pan warming, save, exit and reload. The first 780 rows of the paused captures matched byte for byte in each game. Record the resumed session while shutting the inlet, opening it two notches, closing and reopening the flue, then moving the pan left. F4 exports the F3 history. Inspect the hidden view and extinguish the fire.

| Trace | Frames | One step, count | Mean sim / draw and present (ms) | Ten steps, count | Mean sim / draw and present (ms) |
|---|---:|---:|---:|---:|---:|
| [Grid](../benchmarks/results/2026-12-23-range-grid.csv) | 197 | 49 | 0.059 / 6.548 | 141 | 0.360 / 6.785 |
| [Mesh](../benchmarks/results/2026-12-23-range-mesh.csv) | 192 | 39 | 0.066 / 8.705 | 140 | 0.393 / 8.321 |

Means use the indicated step counts only. The current host republishes the scene when moving the grip and rim or adjusting the shutter. Maximum geometry upload was 2,222,960 bytes on grid and 3,056,240 bytes on mesh. Maximum publication time was 6.78 and 16.78 ms respectively. The pressure estimate is repeated during simulation and display. These short traces include overheads and cannot establish scaling.

## Forge

Run [thermal_tests](thermal.cpp) for the independent energy check, [clearing_tests](clearing.cpp) for both hosts and the [playable trial](../games/clearing/README.md#forge) for visual inspection. These cover parts of F-02, F-06, F-09, F-11, S-03, S-04, S-19, S-20 and S-24.

For 2 kg at 100 J/(kg K), heating from 10 to 50 °C takes 8 kJ. A further 5 kJ melts one quarter at 10 kJ/kg latent heat. The next 15 kJ completes melting. Another 6 kJ reaches 80 °C. Check reversal through half liquid to the original state and a single 34 kJ step across both endpoints. Repeat with reference temperatures of 0, 50 and 80 °C. Reject negative latent heat and an unstable cooling step. Refined portions at the same temperature with different liquid fractions must survive compaction.

In each clearing, run 12,600 steps with four fuel portions and both openings open. Extinguish the fire and move the iron to the rack and back. Its stored energy and emission must stay unchanged through those actions. Set the 0.224304 kg wax sample on the iron. At 20 seconds check a rejected duplicate shelter transaction, restart from the partial melt and check the next step against mass × 180,000 J/kg × change in liquid fraction. Temperature stays at 56 °C. Require byte-identical cabin saves through completion. Remove the tray as soon as melting finishes and time the return to solid.

| Release, 2026-12-23 | Iron at extinction | Liquid at 20 s | Full melt from placement | Solid again from removal | Final iron | Energy residual |
|---|---:|---:|---:|---:|---:|---:|
| Microvoxel | 894.27 °C | 46.15% | 34.23 s | 242.78 s | 330.55 °C | −1.68 × 10⁻⁸ J |
| Traditional 3D | 894.28 °C | 46.16% | 34.23 s | 242.83 s | 330.49 °C | −2.42 × 10⁻⁸ J |

Times are simulated. The balance includes room, walls, exported heat, loaded and reserve fuel and all four pieces. Allow 0.0001 J residual and require unchanged wax mass and no further fuel use after extinction. The [Afterheat](#afterheat) stone near 100 °C stays dark. The regular copper trial still uses constant capacity.

### Live forge measurements

Windows x64 Release, RTX 4070 Ti SUPER, 1920 × 1080. In each game move the hot iron, melt part of the wax, save while paused, exit and load in a fresh process. The first 760 rows of the paused captures matched exactly across each restart. Record F3 through full melt, removal and early cooling, export with F4 and continue until solid. The Vulkan tours also exercise the rack and cooling sequence.

| Trace | All frames | Frames with one step | Mean simulation / draw and present (ms) | Frames with ten steps | Mean simulation / draw and present (ms) |
|---|---:|---:|---:|---:|---:|
| [Microvoxel](../benchmarks/results/2026-12-23-forge-grid.csv) | 294 | 104 | 0.034 / 6.776 | 158 | 0.206 / 6.859 |
| [Traditional 3D](../benchmarks/results/2026-12-23-forge-mesh.csv) | 296 | 101 | 0.032 / 8.621 | 155 | 0.199 / 8.662 |

Means cover only the indicated step counts. The renderer uploaded 16 bytes per changed optical record, at most 32 bytes per frame here. Removing the tray required no static scene upload. Surface preparation took 0.287 ms and 0.188 ms respectively on that edit. These short live sessions include presentation and the overlay. They give no isolated shader cost or large-population estimate.

## Afterheat

These controls exercise parts of F-01, F-02, F-06, F-09, F-11, F-17, F-25, S-19 and S-24. See the [playable trial](../games/clearing/README.md#afterheat) and the [exchange contract](../engine/README.md#reciprocal-radiant-exchange).

- [Foundation](foundation.cpp) checks reciprocity, facing, unavailable segments and invalid sampling. [Transfer](transfer.cpp) compares grid and mesh owners with no air exchange or conduction. At equal temperatures the transfer vanishes. Reversing 90 °C and 10 °C reverses it. Compare both energy changes with a separate fourth-power calculation. Test increased distance, zero emissivity, partial and full masks, a third body, a deliberately oversampled near-field contribution and rejection of stale geometry and unstable timesteps.
- For two parallel 1 m squares separated by 1 m, multiply the analytical view factor by 0.90 × 0.65. The reference effective area is 0.116898 m². Four samples per axis per patch give 0.119159 m² (1.93% high), sixteen give 0.117035 m² (0.12% high). The hearth uses four. This comparison gives no general error bound for narrow gaps or thin screens.
- [Clearing](clearing.cpp) heats Stone C on the pad for 110 s, extinguishes the fire and moves C to the rack. Clone the same state and disable secondary exchange in one copy. Direct heating and copper contact both vanish. The air removes the same initial power in each branch. Check the indicated rate against the first tick and compare ten seconds later.

| Host | Initial secondary W | Initial copper °C/s on / off | Copper °C after 10 s on / off |
|---|---:|---:|---:|
| Grid | 10.9064 | +0.001948 / −0.000124 | 14.4433 / 14.4233 |
| Mesh | 10.9065 | +0.001963 / −0.000109 | 14.4445 / 14.4245 |

The enabled runs conserved solids, room and net exterior loss to within 1.1 × 10⁻⁸ J. Check the shared surface cache across ticks, then move the stone away and back. Interposing Stone B reduces the net radiant input to less than one tenth. Duplicate room owners reject a staged update. HOT6 restores both settings and repeats the next 600 ticks byte for byte. HOT2–5 migrations disable secondary transfer. The two-charge burnout test with both modes enabled reached about 99.58 °C on the stone and 33.28 °C on copper, with residuals below 1.2 × 10⁻⁸ J. The earlier [direct](#radiant-heating) and [sandwich](#two-sandwich-outcomes) controls retain their original modes.

### Live afterheat measurements

Windows x64 Release, 2026-12-23, RTX 4070 Ti SUPER at 1920 × 1080. Launch each Afterheat.cmd, disable secondary exchange with Y and save with F5. Restart, move the stone away and load with F9. The first 760 pixel rows matched each paused save. Turn on F3, resume, enable exchange, move 4 → 1, then 1 → 4 and export with F4. Means below group single-advance frames by final mode and contact count.

| Host | State | Frames | Simulation ms | Draw and present ms |
|---|---|---:|---:|---:|
| [Grid](../benchmarks/results/2026-12-23-afterheat-grid.csv) | Disabled | 78 | 0.065 | 6.43 |
| Grid | Rack | 142 | 0.050 | 6.70 |
| Grid | Away | 76 | 0.053 | 6.88 |
| [Mesh](../benchmarks/results/2026-12-23-afterheat-mesh.csv) | Disabled | 76 | 0.068 | 7.70 |
| Mesh | Rack | 148 | 0.052 | 7.37 |
| Mesh | Away | 79 | 0.052 | 7.39 |

The grid and mesh traces contain 312 and 313 frames. Placement rebuilt exposed surfaces and both visibility caches in 0.217 / 0.510 ms on grid and 0.218 / 0.385 ms on mesh (away / back). The renderer received 16 B per move with no static upload. The short sequential samples include diagnostics and a changing atmosphere. They cannot establish a speed difference or predict costs at large populations.

## Radiant heating

Run [foundation](foundation.cpp) without games, [clearing](clearing.cpp) for both geometry styles, then the two [Vulkan tours](../client/application/windows.cpp). These check parts of F-01, F-02, F-09, F-11, F-17, F-23, S-19 and S-24.

- Compare a centred two-metre square at distances 1, 2 and 8 m to the analytical solid angle `4 atan(1 / (d sqrt(d² + 2)))`. At 64 × 64 samples, relative error stayed below 0.01% for those three cases. Reverse its normal. Cover half with a box and the rest with a grid box. Reverse blocker order and test missing evidence. This tolerance applies only to those unobstructed reference views.
- Start three 12 °C cabins with an empty pad and identical fire. Keep copper alone on the right ledge. Give one cabin an empty rack, one Stone C on the rack from the start, and one an empty rack with direct radiation off. All start with zero conductive and convective copper power. Check the instantaneous rate against the next step and verify the combustion split. After 600 ticks at 60 Hz the following results matched in both games to the precision shown.

| Case | Copper radiant W | Copper °C at 10 s |
|---|---:|---:|
| Direct | 109.509 | 12.2145 |
| Shielded | 0 | 12.0086 |
| Radiation disabled | 0 | 12.0088 |

Stone C on the rack absorbed 374.938 W and reached 12.5454 °C. Air exchange explains the slight rise behind the shield. The [playable tour](../games/clearing/README.md#shield-the-copper) instead gives copper ten seconds in direct view before inserting the stone, so its screenshot shows a warmer plate.

- Restore the shielded HOT5 state, verify the next step against uninterrupted play, preheat the shield on the pad, move it back without changing stored energy, exhaust the last quarter-step and check heat returned to air. Test copper on the rack and four pieces stacked there. HOT2–4 migrations disable direct radiation. The [sandwich controls](#two-sandwich-outcomes) retain their original inputs.
- With direct radiation only, the two-charge cabin run tested a failed multi-owner update, oxygen limitation, restart and exhaustion. Grid and mesh reached 99.58 and 99.59 °C stone, 33.28 °C copper and about 614 W returned after burnout. Absolute ledger residuals were below 4 × 10⁻⁹ J. The contact and cut-wood baselines still isolate pad delivery.

### Live radiant measurements

Windows x64 Release, 2026-12-23, RTX 4070 Ti SUPER at 1920 × 1080. Launch Play.cmd, M, F, pause, 1 → 4 and F5. Restart, M, pause and F9. The first 760 pixel rows matched the saved view byte for byte in each host. Enable F3, resume, remove the shield, toggle I off and on, put the shield back and export with F4. Each trace has 306 frames. Means use only single-advance frames grouped by the final readings.

| Host | State | Frames | Simulation ms | Draw and present ms |
|---|---|---:|---:|---:|
| [Grid](../benchmarks/results/2026-12-23-radiant-grid.csv) | Shield | 136 | 0.057 | 7.26 |
| Grid | Direct | 80 | 0.055 | 7.29 |
| Grid | Disabled | 77 | 0.063 | 7.48 |
| [Mesh](../benchmarks/results/2026-12-23-radiant-mesh.csv) | Shield | 140 | 0.058 | 8.72 |
| Mesh | Direct | 80 | 0.059 | 8.69 |
| Mesh | Disabled | 77 | 0.066 | 8.70 |

All four edits published 16 B each with zero static geometry uploads. Edit time including placement, visibility and scene refresh ranged from 0.066 to 0.111 ms. Disabling absorption retains the geometry cache. These short sequential runs include diagnostics and different room histories. They cannot isolate ray cost or establish performance at larger scales.

## Surface exposure and copper

Run the standalone foundation and transfer tests, both clearing styles in `clearing_tests` and both [Vulkan tours](../client/application/windows.cpp). These cover subsets of F-01, F-03, F-09, F-11, S-19 and S-24.

- [Foundation](foundation.cpp) checks all six directions, a sealed cube, a one-pitch gap, edge and corner touches, partial coverage, duplicate and overlapping rectangles and invalid supports. Compare every cyclic ordering of the masks against an independent 8 × 8 face count. Clip at mid-height and sample exactly on horizontal boundaries.
- [Transfer](transfer.cpp) checks unequal couplings including zero, heat entering a solid, identical inter-solid conductance and rejection of negative, unstable or incorrectly sized input without changing owners.
- [Clearing](clearing.cpp) checks the 0.21484375 m² plate on a stone, covered and uncovered again. Compare the upper layer against the top plus half the edge area or just half the edges. Check held snapshots, readouts against the following tick, failed room advancement, continued runs and HOT2/3/4 recovery. Two stacked stones can still exchange heat after copper leaves. The separation check now isolates copper.
- Before direct radiation the two-charge burnout fixture reached about 98.62 °C stone and 28.91 °C copper in both games. Return after burnout was about 521 W. Both absolute energy residuals were below 2 × 10⁻⁸ J. The earlier [fixed measurements](#finite-fuel-and-cabin-heat) remain historical controls.

### Two sandwich outcomes

For the [owner's sequence](../PROJECT_MEMORY/Emergent_Play.md#copper-between-stones), preheat copper for two seconds, place it between cold stones in slot 3 and heat Stone A to 60 °C. Extinguish the fire, remove the top stone and put copper on A with one second between actions. After five seconds, compare the current rate with and without the remaining cold stone. Both hosts went from about +0.176 to +0.163 °C/s. The warm air supplied approximately 40 W before covering and 7 W afterward.

For the [prewarmed stone trial](../games/clearing/README.md#compare-copper-cooling), compare identical temperatures and layouts before advancing. The grid trace gives the following instantaneous values. Positive stone heat enters the plate and positive air heat leaves it.

| Cooling | Exposed | Net from stones | To air | Copper rate |
|---|---:|---:|---:|---:|
| Area, top open | 54.55% | 681.52 W | 74.83 W | +0.11526 °C/s |
| Area, covered | 9.09% | 660.47 W | 12.47 W | +0.12311 °C/s |
| Fixed, top open | 54.55% | 681.52 W | 93.54 W | +0.11170 °C/s |
| Fixed, covered | 9.09% | 660.47 W | 93.54 W | +0.10771 °C/s |

After ten seconds under the area rule the open and covered plates reached 20.4291 and 20.4944 °C in grid, 20.4301 and 20.4953 °C in mesh. These are simulation outcomes under a calibrated coefficient. No real-world heat-transfer accuracy is inferred.

### Live copper measurements

Windows x64 Release, RTX 4070 Ti SUPER, 1920 × 1080, 2026-12-23. Launch each Copper.cmd, cover the plate, press Tab and save. Restart and press F9. The upper 265 pixel rows matched each host's paused save. Enable F3, uncover, switch to area, cover, resume and switch back to fixed after 1.5 seconds. Export after another 1.5 seconds. Both movements in each trace wrote 16 B with zero static geometry. Instantaneous rate and flux are sampled after frame simulation. Energy totals accumulate during the frame.

| Trace | Total frames | Single-step area / fixed frames | Mean simulation ms, area / fixed | Mean draw and present ms, area / fixed |
|---|---:|---:|---:|---:|
| [Grid](../benchmarks/results/2026-12-23-exposure-grid.csv) | 275 | 91 / 90 | 0.033 / 0.029 | 5.95 / 6.39 |
| [Mesh](../benchmarks/results/2026-12-23-exposure-mesh.csv) | 274 | 90 / 90 | 0.029 / 0.032 | 6.91 / 7.26 |

Means use rows with one advance. The short sequential samples have different room histories and include diagnostics. They cannot resolve a timing advantage or predict costs for dense contact sets.

## Harvested timber

Run `ctest --test-dir build-cpu -R clearing -V` and both [Vulkan tours](../client/application/windows.cpp). These checks cover parts of F-09, F-11, F-14, F-21, S-19 and S-24.

- [timberTest](clearing.cpp) starts with 4.5 kg, 81 kJ of sensible heat and 75.6 MJ of available chemical energy. Compare remaining material and wood-derived products after cuts, transfers and burns. A three-domain limit rejects the final cut without changing the checkpoint. A duplicate pickup, two hands in a checksummed save, double load, exhausted beam and duplicate atmosphere owner all fail. Compare fresh geometry, blockers and flat obstacle rays against incremental updates through a cleared timber page.
- Restore after sawing, while carrying, after a partial burn and after depletion. Compare another 120 steps byte for byte. Check a synthesized HOT2 record with no timber data. Exercise a tick that consumes 175 J from a split and 175 J from the starter, then a fractional final step with 87.5 J. The boundary tests shorten the fuel inventory directly.
- In the separate full-duration test, load one 375 g piece with no starter fuel. Put a stone on the pad, open the door and window and ignite. At 21 kW the predicted burn lasts 300 s. Both games reached **300 s, 1.8 MJ to the stone, 4.5 MJ directly to the room and 3.75 g of ash** on 2026-12-23. The combined supply tolerance is 10⁻⁵ J. This checks the [game model](../docs/Environmental_and_Resource_Systems.md#harvested-timber). It does not validate the yield or ash fraction against real wood.
- The tours approach the bench from spawn, saw, split, take, return, pick up, open the door, enter, load and light the fireplace. Inspect [the split](../games/clearing/wood-split.png) and [the loaded grate](../games/clearing/wood-grate.png). Check that the starter stays untouched for the first ten seconds. The live Play.cmd runs saved with a piece in hand, restarted, loaded it into the fireplace, saved again during the burn, added a starter and restored. In each host, the first 270 pixel rows matched the paused burn capture after reload.

### Timber publication measurements

Windows x64 Release at 1920 × 1080, RTX 4070 Ti SUPER, 2026-12-23. Approach the bench, enable F3 and press E five times roughly 0.3 s apart. Press F4. Compare the five rows with positive `edit_ms`. The baseline rebuilt the entire static scene. The second run used a separate obstacle page and updated changed 16 B ranges of the placement buffer. The CPU edit time in the second run includes updating obstacles. The baseline did this during publication.

| Host | Static geometry per edit before | Placement per edit after, in order | Frame interval range on edited frames before / after |
|---|---:|---|---|
| Grid [before](../benchmarks/results/2026-12-23-wood-grid-before.csv) / [after](../benchmarks/results/2026-12-23-wood-grid.csv) | 2,216,560–2,217,040 B | 48, 160, 32, 32, 32 B | 23.04–24.32 / 16.46–16.91 ms |
| Mesh [before](../benchmarks/results/2026-12-23-wood-mesh-before.csv) / [after](../benchmarks/results/2026-12-23-wood-mesh.csv) | 2,981,200–2,986,960 B | 48, 160, 32, 32, 32 B | 33.80–34.65 / 16.58–17.96 ms |

Each baseline event also wrote 192 B of placements. All ten final events wrote zero static geometry bytes. One run per configuration, with very few edits. Timing includes scheduling and presentation. These samples establish upload sizes for the selected actions. They cannot establish general throughput or isolated GPU costs. Full reloads, ignition and door changes still publish the static scene.

## Finite fuel and cabin heat

Run `ctest --test-dir build-cpu -R "environment|clearing" -V` and both Vulkan tours. These cover parts of F-09, F-11, S-19 and S-24. Measurements below are Windows x64 Release on 2026-12-23.

- [Environment](environment.cpp) limits the oxygen-dependent reaction to the available energy. [Clearing](clearing.cpp) gives a full-power fire just 87.5 J, a quarter of one 60 Hz step. Check proportional smoke and oxygen, extinction, no further combustion and transfer from a finite rack. Check warm air heating cold pieces, a stack spanning layers, ventilation loss with the window open and rollback when a room owner appears twice.
- Sum loaded and reserve fuel, air and wall energy, all four solids and cumulative net loss. Start with 15% lower-layer oxygen, run one step, open the window and door, move board 3 and add a second charge. Save after another 1,100 steps with active smoke. Corrupt one byte and require rejection. Compare the valid restore with diagnostics enabled against uninterrupted play without diagnostics for 400 more steps. Both hosts reproduced the same checkpoint bytes within each host.
- Continue to exhaustion and sample the following step. Grid and mesh reached 123.900 and 123.917 s respectively. Stone C reached 92.67 °C in both, copper about 27.89 °C. The pieces returned 1,230 and 1,229.6 W to the room with zero new combustion. Absolute residuals were below 6 × 10⁻⁹ J in these runs. The test tolerance is 10⁻⁵ J.
- Revisit the [copper experiment](../PROJECT_MEMORY/Emergent_Play.md) using the earlier constant 12 °C surroundings. Heat the stone at 6 kW for 60 s, then add copper for 10 s. Clone at 13.907 °C and put a cold stone on one plate. Ten seconds later copper reached 15.9155 °C exposed and 15.8118 °C covered. The covered plate was cooler at every one of the 600 samples. The owner's exact initial conditions are unknown.
- In both tours use M, 1 → 2, 3 → 2 and F. Move the plate off and back on, open the window and let a single portion run out. Compare the [burning stack](../games/clearing/fuel-hearth.png) with [stored heat after exhaustion](../games/clearing/after-fire.png). Copper was still warming at +0.150 °C/s with 0 W at the pad. Add wood with U and relight with F.

### Live cabin measurements

RTX 4070 Ti SUPER, 1920 × 1080 client area. Launch each Play.cmd with a separate save directory. F3, Q, 3, E moves a board. M, 1 → 2, 3 → 2, U, F starts a two-portion burn. Move the copper aside, open the window, replace the plate and close the flue. Export with F4. Each CSV contains 282 frames including 254 in hearth mode. Means and energy sums below use just the hearth rows.

| Trace | Mean interval / simulation / draw and present (ms) | Burned (J) | Solids to air (J) | Net ventilation loss (J) |
|---|---|---:|---:|---:|
| [Grid](../benchmarks/results/2026-12-23-fuel-grid.csv) | 17.178 / 0.053 / 6.098 | 85,750 | 73.55 | 488.29 |
| [Mesh](../benchmarks/results/2026-12-23-fuel-mesh.csv) | 17.123 / 0.054 / 7.627 | 85,400 | 72.96 | 484.51 |

These short interactive samples include captures and scene rebuilds. Isolated piece moves wrote 16 B of placement data and zero static geometry. Ignition, window and flue changes still wrote megabytes. Timing varies with input and presentation.

Hide the profiler, pause and save with F5. Restart, pause, press M and F9. The first 205 pixel rows of each captured frame matched that host's saved view, including contact power and the signed copper rate. Resume, walk inside, visit the lab, click the heat array and return. The test covers stationary cabin plumes and a single local writer. Moving sources, player recovery and network restart remain open.

## Movable hearth

These earlier measurements describe the fixed bath and placement trial at 6792aca.

Run `ctest --test-dir build-cpu -R "transfer|clearing" -V` and both [Vulkan tours](../client/application/windows.cpp). These cover parts of F-09, F-11, F-21, F-25, S-19 and S-24.

- [Mixed-provider contact](transfer.cpp) uses two unit cubes, 0.5 m² overlap, 1 and 2 W/(m K) conductivity and a 30 K difference. Expect 20 W and 5 J over 250 ms. Check distinct bath and input terms, reversed order, retained readers, gap, edge, corner, duplicate ID, overlap, rotation and rejected time step.
- [Clearing](clearing.cpp) compares a flat obstacle rebuild and refreshed pages for both hosts, including rays through the old and new hearth, a rotated fence and the wall. Check the 21 kW split, external sink and aggregate stored energy over 1,800 steps. Move hot copper, compare exact resumed states after another 120 steps, restore contact and reject an empty stack, a truncated save and an invalid step. Reject duplicate atmosphere owners after thermal preparation and check the combined power at reduced oxygen.
- Both tours placed Stone C under copper, heated for 30 seconds and broke and restored contact. The [grid frame](../games/clearing/hearth.png) shows 36.19 °C stone, 13.32 °C copper and 455.38 W between pieces. Check the isolated board and stone edits each publish 16 B with zero static geometry writes.

### Live placement measurements

Windows x64 Release, RTX 4070 Ti SUPER, 2026-12-23. Start each Play.cmd with an isolated `SPATIAL_SAVE_DIR`. Press F3, Q, 3, E, 2, Tab, E, X, X. Press M, 1, 2, 3, 2, F. Wait about three seconds, press 2, 3, then 3, 2. Export with F4. Pause and save with F5 in the hearth view. Restart, pause, enter with M and load with F9. Both games restored Stone C at 17.96 °C and copper at 12.07 °C in these runs. Walk inside to inspect the same layout, then switch through the lab and array and check the placement buffer on return.

| Trace | Single board edit, two events | Hearth move, four events | Mean hearth frame / simulation / draw and present |
|---|---|---|---|
| [Grid, 321 frames](../benchmarks/results/2026-12-23-hearth-grid.csv) | 1.62–1.71 ms | 0.014–0.028 ms | 16.95 / 0.035 / 3.60 ms |
| [Mesh, 318 frames](../benchmarks/results/2026-12-23-hearth-mesh.csv) | 7.25–7.49 ms | 0.016–0.042 ms | 16.99 / 0.038 / 3.70 ms |

Each isolated move wrote 16 B to the mapped placement buffer. Three and four changed records wrote 48 and 64 B. The earlier runs below wrote over 2 MB of geometry per move. The current clearing keeps four shared extents and eight placement records, 192 B together. The shader traces these opaque rectangular instances for visibility, smoke occlusion and shadows. The CPU retains the selected grid or triangle geometry. Static scenery and unchanged obstacle pages survive ordinary placement changes. Board moves still copy the scene for opening measurements. Fire toggles and unrelated scenery changes still cause a full publication.

These are short interactive samples including captures, pacing and queue waits. The byte counts measure mapped writes. GPU time, transfer across the bus and large instance scaling remain unmeasured.

## Construction and live profiling

Run `ctest --test-dir build-cpu -R clearing -V` and both [window tours](../client/application/windows.cpp). The [construction fixture](clearing.cpp) covers subsets of F-08, F-09, F-11, F-21, S-06, S-19 and S-24. See the [status register](../docs/Implementation_Status.md) for the remaining criteria.

- Compare all 16 installed subsets per host with removed count × 1.15625 m × 0.21875 m. Ray-test each row independently and check identity, mass, energy, a held layout and save/load bytes. Verify movement through the empty span and collision with installed material.
- Try a single blocked slot, a blocked section, an out-of-range destination, a corrupted checkpoint and a restore overlapping the player. Exchange rows and turn a board onto the side fence. Confirm the fully rebuilt wall seals. Existing atmosphere tests check smoke release through a missing section under reversed wind.
- Compare 180 steps with extra targeting and atmosphere counters against ordinary advancement. Require identical room smoke, average temperature and board bytes. This checks those observations under fixed inputs. Sustained concurrent diagnostic load remains open.
- The tours preview, place, turn and restore one plank through normal key handling. Use the [play instructions](../games/clearing/README.md#build-with-the-cabin-boards) to reproduce the separate live run. Set `SPATIAL_SAVE_DIR` to an isolated directory.

On 2026-12-23 both Play.cmd hosts ran on Windows x64 Release with the RTX 4070 Ti SUPER. [Grid CSV](../benchmarks/results/2026-12-23-build-grid.csv) has 560 samples and [mesh CSV](../benchmarks/results/2026-12-23-build-mesh.csv) has 554. Enable F3, press Q, 3, E, E, 2, Tab, E and F5. Pause and resume, light the fire and block the flue. Visit the lab, switch profiler sides with F2, visit the array, return via the clearing and visit the ridge. Return and export with F4. Restart, enter build mode, load with F9 and check three missing boards, 0.759 m² and the rotated piece. Use X twice to restore the cabin. Inspect airflow, smoke and the preview from closer up.

Each of three individual board moves rebuilt and uploaded the complete scene. Grid moves staged in 2.79–3.00 ms in this trace and uploaded 2,208,720 B each. Mesh moves staged in 10.54–11.02 ms and uploaded 2,887,120 B each. The separate publication column includes geometry preparation and host writes to mapped buffers. The [column definitions](../games/clearing/README.md#live-profiler) distinguish selected storage, process counters and Vulkan allocations. This short interaction trace includes screenshot requests and changing workloads. Avoid treating it as a controlled frame-rate comparison or a measurement of GPU execution alone.

## Immutable publication

Run `ctest --test-dir build-engine -R population -V` for the short checks. In [population.cpp](population.cpp), `publicationChecks` exercises parts of F-11, F-25, F-32, F-34 and F-37. It checks a non-power-of-two page directory, erasure of extrema, empty geometry, repeated labels, exact ties, gaps, stale bases, malformed batches, sparse IDs up to UINT64_MAX, reparenting, cycles and retained observations. For 300 batches, seed 412, compare 3,000 ray results with freshly resolved domains. Cut across a page boundary, move and restore grid, triangle and box materials. Compare each local index against 1,024 scene rays per representation. Check exact checkpoint re-encoding and the original reader after rejoining. Successive ordinary allocation failures cover 79 split, 26 move, 42 join, 10 refine, 66 decode, 72 multi-page cut and 14 combined index publication sites in this build. These are single-writer, serial tests.

Run `build-engine/population_tests.exe --publication` and `build-engine/population_tests.exe --transactions` separately. [Three Release trials](../benchmarks/results/2026-12-23-publication.txt) use the same [timing and allocator conventions](#represented-and-active-populations) as the earlier population runs. Tables show the median of the three per-run statistics. Treat sub-microsecond readings as approximate. No filesystem, GPU or other process memory is included.

### Retained query snapshots

Each case updates the first *k* records 128 times, replacing geometry or moving placements vertically. The object count varies from 64 to 4,096 along a line at one metre spacing, so extent grows with population. Local pages hold 16 boxes. Placement pages group 16 ID slots. The material adapter uses its own grouping. The driver prepares page spans before timing, writes new values inside the timer and measures the resulting shared pointer replacement. Each step checks four downward rays against expected distances. The first and last changed records coincide for one edit. The ring keeps 0, 8 or 32 old observations, checks older edits before eviction and times release separately. With no ring, publication includes release. Retained peak counts live query snapshots after publication, excluding input records, the ring array and shared source asset. Extra peak counts allocations above the live set at the start of a single update. Draining the ring must return to the initial one-snapshot payload and releasing that snapshot must return to baseline.

| 4,096 records, one change, 32 older readers | Publish median / p99 µs | Four rays µs | Release median µs | Retained peak B | Drained B |
|---|---:|---:|---:|---:|---:|
| Full geometry BVH | 382.2 / 574.9 | 0.4 | 0.3 | 17,846,400 | 540,800 |
| Shared geometry pages | 0.9 / 6.7 | 0.5 | 0.2 | 747,320 | 624,440 |
| Full domain map and placement BVH | 1,117.2 / 1,678.3 | 0.7 | 120.3 | 64,353,432 | 1,950,104 |
| Rebuild every placement page | 495.4 / 787.6 | 0.8 | 34.0 | 27,728,448 | 840,256 |
| Shared placement pages | 0.8 / 4.2 | 0.6 | 0.2 | 995,392 | 840,256 |

Exclusive refit with no retained history took 0.2 µs for one move. For 4,096 moves it took 593.4 µs. The dense batch rebuilt the placement directory in 488.5 µs with eight retained readers. Replacing every geometry page cost 137.8 µs against 417.9 µs for a full BVH, but made 1,023 allocations against three and retained 5,619,960 B against 4,867,200 B. No universal change-fraction cutoff follows.

**Adverse layout.** Permuting positions by multiplying the zero-based index by 7,919 modulo 4,096 makes adjacent IDs spatially incoherent. With eight readers and one change, four rays through shared geometry pages cost 17.4 µs against 0.5 µs on a fresh spatial tree. Shared placements cost 27.9 µs against 0.7 µs. Use the spatial tree for scattered read-heavy workloads. The [paged API](../engine/README.md#incremental-immutable-publication) does not infer future query frequency.

### Complete transaction comparison

The [existing mixed and sustained controls](#localized-material-transactions) ran before and after the changes against cdb17ac. All 13 sustained cases matched their sampled byte fingerprints in all three trials. The mixed case retains a whole application copy. The standalone publication test above only keeps query snapshots.

| 512 sources | Before median µs | After median µs | Before p99 µs | After p99 µs |
|---|---:|---:|---:|---:|
| Cut one stripe | 163.1 | 85.1 | 227.9 | 139.5 |
| Return one stripe | 147.7 | 70.4 | 205.3 | 117.5 |
| Cut 64 stripes | 165.5 | 90.0 | 228.4 | 138.0 |
| Cut 256 stripes | 159.4 | 109.4 | 243.4 | 155.3 |
| Mixed cycle including checkpoint restore | 1,017.3 | 874.9 | 1,197.5 | 1,016.9 |

One-stripe peak extra payload fell from 333,944 to 271,320 B. Mixed cycle peak fell from 723,660 to 697,404 B while allocation count rose from 227 to 318. The 64-source fixture with 24 pieces away cut in 22.6 µs versus 29.7 µs. Neither material preparation nor checkpoint restore is proportional only to changed pages. Concurrent contention, large changes in object locality and prolonged production workloads remain unmeasured.

## Represented and active populations

Run `ctest --test-dir build-engine -R population -V` for the short controls. Run `build-engine/population_tests.exe --bench` and `build/microvoxel.exe --array-bench` separately for the curves. Both games also support the [interactive array](../games/clearing/README.md#heat-array) and scripted `--tour`.

Tables use the first of [three local Windows Release runs per executable](../benchmarks/results/2026-12-22-populations.txt), 2026-12-22. The file includes throughput and median / p95 / p99 / maximum in µs, with upper middle and nearest-rank tails. Single initializations have one timing per run. Sub-microsecond intervals approach clock resolution and zeros mean below resolution. No background load control. CPU timings include the test executable's ordinary C++ allocation counters. Peak bytes count the greatest extra live payload during the operation. Capacity counts cover named arrays. Neither includes allocator metadata, aligned or foreign allocations, stack, OS or driver memory. Retained snapshots already alive at the start of an interval are outside its extra peak.

### Geometry and placements

Build one [local index](../engine/README.md#independent-domains) of disjoint half-metre grid cubes scattered through the same 1,000 × 1,000 m footprint. Probe 200 occupied centres, downward rays and 10 × 2 × 10 m boxes. Point and region queries count closed bounding candidates. An early million-record run failed the single-owner check because the fixture permutation overflowed 32-bit multiplication. The corrected permutation uses a 64-bit product. All reported runs use the correction.

| Cubes | Build ms | Index bytes | Build peak bytes | Point µs | Ray µs | Region µs |
|---:|---:|---:|---:|---:|---:|---:|
| 100 | 0.023 | 14,208 | 16,656 | 0.1 | 0.1 | 0.1 |
| 1,000 | 0.327 | 132,864 | 151,440 | 0.1 | 0.2 | 0.1 |
| 10,000 | 5.007 | 1,254,912 | 1,402,512 | 0.2 | 0.3 | 0.2 |
| 100,000 | 59.354 | 14,318,592 | 16,678,032 | 0.3 | 0.3 | 0.4 |
| 1,000,000 | 726.769 | 133,748,736 | 152,623,248 | 0.6 | 0.4 | 2.2 |

For motion, vary placements of one shared index within a 200 m square, moving one or all each round. Over 120 rounds compare linear and indexed rays in the original frame, then rotate and translate, refit, rebuild immutable domains and compare moved queries. Keep the first snapshot. A separate 3,000-ray control includes grid and mesh placements, unavailable coverage, ties, invalid poses and invalidation on append. At 1,000 objects, one shared shape uses 168 bytes of local index arrays against 168,000 for unique copies.

| Objects | Linear ray µs | Indexed ray µs | Rebuild after one move µs | Refit one µs | Refit all µs |
|---:|---:|---:|---:|---:|---:|
| 100 | 0.5 | 0.2 | 38.7 | 0.2 | 15.4 |
| 1,000 | 4.2 | 0.4 | 487.4 | 0.3 | 191.9 |
| 10,000 | 37.4 | 1.0 | 6,439.9 | 0.5 | 2,483.4 |

The 10,000-placement movable field took 3.19 ms to prepare from an existing linear field. Refit had no counted allocations. It updates an exclusively held query field and carries no parent resolution, atomic batch or snapshot retention guarantee. A full domain publication provides those resolved transforms and a new snapshot, with a 6,849,168-byte incremental peak. Long-distance rearrangements can degrade pruning. The 64-record automatic index threshold remains provisional.

### Thermal activity

The [controls](population.cpp) check a 257-store irregular contact graph against a separate per-edge flux sum for 160 steps. Compare every store, energy balance, retained copies, pulse cancellation, rejected steps, missing endpoints and full versus selective change results. The scaling fixtures seed groups of ten, then conduct and cool for 101 measured steps without further input. Sweep degree two from 100 through one million stores. At 10,000 also compare zero, four and eight contacts per store. Only whole groups can be activated. Both paths maintain the next schedule and change list. Final energy vectors must match exactly. Construction is separate and steady steps had no counted allocations.

| Active of 1 million | Selective median µs | p95 µs | p99 µs | Max µs | Full median µs |
|---:|---:|---:|---:|---:|---:|
| 0% | <0.1 | 0.1 | 0.1 | 0.1 | 2,837.8 |
| 0.1% | 6.4 | 6.7 | 7.7 | 8.0 | 2,999.2 |
| 1% | 62.7 | 66.7 | 67.3 | 69.5 | 2,967.1 |
| 10% | 683.8 | 698.6 | 702.5 | 773.2 | 3,286.7 |
| 100% | 5,057.5 | 5,143 | 5,439.4 | 6,588.3 | 5,044.9 |

At 1% activity the three selective medians spanned 62.7–66.1 µs. Each network used 45,000,004 array bytes at one million stores with degree two, including preallocated work space. The dense case takes the same sequential path in both modes. Fixed contacts, equal capacities and spatially grouped activity limit these results. The material solver still has its original limits and pair scans.

### Mixed material workload

At fixed 1 m³ and one or two owners, retain a snapshot, detach half, move and rotate, heat with bath exchange, encode v2, decode in memory and return. Use 120 cycles per case. Distinct source identities keep the stripes separate even when the cube is full. Verify balance, retained identity, support count and equal live allocation totals at cycles 40 and 120. Compare with [recoverable shapes](#fragmentation-and-recovery). The file system and rendering are excluded.

| Sources | Save bytes | Extra peak bytes | Median cycle µs | p99 µs |
|---:|---:|---:|---:|---:|
| 8 | 2,116 | 22,160 | 32.8 | 54.4 |
| 32 | 7,108 | 62,256 | 88.6 | 112.8 |
| 128 | 27,076 | 221,808 | 463.7 | 524.9 |
| 512 | 106,948 | 860,016 | 3,927.9 | 4,160 |

At 512 sources, median cut, restore and return cost 1,205, 1,067 and 1,168 µs respectively. Thermal advancement took 72.5 µs. Retained payload growth was 1,840 bytes across all four sizes. The experiment measures bounded reuse, with a checkpoint resetting journal history every cycle. It does not establish open-ended stability.

### GPU publication

The [Vulkan experiment](../client/application/windows.cpp) varies 2,048, 8,192 and 32,768 float samples in the same mapped allocation. Test zero, one, half and all heaters. After 90 initial steps and five warmup pairs, measure 100 pairs. Time host tick including change preparation, indexed writes plus acknowledgement, synchronous dispatch, full copy and synchronous redraw in that order. Compare all pixels and reject a patch with a late invalid offset without disturbing the previous image. Dispatch includes the queue wait. No GDI presentation, device-only timing or separate bus bandwidth measurement.

At 32,768 samples, one powered plate wrote 1,024 bytes in 2.4 µs versus a 131,072-byte full copy in 10.1 µs. With half powered, scattered writes took 159.6 µs versus 10.2 µs for a full copy. The two median draws were about 321 µs each. Automatic mode therefore uses a full copy above a provisional 1/64 changed fraction. The benchmark forces both paths. The allocation remains fixed. Plate samples are directly indexed and these timings do not predict large 3D geometry rendering costs.

## Independent thermal field

Run `build-engine/thermal_tests.exe` in a standalone Release build. The [engine tests](thermal.cpp) exercise equilibrium, 1,600 J from a 200 ms pulse, submillimetre queries within one region, a prescribed bath, unequal capacities, four fine contacts against one coarse face, two different materials and a mesh with an empty notch. Rejected edits, an unstable timestep, excess subdivision and a missed source leave the previous field and journal available. Check exact and approximate compaction separately, including the capacity-weighted result after a nonuniform pulse.

### Temperature comparison

Heat a 0.5 m corner cube of an insulated 2 m cube at 2 kW for 2 s. Compare at all 4,096 cell centres of an independent six-neighbour finite difference stencil with 0.125 m spacing and 0.0125 s steps. Constant diffusivity is 0.03 m²/s. Each run stores 4,000 J within 1e-8 J. A separate uniform 8³ stencil at matching spacing and timestep agrees with the full 512-region solver within 1e-10 K. The table compares against the finer 16³ stencil, which itself has discretization error.

| Partition | Finest spacing (m) | Step (s) | Regions | RMS (K) | Max absolute (K) |
|---|---:|---:|---:|---:|---:|
| Uniform | 0.25 | 0.025 | 512 | 0.512 | 6.046 |
| Adaptive | 0.5 | 0.05 | 11 | 1.084 | 14.515 |
| Adaptive | 0.25 | 0.05 | 49 | 0.516 | 6.086 |
| Adaptive | 0.25 | 0.025 | 49 | 0.514 | 6.058 |
| Adaptive | 0.125 | 0.0125 | 196 | 0.119 | 1.148 |

### Heating, placement and recovery

One local Windows x64 Release run on 2026-12-22. Each of four cycles heats 1 m³ for 4 s at 30 kW, retains a hot snapshot, moves and rotates the body, then cools for 11 s toward 20 °C at 1/s. Steps are 0.05 s. Each solid keeps one grid record. At the end of the first pulse all three have 198 active records and 2.34375 m³ at maximum side length 0.25 m or less. Thermal records return to one after every cycle with the 0.02 K merge allowance. The original placement and temperature remain queryable through the retained copy.

| Side (m) | Logical sites | Hot regions | Hot bytes | Scratch bytes | Four cycles (ms) | Worst residual (J) |
|---|---:|---:|---:|---:|---:|---:|
| 8 | 549,755,813,888 | 199 | 24,936 | 23,664 | 71.37 | 1.01e-8 |
| 16 | 4,398,046,511,104 | 202 | 25,176 | 23,712 | 75.60 | 9.26e-9 |
| 32 | 35,184,372,088,832 | 205 | 25,416 | 23,760 | 74.42 | 3.44e-9 |

The 16 m run spent 0.34 ms on source integration, 68.67 ms on transport including the bath, 2.02 ms on staging and refinement, 0.59 ms on compaction and 3.40 ms on field publication across four cycles. The first move including snapshot and checks took 0.0064 ms. A batch of 10,000 transformed queries took 0.245 ms. Total includes those probes and test overhead. These are indicative CPU measurements with fixed active detail. No large active population or GPU throughput claim follows.

Estimated live body storage began at 392 bytes and recovered to 9,096 bytes on each cycle including bounded journal history. Counts cover body and material data, region capacities and live journal records. Scratch counts staged region capacity and flux or grouping arrays. These estimates omit allocator overhead, reallocation peaks, transient journal copies, additional retained snapshots, geometry, GPU and process memory. Repeated counts check representation growth only. Allocator fragmentation remains unmeasured.

In both [playable labs](../games/clearing/README.md#thermal-lab) the Vulkan tour checks heating, unchanged field storage during placement, cooling and return to a suspended clearing. The existing domain movement and drill/restore checks remain separate.

## Localized material transactions

Run `build-engine/population_tests.exe --transactions` for the [transaction workloads](population.cpp). The ordinary population test includes the fault sweep and independent overlap checks. The [raw measurements](../benchmarks/results/2026-12-23-transactions.txt) contain three runs before and three after optimization, Windows x64 Release on 2026-12-23. The baseline uses 9e6021b with the workload driver and timing probes added first. The original [mixed control](#mixed-material-workload) uses the same 120 cycles in both versions. Each cycle retains a copy, cuts half the material, moves, heats, exchanges heat with the bath, encodes, restores from memory and rejoins. It includes temporary retirement and invariant checks. Filesystem and renderer work are separate.

### Before and after

Median of three run medians in µs. Peak extra live bytes and maximum ordinary allocation counts are for one complete cycle. Timings in the raw file include upper median, nearest-rank p95, p99, maximum and throughput.

| Sources | Before µs | After µs | Before peak bytes | After peak bytes | Allocations before / after |
|---:|---:|---:|---:|---:|---:|
| 8 | 35.0 | 26.6 | 22,160 | 21,612 | 335 / 174 |
| 32 | 92.1 | 63.8 | 62,256 | 54,252 | 525 / 195 |
| 128 | 485.3 | 283.8 | 221,808 | 187,596 | 1,035 / 215 |
| 512 | 4,019.9 | 1,032.6 | 860,016 | 723,660 | 2,841 / 227 |

For 512 sources, the three median cycles ranged from 3.978 to 4.163 ms before and 1.021 to 1.067 ms after. The median p99 went from 4.430 to 1.193 ms. Median cut time went from 1,278.3 to 203.2 µs, return from 1,187.8 to 162.8 µs and in-memory restore from 1,082.0 to 317.6 µs. Operation medians do not add up to a cycle median.

The separate profile reports stage means. In the first 512-source trial the cut's inventory pass went from 443 to 5.3 µs and clipping from 141 to 9.2 µs. Partition includes lattice validation and support checks. Recovery includes disjointness and grouping. Build includes local indexes and initial thermal validation. Journal includes field preparation. Staging covers the former assembly copy and map updates, now just insertion for a cut. Placement includes participant validation and shared frame preparation. Commit includes live replacement and immediate retirement. Later destruction of scratch values falls outside the individual probes. The decode rebuild subset overlaps construction and placement. The optimized reader no longer creates a temporary index for the entire original solid.

### Sustained edits and retained readers

Each of 13 additional cases makes 120 cuts and returns without reloading. The root journal fills and rotates. Apply a heater and bath to the detached piece between operations. Verify the ledger, ownership count and live allocation totals at cycles 80 and 120. The recorded fingerprints of six detached states and the final joined v2 bytes agreed for every corresponding case across all six runs. These are regression checks alongside the [dense oracle](#fragmentation-and-recovery).

| Variable | Control | First optimized run |
|---|---|---|
| Other owners | 64 source stripes, one stripe edited, 0 / 8 / 24 other stripes detached and moved | Median cut 21.7 / 25.7 / 29.6 µs |
| Fragmentation | One material, 0 / 8 / 24 persistent holes with their own pieces | 1 / 33 / 81 root boxes, median cut 5.8 / 25.9 / 73.6 µs |
| Thermal detail | One material, intact box, no pre-refinement or 4³ / 8³ | 2 / 80 / 512 heat regions after return, median cut 5.8 / 8.3 / 18.8 µs |
| Retained snapshots | 24 moved owners, 0 / 1 / 8 old snapshots | 127,928 / 242,608 / 1,045,368 live payload bytes |
| Changed fraction | 512 stripes, 1 / 64 / 256 stripes removed | Median cut 164.5 / 165.6 / 159.5 µs |

The last row exposes the remaining cost of rebuilding the affected owner's whole index. Detached holes also change owner count. Compare the separate moved-owner series before attributing cost to fragmentation. Retaining eight snapshots cost 6.2 µs per copy and 3.8 µs per retirement at the median, including vector maintenance.

The repeated cases measure extra peak bytes and allocation count for the largest individual cut or join. Resident bytes count live ordinary C++ allocation payload above a baseline taken after allocating the input, timer vectors and history slots. The snapshot column measures incremental payload at copy time. Shared arrays can stay live longer after subsequent writes. The [allocation exclusions](#represented-and-active-populations) apply throughout. `TransferWork::stagingBytes` remains a separate destination-array admission check.

### Rejection checks

The ordinary test fails each successive ordinary C++ allocation until an operation succeeds. On the reference build this exercised 91 detached split, 30 motion, 47 return, 10 refinement and 76 decode failures. Compare encoded state, placement snapshots and untouched scene, journal and field storage after rejection. Compare the successful result with a control. These tests use exclusive access and do not model a concurrent reader racing publication. Compare the interval sweep against direct pair tests for 500 randomized collections (seed 2459). The [checkpoint tests](checkpoint.cpp) also reject duplicated heat regions and cross-owner overlaps with matching volume totals and recomputed checksums, and migrate single-slab v1 states with one and two owners.

## Checkpoint recovery

Run `ctest --test-dir build-engine -R checkpoint -V`. The [driver](checkpoint.cmake) starts a writer, terminates subsequent writers with `_Exit(73)` after exclusive open, partial write, complete write, file sync and close, and committed replacement, then launches a fresh reader each time. Repeat all five stops for two transitions. First detach one piece from the intact solid, then split that piece again. The reader must recover the prior owners until replacement and the new owners afterwards. The three-owner run checks further cooling, two joins and resumed conduction against an uninterrupted control. The pending path is never selected. These are real process exits on the test machine. They do not simulate failed storage hardware, torn filesystem metadata or loss of power.

The [reference run](checkpoint.cpp) heats for 80 steps, cuts, moves and rotates the piece and applies 17 cooling steps. A new process loads that state and builds an independent uninterrupted control. Compare canonical bytes, generated primitives, each inventory and transformed queries at all region centres on load and after each of another 140 steps, rejoining at step 70. Observed **zero byte differences** for this build. Separate controls cover mixed materials, compaction, mesh and analytical providers, retired IDs, pending heat pulses and tick phase in both [game clients](clearing.cpp).

Mutations cover unsupported schema and provider, truncation, checksum mismatch, lengths, participant count, duplicate ID, parent and revision mismatch, fragment reference, invalid capacity and altered coverage. The tests recompute the checksum for semantic failures and require the prior live bytes and snapshot pointer to survive rejection. Rebuild the renderer on every successful reload. Never use a pre-load journal cursor against a restored timeline.

### Local checkpoint measurements (historical v1)

Medians of three [Windows Release run means](../benchmarks/results/2026-12-22-checkpoint-grid.txt), 12 serial save/read/restore cycles per size and run. Each has three retained grid boxes and one piece. Save includes encoding, flush and replacement. Load includes reading, validation and reconstruction. The rebuild subset includes creating the assembly, deriving the partition, indexes and placement snapshots. Timings include warm filesystem caches. No claim about other storage devices.

| Side | Logical sites | Regions | File bytes | Restored field bytes | Save ms | Load ms | Rebuild ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| 8 m | 2³⁹ | 285 | 21,106 | 22,800 | 1.83 | 2.98 | 0.0123 |
| 16 m | 2⁴² | 291 | 21,538 | 23,280 | 1.83 | 2.80 | 0.0126 |
| 32 m | 2⁴⁵ | 297 | 21,970 | 23,760 | 1.84 | 2.90 | 0.0121 |

The table uses a two-byte test payload. The playable 16 m lab used 21,569 bytes with its 33-byte control payload. In that case the input buffer plus newly staged region arrays account for 44,849 bytes during restore. These are partial storage counts excluding the old live assembly, scratch material and coverage arrays, transient reconstruction, indexes, allocator, driver and OS overhead. Repeated round trips retained identical serialized bytes.

## Fragmentation and recovery

Run `build-engine/fragment_tests.exe`. The [8³ dense oracle](fragments.cpp) tracks owner, material and temperature for two materials in grid and mesh providers. Each run includes a nested cut, a cut across a prior seam and both materials, then six batches of six cuts with shuffled returns (seed 1977). Check transformed samples, analytic cooling with zero conductivity, volume, mass, heat capacity, energy, observation without mutation and retained snapshots. Reload before each shuffled return sequence and compare encoded bytes after every join. Other checks cover a full pinwheel tiling without mergeable pairs, distinct provenance, exact thermal collapse on uniform material and rollback under placement and budget failures.

### Local edit measurements

In each of 12 rounds cut N holes of 0.25 × 0.5 × 0.25 m, add 1 J to each piece without conduction, divide the first piece and return all N + 1 pieces to the root in steps of seven modulo their count. Require one geometry box and the expected energy each round. Try exact thermal compaction and check that the recovered record count stays constant after round one. In round six, save and reload in memory just before the extra cut. The table samples that point, including the root in the owner count. Peak owners are one higher. Logical cells use 1/1024 m pitch.

| Side | Logical cells | Holes | Owners | Boxes | Heat regions / active | Journal entries | Save bytes | Peak staged bytes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 8 m | 2³⁹ | 16 | 17 | 49 | 50 / 17 | 64 | 9,504 | 8,840 |
| 16 m | 2⁴² | 16 | 17 | 49 | 50 / 17 | 64 | 9,504 | 8,840 |
| 32 m | 2⁴⁵ | 16 | 17 | 49 | 50 / 17 | 64 | 9,504 | 8,840 |
| 16 m | 2⁴² | 4 | 5 | 25 | 26 / 5 | 40 | 4,272 | 4,488 |
| 16 m | 2⁴² | 30 | 31 | 77 | 78 / 31 | 92 | 15,608 | 12,168 |

First of [three local Windows Release runs](../benchmarks/results/2026-12-22-fragments.txt). Each triplet is median / p95 / maximum in microseconds for the whole engine call. There are 12N root cuts, 12(N + 1) returns and just 12 samples each for subdivision and thermal compaction, so p95 equals maximum for the last two. Thermal steps, observations, checkpointing and rendering are outside the timers.

| Side | Holes | Root cut | Return | Detached cut | Thermal compaction |
|---|---:|---|---|---|---|
| 8 m | 16 | 40.2 / 68 / 79.1 | 41.1 / 69.6 / 81.2 | 32 / 57.1 / 57.1 | 2.3 / 2.8 / 2.8 |
| 16 m | 16 | 36.2 / 56.8 / 69.9 | 38 / 58 / 90.1 | 29.3 / 42 / 42 | 0.9 / 2.6 / 2.6 |
| 32 m | 16 | 35.5 / 53.1 / 72.1 | 37.2 / 62.4 / 74.1 | 23.1 / 46.2 / 46.2 | 0.8 / 1.1 / 1.1 |
| 16 m | 4 | 17.4 / 28.6 / 35.3 | 19.2 / 26.6 / 28.1 | 12.1 / 20 / 20 | 0.5 / 7.1 / 7.1 |
| 16 m | 30 | 51.4 / 71 / 117.7 | 53 / 76.8 / 94.6 | 33.7 / 49.1 / 49.1 | 3 / 3.9 / 3.9 |

Peak staging counts prepared destination geometry fragment and heat arrays only. See [budget exclusions](../engine/README.md#exact-support-recovery). Repeating the same holes recovered one box with 26, 50 or 78 heat regions. Increasing extent at fixed cuts left the storage counts unchanged. Increasing the number of holes increased work. These fixtures leave large regions uniform and say little about fully detailed worlds. The [fixed corner control](#heated-material-transfer) has a different thermal workload and reports means.

In a separate [playable lab](../games/clearing/README.md#divide-and-rebuild) Vulkan tour, four detached pieces and three remaining boxes used 720 bytes of grid hierarchy or 13,040 bytes of mesh hierarchy. Each published 9,584 field bytes for 299 regions plus a header. Four 48-byte placement records use the air buffer each frame. These are payload sizes. Allocated buffers, driver work and frame cost require separate measurement.

## Heated material transfer

Run `build-engine/transfer_tests.exe`. The [independent dense check](transfer.cpp) visits 16 × 8 × 8 cell centres in a rotated 2 × 1 × 1 m solid. Integer ranges determine membership in the source, the two materials and a cut crossing both materials and thermal regions. Different densities, specific heats and initial temperatures include negative energy relative to 20 °C. Zero conductivity isolates the analytical pulse and bath response. Check unique ownership, composition, volume, mass, capacity, temperature, signed energy, transformed queries and retained snapshots for grid, triangulated and analytical boxes.

The failure cases include duplicate IDs, repeating a cut in an empty hole, a missing part of the requested volume, overlapping inputs, an off-lattice plane, an empty remainder and movement into the solid. Independently refining both halves beyond the combined 1,024-region limit forces a failed join. The test compares field storage, shared placement, journal and budget before and after rejection.

### Repeated fixed cut

One Windows x64 Release run on 2026-12-22. After a 120 kJ pulse, cut the same 0.875 m cube and return it 100 times per size. No intervening thermal steps. The initial grid record becomes three remainder boxes plus one piece, then returns to one. The 16 m case represents 4,398,046,511,104 logical sites. The first cut splits 72 thermal records, including splits at the retained slab boundaries. Each subsequent join keeps the same thermal count.

| Side (m) | Initial regions | Solid + piece | Rejoined | Mean cut (µs) | Mean return (µs) |
|---|---:|---:|---:|---:|---:|
| 8 | 199 | 221 + 64 | 285 | 28.1 | 30.9 |
| 16 | 202 | 227 + 64 | 291 | 24.7 | 29.6 |
| 32 | 205 | 233 + 64 | 297 | 18.0 | 16.9 |

The staging arrays for destination fragments and heat records occupied 25,880 bytes on the first cut and 41,016 bytes on return at each size, using vector capacities. These are partial counts. They exclude original state, temporary partition work, materials, geometry, indexes, journals, allocator and GPU memory. Timing includes rebuilding destination geometry and indexes, field clipping, verification and publication. Differences in these single-run means cannot establish a speed trend. Arbitrary cutting patterns and growing active populations remain unmeasured.

A separate conducting run moves the piece away and checks its energy stays constant through 20 insulated steps on both sides. Cool the piece alone, join, cool the whole body, compact, cut again and apply new heat. [Both Vulkan tours](../games/clearing/README.md#cut-and-return-a-hot-piece) also exercise the join after moving, rotating and separately cooling the piece.

## Domain motion and detachment

The [domain test](domains.cpp) retains a negative-origin parent near 2^34 m and a tilted child containing a single 2^42-cell solid. Check all eight corners against the world bounds, point round trips within 5 µm, vector round trips within 1e-14 and relative placement. Move the parent, reverse record order and grow the container. The old hit survives on the old snapshot and the new one misses. Both use the same local index. Duplicate IDs, reserved zero, missing parents, cycles, scale, reflection and nonfinite poses must fail without replacing the published snapshot.

Compare 4,000 seeded rays across 40 poses of two placements sharing analytical boxes, grid boxes and triangles. The linear oracle triangulates boxes, explicitly applies pitch and yaw to vertices, then traces world-space triangles. Require the same hit status, domain and local ID, and distances within 1e-10 m. Separate rotated fixtures check equal-distance ties and unavailable-only domains before, at and beyond known hits in either input order.

One CPU Release run on the development machine gave the following elapsed times.

| Work | ms |
|---|---:|
| Build one local 30-item hierarchy | 0.010 |
| Compose 40 rotations | 0.010 |
| Resolve 40 two-domain snapshots including placement bounds | 0.034 |
| Rebuild the triangle reference for 40 poses | 0.783 |
| Query local indices 4,000 times | 0.426 |
| Linear world queries including comparisons | 13.653 |
| Build 10,000 single-domain snapshots with a one-cell box | 3.432 |
| Same with one 16,384³-cell box | 3.328 |

Both boxes have one stored record. This checks that placement avoids cell enumeration. It says little about a large active population. Timings include clock overhead, and the linear oracle uses more primitives. No throughput or general speedup claim follows.

[Environmental checks](environment.cpp) move a rotated barrier between observations. A stored plume retains the old occlusion and the current query sees the newly clear path. Move and turn an emitter after seven steps, with one active batch and one pending. The old two batches stay near the old opening. New exhaust leaves along the rotated normal. Track 0.8 total tracer units within 1e-10. Reject mixed snapshots, misaligned anchors, tilted atmospheres and mismatched local geometry. [Both ridge styles](clearing.cpp) move while the upper window exhausts, retain the same geometry and indoor inventory, verify changed flow and audit 120 more steps. The [visual comparison](../games/clearing/README.md#move-the-uphill-cabin) freezes both views at 11.5 seconds.

## Localized edits

[Standalone checks](changes.cpp) alternate 2,000 drills and 2,000 restorations in a rotated 16 m cube at 1/1024 m pitch. One through-hole spans 1 × 16,384 × 1 cells. The four remaining disjoint boxes plus the removed column must account for exactly 2^42 cells. A cached ray through the bore must change on both removal and insertion. An adjacent ray still hits. Each restoration explicitly reuses the original solid and index. This measures known inverse edits. Automatic compaction of arbitrary damage and material transfer to debris remain open.

Check rejection of stale and overflowing revisions, missing support, incomplete geometry and a future consumer cursor. Test appearance, availability and temperature subscriptions separately. Test both world placements and local support. Hold the initial snapshot across the loop, check retirement of an intermediate index by weak reference and require exactly 32 retained commits. A consumer older than the retained history must refresh even for a different domain.

One standalone Release run measured 0.878 ms authoring, 4.238 ms journal preparation, 0.348 ms dependency discovery and 1.857 ms for indices and placement across all 4,000 changes. Total time including checks was 10.516 ms. The journal currently copies the bounded history while staging. This fixture has one change per commit.

### Screen edit comparison

The [clearing test](clearing.cpp) shifts and turns the terrace, verifies a one-board change covers 0.1875 m vertically and retains the old obstruction snapshot. Repaint and check frame identity, measured band storage and pressure. Inject unavailable channel coverage and require the failed edit to leave journal, boards, frame and measurements unchanged. Replace the board and verify a formerly clear ray is blocked.

Start with smoke already in the uphill cabin. Reverse wind and compare 39 edits in the moved frame, cycling through eleven openings, full removal and closure three times. The reference regenerates both cabins with the same authored boards merged into the upper scene. It remeasures the entire cabin and outer screen and rebuilds both indices. Check every band, 24 rays per edit, pressure link rates, outdoor uptake and cabin smoke after seven steps per edit. The local update keeps both fixed indices. Physical accuracy remains unverified.

One CPU Release run gave these cumulative milliseconds over 39 changes. Timing of edits excludes the seven simulation steps and correctness checks.

| Work | Grid | Triangles |
|---|---:|---:|
| Generate boards and compare changed records | 0.072 | 0.418 |
| Stage journal | 0.065 | 0.087 |
| Check dependencies | 0.007 | 0.007 |
| Remeasure outside passages | 1.060 | 3.603 |
| Replace screen index and refresh placements | 0.137 | 0.885 |
| Total local edit including publication and timing overhead | 1.413 | 5.099 |
| Total full rebuild | 150.836 | 606.861 |

Separately, the existing [720-step connected trial](#instrumented-connected-trial) with the screen removed used 41.97 / 46.53 ms on airflow, 1.27 / 1.39 ms on room updates, 614.21 / 1,226.54 ms on collection and 184.16 / 315.68 ms on drift and publication (grid / triangles). The fixed-pressure control still uses one combined upper index.

Both [Vulkan tours](../client/application/windows.cpp) verify that turning skips the screen upload and painting reuses the physical snapshot. They compare the paused frame after removing one board byte-for-byte with a fresh upload of every hierarchy. On the development GPU, fixed geometry occupied 2,237,280 / 3,757,760 bytes. The screen alone used 2,640 / 32,560 bytes after removing a board. One tour measured 3.856 / 6.639 ms for fixed geometry preparation and 0.0065 / 0.0369 ms for the edited part. These are host-side hierarchy builds and mapped buffer writes. They exclude shader execution and frame presentation. The whole small screen is replaced each time.

### Parcel filter comparison

Every sixth step of a separate 720-step open-screen run, [filterTrial](clearing.cpp) copies all active pools and current inlets. Run [all-pairs and grouped sampling](../engine/materials/parcels.hpp) in alternating order on identical inputs. Require exact agreement on every final parcel amount and sample receipt. The [standalone fixtures](foundation.cpp) also check oversubscribed proportional sharing and unknown space on a required visibility path.

| Style | All pairs | Group candidates | Positive-density visibility checks | All-pairs ms | Grouped ms |
|---|---:|---:|---:|---:|---:|
| Grid | 1,962,990 | 182,418 | 154,547 | 108.334 | 106.710 |
| Mesh | 1,976,490 | 175,476 | 148,442 | 201.324 | 199.224 |

These CPU Release totals include filter preparation and exclude copying the fixtures. The filter rejects about 91% of pairs. The original density check already skips visibility for zero-density pairs. The measured time difference is small and varies between runs. Keep all-pairs collection as the default. Investigate the cost of the remaining visibility queries before choosing an acceleration strategy.

## Independent environment tests

Use the [engine-only build](../engine/README.md#environmental-module) to exclude both games and Vulkan. A separate 12 m³ chamber supplies its own source, temperatures and vents. Full output is 900 W. At 15% oxygen a one-second sealed step adds 450 J and 0.005 tracer units and consumes 0.001 equivalent m³ of oxygen. Zero oxygen stops the reaction. With both layers initially depleted and the vents reopened, lower-layer oxygen reached 13.38%, 17.27%, 18.67% and 19.31% at 15-second intervals. Power rose from zero to 838 W in 60 seconds.

Two translated chambers exchange smoke and retain one initial unit across rooms, pending emissions, active clouds and dispersion within 1e-10. Repeated read-only observations leave the replay unchanged. Reject duplicate state, a later invalid volume limit, a later negative lifetime and missing obstacle coverage during transport. Verify unchanged counters and inventories and resume against a clean replay.

Compare 3,362 mixed-scene segment queries with linear traversal. Repeat overhead interception, edge escape and removal with analytical boxes, grid solids and triangle surfaces. The clearing test additionally tracks the same cloud through 0.6 seconds with and without the canopy, reverses wind and checks both tracer ledgers. Rejecting a second cabin also preserves the first cabin's time, smoke and rain collection.

## Cabin ventilation check

The [foundation tests](foundation.cpp) check measured area across a one-cell change, incomplete coverage and equal-pressure controls. The [clearing tests](clearing.cpp) compare both providers with a sliding window, an added blocker of the other geometry type, an obstructed shaft, limited makeup air, a taller stack and reversed wind. They also check counterflow at a tall opening, thermal response and the smoke inventory.

Run `build/clearing_tests.exe` to print the 30-second comparison. The door is open, the flue blocked, the fire off and the air at 12 °C inside and out. Start with one unit of smoke and the default wind. The table gives the fraction remaining in the Windows run on 2026-12-22.

| Sash travel | Grid, two layers | Triangle, two layers | Earlier grid, one zone | Earlier triangle, one zone |
|---|---:|---:|---:|---:|
| 0% | 1.000 | 1.000 | 1.000 | 1.000 |
| 25% | 0.586 | 0.590 | 0.581 | 0.584 |
| 50% | 0.362 | 0.365 | 0.352 | 0.354 |
| 75% | 0.247 | 0.249 | 0.235 | 0.237 |
| 100% | 0.189 | 0.190 | 0.177 | 0.178 |

At 0% the door and intake have equal external pressure in this fixture. The two-layer run starts with equal concentrations in both layers and checks that halving the timestep changes remaining smoke by less than 0.001. The absolute difference between hosts must stay below 0.005. The separate single-zone control retains the exponential decay check. Grid snapping changes the area slightly. These are simulated results under the [clearing assumptions](../games/clearing/README.md#scope).

## Layer checks

- A stationary control, an insulated 5,000 J pulse, transfers at both volume limits and invalid steps exercise [layer transport](../engine/materials/layers.hpp). Check the combined energy of both air volumes and the lining. During gameplay, include fire input, net exterior heat loss, directly captured smoke and ventilated smoke.
- Night, rain, wind and a fire with the door and window closed reproduced about 0.060 smoke after 120 seconds under the old 99% capture cap. With the flue open and the original intake clear, both hosts now have zero smoke indoors throughout that run. Reducing intake area to one quarter produced over four units of smoke with fixed fire power. With oxygen coupling the same run produces about 2.41 units. After shutdown, stored heat falls.
- Burn for 25 seconds with the door, window and damper shut. Compare eye height and transmission while paused. Extinguish the fire, keep the flue blocked, open the door and compare high and low windows from identical states. After 10 seconds the high opening left 1.141 units of smoke in both hosts. The low opening left 1.406 in the grid cabin and 1.404 in the triangle cabin. Clear areas match within each host.
- Both window tours capture the rainy hearth, standing and crouched views, and both window positions. The rising and descending boundary and temperature probes are also checked headlessly.

## Oxygen and combustion

[Foundation controls](foundation.cpp) compare the layer update with a hand-calculated transfer. Starting with 2.0 and 0.5 equivalent m³ of oxygen, the fixture admits 0.5, exhausts 0.2, transfers 0.2 upward and consumes 0.15. Expect 2.2 below and 0.45 above. Check both volume limits and reject overdrafts and invalid exterior fractions without changing the room.

[Clearing controls](clearing.cpp) start with 75 m³ of air at 20.9% oxygen. Each step checks that initial oxygen plus imported oxygen equals remaining, exported and consumed oxygen within 1e-9 equivalent m³. At full power the accelerated hearth consumes 0.045 equivalent m³/s and supplies 21 kW and 0.065 smoke units/s. Compare the first ten seconds against linear depletion. With the flue blocked, halving the timestep must change final inventory and normalized fire power by less than 0.001 each. Zero oxygen must suppress heat and smoke even with ignition enabled.

Windows runs on 2026-12-22, daytime with default wind and the door and window closed for 120 seconds, followed by 25 seconds with both open in the clear-flue case.

| Measurement | Grid | Triangle |
|---|---:|---:|
| Blocked flue, fire power at 120 s | 31.86% | 31.86% |
| Clear flue, fire power at 120 s | 51.66% | 51.71% |
| Clear flue, mouth oxygen at 120 s | 16.308% | 16.310% |
| Mouth oxygen after cross ventilation | 19.416% | 19.410% |
| Fire power after cross ventilation | 100% | 100% |

In the accelerated fixture, check that oxygen strain slows the player while smoke exposure, cough and smoke strain stay zero. The [Vulkan tours](../client/application/windows.cpp) now check the calibrated open hearth at night in rain, including full fire, clear air, pause and cross ventilation.

## Breathing and plume checks

[Clearing tests](clearing.cpp) compare simultaneous standing and crouching samples during six seconds of smoke descent. Check that the standing player coughs, slows and recovers in clean air while lifetime exposure stays recorded. A single doorway with zero net volume flow must still emit smoke from its upper band when its lower band admits air.

For each host and both wind directions, verify the emitting side, a puff beneath the eave, motion past the roof, nonzero exterior concentration and persistence after closure. A clear flue and ample intake should produce only chimney smoke. The [playthrough](../games/clearing/README.md#breathing-and-outdoor-smoke) shows both paths.

## Smoke re-entry

[Foundation controls](foundation.cpp) numerically integrate a parcel, test its compact support and split an oversubscribed parcel between competing requests in a 1 to 3 ratio. Geometry checks distinguish blocked, divided and unavailable panels. [Clearing controls](clearing.cpp) also divide and cover a newly exposed gap with geometry from the other provider.

For an initially clean room check that emitted plus received smoke equals room inventory plus gross exhaust. Across all rooms check that emitted smoke equals indoor, pending, airborne and dispersed inventories combined to within 1e-9 tracer units. Gross exhaust includes repeated crossings. Each parcel can be drawn down only once per transfer.

The Windows run on 2026-12-22 accumulated smoke with a blocked flue for 31 seconds, opened both passages for six seconds and reversed the wind for 1.5 seconds. Closing both passages instead gave zero return. Calm air with the warm cabin produced simultaneous high exhaust and low inflow at both openings.

| Tracer returned after reversal | Grid | Triangle |
|---|---:|---:|
| Window becomes inlet, authored roof (d81e514) | 0.08138 | 0.08118 |
| Door becomes inlet, authored roof (d81e514) | 0.04911 | 0.04896 |
| Window becomes inlet, local geometry (39bd05d) | 0.05038 | 0.04959 |
| Door becomes inlet, local geometry (39bd05d) | 0.03672 | 0.03737 |
| Window becomes inlet, shared geometry and masked intake | 0.04990 | 0.04909 |
| Door becomes inlet, shared geometry and masked intake | 0.03656 | 0.03716 |

The earlier run was saved before extraction. All other printed single-room controls for opening areas, purge, temperature-dependent draft, oxygen, power and high versus low openings matched at reported precision. The changed cloud trajectories alter concentrations at the intake samples. These differences establish sensitivity to geometry. They do not establish physical accuracy.

The separate two-cabin test places an unlit receiver uphill at offset (−4.8, 5.1, −5.4) m. After 30 seconds of buildup the burning cabin vents through the door in reversed wind. Both cabins solve pressure independently. After 12 seconds the receiving player's exposure was 0.00132 on grid and 0.00135 on triangles in game concentration × seconds (0.00236 and 0.00240 at 39bd05d, 0.00274 and 0.00271 at d81e514). A closed receiving window or a cabin outside the plume gave zero. This tests translated, aligned rooms with outdoor tracer transfer. It includes shared obstructions. Exterior heat transport remains open.

## Shared obstructions

[Independent tests](environment.cpp) put a screen only in the receiving region, translate both sites and compare analytical boxes, grid solids and triangle meshes. Force a parcel's free-space radius through the screen. Its centre stays on the source side, masked density across the screen is zero, same-side density is positive and the inlet receives nothing. Open a gap during observation, check the retained prior snapshot, then advance and verify crossing, delivery and total tracer within 1e-10. Unknown space in front of a known blocker rejects a probe in either placement order. Unknown space behind it is irrelevant. A failed sampling step publishes no changes.

The [playable ridge](../games/clearing/README.md#two-cabins-on-the-ridge) places the unlit receiver at (−5.25, 4.875, −5.5) m on a stone terrace. The [clearing test](clearing.cpp) repeats each layout from a clean reset. Both cabins have opposing openings, reversed wind and blocked flues. In the retained independent-pressure control from revision 98460dc, the receiver has identical initial pressure bands for all screens. The following results cover 720 steps at 60 Hz after 30 seconds of lower cabin buildup.

| Screen | Grid first arrival | Triangle first arrival | Grid received | Triangle received |
|---|---:|---:|---:|---:|
| Sealed | None | None | 0 | 0 |
| Seven boards removed | 4.23 s | 4.10 s | 0.02584 | 0.02659 |
| Removed | 3.75 s | 3.67 s | 0.04170 | 0.04406 |

Check the combined tracer budget every step to 1e-9. Also remove boards during the sealed run, require no inventory change at the edit and verify intake within two seconds. Setup and 720-step CPU timings printed by the test are diagnostics, including conservation checks and excluding rendering. They cannot establish frame rate or general scalability.

## Connected pressure on the ridge

[Engine tests](environment.cpp) use equal orifice resistances in series with a known 0.62 m³/s solution, a sealed three-node loop, a dead end, reordered edges and a closed edge. Two vertically offset chambers check the direction of flow after a wind reversal and a 75% lower-layer share of one incoming band. After 600 sealed steps, check total energy to 1e-6 J, oxygen to 1e-10 equivalent m³ and tracer to 1e-10 units. Check for zero outdoor collection and no emitted parcels. Invalidating the second site's dispersion settings must leave both sites unchanged.

The [connected trial](../game/terrain/ridge.cpp) adds the porch and uses the measured window for internal exchange. The [regression](clearing.cpp) uses the same buildup and 12 s observation period as the control. Airflow here is initial net window flow. Received is cumulative smoke entering the cabin. Each pair is grid / triangle.

| Screen | Free area (m²) | Airflow (m³/s) | First arrival (s) | Received |
|---|---:|---:|---:|---:|
| Sealed | 0 / 0 | 0 / 0 | None / None | 0 / 0 |
| Seven boards removed | 3.035 / 3.032 | 3.807 / 3.794 | 3.40 / 3.33 | 0.03652 / 0.03796 |
| Removed | 5.467 / 5.467 | 4.147 / 4.131 | 3.13 / 3.07 | 0.04125 / 0.04350 |

Smoke arrives earlier than in the control. The new intake samples about 0.8 m farther out at the screen and the porch layers mix incoming smoke immediately. This comparison changes both pressure and sampling location. The Vulkan tour opens the screen at eight seconds, so its arrival clock includes time spent sealed.

Restart the unlit uphill cabin at 28 °C and 16% oxygen with ambient porch air at 12 °C and 20.9%. The sealed screen admits no outdoor air. At 0.5 s the window shows about 0.36 m³/s entering low and leaving high. The cabin still has an exterior door and low intake. Compare mean cabin conditions after 12 s.

| Screen | Temperature (°C), grid / triangle | Oxygen (%), grid / triangle |
|---|---:|---:|
| Sealed | 26.26 / 26.26 | 16.54 / 16.54 |
| Seven boards removed | 20.96 / 20.98 | 18.19 / 18.18 |
| Removed | 20.52 / 20.54 | 18.32 / 18.32 |

Reverse wind and verify that open-screen flow reverses. Reseal with smoke already present and require outdoor withdrawal to stop while allowing internal circulation. Reopen and check recovery. Check combined tracer to 1e-9 each step. These are regression observations for the configured volumes and prescribed wind. Physical validation and larger networks remain open.

### CPU workload comparison

One local Release run timed 720 ambient steps including tracer checks, excluding initialization and rendering. The connected run includes the porch, its outdoor samples, extra budget checks and the joint pressure solve. Each pair is grid / triangle, rounded to milliseconds.

| Screen | Independent control (ms) | Connected (ms) |
|---|---:|---:|
| Sealed | 175 / 332 | 126 / 240 |
| Seven boards removed | 209 / 374 | 257 / 446 |
| Removed | 218 / 325 | 802 / 1432 |

The open face was the most expensive case, about 2 ms per step for triangles. Profile the number of measured bands, inlet samples, visibility tests and pressure iterations separately before attributing the increase to one subsystem. These single-run timings give no estimate of variance.

### Instrumented connected trial

The optional `AtmosphereWork` argument to `advanceAtmospheres` accumulates elapsed CPU-side wall time and counts only on successful publication. The [ridge test](clearing.cpp) prints the following stages for 720 steps. One CPU Release run after domain integration gave these totals in milliseconds.

| Style and screen | Field setup | Airflow | Rooms | Collection | Drift | Inlet samples | Cloud visits | Whole trial |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Grid sealed | 0.18 | 3.24 | 0.66 | 4.13 | 120.87 | 9,762 | 106,617 | 129.48 |
| Grid gap | 0.16 | 23.76 | 1.06 | 68.23 | 170.64 | 19,116 | 170,292 | 264.33 |
| Grid removed | 0.16 | 40.99 | 1.37 | 614.47 | 177.44 | 48,642 | 174,081 | 835.18 |
| Mesh sealed | 0.15 | 3.70 | 0.74 | 4.25 | 248.27 | 9,744 | 106,617 | 257.58 |
| Mesh gap | 0.17 | 29.02 | 1.10 | 134.61 | 333.97 | 19,092 | 171,555 | 499.49 |
| Mesh removed | 0.21 | 46.02 | 1.43 | 1,180.02 | 306.05 | 48,624 | 175,344 | 1,534.51 |

Airflow includes port preparation, solving and routing. Rooms includes state copies, indoor advancement and inlet preparation. Collection includes demand, visibility and credits. Drift includes cloud movement, batching and publication. Counts sum the sample and cloud populations over steps. The whole trial also includes scenario setup per tick, cleanup and conservation checks, excluding initial reset and rendering. With the screen removed, collection cost dominated in both styles. Separate candidate rejection from visibility traversal in a follow-up measurement.

## Window resize regression

On an interactive Windows desktop run `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tests\Resize.ps1` after building. The [probe](Resize.ps1) selects each game's own Win32 window by process and class, then samples the centre pixel of the starting scene for one second at each size. Keep the window visible and the camera stationary. The old presenter occasionally exposed a black centre while painting bars. With retained painting both games produced zero black samples at 1280 × 720, maximized 2560 × 1377, 1034 × 796 and 1444 × 526 on the development machine. On 2026-12-23 both hosts again recorded zero black samples at the new 1920 × 1080 default, maximized 2560 × 1377, 1034 × 796 and 1444 × 526. This targets intermittent black clears. It cannot diagnose all driver, monitor or timing artifacts.
