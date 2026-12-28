# Mechanical Physics and Engineering

**Spatial Engine • Deferred design and experiment brief**  
Version 0.1 · 24 December 2026 · Proposal, not implementation authorization

### Integration checkpoint and proposed consolidation

27 December 2026. [M3d](../../benchmarks/results/Rolling.md) adds slip, angular impulse and rolling on placed geometry. [W6c](../../benchmarks/results/Buoyancy.md) moves one material assembly along a guide. These are **experimental** paths. The standalone plane response and direct volume clip remain **reference** controls. Reserve **preferred** for a specific workload after matched measurements, replay checks and failure tests. These labels describe implementation choices independently of the [acceptance register](../Implementation_Status.md).

28 December 2026. The two steps below now have bounded results in [M3e](../../benchmarks/results/Moving_Material.md) and [W6d](../../benchmarks/results/Basin_Channel.md). The [guided log](../../benchmarks/results/Drift_Log.md) adds hydraulic obstruction feedback. Displacement in moving water remains open. Use the [inventory](../Capability_Inventory.md) and [current integration plan](Consolidation_and_Integration_Plan.md) for the transition to shared terrain.

Original comparison goals follow.

1. **Moving stock.** Publish pose, momentum and edits through the [existing spatial and material services](../Physics_and_Spatial_Services.md#next-integration-test). Compare an intact part and a cut part, including rejection and retained reads.
2. **Finite basin boundary.** Couple a settled pool and one [signed channel](../research/Water_and_Fluids.md#w6c-displacement). Check reversal, overflow, transfer accounting and restart. Test a floating log once both parts work. Let it turn, strike an obstruction, lodge and change the flow. Verify the upstream response and release without special log behaviour.

A proposed consolidation sequence follows. Keep the small controls as well as one reproducible scene with a village, fires, rain and wind, lake, stream, falls, loaded mill and wheel, thousands of sleeping bodies and a smaller moving population. Compare quiet, established motion, edits and synchronized wake on identical input histories. That combined scene remains future work.

| Pass | Decision and evidence |
|---|---|
| O1 Baseline | Profile solver, activation, observation, publication and upload separately and together. Record hardware, input, CPU per simulated second, tick means, p95, p99, worst and memory. |
| O2 Architecture | Trace duplicate staging, full scans and ownership. Check localized edits against full recomputation and observe long-running retention. |
| O3 Advancement | Compare event timing at a grazing contact with the 960 Hz landing control. Check adaptive atmospheric cadence, established mechanical motion and steady discharge against disturbances. |
| O4 Data | Measure allocation, layout, locality, temporary storage and retained snapshots on the same scenarios. |
| O5 Parallel work | Schedule only independent groups. Check deterministic reconciliation, publication cost and wake bursts. |
| O6 Consolidation | Record preferred paths per workload, retain reference cases, polish controls and presentation and rerun integration regressions. |

### Finite contacts and channel movement

27 December 2026. [M3c](../../benchmarks/results/Finite_Contact.md) demonstrates sphere motion past finite, oriented corners, edges and faces. [W6b](../../benchmarks/results/Channel.md) measures currents and backwater. Keep the earlier controls. M3d and W6c now check tangential impulses and hydrostatic displacement separately. Bring them together with a floating object only once a shared owner can account for displaced water, signed current, gravity, drag, contact reactions and work. A useful later test would float a log past a bend, lodge it against a dam and measure changed discharge upstream.

### Local support checkpoint

27 December 2026. [M3s](../Physics_and_Spatial_Services.md#local-support) uses the shared placement service and change history in [Impact Lab trial 7](../../games/clearing/README.md#impact-lab). [Measurements](../../benchmarks/results/Local_Support.md) separate local activation, synchronized collapse, discovery and discrete loss. [Compound mass](../../src/compound_mass.hpp) is a separate read-only calculation. Next compare finite edge witnesses and split impact times against the bounded controls. Keep material pose, inertia and motion at the same accepted revision before extending the lab to moving stock.

### Spatial integration before extending M3s

27 December 2026. The [lab and solver review](../Physics_and_Spatial_Services.md) records where the experiments already use shared services. Preserve the numerical controls for correctness and comparative timing. For general contact discovery and dormancy use the engine's existing addressing, domain transforms, compact occupancy, geometry queries, hierarchical acceleration and local change history. Keep the solver responsible for motion, contact laws and constraints. Resolve ownership of moving stock and atomic publication before treating a lab body as part of a persistent world.

[Four discovery strategies](../../benchmarks/results/Spatial_Discovery.md) agree for three 1,000-body populations. Use the existing [stock removal test](../../tests/spatial_contact.cpp) as a starting point for journal-driven wake across multiple independent groups.

### Contact groups following 55b9195

27 December 2026. [Impact Lab](../../games/clearing/README.md#impact-lab) demonstrates simultaneous sphere contacts, a three-dimensional fork, touching and separated rows and a supported pyramid in both clients. [M3b and early M3s](../../benchmarks/results/Impact.md) quantify the difference between an isolated impact, an entire lattice contracting and a stack carrying load every tick. The first M3b sweep below is historical.

Next extend M3s to local support invalidation. Removing one base sphere changes nine final heights in a 1,000-body fixture. The current global solve still costs about 10.7 ms on the first tick. Compare against that full solve before and after edits, including a bridge or sloped pile where load redistributes sideways. Check support reactions as well as motion and include the cost of discovery, invalidation and publication. Then broaden contact geometry and friction. Keep the regulated wheel as a reference and preserve the M4a hybrid contact, M4b rope and M4c clock work below.

### Development sequence following dced411

27 December 2026. The [governor](../../benchmarks/results/Governor.md) is playable. The following numerical controls run headlessly. Their current scope is narrower than the full roadmap.

1. [M3a and first M3b controls](../../benchmarks/results/Rigid_Body.md) cover analytical free motion, plane support and swept spheres. Next resolve simultaneous shared contacts, starting with a symmetric three-ball impact. Measure momentum, energy, order sensitivity and bounded rejection. Build connected islands, persistent support, wake cascades, arbitrarily oriented face contacts and tipping incrementally. For M3s include dense piles, moving supports and sudden removals alongside separated populations. Report tail costs and dormant work.
2. [M4a](../research/Mechanical_Networks.md) demonstrates connected ideal spur networks. Compare detailed release and engagement at one edge of a retained group. Couple finite drive and useful load through signed work. M4b can add tension-only ropes, pulleys and winding drums before belt slip and chains. Build toward an enterable workshop with distributed shafts, flywheel, branches, disconnectable loads and jams.
3. [M4c pendulum](../../benchmarks/results/Calendar_Pendulum.md) provides the unpowered control. Add physical tooth release, impulse timing and a falling drive weight before clock hands. Change gearing for [10× and 24× calendars](../Reference_Game_Design.md#calendar-and-mechanical-timekeeping). Test winding, interruption and accumulated phase drift before an enterable clock tower and then a compact grandfather clock.
4. Preserve incremental work on strength, elasticity, material fracture, cloth, granular contact and [natural water](../research/Water_and_Fluids.md). The rolling stone remains a mechanical load. Production depends on future material interaction. Leave [network interest management](Chunk_x_Chunk_AoI_Profile.md) and renderer migrations separate.

### W5e finite transit

**27 December 2026.** [Channel experiments](../../benchmarks/results/Wheel_Channel.md) demonstrate repeated gate travel when delivery lags admission. Suggested W5f experiment uses a continuously rotating loaded shaft and a mechanical governor with a separate bounded gate coordinate. Compare against the short rack and fixed opening controls. Track work to the load and regulator separately, test stall and overspeed, and keep production outside the solver. Consider direct integration of the speed-dependent jet separately.

### W5c and W5d waterwheel, M1w shared limits

**27 December 2026.** [Waterwheel trials](../../benchmarks/results/Waterwheel.md) drive a free shaft and close the loop to a gate. Test sensitivity to transit time and upstream storage next. Keep production separate from delivered shaft and rack work. [M1w](../../benchmarks/results/Mill_Matched.md#m1w-shared-relationship-profiles) shares qualified immutable limits without sharing physical state. Automatic discovery and profile reuse across shifted local supports remain open.

### M1v matched interactions and W5b geared winch

**27 December 2026.** [M1v](../../benchmarks/results/Mill_Matched.md) branched identical poses immediately before contact and edits. The phase solver matched key event ticks, but push duration differed. Using rim fallback reduced synchronized spikes. A shorter flight interval improved local agreement and worsened long-run drift. Keep these headless and test reversals that stay inside the profile.

[W5b](../../benchmarks/results/Winch.md) demonstrates bidirectional effort with a continuously engaged geared rack, opposed weight and pressure-loaded blade. The crank applies external torque. A finite flow-driven shaft (W5c) and coupled waterwheel and gate (W5d) are logical next experiments.

### M2c guided motion and the first water load · 27 December 2026

[Lever Lab](../../games/clearing/README.md#lever-lab) retains a hinge and two vertical sliders with horizontal pin slots. The [prescribed-load experiments](../../benchmarks/results/Guided_Lever.md) include self-weight, motion under a changing couple, inelastic travel stops, balanced rest and selective wake. In [trial 0](../../benchmarks/results/Water_Line.md#moving-ends), port heights control flow and transferred water alters the moments. The guided loads remain upright. A filled, externally supported line stays connected. No wheel, valve linkage or production step is implied.

The original candidate was a mechanically operated sluice, now covered in part by W5a and W5b. Let a guided edge control a measured opening between finite inventories. Project fluid reactions onto the moving part, test reversal, and compare with a gate driven through the same motion externally. Check a blocked gate under load, dry supply, reclosure and restart between contacts. Keep line inventory separate from delivered material. Establish the available work before using flow to drive a wheel or transmission.

### M1u transmission and W5a hydraulic gate

**Experiments completed 27 December 2026.** [Windmill](../../benchmarks/results/Mill_Phase.md) isolates rim distance at the usual step policy and tests a periodic clearance derived from the crossed pegs. Advancing by phase under compression and across backlash gaps reduced sustained cost. An arm can finish near the expected position after drifting by over a turn along the way. Keep both candidates experimental. Next separate local event error from long-run drift by replaying matching pre-impact and pre-edit states at several angular bounds.

[Sluice Lab](../../games/clearing/README.md#sluice-lab) demonstrates a vertical gate, guide friction under hydrostatic load, a 1:1 counterweight and a removable stop. Opening changes the head and the head changes the sticking threshold. The [measured loss account](../../benchmarks/results/Sluice.md) separates guide, impact and discharge losses. A future effort port could connect a lever, winch or shaft while debiting equal work at both ends. The current apparatus prescribes the linkage and has no usable jet power.

### M1t retained geometric transmission

**Experiment completed for regular crossed peg rings, 27 December 2026.** [Results and limits](../../benchmarks/results/Mill_Retention.md) · [Engine contract](../../src/README.md#retained-peg-crossing). Press **F** in Mill Lab for the exact comparison. The retained crossing selects potential contacts from shaft phase. Motion, reaction and end contacts still require integration. The headless local interval method advances farther with measurable phase error. Automatic damage, compliance and arbitrary transmissions remain open.

**Original experiment brief.** Keep the [loaded M1k windmill](../../games/clearing/README.md#mill-lab) as the geometric reference and the [M1s population cases](../../benchmarks/results/Mechanical_Scale.md) as scale controls. The earlier [tooth-contact study](../../benchmarks/results/README.md#adaptive-gear-contact) supplies a comparison for conventional profiles. The peg solver still discovers its contacts geometrically.

1. **Discover.** Record supporting frames, geometry revisions, contact positions, normals, signed arms, relative phase and separation bounds. Check an entire relative geometric cycle. Test a missing peg away from the starting contact and a clearance defect. Startup alone cannot certify later travel.
2. **Retain.** Derive admissible phase intervals and loaded flanks from the evidence. Preserve genuine gaps, backlash and interrupted engagement. Advance compatible motion using coupled inertia, current drive and load reactions. Resample wind and steering as needed. Changing speed alone need not discard valid geometric evidence. Do not prescribe a peg ratio from component names.
3. **Requalify.** Stop at the first unsupported phase, separation, geometry change, misalignment, reversing contact or exceeded grip or strength. A load-derived failure must trigger invalidation even without an edit command. Resume detailed discovery before crossing the suspect interval. Preserve energy, impulse, work and shaft phase through the transition. If no bound can be established, keep detailed contact active.

Compare discovery time, retained time, periodic checks, memory and invalidation spikes separately. Vary speed at fixed geometry, then wear, clearance, load reversal, stalls, braking, carrier rotation and replacement. Include isolated and synchronized changes in 1 and 100 mills. Track phase drift, delivered work, first jam or missed contact, impact loss and error against the same geometric history with a smaller contact step. Reject speedups that bridge a missing peg or make a stalled mill deliver work. Keep production outside the comparison.

### M2b progress · 27 December 2026

[Traction Lab](../../games/clearing/README.md#traction-lab) tests a disc against a floor and end planes. Surface grip and applied loads determine whether the contact rolls or slides. With sufficient grip, [measured phase and work](../../benchmarks/results/Disc_Traction.md) agree with the ideal M1k relation over equivalent travel. The straight track omits curved tread scrub. Keep the mill unchanged as a regression fixture.

**Further work.** M2d can test attachment changes and separation. [W2](../../benchmarks/results/Finite_Spill.md) now supports a finite spill. Establish through-flow and a work boundary before coupling a wheel to a water supply. Production stays deferred.

### M1s and M2a progress · 27 December 2026

Retain [Mill Lab](../../games/clearing/README.md#mill-lab) as the M1 regression fixture. [M1s](../../benchmarks/results/Mechanical_Scale.md) shows acceleration cost at scale and synchronized invalidation spikes. See the [M1t comparison](#m1t-retained-geometric-transmission) for the regular crossing. These are independent populations with up to three shaft coordinates each.

[Block Lab](../../games/clearing/README.md#block-lab) opens M01 with uniform boxes translating in the XY plane. Compare gravity, pinning, momentum transfer, stack reactions, pressure and grip. [Resting stacks](../../benchmarks/results/README.md#block-motion-and-rest) retain loads until a change invalidates their own group. Fixed orientation precludes tipping. Fixture refits are external experiments. No material is processed.

The [water research sequence](../research/Water_and_Fluids.md) tracks flow, environmental exchange and hydraulic coupling.

### M1k progress · 27 December 2026

[Mill Lab](../../games/clearing/README.md#mill-lab) now uses the perpendicular peg transmission to carry an upright stone around a stationary basin. The centre of its tread rolls without slip by constraint. Its inertia changes delivery in [matched tests](../../benchmarks/results/README.md#rolling-grindstone). A future friction experiment could compare this control against skid and scrub across the tread width.

### M1j progress · 27 December 2026

[Mill Lab](../../games/clearing/README.md#mill-lab) demonstrates the mechanical path from moving sails through a steering head, wooden pegs and a separately supported vertical shaft to a stone under resistance. [40 trials](../../benchmarks/results/README.md#moving-head-transmission) include useful work from steering alone. The trial uses a preassembled machine with explicit bearings, discrete cylinder contacts and prescribed air. Arbitrary construction, structural failure and material processing remain outside this demonstration.

**Scope clarified by Nathan.** The target here ends at mechanical delivery to the load. Keep production optional. [Mechanical output](../Industrial_Transport_and_Networks.md#mechanical-output) defines how a future consumer can request resistance and account for work.

**M2a candidate.** Start ordinary rigid-body motion under gravity with a freely moving block, a floor and a second block. Verify free fall, rest, sliding friction, pushing and load transfer before more complex assemblies. Then try applying the existing surface pressure to supported and unsupported objects.

### M1i progress · 27 December 2026

[Yaw Lab](../../games/clearing/README.md#yaw-lab) demonstrates a freely turning head, spinning child and a tail of ordinary boards. [22 trials](../../benchmarks/results/README.md#free-yaw) include isolated vanes, steering lock, a change of wind, inertia and drag. The rotor alone can turn downwind. Initial alignment and eventual steering error are distinct. The [engine model](../../src/README.md#nested-bearings) requires intersecting axes and compatible child inertia. All mounts are explicit and the air is prescribed.

**M1j candidate.** Transfer power from a turning carrier to an independently supported vertical shaft. Start with one contact, then compare a locked head with the M1g/M1h fixtures. Use the moving peg's full velocity and apply signed angular impulses to carrier, rotor and output together. Test pure steering with the rotor held, a free and a braked stone, changing wind, disengagement and restoration. Measure which member supplied or absorbed each joule. Verify clearance through the sweep. Leave grain processing for a separate milestone.

### M1h progress · 26 December 2026

[Sail Lab](../../games/clearing/README.md#sail-lab) drives the perpendicular rig from air sampled at moving oak boards. [Controls and comparisons](../../benchmarks/results/README.md#wind-driven-rotation) include a stone, loss of an arm, opposing pitches, partial shelter, coast and disconnected output. The fixture owns the boards and supports. The engine only needs geometry, material parameters, motion and local air.

**M1i candidate.** Let a head turn on a vertical bearing under the moment from a tail vane. First isolate a vane with known inertia, arm and drag. Compare a centred vane, reversed arm, locked bearing, overshoot and a wind change. Then include head rotation in each plank's velocity and test a spinning rotor. Check work on both axes and clearance around the moving assembly. Keep any fixed output disconnected until the contact model accounts for the moving carrier. Defer grain processing and air feedback to separate experiments.

### M1g progress · 26 December 2026

[Cross Lab](../../games/clearing/README.md#cross-lab) demonstrates perpendicular transmission, finite end contact, interference and shifting the output support. [Tests](../../tests/README.md#oriented-cylinders) also check isolated contacts on oblique axes. [Nine layouts](../../benchmarks/results/README.md#perpendicular-shafts) share one response solver. Attachments and supports remain explicit. A later construction trial should test which fitted pegs stay in their holes under load.

**M1h candidate.** Drive a supported shaft from ordinary pitched surfaces in a sampled wind. Evaluate air velocity relative to the moving surface at each force sample. Integrate signed torque and work, including opposing drag. Start with a controlled uniform field, then vary direction, sail pitch, shielding and output resistance. Compare against symmetric cancellation, still air and a stopped shaft. Keep the head fixed initially. Try the existing perpendicular transmission under a load before introducing a free yaw bearing and vane. Continue to defer automatic retention until measured contact evidence justifies it.

### M1f progress · 26 December 2026

[Peg Lab](../../games/clearing/README.md#peg-lab) exercises the first parallel-axis subset. Ordinary cylinders with offset centres carry mass and transmit load through normal contact. The [engine](../../src/README.md#cylinder-contact) receives no pitch, tooth counts, pair list or ratio. [Tests](../../tests/README.md#cylinder-contact) and [seven comparisons](../../benchmarks/results/README.md#peg-wheels) cover unequal wheels, interruptions, reversal and interference. No learned or retained relationships yet.

**M1g candidate.** Try perpendicular shafts for the [wooden mill](#wooden-windmill-acceptance-scenario). Start with a single off-axis encounter and a separating control. Compute the three-dimensional closest points, including ends, and project the common normal onto both axes. Check supported torque, work and reversal before a full peg circuit. Try a shifted or missing dowel and a brake without adding any wheel identity. Keep wind and grinding separate until this contact path works.

### M1e progress · 26 December 2026

[Train Lab](../../games/clearing/README.md#train-lab) now puts two contacts on one shared middle shaft. [The response kernel](../../src/README.md#rotor-trains) accepts arbitrary signed moment arms. The current geometry adapter still supplies aligned spur profiles and pitch ratios. [Tests](../../tests/README.md#rotor-trains) · [Measurements](../../benchmarks/results/README.md#rotor-trains).

**M1f candidate.** Start the unlabelled transmission experiment below. Use ordinary shaped pegs on parallel supported axes and an irregular control. Derive each signed arm by projecting the cross product of the contact offset and world normal onto its axis. Check variable leverage, missed contacts, slip, stall, reversal and energy transfer against the M1e response kernel. Withhold pitch radii, tooth counts and missing-slot masks from contact discovery. Keep retention off until a relationship can be justified from observed geometry and bounded angular support.

### Wooden windmill acceptance scenario

This is a proposed integration test for the unlabelled machinery direction. Build the mill from ordinary material, supports and shaped surfaces. The simulation receives geometry, physical properties and constraints. The scenario supplies no windmill identity, gear ratios, scripted yaw or rotation speed.

1. Drive a horizontal shaft through wooden pegs engaging a perpendicular shaft. Measure signed impulse and work on both sides. Remove a peg or move a support. The next encounter must follow the altered geometry.
2. Sample the shared airflow across ordinary sails and a tail vane. Apply forces from relative wind at the surfaces. Release the head around its yaw axis. Turn the wind and measure the head's response, then repeat with the vane removed or obstructed.
3. Attach grinding stones. Compare startup, coasting and stall with different inertia, wind and load. Hold the output, observe upstream reactions, then release it. Repeat while unobserved and across a save.
4. Verify mechanical output under load, including braking, steering-only travel, disengagement and reversal. Any future production experiment must account for its own materials and accepted work separately.

Record which relationships were discovered, where each ceased to hold, and which quantities remain approximations. A plausible animation alone cannot establish mechanical transmission.

### M1d progress · 26 December 2026

Press **I** in [Contact Lab](../../games/clearing/README.md#contact-lab) to try retaining a ratio after observed rigid contact. The [solver](../../src/README.md#adaptive-gear-contact) uses independent angular states until qualifying teeth push. The retained interval ends before a missing slot could enter the contact strip. [Measurements](../../benchmarks/results/README.md#adaptive-gear-contact) show a large gain with stable independent pairs. The damaged overdrive still jams and backs out across all nine sensitivity controls. Impact energy partition and the arrival speed of damaged pairs remain sensitive to representation.

**M1e candidate.** Try three supported shafts with an interchangeable middle gear and a brake on the output. Start with the ideal inertia/work control. Give the middle rotor one owner and resolve both contacts against its same momentum. Compare both sides under reversal, load changes, a cut tooth and a jam before testing retained sections. Check order dependence and competing reactions. Avoid assigning stress or breaking teeth from M1d peak forces.

### M1c progress · 26 December 2026

[Contact Lab](../../games/clearing/README.md#contact-lab) exercises a second part of M09. Two supported rotors now push through the actual remaining teeth. [Tests](../../tests/README.md#tooth-contact) compare the candidate masks with a complete search, momentum changes with contact arms and phase with ideal transmission. [Measurements](../../benchmarks/results/README.md#tooth-contact) include a reversible tip jam. Limit this conclusion to the tested rigid profiles and loads.

**M1d candidate.** Test when stable tooth contact can safely reuse the ideal relationship. Keep the full geometric path as the control. Compare force direction, backlash on reversal, transmitted work, losses, speed and computational cost. Require a safe fallback on separation, spacing or profile edits, unloading, reversal and competing contact. Test sensitivity of the jam to stepping and profile tessellation before treating impacts as material stress. Keep damage, compliance and fracture as later work.

### M1b progress · 26 December 2026

[Gear Lab](../../games/clearing/README.md#gear-lab) now implements the two-shaft control proposed below. [Energy and phase checks](../../tests/README.md#external-gears) and [measurements](../../benchmarks/results/README.md#external-gears) cover all three ratios. This exercises part of M09. Geometry validates an explicitly requested relationship. No contact solver discovers a mesh yet.

**M1c candidate.** Use the existing profile and analytic pair as controls for a limited geometric contact experiment. Sweep a tooth through a pitch at several speeds. Compare candidate masks against direct edge testing. Vary gap, alignment, load and a missing tooth. Check for missed collisions, lever arm, transmitted work and a real interruption in drive when contact is lost. Keep deformable materials and fracture separate until contact is reliable.

### M1a progress · 26 December 2026

The owner selected a narrow part of M09 first. [Mechanical Lab](../../games/clearing/README.md#mechanical-lab) demonstrates supported rotation, material-derived inertia, braking and energy transfer. [Checks](../../tests/README.md#supported-shaft) · [Measured scaling](../../benchmarks/results/README.md#supported-shaft). The rest of this brief records the original research direction.

The owner's gear-tooth example separates **finding a possible obstruction** from **deciding what gives way**. Here a temporary occupancy mask covers intervals on a mounting axis. Exact supports decide fit. A future moving tooth or pushed block needs a swept test, contact position, normal and reaction. Mass and inertia govern acceleration. Friction, constraints and load determine whether motion is resisted. A bit alone cannot tell us the reaction torque, whether the assembly stalls or whether a tooth breaks.

Keep rigid motion cheap while parts remain locked. For compliant bodies, resolve deformation where local contact and cohesion require it. Bound stretch and bending through material response. Compare a draped sheet with a rigid beam, then a brittle stone tooth driving a heavily loaded metal train. Density alone cannot stand in for stiffness, yield or fracture strength. For arbitrary geometry investigate incremental mass, centre of mass and inertia tensor updates after damage.

**M1b candidate.** Start with two supported shafts and a compatible external gear pair. Use ω₂ = −ω₁N₁/N₂ and reflected inertia I₂(N₁/N₂)² as independent controls. Check phase, output load, reverse driving, disconnection and engagement losses before comparing tooth contact. The other M01–M09 controls remain open.

## 1. Purpose and scope

Capture the mechanical engineering and physics ideas discussed in the project so they can be revisited without diverting the current work. R7 was in progress when this brief was requested. Mechanical physics is a future candidate, not the automatically assigned next milestone. Finish or strengthen the existing renderer, regional information and environmental foundations wherever their evidence is insufficient before deciding whether to begin this work.

**Design intent:** Author the material. Shape the object. Apply the force. Derive the behaviour. Machinery should function because of the physical relationships between its components, not because a component has been labelled as a gear, pulley, spring, clock or other functional block.

### Principles to preserve

- Ordinary developer-built and player-built objects obey the same rules. Discovery and experimentation are more important than predefined crafting categories or advertised capabilities.
- Use the existing spatial engine as a source of geometry and material evidence. Do not duplicate world authority inside a separate physics system. A specialized physics adapter may maintain derived acceleration data and solver state.
- Physical dimensions and geometry determine actual behaviour; the size of a storage region, render LOD or voxel representation must not determine stiffness, mass or mechanical state.
- Select the smallest sufficient amount of mechanical information. Condense equivalent state, refine where necessary and retain authoritative state through changes of representation.
- Prefer ordinary physical contact and connections over semantic mechanisms. Recognized stable relationships may accelerate simulation but must remain physically interruptible.
- Keep realistic consequences even when the cause is fantastical, such as magic gloves that increase a player's applied force.

### Initial scope and non-goals

The proposed lab begins with rigid motion, contact, constraints and mechanical power; then explores compliance, deformation, fracture and mechanically driven automation. It does not require electricity, logic wires, sorters, item transport or a gameplay inventory system. Material accounting remains necessary for fracture and ownership changes even before inventory gameplay exists.

No commitment is made to an octree, a fixed world chunk size, one voxel pitch, a per-voxel solver, a particular numerical method or a third-party physics library. A custom cuboid-oriented physics engine is a hypothesis to evaluate, not a predetermined replacement for all existing physics technology.

**Status:** Park this brief in research documentation. The experiments below are proposed acceptance evidence, not claims of implemented or verified functionality.

## 2. Spatial contact and occupancy

The inspiration is a short video showing bendable worms made from spheres linked like beads on a string. Gravity and a geometry collision-position mask made them drape; a small spatial grid limited overlapping particles and allowed them to pile rather than pass through each other. The exact video and algorithm have not been identified. Adapt the principle, not an assumed implementation: use volumes of material and their connections as the mechanically relevant units.

### Candidate interaction pipeline

1. Predict intended motion from forces, velocities, torques and constraints over a bounded step.
2. Discover possible contacts from swept spatial support, starting with coarse enclosing regions and refining only overlapping candidates.
3. Test occupancy, actual shaped geometry and contact boundaries. Determine which material/body owns each surface, contact normal, separation and contact location.
4. Resolve compatible contact, mounting and connectivity constraints together. Apply equal-and-opposite impulses or forces, friction and reaction torques as appropriate.
5. Advance motion, elastic state and any plastic or fracture state. Publish coherent geometry, pose and ownership changes to affected systems.
6. Simplify or cache proven stable relationships where sufficient; invalidate them when contacts, forces, material, geometry, motion or availability change.

### Cheap where possible, precise where necessary

For aligned binary occupancy masks, a word-wise AND can reject overlap across many positions in one operation; a 64-bit word checks 64 aligned occupancy bits. Hierarchical empty space and uniform cuboid descriptions can avoid checking individual cells. A sparse local grid, region hierarchy or bounding-volume index may discover nearby candidates without an all-pairs search.

A cell being occupied is not by itself proof of actual intersection between partial shapes. Objects in different cells may intersect across boundaries, and a destination-only test can miss a fast-moving or rotating object. Use compatible local frames, conservative swept bounds and appropriate continuous collision or substep checks. Test actual shaped surfaces when occupancy is insufficient. Treat unavailable information as unknown, not empty; resolve required detail before committing an interaction.

### Keep the hierarchy flexible

Volumes within volumes provide both information condensation and coarse-first discovery. They need not subdivide into eight equal cubes. A uniform block, a thin anisotropic sheet, a sparse group of disconnected bodies and an analytical shape may all have different underlying descriptions. The acceleration hierarchy may differ from the information hierarchy. Large objects that cross chunk boundaries retain one authoritative identity; regional references do not multiply mass or forces.

## 3. Rigid bodies, forces and mechanical state

A connected solid may be represented as one rigid body when the approximation is sufficient, even if it contains millions of microvoxels. Store or derive its mass, centre of mass and inertia tensor from geometry and material density. Integrate motion without repeatedly summing its whole volume. Recompute affected mass properties when material or geometry changes.

| Mechanical state or evidence | Use |
| --- | --- |
| Local frame and pose | Position, orientation, nested movement and contact geometry |
| Mass, centre of mass, inertia | Translational and rotational response |
| Linear/angular velocity and phase | Momentum, RPM and tooth alignment |
| Applied force and torque | Player input, gravity, drive and reaction loads |
| Constraints and contacts | Supports, shafts, bearings, links, limits and obstruction |
| Friction, drag and damping | Static/kinetic friction, slip and dissipative losses |
| Stress, strain and stored energy | Compliance, permanent deformation and failure when needed |

Mass determines acceleration under a net force; it is not a minimum force threshold for movement. Static friction, support constraints and other opposing loads determine whether an object remains at rest. Contact forces act through lever arms and may produce both linear and angular acceleration. A gear must be driven against the inertia, drag and reflected loads of connected parts, not merely against their individual mass.

The solver must handle simultaneous contacts rather than granting a contested cell to whichever body is processed first. Test resting piles, stable stacks, joints, opposing forces, self-contact and cyclic assemblies. Use a shared contact manifold or other appropriate compact description; no need to make a constraint for every touching voxel if the result can be represented sufficiently by fewer contacts.

### Candidate adaptive mechanical channel

A rigid pose can cover an entire assembly; flexible regions can use rods, beams, shells or connected volumetric regions; highly stressed areas can receive finer mechanical detail. The choice should follow geometry, material laws, loading and an explicit error criterion, not a gameplay label. Preserve momentum, mass, angular state, elastic energy, plastic strain and fracture history as appropriate when transitioning. If a rigid approximation cannot bound a future failure or deformation, refine before that event is committed. A local contact may generate a stress response throughout connected material; do not assume every consequence stays local.

Possible implementation approaches include contact impulse solvers, compliant position-based constraints (e.g. XPBD-style methods), beam/shell approximations and local stress models. Compare numerical stability, accuracy and cost. No particular solver has yet been selected.

## 4. Material, geometry and deformation

A material describes its potential to give, recover, yield or break. Geometry determines the actual mechanical stiffness and degrees of deformation under load. Do not author a universal `CanBend` switch or assume every thin object behaves like cloth.

| Material property | Intended role |
| --- | --- |
| Density | Mass, inertia and gravity load |
| Elastic and shear moduli | Resistance to elastic bending, stretching and twisting |
| Yield and failure strengths | Onset of permanent deformation and loss of load-bearing capacity |
| Toughness / fracture energy | Resistance to crack growth and separation |
| Damping and friction | Dissipation, internal loss and contact resistance |
| Directional and temperature-dependent laws | Fibre orientation, grain, woven response and material changes |

A simple rectangular beam of fixed width and length has elastic bending stiffness E I, with I = b t³ / 12. Thus, for the same material and comparable conditions, a 16 mm section is 4,096 times as stiff in bending as a 1 mm section. This is a reference scaling law for small elastic deflections, not a universal rule for every shape or load. Self-weight, large deflection, buckling, anisotropy and boundary conditions also affect response.

| Physical thickness | Relative bending stiffness (same material and width) |
| --- | --- |
| 1 mm | 1× |
| 2 mm | 8× |
| 4 mm | 64× |
| 8 mm | 512× |
| 16 mm | 4,096× |

Thin sheet metal can bend elastically, take a permanent set or tear; a thick piece of the same metal may be effectively rigid under its own weight. Cloth is often stiff in tension yet flexible in bending. Its fibres/connections keep it together as it drapes; a pile of sand lacks those persistent tensile links. Paper may crease permanently, and a metal strip can become a leaf spring simply by altering its shape or thickness.

### Connectivity and refinement

Explicit bonded material connectivity is distinct from geometric touching. Chains may consist of rigid, separate interlocking links; ropes and cloth require suitable tensile, bending and possibly torsional relationships. Permit linked regions to move relative to an obstructed region within their physical constraints. Do not create or remove bonds merely because regions change storage level or touch. If stress exceeds the applicable failure criterion, separate the correct material, preserve its mass and account for released or dissipated energy. A fracture should change topology, not just appearance.

Mechanical detail is independent of occupancy, thermal and render detail. Condensing an unchanged 16 mm physical sheet into a larger storage region must not make it stiffer. Conversely, actually thinning that sheet must change its response.

## 5. Mechanical engineering and movable couplings

### Shaft mounting and placement

Represent a shaft as an ordinary physical object with a local axis and appropriate support geometry. A placement tool may snap a component along that axis in increments of the selected voxel pitch. At 7.8125 mm there are 128 intervals per metre; finer authoring may use the approximately 0.9765625 mm target grid. The shaft's finite length, hub dimensions and support clearances determine valid positions from end to end. The chosen pitch is an editor policy, not a universal restriction on movement.

Runtime sliding should be continuous where the mounting permits it. Derive restrictions from compatible geometry and physical connections: a locked hub or key may prevent relative rotation; a sliding keyed or splined coupling may transmit torque while allowing axial travel; a bearing may permit free relative rotation; a stop, collar, clamp or clutch may constrain or release movement. These are possible arrangements, not required hardcoded item types. An actuator can raise, lower or slide a gear into engagement. Tooth phase, axial overlap, clearance, shaft spacing and motion must permit engagement; a clash can produce impact, stall or damage.

### Transmission without a gear tag

Two toothed objects with constrained rotational axes can transfer torque through their contacting surfaces. A rotating tooth pushes another body at an offset from its axis. The body rotates if its constraints and loads allow it. The same principles support rack-and-pinion motion, cams, friction wheels and levers. Once a valid relationship is established, a derived analytical constraint may replace repeated tooth contacts, provided invalidation, phase, slip and interference remain correct.

| Mechanism | Behaviour to derive |
| --- | --- |
| Gears and shafts | Speed ratio, torque, phase, backlash, drag, back-driving |
| Pulleys and ropes | Tension, travel, wrap contact and mechanical advantage |
| Belts and friction wheels | Grip, relative speed, slip, load and loss |
| Springs, weights and flywheels | Stored elastic, gravitational and rotational energy |
| Cams, levers, latches and ratchets | Motion conversion, stops, one-way movement and state |
| Sliding couplings and clutches | Engagement, disengagement and competing constraints |

For an ideal external gear pair with 20 driving and 60 driven teeth, 120 RPM and 10 N·m input imply 40 RPM in the opposite direction and 30 N·m output under steady lossless transfer. Actual torque depends on load and acceleration; real losses reduce transferred power. Use such relations as validation controls, not predefined gear behaviour. Rotational power is torque times angular speed (P = τω).

A later purely mechanical controller could use a float, lever, counterweight and sliding coupling to stop a pump as a reservoir fills and re-engage as it falls, if the contact geometry allows it. No electricity, sorters or scripted logic ports are needed. Water wheels and mechanically driven pumps are later bridges to the hydraulic experiments.

## 6. Mechanical Physics Lab — fixture catalogue

Build a small repeatable headless and playable sandbox before integrating elaborate machinery. Fixture names describe the tests; they must not become semantic prerequisites for the physics to work. Use ordinary material, geometry, mounting and forces wherever practical.

| ID / fixture | Expected evidence |
| --- | --- |
| M01 · Solid cubes and blocks | Empty motion, push, stack, slide, opposing loads; stable resting contact and momentum transfer. |
| M02 · Rods and beams | Leverage, bending, torsion, buckling, elastic recovery and fracture under increasing loads. |
| M03 · Chains | Separate interlocking links; kinks contact neighbouring links, sway, rotate and bend without phasing; cut a link and separate naturally. |
| M04 · String and rope | Slack and tension, drape, self-contact, wrap over obstacles, friction, stretch and load-bearing; later knots. |
| M05 · Paper | Thin sheet folds, crumples, creases and tears; permanent crease versus elastic return. |
| M06 · Cloth | Drape and pile over geometry and other cloth; self-contact, directional stretch, connected flow and tearing. |
| M07 · Sheet / thick metal | Same material at 1, 2, 4, 8 and 16 mm nominal physical thickness; derive stiffness, yielding and failure from geometry and load. |
| M08 · Springs and weights | Elastic storage, oscillation, damping, counterweight and energy return without spontaneous energy gain. |
| M09 · Shafts and toothed bodies | Axis-constrained rotation, ordinary tooth contact, speed/torque ratio, phase, reverse drive, sliding gear and load response. |
| M10 · Pulleys and belts | Tension, grip, slip, multiple pulleys, mechanical advantage and obstruction. |
| M11 · Interruption and failure | Foreign rod jams a running train; load travels upstream; remove it and resume if undamaged and still powered. Overload causes plausible slip, bend or fracture. |
| M12 · Granular material | Independent grains or sufficient aggregates settle, pile and flow without artificial permanent bonds. |

### Combined challenges (after isolated controls)

Drop many chains into a container (e.g. 1, 10, 100); drape cloth across moving geometry; pull a rope through several pulleys; suspend increasing weights from a metal sheet; crush a hollow object; tear cloth under tension; obstruct a transmission while driving another load. Test contact at mixed resolutions and boundaries, and verify that material and energy do not vanish during cutting, tearing or representation changes.

## 7. Emergent play: the working clock tower

The clock tower is a proposed in-world demonstration, not a special simulation system. Most players should simply encounter a believable clock, see the movement and hear its ticking, explore it and move on. Do not advertise its underlying functionality through a quest, tutorial or achievement. Let players discover it through ordinary interactions.

### Build it from ordinary components

A descending weight drives a winding drum and gear train. An escapement and pendulum regulate advancement. Shafts and bearings transmit movement to the hands and, eventually, a cam or lever drives a bell hammer. Parts should use the same physical representation and placement rules available to players. The clock's displayed time derives from the actual motion of the mechanism, not a direct read of world time. Winding restores gravitational potential energy; friction and impacts dissipate it. Avoid an inexhaustible hidden drive.

### Interruption must be real

A player pushes a foreign rod into the moving assembly. Contacts produce reaction forces and torque back through the connected train. A weak drive stalls, a friction coupling may slip, and a sufficiently strong drive may deform or break the rod or a tooth. No dedicated global `Jammed` switch should be the authoritative cause of the result. Cached transmission relationships must accept new constraints or be invalidated before they bypass the obstruction.

Remove the rod. If the mechanism is undamaged, still has usable driving energy and its escapement can resume, the clock starts moving again. A clock stalled for ten minutes should subsequently be about ten minutes slow relative to a continuously running identical clock, absent correction or an additional restart delay. A damaged clock may require repair or re-winding instead.

### Other discoveries

- Stop the pendulum, remove a gear, alter a ratio, attach an extra shaft or apply an unexpected load. The mechanism responds to physical conditions rather than an enumerated interaction script.
- Slide a coupling into or out of contact using a mechanically driven lever. No logical enable switch is necessary for the transfer to stop.
- Increase the force a player can exert with magic gloves. The same heavy crate, spring or shaft that resisted a normal player may move, deform or break under the larger force. Do not restrict this to specially designated movable blocks.
- Dismantle the clock and use its ordinary components in another assembly once construction and ownership systems support this. The clock is simply something the developers built first.

Audio and animation should observe physical motion, contacts, vibration and relevant state rather than advancing the mechanism. Treat the tower as a later integration test: verify basic contact, constraints, material response and interruption in the lab first. Do not make a complex clock the initial solver benchmark.

## 8. Scaling and comparative evidence

The performance hypothesis is that mechanical work should primarily scale with actual contact complexity, connected active constraints and required deformation detail, rather than total occupied volume. A larger rigid body changes mass, inertia, lever arms and possibly contact geometry; it should not automatically become thousands of new bodies or a dense per-voxel simulation.

### Independent benchmark axes

| Axis | Proposed sweep / controls |
| --- | --- |
| Physical size | Geometrically similar gears or solids at 0.25, 1, 4 and 16 m; same authored pitch. Compare controlled contact patches separately from growing contact area. |
| Geometric pitch | Same physical shape at 15.625, 7.8125, 3.90625 and 0.9765625 mm. Quantify approximation and keep mechanical representation fixed where sufficient. |
| Mechanical detail | Fixed geometry, vary rigid/connected/refined state and constraint accuracy; report error and cost. |
| Population | Fixed relevant interactions while increasing distant bodies; then increase local density, chain links, overlaps and active contacts. |
| Motion | Rest, slow, high speed, impacts, sustained drive and obstruction; vary RPM and tip speed independently across sizes. |
| Editing / representation | Cut, reconnect, refine, condense, move across regions, evict derived data and restore; compare uninterrupted histories. |

Control physical conditions explicitly: same angular speed on a bigger gear implies higher tip speed; similar scaled bodies have different inertia; increased contact area or deformation modes may legitimately require more work. Do not interpret those costs as inherently a failure of scale independence. Compare fixed contact geometry and complexity as a separate test.

### Compare methods fairly

Use a simple exhaustive or dense small-scene oracle for correctness. Compare the proposed compact occupancy/contact approach, a locally refined mechanical solver and an established rigid-body library for equivalent rigid scenarios. Use an appropriate deformable reference for cloth or beam cases; a rigid-only library is not a valid reference for all deformation. Record the actual implementation, version, solver settings, geometry, accuracy, substeps, threads and hardware. Match results within declared tolerances before interpreting speed. Include conversion and synchronization costs if an external physics adapter duplicates geometry.

Measure candidate discovery, contact tests/manifolds, active bodies and links, constraint iterations, refinement/rebuilds, step time median/p95/p99/max, memory, publication and save costs. Report occupied sites, represented regions, active mechanical regions, contacts and constraints separately. Check penetration, rest drift, phase and ratio error, momentum/energy residuals, mass conservation, replay and traversal-order sensitivity. Record frame costs separately from simulation. Include short isolated sweeps and sustained piles or running machinery. Do not infer a scalability win from a sparse case alone.

## 9. Return criteria and proposed implementation order

This brief intentionally does not supersede current milestones or the master design. Before picking up mechanics, review the current evidence in the repository and decide what is still insufficient. R7 completion, lighting, chunking and other foundations may justify further work first. Do not require perfection in every system before a bounded mechanical lab can be useful, but do not let novelty displace an unresolved foundational obligation.

| Review area | Questions before reprioritizing |
| --- | --- |
| R7 physical construction | Do render geometry, collision, ownership, airflow, smoke, rain and lighting respond coherently to the same edits? Are boundaries, saved identities and restoration tested? |
| Regional information | Are independent property condensation/refinement, cross-region identities, local updates and unavailable-detail semantics adequate for moving and editable objects? Standalone fields are not proof of integrated ownership. |
| Renderer and lighting | Are actual asset streaming, detail transitions, frame tails, shadow agreement and selective updates sufficiently evidenced? Million-source CPU discovery is not proof of million-light GPU rendering. Dense overlaps and atmosphere remain distinct workloads. |
| Environment and hydraulics | Are current finite-resource, thermal and transport obligations preserved? The previously deferred primed-pipe experiment remains a separate candidate. |
| Foundation contracts | Do compatible snapshots, typed change publication, persistence and failure rollback support the intended lab without corrupting other systems? |

### When selected, use bounded phases

**A — Contact and rigid motion:** headless and playable M01/M02 controls, swept occupancy, contact constraints, gravity, friction, inertia and repeatable benchmarks. Compare against a conventional baseline.

**B — Unlabelled mechanical transmission:** ordinary tooth geometry, constrained shafts, mounting, sliding and load; M09/M10/M11. Confirm stall, restart and interruption without special gear semantics.

**C — Compliance and material failure:** M03–M08 and M12; independent mechanical refinement, geometry-derived stiffness, self-contact, connectivity and energy-aware deformation/fracture. Iterate based on measured correctness and cost rather than insisting on a single solver.

**D — Integrated machinery:** mixed-scale trials, sustained benchmark, physical construction, hydraulic drives and the clock tower. Only then decide how much to integrate into the playable world.

### Reference and handoff

Suggested repository location: `docs/research/Mechanical_Physics_and_Engineering.md`. Cross-reference the master `docs/Spatial_Engine_Design_v0.3.md`, `docs/Spatial_Information_and_Representation.md`, `docs/Spatial_Addressing_and_Query_Contracts.md`, `docs/Interaction_and_Simulation_Contracts.md`, `docs/Verification_and_Benchmarking.md`, and `PROJECT_MEMORY/README.md` when revisiting. This brief records the conversation; it does not alter those documents, the current roadmap or any implementation status. The worm-video reference is unverified. Numerical methods, tolerances, performance targets and scheduling are proposed research decisions to validate when the milestone is authorized.
