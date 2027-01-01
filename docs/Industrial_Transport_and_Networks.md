# Industrial Transport and Networks

**Companion specification:** revision 0.2 · aligned with master v0.3

**Status:** proposed design; not an implemented or validated specification.  
**Scope:** Generalized pathways, physically occupied transport, routing, storage, power and manufacturing.

**Authority:** [Spatial Engine master v0.3](Spatial_Engine_Design_v0.3.md) remains the overarching design reference. This document elaborates its applicable contracts; it does not supersede them. Any new implementation choices, example limits, interface shapes or algorithms here are proposals unless recorded through [Architecture Decisions](Architecture_Decisions.md).

**Master coverage:** [Master §8.2](Spatial_Engine_Design_v0.3.md#82-typed-topological-relationships), [Master §9.2](Spatial_Engine_Design_v0.3.md#92-containers-and-occupancy), [Master §11.1](Spatial_Engine_Design_v0.3.md#111-generalized-transport-pathway), [Master §11.2](Spatial_Engine_Design_v0.3.md#112-transfer-constraints-and-transactions), [Master §11.3](Spatial_Engine_Design_v0.3.md#113-transformation-interface), [Master §11.4](Spatial_Engine_Design_v0.3.md#114-transport-state-versus-flow-solution), [Master §16.3](Spatial_Engine_Design_v0.3.md#163-pipes-contain-actual-resources), [Master §17.1](Spatial_Engine_Design_v0.3.md#171-components-and-networks), [Master §17.2](Spatial_Engine_Design_v0.3.md#172-item-transport-and-occupancy), [Master §17.3](Spatial_Engine_Design_v0.3.md#173-fictional-transport-shrink-technology), [Master §17.4](Spatial_Engine_Design_v0.3.md#174-electrical-power-and-mechanical-generation), [Master §17.5](Spatial_Engine_Design_v0.3.md#175-manufacturing-and-environmental-coupling).

## 1. Purpose and shared concepts

An industrial system is a network of resource-bearing containers, spatial pathways, ports, constraints and transformations. A graph answers connectivity and routing questions; a path describes where contents physically or logically exist. The same infrastructure supports fluid pipes, conveyor belts, pneumatic tubes, electrical networks, rivers and fictional conduits without assigning them identical mathematics.

For general transaction, time, revision and failure rules, use [Interaction and Simulation Contracts](Interaction_and_Simulation_Contracts.md). The global ledger, fluid pressure, phase state and environmental reserve rules are defined in [Environmental and Resource Systems](Environmental_and_Resource_Systems.md). This document adds industrial-specific constraints and proposed execution models.

[W3](../engine/README.md#reversible-water-line) exercises one fully occupied water path. A pressure change affects the current flow, while arrival depends on the intervening stock and cumulative displacement. The [coupled lever trial](../benchmarks/results/Water_Line.md#moving-ends) uses elevation head as an internal exchange. General routing, pump power, live leakage and partially occupied networks remain open.

## 2. Transport and storage descriptor

```text
Path: stable id; domain/frame; shape/centerline/segments; endpoint ports
      allowed payload types; mixing and exclusion rules; physical/effective capacity
      mass/slot/pressure limits; throughput; direction; speed/drive/resistance
      contents and occupancy; exposure/material; routing and revision
Port: id, owner, location, orientation, admissible payloads, typed connectivity
      available intake/dispatch, reserved capacity, valve/gate/filter state
Container: owner, geometry, inventory, supported resource types, capacity policy
```

These are logical data contracts, not object layouts. A path can attach to moving or rotated domains, and cross-domain ports connect without grid alignment. Explicit connection rules determine whether docking creates a hydraulic, electrical or logistical edge. Physical shape, admission, occupancy and throughput can differ. A 20 L pipe may support 100 L/s throughput; a belt rated 60 items/min may hold a different number of items based on length, spacing and occupied lanes. A logical power network need not store electrical energy inside every wire; batteries and capacitors may own it.

| Transport | Allowed payload | Movement model |
|---|---|---|
| Conveyor | Discrete items | Ordered lanes, speed, spacing, backpressure |
| Liquid/gas pipe | Allowed fluids/gases | Pressure/head, conductance, capacity and phase state |
| Pneumatic tube | Small items/capsules and carrier gas if enabled | Driven transport with occupancy constraints |
| Compact/shrink conduit | Configurable items, fluids or both | Effective occupancy transformation and custom drive |
| Electrical wire | Electrical energy / circuit state | Network-specific voltage, current and resistance |
| River/channel | Water and optional sediment | Gravity, stage, discharge, storage |
| Magical conduit | Mana or configured payloads | Game-defined rules |

A minimal transfer-only mode is available only if the host explicitly permits it; physically meaningful fluid paths normally retain contents. A full isolated pipe can contain water even if net flow is zero. Pipe breakage releases actual contents to an eligible owner (see environmental fluids contract). Exposed hot items or pipes can exchange heat, rain can wet cargo, and freezing can restrict transport if enabled.

## 3. Components and connection contracts

| Component | Responsibility | Important constraints |
|---|---|---|
| Source / extractor | Introduce authorized supply or debit environmental inventory | Rate, resource availability, power and ownership. |
| Storage / buffer | Retain material, discrete items or energy | Admission, occupancy, reservations, capacity, identity. |
| Conveyor / tube / pipe | Hold and move permitted payloads | Spatial support, travel time, throughput, pressure or spacing, mixing. |
| Splitter | Distribute accepted flow or arrivals | Routing policy, downstream availability, fairness/priority. |
| Merger | Combine upstream supply | Arbitration, ordering, available receiving capacity. |
| Filter / sorter | Admit or route by type/metadata/destination | Reject or retain unmatched items explicitly. |
| Pump / motor / valve | Apply drive or regulate movement | Resource/energy requirement, pressure/load, state and transition order. |
| Manufacturer | Transform reserved inputs into outputs | Recipe, duration, intermediates, output capacity, conditions. |
| Consumer | Convert resources into work/effects | Demand, capacity and supply; legitimate removal or conversion. |
| Generator / battery | Convert or store energy | Supply curves, charge/discharge limits, losses, permitted circuit connection. |
| Sensor / controller | Observe state and submit explicit control actions | Evidence, freshness, event ordering, authority. |

A sensor read is passive; a control action based on that read is an intentional simulation input. Do not allow presentation-only inspection to actuate machinery. Component states and routing decisions persist independently of their visible meshes.

## 4. Transfer, congestion and routing

A transfer request supplies resource, amount, source, destination, path, interval, expected revisions and acceptable partial policy. Check source amount and reservations, permitted payload, path capacity, destination intake, movement rate and applicable constraints. Prepare receiving representations before losing required information. Commit resource ownership once. Reject, defer or accept a clearly defined partial quantity; leave blocked resources in valid upstream or in-transit state.

Backpressure is resource-specific. Liquid pressure reduces or reverses flow; a full belt prevents advancing into occupied space; an output buffer prevents machine completion; electrical load affects the selected circuit model. Shared interfaces expose acceptance, capacity and reason codes, not one universal equation.

Example proposal: a splitter receives 120 items/min, output A can receive 60, B can receive 30. A balanced policy may allocate 60 and 30 respectively; 30 items/min remain blocked upstream (or enter valid local buffer). The exact timing of each item, arbitration and saturation depend on declared routing and spacing rules. A priority policy, round-robin, weighted distribution, destination route, overflow and lowest-congestion policy are alternatives, not mandatory algorithms. Simultaneous competing transfers must resolve consistently under the declared reproducibility requirement. A graph cycle cannot create inventory or unlimited throughput.

## 5. Item path representation and adaptive advancement

Represent unique items individually where identity/properties matter; fungible items may compact into ordered runs or batches. Record path occupancy and arrival schedules, not only rate. A constant speed path can derive position analytically from entry time until a drive, geometry, spacing or receiver condition changes. Congestion requires re-evaluating schedules and preserving sequence. If a downstream machine blocks, its output buffer fills, then upstream movement/production is constrained according to actual capacities.

```text
Detailed: [item A @ x0, item A @ x1, item B @ x2, unique item C @ x3]
Compacted: ordered runs [A x2, B x1, unique C x1], with valid spacing/time support
Aggregate: only if count, composition, order/timing and unique state obligations remain satisfied
```

Visual interpolation is a derived observation; it does not consume or deliver items. Moving a conveyor domain does not rebuild unchanged local transport state. If the item leaves a moving network, ownership and spatial support transfer explicitly. A stable solved drive or rate does not imply stationary contents. Distant factories continue obligations analytically, by events or under periodic advancement as required; unloading cannot cancel in-transit items or committed deliveries.

Apply [conditional advancement](Interaction_and_Simulation_Contracts.md#conditional-analytical-advancement) to scheduled deliveries, stable pipe flow and battery discharge where valid. A changed belt speed, port, valve, receiver reservation or electrical load can end the interval. Keep in-transit ownership and timing through any reschedule. A [parcel](Environmental_and_Resource_Systems.md#detached-material-and-particle-parcels) entering a hopper becomes a batch only for the accepted quantity. Publishing a batch description can save position updates if the consumer can reconstruct the required order and spacing.

## 6. Fictional compact/shrink transport

The developer can define a conduit admitting liquids, gases, items or a mixture using effective occupancy rules. A shrink gate might reduce linear dimensions by factor `k`, reducing effective volume by `k^3` (uniform scaling assumption). Identity, original size, metadata, contents and mass rules remain recorded. The designer decides whether the fictional transformation changes effective mass, consumes energy or limits time in transit. This does not impose physically realistic material shrinkage on the world.

On egress, validate that destination capacity can receive the restored item; if not, retain it in an accountable compacted buffer. If the conduit fails, a configured spill/recovery/exit policy must preserve item identity and explicitly manage physical occupancy. No duplicate item is created by restoring size. Ordinary belts need only permit discrete items; ordinary pipes may permit fluids/gases; small-cargo or magic tubes are configurable, not universal defaults.

## 7. Electrical and mechanical power

The minimal proposed electrical model is a supply/demand network with rated generators, storage, consumers, loss and connection constraints. Richer models solve voltage, current and resistance with appropriate circuit equations, including wire limits and dynamic load. Bare wires may create connections on contact where the host's electrical geometry policy permits; insulation restricts unintended contacts. Electrical topology is not automatically the same as physical adjacency or plumbing.

Windmills sample available wind, waterwheels sample flow, engines convert configured fuel or thermal resources, and solar collectors sample incident light. Energy accounting separates generated power, stored energy, work, waste heat and explicitly allowed losses. An enabled detailed environmental model can account for energy extracted from its medium; simpler games may treat generation as authorized supply subject to a resource policy. Power transfer is not an item queue by default. Use the master ledger and thermal contribution interfaces for energy continuity.

A battery has energy capacity (e.g. joules), charge/discharge power limits (watts), efficiency and state; a full battery rejects extra charge or routes it through a declared loss/export. A pump applies a head/pressure contribution based on selected power and hydraulic model; loss of power changes driving state without deleting liquid in the pipe. Wires, generators and engines may produce waste heat or sound if modules are enabled.

### Constrained rotational power

[M1a](../engine/README.md#supported-shaft) gives one supported assembly a shared angle and signed velocity. Its rotating mass comes from the shaft and attached annuli. Rigid bearings constrain the other degrees of freedom. The external drive supplies or absorbs work. A useful load exports work. The brake and bearings receive separate dissipation receipts. For an interval, opening kinetic energy plus supplied work equals closing kinetic energy plus returned work, useful output and both heat receipts. Torque can hold a body still at zero power. When motion changes direction, account for each direction separately.

A future thermal owner must claim a receipt once before crediting its heat. A future coupling must settle the same transmitted work on both sides and account for engagement loss. The drive in [Mechanical Lab](../games/clearing/README.md#mechanical-lab) is an external source. No electrical, fluid or thermal inventory funds it. The fixed supports and external torque exchange angular momentum with the surroundings.

[M1b](../engine/README.md#external-gears) adds an ideal external gear pair. Rigid engagement combines two angular coordinates under a signed ratio while retaining the individual kinetic energies. Signed transfer at the mesh is internal. Count exported loads, brake, bearing and speed synchronization losses once. A valid disconnected state retains both signed speeds and phases. Reject incompatible mounting or moving alignment before changing either shaft. [Measured trials](../benchmarks/results/README.md#external-gears) cover three ratios.

[M1c](../engine/README.md#tooth-contact) keeps both angular coordinates even while the profiles overlap axially. The candidate mask may exclude impossible encounters. Only a geometric normal with a compressive impulse may couple the shafts. The moment arms come from that same point on both bodies. Count normal work and implicit integration loss separately alongside the prior external receipts. Preserve both phases and speeds across separation. No free resynchronization on insertion. [Observed stops and gaps](../benchmarks/results/README.md#tooth-contact) depend on load, alignment and tooth shape. [M1d](../engine/README.md#adaptive-gear-contact) optionally retains a ratio after distinct compressive tooth contacts. Keep measured angles and account explicitly for the energy lost on velocity projection. Reject an analytical advance before publication if the swept interval approaches a cut, controls change or motion ceases to qualify. Resume geometric contact from the same accepted state. Analytical ticks have no measured tooth force. The continuation must preserve qualification evidence independently of observation.

[M1e](../engine/README.md#rotor-trains) gives the middle shaft one inertia, angle and momentum. Both contacts and the output resistance act on that same trial state. Solve the simultaneous normal constraints before publishing any impulse. If a retained ratio loses support or sees an excessive correction, retry from the opening state with geometric contact. Keep the two signed reactions on the middle shaft visible even at zero speed. Count transmitted work internally and report normal and integration losses separately. This reference solve covers three supported parallel axes. General networks and flexible connections remain open.

[M1f](../engine/README.md#cylinder-contact) takes supported axes and attached cylinders with dimensions and density. Compute normal leverage from the instantaneous geometry. Discover contacts between all distinct owners. An ordinary tangent rim can exert zero torque, a gap can interrupt delivery and several pushes can hold the assembly at rest. Keep accumulated turns distinct from instantaneous speed. A [measured transmission ratio](../benchmarks/results/README.md#peg-wheels) is an observation and confers no future coupling. A support edit must clear the swept path without changing either phase or angular momentum.

[M1g](../engine/README.md#oriented-cylinders) allows each shaft its own bearing orientation. At a contact, project each body's moment onto its own axis. Do not equate torque magnitudes across different arms. The common normal and compressive impulse provide both signed contributions. Finite ends may drive the output even if the closest points on the infinite lines fall outside the parts. [Cross Lab](../games/clearing/README.md#cross-lab) separates end engagement from clearance, intermittent delivery and blocked rotation.

[M1h](../engine/README.md#surface-pressure) connects a velocity and density sample to an ordinary moving rectangle. Sum signed moments and apply only the component about the supported axis. Pressure can drive or oppose a turning shaft. At rest the force can be large while delivered power stays zero. [Sail Lab](../games/clearing/README.md#sail-lab) couples that shaft to a stone through the same peg contacts. The fixed support carries off-axis reactions.

The [trial](../benchmarks/results/README.md#wind-driven-rotation) treats wind as an external source or sink. Book shaft work from actual angular displacement. A future finite atmosphere would need a coordinated impulse and energy exchange with the affected air, including dissipation, before claiming conservation across both systems.

### Nested rotation

[M1i](../engine/README.md#nested-bearings) demonstrates two rotations about intersecting axes. The moving carrier and the child have independent angles and work accounts. A force at a child panel can do work on both. Compute relative velocity once with the full motion, then project that same moment onto each permitted axis. Do not charge the pressure work again on transfer to the carrier.

[Yaw Lab](../games/clearing/README.md#yaw-lab) uses this model for a steering head and a spinning rotor. A lock removes the head's kinetic energy to heat and leaves the child free. The output is disconnected. A transmission crossing this boundary must use actual relative velocity at the contact, including carrier motion, and apply the resulting reaction to all affected coordinates.

### Mechanical output

[M1j](../engine/README.md#moving-head-transmission) completes the controlled mechanical path from wind through moving peg contacts to a resisted shaft carrying a stone. The scope ends at mechanical work. The stone contributes inertia. The controlled load supplies resistance. Neither owns a production recipe.

[M1k](../benchmarks/results/README.md#rolling-grindstone) puts a rolling stone on a radial axle. Account for work once at the upright shaft. An equivalent tangential force at the tread centre is shaft resistance divided by orbit radius. Multiply by total path length to recover the same joules. The ideal rolling constraint itself consumes no energy. Any later friction or processing model must distinguish dissipation from useful delivery.

1. A future consumer can request nonnegative resisting torque for the next interval, limited by its capacity to accept work. The solver resolves the attached machine and load together. A blocked output can sustain torque while delivering zero work.
2. After successful advancement, read the output's forward and reverse travel magnitudes, delivered joules and brake heat for that interval. A directional consumer will need direction-aware resistance and may need shorter intervals. Net angle alone can miss work during reversal. Coasting can deliver stored energy after disconnection.
3. Book only accepted load work once. Internal gear impulses, brake heat, numerical losses and energy still in the shafts are unavailable to production. Average mechanical power is accepted work divided by elapsed simulation time. Rendering, pausing and re-reading the same interval grant no additional work.
4. The current [lab](../games/clearing/README.md#mill-lab) has a cumulative mechanical ledger and transient last-step diagnostics. A production integration still needs coordinated reservations, commit or rollback, and restart-safe consumption with its own material balances. Do not infer quantities produced from turns or speed.

[W5c and W5d](../benchmarks/results/Waterwheel.md) use finite flow to drive a resisted shaft or the gate regulating that flow. Work can reverse as the counterweight drives the wheel. Only the unlinked load is an external consumer. The ideal belt and rack enforce one coordinate throughout a linked trial. [Finite transit](../benchmarks/results/Wheel_Channel.md#feedback) can produce repeated closures from the same mechanism. A stopped wheel can still receive water and sustain torque while delivering zero work.

The [W5b winch](../benchmarks/results/Winch.md) accepts prescribed crank torque and can return energy to that external boundary. A signed rack transfer is internal to the combined mechanism. Debit brake, guide and impact losses separately. Replacing the crank with a finite source requires solving both efforts over the same interval and respecting a stalled or backdriven source.

[Benchmark evidence](../benchmarks/results/README.md#moving-head-transmission) includes steering as the sole source of work with rotor spin held.

[W5f](../benchmarks/results/Governor.md) separates shaft rotation from gate travel through opposed sliding masses. Changes of rotational inertia transfer work to and from the regulator. Include radial inertia with the gate and count the load once at the rotating port. The spring stores recoverable energy. A stopped gate can sustain force while the wheel continues to deliver power.

[M4a](research/Mechanical_Networks.md) qualifies coplanar spur contacts and projects each compatible connected component onto one rotation. Count each inertia once even around a closed loop. Withdrawals regroup from accepted velocities. Incompatible re-engagement fails before publication. Detailed contacts remain necessary for impact, backlash and slip. The wheel and network currently have independent work controls.

## 8. Manufacturing and transformation

A recipe/process specifies typed inputs and quantities, outputs and by-products, duration, environmental conditions, energy/mana requirements, intermediate progress and cancellation/failure behaviour. Reserve inputs before consuming them; avoid promising unavailable output space. Decide whether a machine starts only with output capacity reserved or may accumulate intermediate/finished goods in an accounted buffer.

```yaml
process: example-smeltery
inputs: [ore, reductant, thermal_energy]
outputs: [refined_material, slag, exhaust, waste_heat]
conditions: [minimum_temperature, required_duration]
output_policy: reserve_or_buffer
cancellation_policy: preserve_or_explicitly_transform_intermediates
```

Quantities, chemistry and durations are intentionally unspecified; actual recipes are game-defined. Industrial transformations, boilers, turbines, cooking, material phase changes and magic use shared resource transactions; their kinetics/conditions remain domain-specific. A machine may receive integrated power or heat over time, not merely sample instantaneous availability. A failure cannot duplicate resources or claim completed production twice.

## 9. Environmental integration scenarios

A factory's smelter consumes ore/fuel and power, releases heat/exhaust, and requires ventilation. A windmill powers a pump from rain-filled reservoir to irrigated field; batteries smooth supply fluctuations. A cold night can freeze a pipe; a heater may thaw it. A boiler can generate steam, transport heat and feed a turbine according to selected fidelity. Vehicles carry their own fluid, electrical and logistics networks and can dock without grid merging. These effects are optional couplings: disabling thermal or atmospheric modules should leave a conventional industrial game with explicit fallback rules.

## 10. Minimum industrial implementation and verification

Start with path state, a container, source, consumer and deterministic admission; then add splitter, merger, buffer and manufacturer. Validate no loss under backpressure, unique items, ordering, travel time, changing speeds, path destruction, move/unload/save and concurrent requests. Integrate a simple power provider and a pump with occupied pipe; add hydraulic and electrical detail only where needed. The candidate representation must be compared against explicit per-item transport for correctness and complete workload cost. All rates, routing algorithms, electrical model, supported payload rules and performance targets remain proposals. See [Verification and Benchmarking](Verification_and_Benchmarking.md) and [Architecture Decisions](Architecture_Decisions.md).
