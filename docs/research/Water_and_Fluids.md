# Water and shared fluid experiments

**W0 research · 27 December 2026.** Start with a finite amount of liquid and ask which connected space it can occupy. A quiet lake needs a level and a capacity model. A river can have a steady level while continually delivering material downstream. These cases need different work even if their surfaces look identical.

[Master §§15.3 and 16](../Spatial_Engine_Design_v0.3.md#153-water-cycle-moisture-and-weather) and [environmental contracts](../Environmental_and_Resource_Systems.md#8-fluids-irregular-reservoirs-and-occupied-pathways) govern this investigation. W1 and W2 have a bounded transition in W2b. W3 covers a filled path. One moving-load trial connects it to M2c. Broader environmental and hydraulic coupling remains research.

## Generated terrain

[I2b](../../benchmarks/results/Twin_Pools.md) uses two naturally bounded depressions on the same seed. The receiving level reduces discharge and can reverse it. [World playback](../../benchmarks/results/Twin_Replay.md) separates hydraulic unavailability from observer residency. Unloading either side pauses the connected patch. The next comparison needs a longer reach between unequal floors with a real overflow receiver, measured momentum effects and explicit ownership during a missing arrival. The [G2 shaped dish](../../benchmarks/results/Cap_Water.md) supplies a separate test of capacity and tailwater at an editable notch.

[I2c](../../benchmarks/results/Ridge.md) compares the same unequal terraces under head-only transfer and the W6d flux extended across the two surface axes. Current carries water against a small adverse slope and responds to a returned barrier. Keep it at this third site. [Exact current compression](../../tests/reach.cpp) reduced retained bytes but increased median cost. Full physical eviction, partial beds and simultaneous catchments remain open.

[I2a](../../benchmarks/results/Terrain_Water.md) reuses the terrace and W1 to bound the source, W6a for metre beds, signed transfers and falls, and GEO1 for extraction. The unchanged flat-grouping control remains useful away from a new breach. Resolving every square on this small patch prevents instantaneous sharing along the shelf. The [separate replay](../../benchmarks/results/Terrain_Water_Replay.md) checks observation schedules, restart and arrivals. Next compare a [communicating receiver](../todo/Consolidation_and_Integration_Plan.md#integration-order) to the present collector. The [four-cap test](../../benchmarks/results/Sculpting.md#a-shaped-storage-boundary) supplies a static volume oracle for shaped floors.


## W6d and W6e

[W6d](../../benchmarks/results/Basin_Channel.md) completed the finite-boundary comparison proposed below. It preserved the donor ledger but damped the return wave. [W6e](../../benchmarks/results/Drift_Log.md) adds a guided beam. A screen contact can reduce the effective opening enough to measure an upstream response. Compare a future joint displacement and momentum solve with the tank, contact-only and unobstructed controls. Check the same stock moving through a section boundary, including overflow and restart. Apply hydrostatic force once.

## W6c displacement

[Guided flotation](../../benchmarks/results/Buoyancy.md) checks one idea in the [SpatialLab water proposals](SpatialLab.md). Keep the water inventory in one bulk owner and invert free capacity for level. Here the assembly moves, so its occupied cross-section translates relative to the bed. A separate direct clip checks the answer. The body can spill water by moving down even when there is no inflow. Both experiments and measurements are local to Spatial Engine.

The original follow-up proposed a finite pool at one channel boundary. Start with equal heads and zero flow, then pulse the inlet, partially close the connection, reverse the gradient and restart while discharge opposes it. Add a dipping body only after proving conservation on the stationary case. Account for liquid, heat, signed momentum and the reaction at the interface. Compare against a longer resolved reach. A failed transfer must leave both owners unchanged.

## W6b results and remaining comparisons

[The channel experiment](../../benchmarks/results/Channel.md) implements the one-dimensional candidate described below. A 1 cm rise reached the 19 m gauge at 2.32 s in the 36 m test. The thermal signal crossed its threshold later at 3.48 s. With the gate closed at 2 s, flow continued up the local surface gradient before reversing at 7.37 s. [Tests](../../tests/channel.cpp) separate equal-head movement, small-signal speed and the reaction of a dry step. The W6a flat instead changes everywhere at once.

Before extending to a branched valley, compare a finite tail basin with a longer resolved reach, including downstream fill, signed backflow, partial closure and a restart during reversal. Preserve the existing two owners at the boundary. A transfer must commit or reject on both sides. Lateral inundation and wave providers remain proposals.

## W6a terrain and the next channel comparison

The [Natural Water Lab](../../games/clearing/README.md#natural-water-lab) uses [domain queries and equal-bed terraces](../../src/natural_water.cpp). The [measurements](../../benchmarks/results/Natural_Water.md) include split and merged basins, branching paths and in-flight interception. The model is useful for head-driven drainage. It can reverse a difference in head but does not carry a current through a moment of equal head. Water placed anywhere on one flat terrace affects its full length immediately.

**Original W6b comparison. The straight reach now has results above. The branching extension remains open.** Raise and lower a downstream barrier during a finite upstream release. Vary length, slope, constriction and tailwater independently. First use a straight reach, then introduce a branch that can flood over a bank. Keep the W6a rebuild and flux calculation as a simple comparison.

| Candidate | Quantity carried | Discriminating test |
|---|---|---|
| Current terrace model | Liquid and heat per flat, instantaneous edge rates | Equal levels and no supply must remain quiet. Measure the early arrival on a long flat. |
| One-dimensional open reaches | Wetted cross-section, liquid, heat and signed discharge along each reach | Compare first arrival, reversal time, backwater height and momentum loss at a restriction. Derive sections from bed and banks. |
| Local depth and horizontal momentum patches | Wet area, volume, heat and two horizontal components | Compare lateral inundation, split and return flow at a junction and cost per active area. |

Use [W3](../../benchmarks/results/Water_Line.md) to check marked inventory after reversal and [W5e](../../benchmarks/results/Wheel_Channel.md) for delayed delivery under changing tailwater. A filled pipe and a reserved landing impose different boundary conditions from an open river. At each interface accept one signed transfer, carry its liquid and heat once and name the owner of any in-transit balance. Measure mass, heat, work, dry-front stability, wake cost, worst tick, memory and cold restart. A steady stage can conceal continuing transport. Retain discharge only while geometry, forcing and the downstream condition justify it.

**Movement and waves.** Try the existing [independent movement scheduling](../../src/README.md#independent-movement-scheduling) idea with a sample carrying support, frame, time interval and validity evidence. Keep bulk transport distinct from local velocity, oscillatory wave motion and any net drift. A uniform channel can supply a mean current from discharge and wet area. Combine a local correction only over its valid support. A physical wave provider would also need a surface displacement and velocity at a common phase. A cosmetic ripple cannot move stock. Test a still tank, a zero-mean travelling disturbance and a current carrying a marked batch with observation disabled and enabled. Only a single agreed flux can move the batch or deliver work to a wheel. None of these proposed movement or wave providers is active in W6a.

## What we already have

| Local evidence | Reuse and boundary |
|---|---|
| [Liquid, WaterPool and Moisture](../../src/water.hpp) and [thermal checks](../../tests/thermal.cpp) | A liquid batch carries kilograms and sensible joules relative to liquid at 0 °C. The open pool also tracks exported mass and energy. The room accounts for vapour, wet film and exterior exchange. Read only the increment of an export counter when crediting another owner. |
| [Containment and discharge](../../src/water.cpp) and [clearing tests](../../tests/clearing.cpp) | Upright vessels have constant cross section. A vertical drop chooses the highest eligible opening and returns any excess. Outlets at one elevation divide a single withdrawal by effective area. The signed head kernel integrates to equilibrium for a constant aperture and head linear in transferred volume. None of these establishes arbitrary terrain connectivity or finite pipe contents. |
| [SharedAir](../../src/shared_air.cpp), [movement scheduling](../../src/README.md#independent-movement-scheduling) and [timing trials](../../benchmarks/results/README.md#configurable-atmospheric-advancement) | Held projected faces can serve later transfers while forcing remains valid. Passive reads can evaluate deferred changes. Changing the advancement rate changed some outcomes. Keep transport, renewed movement, observations and physical event times distinct. |
| [Atmospheric appointments](../../benchmarks/results/README.md#block-owned-atmospheric-scheduling) | Event masks combine work requests. In one sparse pulse case 2 m events cost 15.40 µs per advance versus 20.16 µs indexed. During sustained burning the same comparison was 124.85 versus 97.71 µs. Compare an ordinary sweep with events under both isolated breaches and widespread rain. These are earlier **air** measurements. |

## Evidence from other implementations

These are source and report inspections. No external code was incorporated, no external benchmark was reproduced and no dependency was added.

**Read-only SpatialLab.** Checked the [companion](SpatialLab.md) at [781dfc08](https://github.com/DeityZeke/Spatial-Engine/tree/781dfc08c578c3c2ff0fc5ab9178723bd967d332). Its [water volumes](https://github.com/DeityZeke/Spatial-Engine/blob/781dfc08c578c3c2ff0fc5ab9178723bd967d332/docs/ENVIRONMENTAL_WATER_VOLUMES.md), [fluid methods](https://github.com/DeityZeke/Spatial-Engine/blob/781dfc08c578c3c2ff0fc5ab9178723bd967d332/docs/ENVIRONMENTAL_FLUID_METHODS.md) and [transport networks](https://github.com/DeityZeke/Spatial-Engine/blob/781dfc08c578c3c2ff0fc5ab9178723bd967d332/docs/ENVIRONMENTAL_TRANSPORT_NETWORK.md) propose separating spatial membership, hydraulic access and ownership. A one-surface terrain column can test runoff. Stacked passages require distinct supports. Neither proposal proves a terrain water solver. Two earlier experiments supply useful failure cases. Source was inspected inside the frozen Foundation archive.

- [EF.2G duct](https://github.com/DeityZeke/Spatial-Engine/blob/af6ce696b8f9512165c5a58599c152ea21932bfc/experiments/Environmental.Transit/Duct.cs) stores ordered runs and withdraws from the opposite end on reversal. In the [pulse data](https://github.com/DeityZeke/Spatial-Engine/blob/781dfc08c578c3c2ff0fc5ab9178723bd967d332/docs/evidence/ef.2g/duct.csv) at volume 4 and step 0.2 s, first marked arrival was 4 s with ordered runs and 0.2 s with one mixed tank. Both means were about 4.5 s. Measure first arrival and tails alongside mass.
- [EF.3C feedback](https://github.com/DeityZeke/Spatial-Engine/blob/af6ce696b8f9512165c5a58599c152ea21932bfc/experiments/Environmental.MovementReuse/Feedback.cs) includes a deliberately stale movement control. The [thermal case](https://github.com/DeityZeke/Spatial-Engine/blob/781dfc08c578c3c2ff0fc5ab9178723bd967d332/docs/evidence/ef.3c/feedback.csv) missed local temperature by 10.05 K with a near-zero ledger residual. For hydraulics, invalidate retained flow when downstream head, geometry or mechanical extraction changes. Test local consequences independently of conservation.

**Scheduled liquid updates.** Minecraft 1.21.4 Yarn exposes [fluid callbacks and delay selection](https://maven.fabricmc.net/docs/yarn-1.21.4%2Bbuild.1/net/minecraft/fluid/FlowableFluid.html) and [position/type queue queries](https://maven.fabricmc.net/docs/yarn-1.21.4%2Bbuild.4/net/minecraft/world/tick/TickScheduler.html). Those are API observations only. [Luanti 5.10.0](https://github.com/luanti-org/luanti/blob/5.10.0/src/servermap.cpp#L860-L1228) processes up to the starting queue length and a configured limit, queues affected neighbours and can discard old work under pressure. Try bounded passes and neighbour wakeups. Retain all outstanding physical obligations and elapsed time during overload. Discrete source regeneration and flow levels would fail the finite donor control.

**[Lithium](Lithium.md) at d7be9322.** Its [water core](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-sim/src/water/core/mod.rs) separates settled bodies, moving columns and [fall streams](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-sim/src/water/core/fall/mod.rs). A stream caches an arc and holds amounts in arrival order. Its [scheduler](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-sim/src/water/core/schedule.rs) rejoins prepared work before completion. Adapt the questions from the [terrace](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-sim/src/water/core/terrace_tests.rs) and [receipt tests](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-sim/src/water/core/receipt_tests.rs). Does a cascade stay settled? Does a pending transfer survive a skipped update? Use independent physical units, world coverage and observation policy here.

## W1 bounded accumulation

[SettledBasin](../../src/basin.hpp) owns one well-mixed liquid batch in an open, vented interior. The [implementation](../../src/basin.cpp) accepts known upright boxes with disjoint footprints, variable floors and a common rim. Gravity points down Y. Water density is 1,000 kg/m³. A path from a lowest column to every other column must cross positive-length shared edges with nondecreasing floor elevation. Thus every wet column has a wet path back to the lowest one. Corner contact gives no path. This assumes open shared faces and instantaneous settlement.

For each floor band, retain its starting elevation, volume already below it and total active area. Invert the piecewise linear volume curve at mass divided by density. At an interior point, depth is the positive part of surface elevation minus point elevation. Gauge pressure is density × gravity × depth. Outside the interior there is no sample. Inside a dry part there is a sample with zero depth. An empty basin returns its lowest floor for level queries.

- The [acceptance controls](../Verification_and_Benchmarking.md) include S-07. The first two layers hold 60 m³. The next 40 m³ occupy half the 80 m² layer, giving 2.5 m elevation. Check independent fill enumeration and point pressures in [W1 tests](../../tests/basin.cpp). Rendered agreement remains open.
- For S-08, give separate pools separate owners. Route only the remainder above a known rim to the next receiver. Real spill discovery, reverse flow, submerged cavities and changing connections remain open. A proposed single basin containing two minima separated by a higher saddle is rejected.
- Raising a floor displaces excess into a caller-owned batch. Excavation changes level at fixed retained mass. In the two-column test a full 3 m³ terrace loses 0.5 m³ of capacity and spills 500 kg. Lowering the raised floor to the other column's height spreads the remaining 2,500 kg over 2 m² at 1.25 m depth. Validate both inventories before publication. A rejected edit leaves the previous geometry and amounts intact. This control accounts for mass and sensible heat. It omits work done by moving the terrain.
- With C columns and B distinct floors, storage scales with C + B and the level lookup uses binary search over B. Membership scans columns. Connectivity validation compares pairs and a floor edit rebuilds that basin. The [scale experiment](../../benchmarks/basin.cpp) separates depth, shape complexity, queries and edits. Millions of shoreline elements in one owner would require a different update strategy.

## W2 finite release and re-settlement

In [Spill Lab](../../games/clearing/README.md#spill-lab), release 48 L from a vented tank. A dry landing 0.56 m below the outlet receives the first packet at tick 21. Raise that bed by 90 mm before arrival to intercept the first packet at tick 19. The landing and two lower pools share a stepped bed. Simultaneous transfers use the previous levels. Only the jet has ballistic flight time. Read the [algorithm and limits](../../src/README.md#finite-spill).

With both gates open, each depression receives 24 L. Close one gate before release and about 0.465 L remains in the low pocket behind it. A later gate edit wakes the neighbourhood. With both gates shut the 96 L trial retains 65.10 L uphill and collects 30.90 L as overflow. These are consequences of the chosen heights, outlet, local redistribution rate and capacity rule. Vertical jet speed at release is zero by convention. There is no separate horizontal momentum state.

The [ridge test](../../tests/spill.cpp) isolates a 100 mm crest between two 1 m² pools at 100 and 25 mm elevation. Only adding another 20 kg causes spill. The two levels settle within 0.1 mm of 100 and 45 mm. [Timing and restart evidence](../../benchmarks/results/Finite_Spill.md) separates the cost of checking active tiles from the storage cost of the full field. Test how to hand stock between an active front and a compact settled owner before extending this approach across large connected bodies.

## W5f governed rotation

[Governor Lab](../../games/clearing/README.md#governor-lab) keeps the finite W5e channel and separates continuous shaft rotation from the gate stroke. [Measured](../../benchmarks/results/Governor.md) changes in load, friction, head and weight alter admission. The axial clamp can stop feedback without stopping rotation. The next hydraulic comparisons should separate receiver backpressure, variable travel speed, downstream pooling and flooding. Keep W4 rain, evaporation and absorption, buoyancy, displacement and moving containers on the broader roadmap.

## W5c wheel and W5d feedback

[Waterwheel Lab](../../games/clearing/README.md#waterwheel-lab) demonstrates useful work, stall and reverse transfer, followed by a feedback loop through the winch. A 32 kg opening weight and the jet opposing it produced similar partial openings from opposite initial conditions. Falling head subsequently changed the balance. [Evidence and equations](../../benchmarks/results/Waterwheel.md). [W5e](../../benchmarks/results/Wheel_Channel.md) compares four delays. Water carries its mass, heat and jet energy. The gate uses reserved downstream head. Future work can vary storage area and resolve backpressure separately from this prescribed delay.

## W5b geared lift

[Winch measurements](../../benchmarks/results/Winch.md) cover stalls, pressure-dependent starting torque, braking, return work and impact under a fixed gear ratio. W5c and W5d extend this fixture with a finite jet and a return linkage. Any power recovered from a discharge must reduce the loss booked there.

## W5a pressure-loaded gate

[Sluice Lab](../../games/clearing/README.md#sluice-lab) explores the guided gate part of W5. Transfer between two finite columns changes the pressure on a moving blade. Even a stationary blade with a small gap can start to lift as friction falls. [Tests and measurements](../../benchmarks/results/Sluice.md) include reversed pressure, a jammed blade, a dry fixture and a prescribed motion control. General water networks, displaced volumes and the separate W4 environmental exchanges remain open.

## W2b qualification and W3 transport

[W2b](../../benchmarks/results/Basin_Spill.md) answers the W2 residue question with a reversible projection. A resting tray can retire its tile array only when the shared surface fits the entire wet support and permits bit-exact local reconstruction. A 0.498 mm accumulated slope across an 8² test bed failed even though every local edge was quiet. The tray stayed detailed. This avoids deleting the residue. Compare a compact restart format and localized expansion next. The current format still expands the whole field on save.

[W3](../../benchmarks/results/Water_Line.md) uses finite end stores with the earlier head law and a separate ordered pipe inventory. A receiver can fill while its temperature stays unchanged until the warm front arrives. Reversing flow reverses the choice of exit without instant mixing. The regulated case tests constant pressure at finite stock. Variable floor bands, partially full conduits, network junctions and open rivers remain separate cases.

[Two moving vessels](../../games/clearing/README.md#lever-lab) connect through one full line. Both poses and contents affect the next displacement. Check mechanical energy and column potential together. The pressure contribution from changing port height belongs to this system. Counting it again as external shaft work would create energy. Before adding a wheel, test a gate whose actual motion changes the opening. Compare fluid reaction, travel, delivery, bypass and the blocked condition.

## Proposed contracts across fluids

Keep the [preservation guarantees](../Spatial_Information_and_Representation.md#5-preservation-contracts-and-transition-procedure) and [time rules](../Interaction_and_Simulation_Contracts.md#2-time-and-observation). Test the [independent fidelity proposal](Simulation_Fidelity.md) on real interfaces before extracting reusable code.

| Responsibility | Invariant to test |
|---|---|
| Store material | One owner per amount, including material inside a conduit, in flight, absorbed or pending acceptance. Track mass, composition, energy reference and physical time. Pressure, wet coverage and render surfaces can be regenerated without changing totals. |
| Resolve support | Track frame, geometry revision, accessible components, openings and boundary pressures. Distinguish known dry space, implicit background, omitted fields and unavailable coverage. Defer an edit that needs unavailable geometry. |
| Retain movement | Keep velocity or discharge separate from stock. A prescribed tide, depth-dependent current, local jet and transient correction can coexist. Resolve a single flux through each physical interface. A refined region replaces the background there or supplies a bounded correction to it. Record the source of energy and momentum. |
| Transfer | Stage competing requests against the same snapshot. Limit joint withdrawals and admissions, debit and credit once, commit in stable order. Keep rejected amounts with a named owner. At a fine/coarse boundary sum fluxes over disjoint areas and matching times. |
| Change detail | Before joining, prove connectivity at the actual level and preserve gradients required by consumers. Before splitting, intersect the current wet support with each new component, then distribute the inventory and pending obligations. Rebuild from current amounts. Replaying stale fine contents would duplicate stock. |

The constitutive law remains local. Air needs pressure and buoyancy feedback. Settled water can derive pressure from depth. A viscous front may need a different resistance law, temperature-dependent viscosity, cooling, phase energy and solid deposits that change the next flow boundary. Defer lava until those mechanisms have independent tests.

### Scheduling and observation

Merge wake signals by owner and affected channel. Give each actual transfer its own identity, endpoints and interval. An owner with stable inventory and no throughput can sleep. Constant rain can schedule the next capacity crossing. Steady transport must still advance even if inflow and outflow balance. Revalidate the geometry, heads, forcing, receiver space, material law and elapsed interval before reusing any transport plan. Split at interventions, capacity boundaries or loss of validity.

Test a 100 ms interval with 16, 20, 30 and 50 ms host updates. All should deliver ten physical intervals by one simulated second, including an explicit final partial host update when required. Then close a gate at 245 ms. Integrate the old state up to the edit, settle transfers once and solve the remaining time with the new aperture. Repeat with held readers, reversed worker completion, a failed admission and restart while water is travelling. A delayed callback cannot extend a stale rate across the edit.

The renderer may sample wind, depth, fetch and current to animate waves, ripples, foam and spray. The physical surface and payload mass stay invariant when effects are disabled. A boat requiring wave forces needs a separately specified physical input.

## Comparison sequence

1. **W2 · Spill and rest, bounded control above.** Feed two offset trays from a finite batch. Give the upper lip a measured drop to the lower tray. For zero initial vertical speed and uniform gravity, check first arrival against `sqrt(2 × drop / g)`. Count source, both trays, transit and explicit overflow at every step. Change the landing surface mid-flight. Preserve already released stock through redirection. Then compare an active spreading frontier to a fixed-step sweep over supported terrain, including reactivation and a final quiet interval.
2. **W3 · Through-flow, filled path tested above.** Compare a retained head law with smaller steps. Split at floor bands, exposed ports, submergence and reversal. Test a finite river supply, a pulse through an isolated full pipe, backpressure and a break while the valve is closed. Pressure propagation and parcel arrival can differ. Measure equilibrium, gross flow and local arrival separately (S-09, S-10).
3. **W4 · Environmental exchange.** Collect 20 L at 10 mm/h on 1 m² for two hours at full efficiency. Cover the receiver, reroute runoff and account for the rain source (S-11). Return evaporated mass and enthalpy to air. Give absorbed water to the material and update wet mass. Check film drainage, phase transfers and limited receiving capacity.
4. **W5 · Hydraulic mechanics.** [W5a](#w5a-pressure-loaded-gate) covers a guided gate. Reuse the [mechanical work boundary](../Industrial_Transport_and_Networks.md#mechanical-output). Compare a guided gate with integrated pressure on each side, a floating body with displaced weight, and a filling counterweight with its changing centre of mass. Test tilted and leaking supports (S-12, S-23) and a trapped air pocket with controlled venting (S-13). Avoid counting hydrostatic surface forces twice through a second buoyancy term.

Compare the [existing wheel and finite feed](../../benchmarks/results/Waterwheel.md) with an undershot wheel in the signed channel. Check whether braking changes local current and available power. Keep the [mechanical experiments](../todo/Mechanical_Physics_and_Engineering.md) as controls. For an overshot wheel transfer each captured batch into the moving compartment and release it once as the opening tips. For a pump, require useful delivered work to cover the mass lifted times gravity times head gain, plus losses. No shaft travel means no work from that drive. Keep solver residuals separate from physical heating. Production remains outside these controls.

**Scale and rejection criteria.** Vary settled depth and logical extent at fixed represented shape, then shoreline complexity, thousands of dormant owners, a single breach, simultaneous storms, repeated cuts and partial openings. Compare localized invalidation with a full topology rebuild. A cut through the sole connection can force a distant search. Report how far it reached. Include activation, staging, topology maintenance, delivery, publication, retained readers, peak temporary and resident memory, plus passive query and rendering costs separately. Reject a faster candidate that crosses a sealed ridge, loses pending stock, creates a source, changes results with camera position or misses a required arrival. Follow the [measurement protocol](../Verification_and_Benchmarking.md#7-run-protocol-and-results-schema).
