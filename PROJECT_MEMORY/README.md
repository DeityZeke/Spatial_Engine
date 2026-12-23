# Spatial Engine handoff

## 2026-12-22 · Environmental module and measured smoke clearance

- Owner wants one custom C++20 engine and independent consumers. Follow the [integration workflow](../AGENTS.md#engine-integration-for-playable-experiments) for each experiment. Open, play and visually inspect both games after playable changes. Preserve master v0.3 and existing acceptance IDs.
- **Integrated and independently tested within bounds.** [spatial_environment](../src/README.md#environmental-module) now owns reaction rates, pressure and buoyancy, layer routing, air queries and attenuation, outdoor batching, transport and re-entry. Exposure is optional. Use [tests/environment.cpp](../tests/environment.cpp) for an example without game, player or renderer. All competing regions advance together or none publish. The clearing adapts scenario geometry, combustion parameters, occupant responses and HUD and only commits bucket changes after success.
- **Demonstrated.** Both games use the same environmental library. [Y changes the canopy](../games/clearing/README.md#change-the-overhang). Structural scene geometry now guides plume centres around roofs, trim and other obstacles. Keep d81e514 as the authored-roof comparison. The [regression notes](../tests/README.md#smoke-re-entry) record changed re-entry and exposure. Indoor controls matched the prior printed results.
- **Checked on Windows.** Engine-only 2/2, CPU and preview configurations 3/3 each. Both Vulkan tours and live Play.cmd runs passed on RTX 4070 Ti SUPER. Entered and closed the door, built up smoke, crouched, vented, toggled the canopy, reversed wind and inspected captures. Tests cover late failure, missing coverage, conservation and movement of an already airborne puff through canopy removal.
- **Limits.** Cloud edges can overlap solids. An edit enclosing an existing centre does not resolve penetration. Each source uses a local obstacle snapshot. Other rooms compete for tracer but do not yet share obstacles. CPU staging copies, full snapshot rebuilds and repeated probes need workload measurements. The preview buffer layout still knows about clearing effects.
- **Research only.** [Lithium](../docs/research/Lithium.md) is indexed and pinned. No dependency or code imported. The owner permits suitable licensed translations and adaptations. Follow [reuse requirements](../AGENTS.md#external-implementation-reuse) and maintain [attribution](../THIRD_PARTY.md).
- **Suggested next experiment.** Share measured obstructions across two translated regions. Put a barrier between an exhaust and a receiving inlet, cut a gap and compare arrival, return and cost with the existing unobstructed control. Include the sampling footprint so a solid cannot transmit smoke solely through overlapping cloud radii. Keep full fluid simulation out of this bounded test.

## 2026-12-22 · Oxygen and combustion

- [LayeredAir](../src/layers.hpp) transports oxygen at donor fractions with the same signed airflows and moving interface as heat and smoke. Track oxygen inventory as volume times fraction at fixed density. Check initial plus admitted against remaining plus exported plus consumed oxygen. Reaction products replace consumed gas volume. Exterior O2 stays at 20.9% even in returning smoke.
- [Both games](../games/clearing/README.md#oxygen-and-fire) keep F as a sustained fuel and ignition toggle. Lower-layer O2 scales output between 14.5% and 18%. The full-power experiment uses 21 kW, 0.045 equivalent m³/s oxygen consumption, 0.065 tracer units/s and 0.24 m³/s required flue flow for direct capture. Output, heat, smoke, buoyancy, capture demand, lighting and flame size vary together. These accelerated settings are for gameplay. There is no finite log inventory or ignition history yet.
- The right HUD reports mouth and layer O2, separate oxygen and smoke strain, and fire power. Smoke alone triggers coughing. Low O2 can impair movement and peripheral vision in visibly clear air. Player sampling leaves inventories unchanged.
- [Tests and measurements](../tests/README.md#oxygen-and-combustion) cover a hand-calculated layer transfer, invalid inputs, a zero-O2 start, half timesteps, closed and ventilated burns and recovery. With flue open and door and window shut for 120 seconds both hosts had zero room smoke and about 52% fire power. O and V restored full intensity and movement within 25 seconds in default wind. Keep checking the blocked-flue, smoke re-entry and two-cabin cases when adjusting rates.
- CPU-only and Vulkan CTest passed on Windows. Opened and played both launchers, including low oxygen with zero smoke, crouching while paused, recovery and fire shutdown. Moved the hearth prompt down to keep small flames visible. The scripted tours also compare the full, limited and restored flame from the same viewpoint.
- Completed in the environmental module milestone above. The proposal was to steer outdoor smoke using measured obstacles. Change a roof overhang or add a canopy in both hosts and verify plume deflection, release around the edges, re-entry and conservation without authoring new motion rules for each shape. Keep the former eave approximation as a comparison.

## 2026-12-22 · Wind trails, discovered openings and smoke re-entry

- Owner wants emergent outlets. Removing material or adding a window should change airflow through the resulting geometry. Keep manual controls and HUD labels separate from the solver. [Both games](../games/clearing/README.md#wind-trails-and-returning-smoke) scan four authored wall panels using `Scene::passages`. X removes/restores boards beside the door. Up to four extra clear rectangles get pressure bands, inflow sampling and exhaust without individual registrations. This earlier revision used authored flue, wall, roof and collision rules. The environmental module has since replaced the roof rule.
- In the reported view, +4.18 m³/s at the doorway meant inflow and −4.35 at the window meant outflow. Pale tapered trails follow incoming bands and I toggles them. B swaps wind direction. G allows buoyancy-driven counterflow. Smoke now starts inside the reveal, biased toward the upper portion of each emitting span. The [plume model](../src/aerosol.cpp) batches at 0.1 s and retires local clouds after seven seconds.
- [Engine parcels](../src/parcels.hpp) provide compact concentration and capped, proportional withdrawal. `tickShelters` gathers all inlets before releasing fresh exhaust. **Smoke back in** is cumulative. Count gross exhaust only in transfer balances. [Regression results](../tests/README.md#smoke-re-entry) include closure, reversal, competing inlets and two translated rooms. The second uphill cabin is headless only. No shared exterior obstacle or heat field yet. Dispersed material is accounted for, with regional transport deferred.
- The external review correctly distinguishes smoke strain from oxygen. The subsequent oxygen milestone introduced a separate oxygen inventory and ventilation-limited combustion, including controls with clear air and low oxygen. Keep oxygen, smoke and gameplay response independent. Longer-term ideas include querying real obstacles for plume deflection, connected rooms, material properties, adaptive resolution and persistence.
- Windows CPU and Vulkan tests passed. Both native tours exercised new controls. During live play a tree obstructed the stream-side approach. Moved the trunk back and raised low foliage. Keep testing the view from the front-right corner in both games.

## 2026-12-22 · Breathing and outdoor smoke

- [Both games](../games/clearing/README.md#breathing-and-outdoor-smoke) now sample smoke at the mouth. Lifetime exposure and recoverable strain are separate. Coughs, movement penalties and recovery are gameplay effects. Home preserves breathing state. P freezes transport and symptoms.
- The owner wants smoke to leave through windows and doors, linger under the eaves and roll outside. The shared clearing [plumes](../src/aerosol.cpp) use each band's outward tracer flux, including counterflow and direct flue capture. They persist after closure, move with the wind and affect outdoor exposure. This first version assumed clean incoming air.
- [Regression controls](../tests/README.md#breathing-and-plume-checks) track room, queued, airborne and dispersed inventories. Keep cumulative exhaust separate from remaining outdoor smoke. For a quick visual check, use a blocked flue and closed door and window with fire for 30 seconds. Press Home, B, O and V for doorway exhaust. B again switches the outlet to the side window.
- The smoke re-entry experiment proposed here is recorded above. Local airflow and general obstacle discovery remain separate tasks.

## 2026-12-22 · Heat and smoke layers

- Both games now use [two air layers](../src/layers.hpp) with a moving boundary, separate temperature and smoke, signed opening bands, wall heat storage and an energy and tracer balance. Keep the one-zone exponential control. [Measurements and controls](../tests/README.md#layer-checks) include high and low vents, an insulated pulse, cooldown, restricted intake, smoke clearance and timestep checks.
- Reproduced the owner's reported smoke increase with matching intake and flue rates. The old capture cap always spilled 1% indoors. The clearing now permits full direct capture at or above 0.24 m³/s outward flue flow. Weak or reversed flow can still spill smoke. Previously accumulated smoke must leave through ventilation.
- [Z crouches, T selects high or low window openings](../games/clearing/README.md#smoke-at-eye-height). Both CPU-only and Vulkan tests passed on Windows. Both tours and live launcher playthroughs covered standing, crouching and window height. Eye-level temperature and transmission follow the layers. Use P to compare poses at the same instant.
- Heat Room reference consulted read-only in the sibling checkout, especially `docs/Consolidation.2E-HeatRoom.md` and `experiments/HeatRoom/Simulation/Flow.cs`. Borrowed the test ideas of stationary air, heat pulses, internal transfers and cooldown. Our reduced model has a single lining and no local velocity grid. No dependency.
- The tracer and temperature parameters are illustrative. Independent frames, adaptive properties and discovery of new openings remain open.

## 2026-12-22 · Geometry-driven ventilation

- [Clearing controls](../games/clearing/README.md) now include `[` and `]` for quarter window steps and B for wind reversal. E targets the doorway or window opening, including empty space. Keep interaction targets separate from physical barriers and preserve reach, occlusion and the threshold guard.
- [Spatial and exchange routines](../src/README.md) measure clear area and centroid through axis-aligned passages and balance signed airflow. Both games use the same solver. The door and window each have two height bands. The hollow chimney, physical damper and low intake affect exhaust. Passage locations and pressure assumptions are authored. This earlier experiment used a single mixed room.
- [Tests and measured results](../tests/README.md#cabin-ventilation-check) passed in Windows CPU-only and Vulkan builds. Both tours and live launcher playthroughs exercised the inside door, partial window, wind reversal and grass. Keep checking close-ups. Grass speckles came from hashing reconstructed Y near zero. Smoke now integrates only across the visible cabin interior, including views beyond 8 m.

## 2026-12-22 · First playable clearing

- The owner wants both games to consume one engine. Exercise the same openings, ventilation, heat and fluid scenarios across both representations. Open and play each affected game, inspect the visuals, fix obvious defects and replay before finishing a turn.
- [Build and play](../README.md#build-and-play) with `Build.ps1 -Tours` after edits. Both [game launchers](../games/clearing/README.md) work on the Windows workstation. The tours exercise the keyboard handler and capture PPM files. Also try real-time walking and interaction. Check the approach to the door, foliage clearance, firelight, ventilation, chimney, lantern and rain collector.
- [Foundation experiment](../docs/decisions/Foundation_Experiment.md) and [tests](../tests/README.md) cover signed addressing, a single-cell edit of a solid representing 1,073,741,824,000 cells, shared grid/triangle queries, heat, smoke and rain. Both CPU-only and preview configurations passed CTest on Windows. Both Vulkan tours ran on the RTX 4070 Ti SUPER. No Linux run, production storage decision or performance benchmark yet.
- The grid cabin uses provisional 7.8125 mm alignment. The traditional cabin uses generated triangles. Shared scenery, collision proxies and single-volume ventilation are simplified. The stream is visual. Weather inputs and openings are explicit. The custom Vulkan preview uses synchronous CPU readback.

## 2026-12-22 · Current direction

- The owner likes nominal 8 mm for visible voxels and 4 mm for smoother forms, with adaptive detail attractive if economical. The supplied farm imagery was described as 25 mm. No pitch chosen. [Asset research](../docs/research/Voxel_Assets_and_Damage.md) records optional edge treatments, surface export, additive shell and interior data, local promotion and chopping. These ideas are hypotheses, with [proposed comparisons](../docs/Verification_and_Benchmarking.md#voxel-asset-comparisons).

- The owner confirmed [C++20, optional C, Windows first, Linux portability, Vulkan and future server authority](../docs/decisions/Initial_Project_Direction.md). Use the local workstation for initial benchmarks and preserve the ability to scale down for lower-end hardware.
- [Playable world](../docs/Reference_Game_Design.md#playable-world-goal) and [environmental comparisons](../docs/Verification_and_Benchmarking.md#environmental-comparisons) describe the desired emergence. A useful first play scenario is changing shelter, ventilation and fire in a windy cabin with a rain bucket outside.
- The [voxel comparison](../examples/voxel_scale/README.md) is a separate offline C++20 study. The owner will choose everyday voxel scale after comparing the candidates.

## 2026-12-22 · Earlier documentation baseline

- Active checkout is `Spatial_Engine` (underscore). Start with [development guidance](../AGENTS.md) and the [documentation map](../README.md#3-documentation-map). Master v0.3 is canonical. Companion revision 0.2 incorporates the owner's guidance. This file is a handoff, with no independent design authority.
- The ground-up engine serves [two games](../games/README.md) and mixed scenes. The minimum grid target is binary. Trillion-scale logical occupancy says nothing by itself about resident data or active work.
- The documentation review preserved all 38 F and 26 S scenarios and ADR-001 through ADR-028 in their original order.

## Optional read-only reference

The owner permits reading the sibling checkout `Spatial Engine` (space) and adapting snippets here. Keep it read-only and independent. No part of this repository requires it. Its C# experiments and timings do not qualify the C/C++ engine.

The following files are optional reading within that checkout.

- `docs/Architecture-Review.1D.3B.1.md` and `docs/evidence/architecture.1d.3b.1/Panels-Project.txt` describe retained observations and thin geometry. A moving jamb can change the exact answer while coarse coverage stays constant. This motivates the shared opening test.
- `docs/Architecture-Review.1D.3B.4C.md` and `docs/evidence/architecture.1d.3b.4c/summary.csv` compare summary publication and lookup workloads. Measure both cheap single reads and repeated rays after an edit. Separate changes to local content from changes to regional presence. Preserve instability flags.
- `docs/PERFORMANCE.md` indexes other experiments. Check scope, costs of retained history, cold starts and burst timings before designing a local comparison. Recreate useful controls independently.
