# Simulation fidelity and spatial ownership

**R11j research proposals · 2026-12-26.** These are candidates for future consolidation. The [master fidelity contract](../Spatial_Engine_Design_v0.3.md#133-fidelity-controls) governs changes to physical detail. [R11i](../../benchmarks/results/README.md#block-owned-atmospheric-scheduling) scheduled selected heat and soot work within one shared publication interval. The [activity controls](../todo/Consolidation_and_Integration_Plan.md#activity-and-observation) now test when an owner needs work. The atmospheric modes below remain proposals. [Mechanical Lab](../../games/clearing/README.md#mechanical-lab) now demonstrates the first single-shaft experiment.

## C1 activity comparison

[Polling and skipping supported fixtures](../../benchmarks/results/Activity.md) now have a matched 150-tick control. The stream continues even with no readers. Skipping preserves a known constant reaction and wakes one bar on a scheduled withdrawal. It leaves fixture call counters behind world time. [C2](../../benchmarks/results/Activation.md) tests dependency discovery and persistent time for resting beams. A synchronized release can still exceed the tick budget. Other channels need independent tests. Reduced and statistical advancement and the [publication profile](../todo/Chunk_x_Chunk_AoI_Profile.md) remain separate studies.

## Atmospheric physics as a world setting

A world or server could offer **Enable advanced atmospheric simulation**, eventually exposing three choices. The authority records the policy because it can affect combustion, survival and production. Clients may choose presentation quality independently. Selecting a slower cadence for a detailed solver still uses that solver's physical model.

| Candidate | Physical behaviour |
|---|---|
| Simplified | Retain solid conduction, material heat storage, exchange with air and thermal diffusion. Approximate oxygen supply, ventilation and smoke transport using openings and background wind. Heat still spreads with pressure projection disabled. |
| Adaptive | Use detailed physics for important interactions and cheaper models elsewhere. Protect narrow paths and remote processes that affect occupied regions. |
| Advanced | Resolve buoyancy, connected pressure, advection, heat and smoke mixing, oxygen transport, combustion and material exchange wherever physical activity warrants it. Let geometry determine draft. |

All three can use sparse representations, independent update intervals and verified dormancy. Reconcile inventories, outstanding transfers and time when switching models. Test a burning sealed workshop, a blocked chimney and an open fire under each policy, including an unoccupied interval. Compare oxygen recovery, fuel used, exhaust, smoke accumulation and heat stored in the lining. See [S-14, S-18 and S-19](../Verification_and_Benchmarking.md#4-subsystem-acceptance-catalog).

**Simplified smoke experiment.** Inspired by the visible behaviour of smoke in Valheim, try compact parcels carrying quantity, extent, position and creation time. Integrate prescribed rise and background drift analytically until the next obstruction or weather change. At a ceiling, accumulate material and test local routes to openings. Merge compatible parcels while preserving quantity and relevant age information. Account for dispersal into a regional field, deposition or an explicit decay sink. Use the same open paths to estimate oxygen replenishment across buildings and machines. Keep sources active without observers.

## One scheduling unit can contain many resolutions

An owner could manage relationships, records, local calculations and a small set of appointments. Separate owner extent, storage detail, numerical resolution, scheduling granularity, interface detail, physical reach and rendering detail. A metre of space could contain fine geometry, adaptive heat, uniform oxygen, separate smoke, analytical movement, cached lighting and dormant rock. Only a shared relationship that needs more precision should force a neighbour to refine.

1. A change wakes affected owners. Merge redundant dependency signals. Keep [physical receipts](README.md#spatial-owner-appointments-and-receipts) individually accountable. A committed receipt belongs to its recipient even if further propagation waits.
2. Read compatible snapshots over the shared interval. Choose local detail and compute private proposals. Resolve both directions of influence with one transfer responsibility per interface, channel and interval. Publish together in deterministic order. Preserve pending amounts on rejection, restart and retry.
3. Notify affected neighbours, reschedule, condense or sleep as dependencies allow. Retire storage only after another representation accounts for its obligations. Balanced through-flow can still require work.

Example owner widths of 1, 2, 4, 8 and 16 m could use internal steps of 0.125, 0.25, 0.5, 1 and 2 m respectively. In a fully populated 16 m cube the two extreme pitches imply 2,097,152 and 512 samples. This arithmetic predicts no runtime speedup. Keep exceptional detail local to a fire, fracture or pipe. The [deferred addressing idea](Hexadecimal_Spatial_Addressing.md#direction-and-inherited-prefixes) could share parent prefixes, shorten offsets and skip empty levels while retaining octant flags, distinct signed origin cells and independent frames. The aligned 1/1024 m increment imposes no solver pitch.

## When a summary can advance the world

Build [regional summaries](../Spatial_Addressing_and_Query_Contracts.md#conservative-summaries) upward from represented information. A derived query summary owns no additional inventory. To simulate at a coarser level, first prove the summary sufficient for the requested behaviour.

- Preserve totals, coverage, weighted means, extrema, directional gradients, persistent sources and sinks, material contacts, effective transport coefficients, connected openings, validity and physical time. Keep disconnected spaces separate even if their averages agree.
- At a coherent boundary, [transfer authority](../Spatial_Information_and_Representation.md#5-preservation-contracts-and-transition-procedure) once. Suspend fine evolution. Reconstruct later from the **current** coarse state, using any retained detail only where compatible. Reject a transition that would erase a required connection.
- A 16 m owner can retain detailed boundary patches facing many 1 m owners. Sum fine fluxes over matching areas and elapsed times. Reconstruct local movement and gradients subject to donor budgets. Test both directions for leakage, reflection and jumps across a wall with a tiny vent. Use hysteresis and repeated crossings to check for exploitable gains.

## Persistent background activity

Distinguish [physical activity from observation](../Interaction_and_Simulation_Contracts.md#2-time-and-observation). Consider all players and remote dependencies in an explicit server policy. Camera motion, passive queries and visibility cannot choose authoritative outcomes. A distant workshop consumes stock, delivers work and wears down. Compare analytical cooling, lumped ventilation, aggregate power and manufacturing, scheduled geology and statistical ecology against finer histories. Defer evolution only while retained inputs cover the interval. Split at interruptions such as fuel exhaustion or a broken shaft.

[Weather coupling](../Environmental_and_Resource_Systems.md#weather-from-local-to-regional-scales) could pass solar and seasonal forcing into circulation, regional wind, cloud, humidity and precipitation, then into terrain exchange and individual vents. Return integrated heat, evaporation, condensation, aerosols and momentum or approximate uplift across each boundary once. A distant forest fire still influences regional weather even when individual plumes are unresolved.

Test similar scheduling for water, conduction, geology, machinery and resource networks. For lighting, invalidate affected caches when sources, obstructions or materials change. Compare direct visibility queries with localized updates for indirect light and scattering. Light needs its own response time.

## Mechanical Lab first experiment

[M1a results](../../benchmarks/results/README.md#supported-shaft) · [Analytical checks](../../tests/README.md#supported-shaft) · [Broader contact research](../todo/Mechanical_Physics_and_Engineering.md). The original experiment follows.

Start with a supported shaft, a flywheel and an adjustable brake. Let the assembly own angular position, signed angular velocity, inertia and accepted time. A drive supplies torque. A load takes work. Bearings dissipate energy. Keep the [energy accounts](../Industrial_Transport_and_Networks.md#7-electrical-and-mechanical-power) explicit even without a heat receiver.

Spin a 2 kg·m² rotor from rest with 4 N·m for 3 s without losses. Expect 6 rad/s, 9 radians travelled and 36 J stored. Disconnect the drive and apply a 2 N·m brake. Expect rest after 6 s and 36 J dissipated. Split at the stopping instant so a passive brake cannot reverse the rotor. Compare small fixed steps with analytical intervals, save midway and replay with different observation rates. Verify that rejected changes leave time and energy intact.

[M1b results](../../benchmarks/results/README.md#external-gears) now cover the following control. Connect a second shaft through a gear pair and check direction, ratio, reflected inertia and work under load. Explore when a constrained assembly can advance as one unit and when a changed connection requires resolving its parts. This leaves general rigid bodies and complete machines for later.
