# Interaction and Simulation Contracts

For the implemented 60 Hz owner clock, publication, command validation, replacement and observation boundaries see [Shared Riverlands](Shared_Riverlands.md#runtime-contract) and [controlled physical domains](../game/laboratories/README.md#boundaries-and-time). These are scoped applications of the contracts below. The private menu requests suspension through the same authority. Multiplayer menus cannot suspend that clock.

**Companion specification:** revision 0.2 · aligned with master v0.3

**Status:** proposed design; not an implemented or validated specification.  
**Scope:** Time, snapshots, module communication, typed topology, atomic changes, execution and reproducibility.

**Authority:** [Spatial Engine master v0.3](Spatial_Engine_Design_v0.3.md) remains the overarching design reference. This document elaborates its applicable contracts; it does not supersede them. Any new implementation choices, example limits, interface shapes or algorithms here are proposals unless recorded through [Architecture Decisions](Architecture_Decisions.md).

**Master coverage:** [Master §2.4](Spatial_Engine_Design_v0.3.md#24-standalone-numerical-libraries), [Master §4.5](Spatial_Engine_Design_v0.3.md#45-observation-independence), [Master §7.3](Spatial_Engine_Design_v0.3.md#73-required-refinement-and-predictive-preparation), [Master §8.2](Spatial_Engine_Design_v0.3.md#82-typed-topological-relationships), [Master §8.3](Spatial_Engine_Design_v0.3.md#83-phenomenon-specific-boundaries), [Master §11.2](Spatial_Engine_Design_v0.3.md#112-transfer-constraints-and-transactions), [Master §11.4](Spatial_Engine_Design_v0.3.md#114-transport-state-versus-flow-solution), [Master §12.1](Spatial_Engine_Design_v0.3.md#121-independently-addressed-time), [Master §12.2](Spatial_Engine_Design_v0.3.md#122-communication-contracts), [Master §12.3](Spatial_Engine_Design_v0.3.md#123-publication-and-synchronization), [Master §12.4](Spatial_Engine_Design_v0.3.md#124-coordinated-changes-across-authoritative-owners), [Master §12.5](Spatial_Engine_Design_v0.3.md#125-determinism-repeatability-and-reproducibility), [Master §13.1](Spatial_Engine_Design_v0.3.md#131-module-contracts), [Master §13.2](Spatial_Engine_Design_v0.3.md#132-scheduling-and-coupling), [Master §13.3](Spatial_Engine_Design_v0.3.md#133-fidelity-controls), [Master §13.4](Spatial_Engine_Design_v0.3.md#134-runtime-profiles-and-safe-degradation), [Master §14.1](Spatial_Engine_Design_v0.3.md#141-independent-activity-dimensions), [Master §14.2](Spatial_Engine_Design_v0.3.md#142-equilibrium-steady-state-and-execution-modes), [Master §14.3](Spatial_Engine_Design_v0.3.md#143-causal-relevance-beyond-proximity), [Master §14.4](Spatial_Engine_Design_v0.3.md#144-distinct-extents-of-a-phenomenon), [Master §22.4](Spatial_Engine_Design_v0.3.md#224-contract-precedence-and-budget-failure), [Master §23.3](Spatial_Engine_Design_v0.3.md#233-streaming-and-persistence).

## 1. Capability boundaries and module descriptor

An optional module declares what it owns, what it consumes, which outputs are authoritative or derived, and its fallback when an optional dependency is absent. A constant wind provider, a hand-authored wind volume or an atmospheric solver can fulfill the same velocity input contract at different fidelity. The core has no fire-specific or weather-specific rule. Standalone numerical functions accept explicit values/arrays/graphs without requiring a domain or runtime. Host advancement may replace an engine scheduler if the same logical contracts are upheld.

```yaml
module: example-thermal
version: proposed
owned_state: [thermal_energy]
observations: [temperature]
required_inputs: [] # actual solver declares requirements
optional_inputs: [material_properties, air_velocity, moisture, light_exposure]
fallbacks: {air_velocity: configured_still_air_or_baseline}
contributions: [heat_energy]
transactions: [thermal_transfer]
clock_and_steps: defined_by_profile
representation_contracts: defined_per_provider
persistence_and_replay: defined_by_profile
```

This is an illustrative descriptor, not a choice of schema. Declare module disable/enable effects: retain, convert, hand off, drain or otherwise account for owned quantities and commitments. A disabled consumer may use an explicit fallback or pending store; disabling a module does not delete its inventory. Derived outputs may be evicted if their dependencies and reconstruction obligations permit.

## 2. Time and observation

Logical world time is separate from simulation time, observation time, publication time, presentation time and scheduled event time. Each provider declares valid intervals, accepted age, interpolation/prediction rules and retained history. Pause and acceleration require an explicit clock mapping. A slow module catching up uses retained inputs, contributions or declared approximation, not an assumption that current conditions applied for the entire gap. No universal 4D storage or unlimited event history is required.

| Operation | Authorized effect |
|---|---|
| Passive query, rendering or recording | Read committed/qualified state without changing authoritative evolution. |
| Observation preparation | Allocate/update derived read indexes or views; no physical advancement or world randomness consumption. |
| Simulation fidelity request | Explicitly alter authorized solver/representation/time configuration within preservation guarantees. |
| World intervention / sensor-driven control | Submit an intentional ordered input or transaction. |

Equivalent committed initial state, ordered inputs, logical time and authorized fidelity history must produce equivalent authoritative histories under the selected reproducibility contract regardless of observation count/order. Camera distance, rendering LOD, graphics settings and debugging overlays are presentation choices. Player proximity may affect authoritative fidelity only through an explicit policy with declared behavioural guarantees. Keep the [resolution dimensions](Spatial_Addressing_and_Query_Contracts.md#7-resolution-and-observation-support) independent. Throttle or defer optional reads under load and report logical-time lag. Keep required gameplay inputs and deadlines explicit.

### Calendar mapping

The [provisional reference game profiles](Reference_Game_Design.md#calendar-and-mechanical-timekeeping) scale the calendar by 10× or 24×. [WorldCalendar](../engine/runtime/calendar.hpp) accepts explicit physical intervals in the same 60,000 units per second as the [atmospheric experiment](../engine/simulation/heat/combustion_air.hpp). It has no dependency on that solver. For accepted physical duration d, increment the elapsed counter by d and the calendar by d times the current integer multiplier. Day zero starts at the common epoch. Calendar days each span 86,400 calendar seconds.

The host converts elapsed time to physical intervals under an explicit playback policy, preserving any fractional remainder. Pause accepts zero and accumulates no debt. At a profile change, finish the preceding interval under the old rate, leave both counters untouched and use the new rate for subsequent intervals. A host that must commit several owners together stages the calendar with the physical owners and publishes only after all accept. A rejected advance leaves the prior counters intact.

Host updates at 16, 20, 30, 50 ms or another supported interval can each cover zero or more subsystem appointments. Mechanics use physical time. Calendar-based events such as a designated season boundary use logical calendar time. A passive sample, presentation frame or publication never supplies additional elapsed time. The host retains any pending physical appointments and required input history across checkpoint boundaries.

CAL1 persists physical and calendar counters, multiplier and pause state. Restore checks the checksum and that some combination of the two permitted rates can produce the counters. The record supplies the current mapping, with historical rate changes left to the host's command history. [Tests and evidence](../benchmarks/results/Calendar_Pendulum.md) cover the isolated mapping and a pendulum replay. The clients still use their existing clocks.

## 3. Communication mechanisms

| Mechanism | Purpose and semantics |
|---|---|
| Observation | Read a value/bound with scope, revision, validity and accepted error. |
| Invalidation | Mark relevant data potentially stale; not a statement of its new value or integrated effect. |
| Contribution | Accumulate a signed quantity or influence over a defined interval and support. |
| Ordered event | Record an occurrence or transition with time, order and identity. |
| Transfer | Debit and credit authoritative resource owners under an explicit transaction. |
| Reservation | Commit future quantity, capacity or a scheduled delivery without counting it twice. |
| Constraint | Describe a limit or condition another calculation must respect. |
| Coupled advancement | Advance mutually dependent states together when lagged sampling is insufficient. |

Sampling is not transfer. An invalidation conveys possible staleness, not a new value or elapsed contribution. A producer emitting 8 kW for 0.2 s supplies 1,600 J, even if the consumer samples power only before and after the pulse. Commit the integrated contribution once over its spatial and temporal support. A moving source may require swept support rather than one endpoint. A valve's opening and closing can affect flow even between consumer steps; preserve ordered transitions and relevant duration.

Proposed message envelopes:

```text
Observation: provider, support, value/bound, time, revision, evidence
Contribution: id, producer, target, unit, integrated amount, support, interval, order
Event: id, type, logical time, ordering key, payload, dependencies
Reservation: id, source inventory, destination/path capacity, amount, expiry/release policy
Transfer: operation id, reservation(s), authoritative debit/credit, time, result
Constraint: scope, owner, validity, permitted bounds or conditions
```

Batch or aggregate messages only if needed timing, distribution, ordering and quantity survive. Consumers acknowledge committed effects; retries or load recovery must not duplicate them. Retain contributions until acknowledged or safely compacted according to consumer obligations. Exactly-once effect is the logical invariant, not a requirement that physical messaging never retries. Use scoped write access; producers submit heat, moisture or resource contributions rather than overwriting another owner's fields.

## 4. Coherent publication and typed topology

Select snapshots with compatible transform, geometry, boundary, topology, channel and inventory revisions. A reader may retain a coherent previous revision if its requirements allow stale data. Otherwise return a qualified result or defer. Providers can use immutable snapshots, versioned buffers, locks or other candidates; no one technique is finalized. Do not require a global barrier for every unrelated update.

Connectivity is typed: adjacency, structural attachment, hydraulic flow, atmospheric exchange, thermal contact, optical transmission, acoustic transmission, electrical circuit, logistical routing, navigation and computational dependency are different relations. A sealed glass door blocks walking and bulk air, passes visible light, and transfers heat and attenuated sound. A paint change may affect optical transmission without modifying hydraulic or atmospheric connectivity. Edits invalidate only relevant derived relationships, with old data marked stale or unavailable until valid. Graphs may be shared, derived or evaluated on demand; the public semantics must remain separate.

### Publishing descriptions

Where a consumer can reconstruct the required result, consider publishing a transform with stable local geometry, a motion function, a transport batch, a reservoir inventory with its surface rule or an analytical gradient. Identify the source revision, frame, time interval, dependencies and reconstruction error. An incremental update needs a compatible base. If it is missing, recover a coherent snapshot or qualify the gap. Reconstructing a view cannot deliver cargo or commit a landing.

GPU presentation and computation are optional. Keep profiles such as the standalone foundation usable without a GPU. Any authoritative GPU path must meet the same applicable consistency, persistence, reproducibility and verification obligations, including recovery of pending effects. Compare [publication through consumption](Verification_and_Benchmarking.md#supplemental-workloads) before choosing the execution device.

### Implemented change notifications

The [spatial journal](../engine/README.md#change-journal) distinguishes geometry, appearance, temperature, permeability, pose, representation, availability and derived updates. An invalidation names the previous and next revision, origin, domain and affected support. Consumers declare their relevant channels and test either local or world bounds. Losing history requires refreshing the observation. A cached clear path must respond to a new blocker even if its previous result contained no object IDs.

In the [ridge trial](../games/clearing/README.md#edit-the-screen), a local edit can change the flow of the entire connected set. The host publishes new opening bands with the matching obstacle snapshot, keeps the existing inventories and resolves pressure for the connected rooms. A paint change leaves those physical inputs intact. Derived GPU publication has a separate consumption cursor. The prototype uses a single synchronous writer and supports no durable replay.

## 5. Coordinated world transaction

A structural edit may affect several authoritative owners. The following immediate invariants differ from physical effects that evolve after commit:

| Must be coherent at structural commit | Can advance after commit under its own time contract |
|---|---|
| Applicable geometry and open/closed boundary state | Hydraulic flooding and gas equalization |
| Required typed topology and ownership/identity mappings | Heat exchange, sound/light propagation |
| Displaced/retained/transferred resource accounting and valid capacity or explicitly pending resolution | Sloshing, buoyancy updates as quantities move |
| Host collision revision or an explicit barrier preventing inconsistent gameplay access | Derived indexes, rendered meshes and nonessential caches |
| Required reservations, contribution/event positions and revision dependencies | Optional refinement and maintenance |

Proposed state machine (implementation mechanism open):

```text
PROPOSED -> PREPARED -> VALIDATED -> COMMITTED -> PUBLISHED
    |           |          |
    +-----------+----------+-> ABORTED or DEFERRED (old state retained)
```

1. Identify required authorities, dependencies and expected revisions.
2. Stage geometry/topology/ownership changes and reserve any displaced or received capacity; prepare a valid receiving representation.
3. Validate that immediate invariants hold together. Revalidate if revisions changed while preparing.
4. Commit coherent state, including inventory debits/credits, reservations and durable operation identity. Publish a compatible revision set.
5. Invalidate derived views, schedule subsequent physical consequences and retire old revisions when safe.

An aborted operation releases or explicitly retains reservations per policy. An unsupported atomic host edit must be rejected/deferred or use a coordinated handoff/access barrier. Do not claim global atomicity over arbitrary external physics APIs. A breach can commit the opening and inventory obligations before flooding reaches equilibrium; later flux is physical advancement, not part of the structural commit. A capacity decrease must retain displaced contents in a valid destination or accounted pending representation, rather than commit impossible over-capacity state.

Persistence must recover the previous coherent state or fully committed new state, never a mixture. Include durable transaction and event positions, pending buffers, identifiers, schemas and applicable revisions. Test interruptions at every chosen commit boundary. Old readers must remain coherent through rebuild and retirement.

### Material checkpoint boundary

The [material transaction](../engine/README.md#localized-transaction-preparation) borrows unchanged owners under exclusive access while preparing replacements. The affected set includes root journal changes and all dependencies of modified placements. Every participant receives the common frame snapshot at commit. Borrowed views require caller synchronization. A retained copy remains on the prior revision. [Allocation fault tests](../tests/README.md#localized-material-transactions) cover this in-memory boundary.

The [thermal checkpoint](../engine/README.md#material-checkpoints) captures a completed assembly operation and the lab's pending forcing together. All owners share one placement revision. Their fields can have distinct revisions. Publication replaces one slot after preparation. Recovery ignores pending files, validates participants and reconstructs derived views before further use. The [process interruption checks](../tests/README.md#checkpoint-recovery) exercise a bounded subset of F-12. General in-flight transactions still need durable operation identities and recovery rules.

## 6. Process advancement and coupling

Separate geometry rebuild, connectivity, driving solution, transport, thermal exchange, transformation, publication, observation preparation and presentation activity. A reservoir receiving and releasing 100 L/s can retain constant level while contaminants and energy move. Reuse the stable pressure solution if valid, but still advance its contents. A resting isolated tank with no sources, exchanges or due events can potentially sleep.

| Mode | Suitable case | Wake / invalidation |
|---|---|---|
| Dormant | No relevant process changes | New input, edit, boundary/source change, due event. |
| Analytical | Constant-speed transport or simple relaxation with stable coefficients | Changed drive, blocked receiver, boundary or validity expiry. |
| Event-driven | Scheduled item arrivals, recipe completion, valve transitions | Event due or cancellation/revision. |
| Periodic | Slow environment processes or regular local integration | Tick due; adjust only by authorized policy. |
| Adaptive | Fronts, gradients, varying timescale | Error, activity or fidelity criteria. |
| Coupled | Gas pressure/volume, thermal phase change, fire/oxygen feedback | Participating dependencies and solver contract. |

A constant-speed item can use `x(t)=x0+v*(t-t0)` over the interval of validity. On congestion or changed speed, resolve current position and rebuild arrival schedules without changing order or duplicating items. For strongly coupled states, lagged sampling may be insufficient; use bounded substeps, coupling iterations or a specialized combined solver for the selected participants. The scheduler chooses valid execution, not one universal numerical method.

### Conditional analytical advancement

When a model is sufficient, a process can retain initial state and timestamp, evolution rule, valid interval, spatial or swept support, dependency revisions, error limits, scheduled transitions and wake or recalculation rules. Candidates include ballistic fragments, deposition, cooling, filling, battery discharge, sound arrival and industrial deliveries. Evaluating a permitted prediction is passive. Only authorized advancement can commit effects.

Consider a falling fragment with a predicted landing. A new platform can intersect its path even though the original destination never changed.

1. Track relevant changes across the swept support and interval, including geometry, moving contacts, gravity, airflow and boundaries. Local revisions, change notifications or scheduled checks may suffice.
2. On a relevant change, account for evolution up to the change under the prior valid conditions. Resolve simultaneous events by the declared order. Invalidate the obsolete arrival and recompute from the valid state, refine locally or switch to stepping. Missing history requires a declared bound, deferral or explicit failure.
3. Before settlement, verify the applicable dependencies and receiver, then commit once under §§3–5. Preserve pending ownership across unloading and retries. An expired prediction cannot establish a deposit.

Prefer scoped invalidation where correct. Continuous interaction or uncertainty may make direct stepping cheaper or necessary. Compare both under changing conditions before adopting global dependency tracking or per-frame validation.

The [deferred air experiment](../engine/README.md#deferred-atmospheric-evolution) publishes a regional age and immutable change description. A reader can reconstruct the committed value without requesting another tick. Settlement may rewrite the stored base at that same age even if a subsequent proposal fails. Only the accepted proposal can change physical time or issue export receipts. This experiment covers a single writer and retained copies.

## 7. Selective advancement and budget hierarchy

[Local pressure scheduling](../engine/README.md#local-pressure-scheduling) separates a page's pressure work from transport and receipt of flux. An approximate 16-tick cadence for faint disturbances is a caller-selected experiment. Replaying requires the same policy per tick. The key and saved time recover each phase. Passive samples have no scheduling effect.

The scheduler receives declared dependencies, due commitments, process activity and relevance hints. A distant dam supplying an occupied town remains relevant; nearby inert rock may sleep. Use explicit network/dependency relationships, direction, estimated time to impact, potential consequence and ownership. Avoid an unbounded global causality graph until measured benefits justify it.

A phenomenon can have different physical, source, potential influence, actual affected, dependency, observation, active and persistence extents. A moving fire sword's source follows the player; heat, smoke and ignition already emitted remain where their owning processes place them. Invalidate affected support, not every domain touched by a large conservative bounding box unless necessary.

Required preparation preserves incoming information before commit. Predictive preparation is optional, cancellable and budgeted. If memory is exhausted, preserve accounted pending state or defer/reject according to the applicable contract. Follow master §22.4: immediate integrity and hard invariants precede authorized quality targets, performance and optional work. Optional diagnostic costs must not silently alter authoritative advancement.

### Retaining a supported group

[W5d feedback](../benchmarks/results/Waterwheel.md) solves gate travel, transferred mass, wheel torque and work for one accepted interval. Each correction starts from the same pre-step state. Failure to converge triggers subdivision or rejection without partial publication. Accounting cancels internal rack work and deducts net shaft work from gross head release. [W5e](../benchmarks/results/Wheel_Channel.md) stages discharge, reservations, arrivals and motion together. Each slot acts once at its due interval. A closed gate with pending deliveries remains active. Save in arrival order and reject a tank exchange while any reservation remains.

[W5b](../benchmarks/results/Winch.md) binds the winch, gate and water to one accepted interval. Use the same signed rack displacement to book shaft output and gate input. Resolve stops and direction changes before aggregating work. A held mechanism can skip the coupled step only while transfer also vanishes. Restore the drive and both energy accounts together.

[W5a sluice](../benchmarks/results/Sluice.md) accepts blade movement, counterweight movement, guide and stop reactions and both water stores together. An edit to the moving mass supplies or removes energy at the current speed and height. Reject a pin inside the blade's occupied travel. A resting gate with continuing transfer remains active because decreasing pressure can release it.

[M2c and W3](../benchmarks/results/Water_Line.md#moving-ends) share an accepted interval in Lever Lab. Freeze the port elevations for one displacement, apply the resulting masses at the current pose, advance the hinge, then update elevations. Publish both or neither. A motionless beam against a stop can still have changing inventory. Skip the joint solve only after checking both owners. A pressure change can reverse the exit face immediately while the water retains its physical order.

[M2b](../engine/README.md#disc-traction) can retain balanced support with a nonzero axle force and applied couple. Check both translation and spin. Catch up at the instant of a drive or surface change. [W2](../engine/README.md#finite-spill) can skip ground transfer only when the relevant edges are quiet. A closed valve still leaves released water in transit. Reopen the work list on arrivals and terrain changes. Restore rechecks wet tiles without applying any transfer at read time.

[M2a](../engine/README.md#translating-blocks) retains the reactions of an independent, motionless contact group. Intervene at accepted time. Catch up an unchanged group before applying any change of support, force, properties or wind. An edit invalidates that whole group. A caller supplying only changed owners needs to prove there are no missed dependencies. [The workload](../benchmarks/results/README.md#block-motion-and-rest) knows its isolated owners in advance. A passive read cannot wake or advance a group. Stable water levels with balanced flow would need a separate transfer account.

[M3b and early M3s](../benchmarks/results/Impact.md) stage a synchronized packet for each swept impact or support step. All participating bodies advance to the same accepted time. A rejected contact or incomplete solve publishes no body changes. A contact island binds normal reactions for that solve only. It creates no structural bond. Fixed planes supply external reactions without connecting otherwise independent bodies. BallRest can reuse an unchanged stationary packet after checking membership, motion, support geometry, mass inputs, gravity and duration. Restoring only the physical records must give the same subsequent state.

[Shared spatial discovery](Physics_and_Spatial_Services.md) keeps candidate selection with the spatial services. The support adapter checks fixed geometry before reusing a resting solution. The standalone plane and pair trials remain independent numerical controls. In a world, validate changed supports against the owning snapshot and journal, account for incoming motion and external loads, then propagate wake through contacts and constraints. An island is a set of coupled equations for an interval. Its membership grants no ownership over material, pose or identity.

[M3s local support](Physics_and_Spatial_Services.md#local-support) consumes all fixed edits since its accepted cursor from one snapshot producer. A changed interval, changed acceleration or expired history requests full qualification. Remove retired endpoints, seed affected and moving bodies and follow retained positive impulses. Recheck trial drift against sleeping candidates. A new possible contact expands the work at the same start time. Commit motion, refitted placements, reactions, retained dependencies, time and cursor only on success. A body stopping during this step must qualify its stationary reaction before reuse. Unloaded touching surfaces can later transmit load and still need the drift check. These receipts cover the bounded normal-contact solver only.

[M3c](Physics_and_Spatial_Services.md#finite-contact-evidence) qualifies loaded responses against the same fixed snapshot at every retry. A corrected drift can reach a new feature, even if the uncorrected free path was clear. A rejected step leaves the accepted clock, moving placements and receipts unchanged. The observed feature type and ID can be discarded and recomputed. [W6b](Environmental_and_Resource_Systems.md#8-fluids-irregular-reservoirs-and-occupied-pathways) retains physical momentum even if no consumer samples it. The displayed flow is the last accepted interval's transfer. Restart restores both values, while visual current markers may start at a fresh phase.

[M3d](../benchmarks/results/Rolling.md) keeps a moving contact active even at zero slip. The tangential impulse applies at a shared witness and changes spin as well as translation. Solve all coupled rows against the same beginning state. Reject unconverged results before publishing. [W6c](../benchmarks/results/Buoyancy.md) derives draft and lift from the current assembly and liquid inventory. A pose change that displaces excess liquid must publish the pose, pool debit and spill receipt together. Checkpoints store the motion and inventories. Rebuild the displacement curve and all visual indicators on restore.

[M3e](../benchmarks/results/Moving_Material.md) accepts all changed poses at one material revision. At a cut each new centre receives its old rigid velocity and spin. Reject stale authority, unsupported motion, missing support coverage or a failed edit before changing any participant. Retained support requires unchanged loads and matching history. See [C1](../benchmarks/results/Activity.md) for a restricted control where the next possible edit is known.

[W6d](../benchmarks/results/Basin_Channel.md) treats the pool and reach as the two owners on a terminal face. Only the accepted signed batch changes their inventories. [W6e](../benchmarks/results/Drift_Log.md) stages the beam, opening and water together. It samples lift and drag on the previous accepted state. Preserve the distinction between a constricted aperture and a displacement or momentum transfer.

[C2](../benchmarks/results/Activation.md) accepts elapsed physical time for all members of a packet even when a sleeping member need not run. The last evaluation time and validity of continuing support are separate facts. Split intervals at interventions. Wake against both ends of a change and validate the current support before accepting the interval. Missing history forces requalification. Unavailable geometry or failed motion rejects the packet including the clock. Restore external commands and terrain at the same physical instant as ACT1.

[I1](../benchmarks/results/Geology.md) establishes terrain by a versioned recipe and sparse exceptions. A removal receipt also owns the intact transferred material. Publish the receipt, stock and changed support together. Derived pages, visual interpolation and visibility cannot establish or return material. On restart validate provenance, reconstruct the immutable parcels and discard cached observations.


### Regional appointments and publication experiments

[R10r](../engine/README.md#distributed-regional-renewal) explores eligible refresh times within an atmospheric calculation. Existing per-step guards and coordinated publication still apply. An early refresh can change a numerical trajectory, so the policy belongs to reproducible advancement state. Required work on loss of validity always takes precedence. Optional preparation must not alter the committed physical result.

The [scheduling research plan](research/README.md#scheduling-and-publication-research) records separate clocks, estimated-cost batches on one thread, dependency-safe worker preparation, versioned reader and writer buffers, independently timed channels and analytical advancement. Any future appointment must identify the owner, support, dependency revisions, legal time window and write set. Distinguish a permitted change in physical cadence from preparation that still publishes together. Define the exact time and inputs for settling a partially advanced interval. Keep retained revisions alive through publication, reuse and rollback. These experiments introduce no universal tick, ring size or threading requirement.

## 8. Reproducibility and random streams

| Guarantee | Meaning |
|---|---|
| Input repeatability | Recorded commands, events, timing and configuration can be replayed. |
| Structural determinism | Equivalent edits produce equivalent authoritative geometry, identity and ownership. |
| Transactional determinism | Competing requests follow a stable, specified arbitration rule when required. |
| Numerical repeatability | Computed values agree within declared tolerances on a specified configuration. |
| Bitwise determinism | Identical bits under specified platforms/builds/execution rules; opt in only when needed and proven. |
| Behavioural reproducibility | Supported gameplay outcomes agree within defined conditions and time horizons. |
| Statistical reproducibility | Distributions and long-term aggregate behaviour agree within specified statistical bounds. |

A contract identifies equivalence level, initial state, ordered commands, logical time, solver/platform version, authorized fidelity configuration, seed and tolerance/horizon. Use exact logical checks for identity, committed edits and no double spending. Numerical, behavioural or statistical reproducibility may be more appropriate for wind or cloud patterns; specify and test rather than assume. World-generated facts use stable keys such as seed, domain/region, phenomenon, generator version and logical event identity, not one shared sequential stream whose consumption depends on discovery or diagnostics. Persist established facts and define generator migration policy.

## 9. Integration lifecycle and failure reporting

A host adapter supplies stable identity, geometry/transform changes, gravity, time and external inputs; it consumes snapshots, changes and diagnostics. A notification of a committed edit is not a second edit. Declare who authoritatively applies an ice/damage geometry change, and which revisions require coordination. On missing dependency, stale snapshot, capacity conflict or budget failure, report the explicit status, affected support, held commitments and safe next action. Never make unavailable equivalent to absent.

First implementation: validate standalone numerical functions; build coherent read/write boundaries; implement one transactional transfer and one structural edit across two participating owners; exercise exact pulse accounting, ordered valve events, independent observation stress, deterministic reservation arbitration and save/replay failure injection. Add coupled stepping and optional predictive scheduling only where the chosen modules demand them. See [Verification](Verification_and_Benchmarking.md) and [Architecture Decisions](Architecture_Decisions.md).
