# Foundational Principles

**Companion specification:** revision 0.2 · aligned with master v0.3

**Status:** proposed design; not an implemented or validated specification.  
**Scope:** Stable objectives, obligation hierarchy, dependency boundaries and rules for changing the architecture.

**Authority:** [Spatial Engine master v0.3](Spatial_Engine_Design_v0.3.md) remains the overarching design reference. This document elaborates its applicable contracts; it does not supersede them. Any new implementation choices, example limits, interface shapes or algorithms here are proposals unless recorded through [Architecture Decisions](Architecture_Decisions.md).

**Master coverage:** [Master §1.2](Spatial_Engine_Design_v0.3.md#12-requirements-by-scope), [Master §1.3](Spatial_Engine_Design_v0.3.md#13-non-goals), [Master §1.4](Spatial_Engine_Design_v0.3.md#14-foundational-design-principles), [Master §2.1](Spatial_Engine_Design_v0.3.md#21-logical-layers-and-dependency-direction), [Master §2.2](Spatial_Engine_Design_v0.3.md#22-capability-profiles), [Master §2.4](Spatial_Engine_Design_v0.3.md#24-standalone-numerical-libraries), [Master §4.5](Spatial_Engine_Design_v0.3.md#45-observation-independence), [Master §7.1](Spatial_Engine_Design_v0.3.md#71-minimum-sufficient-representation), [Master §22.4](Spatial_Engine_Design_v0.3.md#224-contract-precedence-and-budget-failure).

## 1. Purpose and non-goals

Spatial Engine is a general-purpose spatial information and simulation infrastructure for persistent, interactive worlds. Environmental simulation is a major use case, not a dependency of the spatial library. The aim is believable, game-relevant consequences with measurable computational economy, not globally exact physics. A designer can introduce natural, industrial, biological or fictional causes without rewriting the environment for each cause.

The engine is not intended to replace a host renderer, audio mixer, rigid-body engine or complete game. Addressability at submillimetre scale is not a requirement to allocate or solve at that scale everywhere. No assumption of universal storage, global grid alignment, full historical retention, deterministic cross-device floating-point physics or one universal solver is part of the architecture.

### Greenfield architecture

Own the spatial architecture and design its contracts from first principles. Existing technologies may implement a service where their costs, limitations and guarantees fit. A host's scene graph, asset format, physics model or grid layout must remain replaceable at the integration boundary. A custom runtime, renderer or destruction system for a reference game belongs on the host side of [master §21.1](Spatial_Engine_Design_v0.3.md#211-integration-boundary). Keep rendering, audio playback, host physics and gameplay independently adaptable. Other hosts should be able to use spatial services without adopting either game.

### Scale and geometry

Design for billions, trillions and larger logical populations from the outset. Aim for storage and work that follow information complexity, activity, interactions and required fidelity. A uniform mountain may need less work than a burning workshop. Keep bounded dense regions available when local detail warrants them. [Representation §3](Spatial_Information_and_Representation.md#3-independent-spatial-domains-and-property-layouts) gives the scale calculation and [verification §6](Verification_and_Benchmarking.md#6-benchmark-workload-design) separates the populations to measure.

Standardize what spatial information means and which guarantees a consumer can request. Allow providers to specialize how they store, traverse and edit it. A traditional mesh world, an editable voxel world and a combination of both must be viable under the same spatial contracts.

## 2. Foundational principles

These are the fifteen principles of master §1.4, retained here as the review checklist for all components. Their detailed operational meanings belong in the companion specifications, not in competing definitions.

1. Logical addressing and alignment are independent of physical storage.
2. Begin with the largest sufficient description; refine only where required. Select dimensionality, precision and update rate by the required service.
3. Independent domains may move, rotate, overlap and nest without global resampling.
4. Existence, authority, representation, resolution, residency, activity, observation and presentation are independent dimensions of world state.
5. Ownership is explicit; spatial overlap does not imply resource duplication, permission or connectivity.
6. Queries establish only what available evidence supports; precision does not manufacture accuracy.
7. Adaptation preserves applicable inventory, observations, structure and bounded future behaviour; unrelated properties need not subdivide together.
8. Prepare sufficient representations before consequential information is lost.
9. Passive observation, inspection, presentation and recording do not change authoritative evolution. Fidelity changes are explicit and governed by behavioural contracts.
10. Advance only processes that require advancement, with analytical or event-driven methods where sufficient and causal obligations preserved.
11. Independent systems exchange observations, contributions, events, constraints and transactions through defined contracts. Immediate multi-owner changes commit coherently.
12. Resources remain accountable through transfers, transformations, authorized creation/removal and configured recovery; established facts survive unloading.
13. Shared infrastructure does not imply a universal mathematical solver or topology. Natural, industrial, biological and fictional causes use common interaction mechanisms.
14. Correctness obligations take precedence over speculative optimization; reproducibility is specified per service and application.
15. Optimize complete useful work under explicit guarantees, and select implementations through evidence rather than assumptions.

## 3. Apply the principles as engineering obligations

| Obligation | A component must establish | Primary elaboration |
|---|---|---|
| Spatial independence | Frames, support, transformations, ownership and meaningful identities survive motion and representation changes. | [Information and representation](Spatial_Information_and_Representation.md), [Addressing and queries](Spatial_Addressing_and_Query_Contracts.md) |
| Evidence and observation | Reads distinguish absence from uncertainty and do not implicitly advance or modify authoritative state. | [Addressing and queries](Spatial_Addressing_and_Query_Contracts.md), [Interaction contracts](Interaction_and_Simulation_Contracts.md) |
| Adaptation | Declare preserved services, tolerated losses, supported operations and a safe preparation path before committing a change. | [Information and representation](Spatial_Information_and_Representation.md) |
| Continuity | Enabled resource services account for quantities, transfers, ownership, transformations and explicitly authorized boundary operations. | [Environmental and resource systems](Environmental_and_Resource_Systems.md), [Industrial networks](Industrial_Transport_and_Networks.md) |
| Time and consistency | Specify logical time, contribution/transition semantics, compatible revisions and atomic immediate changes. | [Interaction contracts](Interaction_and_Simulation_Contracts.md) |
| Economy | Demonstrate total cost and correctness on representative workloads, not solely compression ratio or an isolated kernel. | [Verification](Verification_and_Benchmarking.md) |

A component may support fewer operations than another. Unsupported is a valid answer if it is explicit, and another provider may supply the missing service. It is not valid to advertise an exact operation and silently substitute a cheaper approximation.

## 4. Capability composition

| Capability | Spatial library | Construction | Environmental world | Industrial automation | Reference sandbox |
|---|:---:|:---:|:---:|:---:|:---:|
| Spatial domains, addresses and queries | R | R | R | R | R |
| Evidence, coherent reads, representation contracts | R | R | R | R | R |
| Adaptive representation support | R | R | R | R | R |
| Editable authoritative geometry | O | R | O | O | R |
| Typed boundaries and topology | O | O | R | R | R |
| Resource transactions and capacity | — | O | O | R | R |
| World ledger / conserved resource accounting | — | O | O | O | R |
| Environmental reserve and reconciliation capability | — | — | O | O | R |
| Integrated runtime or host-supplied advancement | — | O | R | R | R |
| Engine-provided scheduler | — | O | O | O | R |
| Atmosphere, thermal, weather, hydrology, ecology | — | O | O | O | R |
| Logistics, manufacturing and electrical networks | — | O | O | R | R |
| Light and acoustic simulation | — | O | O | O | R |
| Resource-based magic / fictional conduits | — | — | O | O | O |

R = required in that illustrative profile; O = optional; — = not needed. A host-supplied service may satisfy a capability where the master allows it. The full reference sandbox is the lifetime target, not the first build. For the environmental profile, the selected environmental capabilities are required, not necessarily every environmental module. In the reference sandbox, the reserve capability is required but automatic repair is configurable and disabled for raw numerical verification.

Dependency direction: standalone numerical routines have no mandatory world dependency; spatial providers do not require interaction services; optional interaction services depend only on selected foundation contracts; the runtime coordinates selected services; modules own domain-specific rules; the application supplies gameplay policy and presentation. Cyclic dependencies in physical behaviour are allowed; cyclic mandatory library dependencies are not a design objective. Use explicit coupling at the runtime boundary instead.

### Profile acceptance declaration (proposed template)

```yaml
profile: example-spatial-only
master_revision: '0.3'
required_capabilities: [domains, addressing, evidence_aware_queries, adaptive_representation]
selected_optional_capabilities: []
unsupported_operations: [] # enumerate before implementation
host_supplied_services: []
required_guarantees: [] # identify concrete contracts and test IDs
persistence_policy: to_be_defined
```

This is a documentation template, not a configuration-file schema or a claim that the profile exists. For each implementation, record which provider fulfills a required capability and how it is tested. Adding an optional module must not force unrelated systems to allocate or advance.

## 5. Contract precedence and resource exhaustion

Use the master §22.4 obligation ordering. In particular, a deadline, speculative refinement or rendering request cannot authorize an invalid committed world state. Distinguish hard obligations from selected quality targets; no optimization may silently relax a hard guarantee.

- When a valid cheaper representation exists, use it subject to the preservation contract.
- When a receiving region lacks adequate representation, retain the quantity and its required timing/identity in an accounted upstream or pending state, prepare it, or reject/defer the operation explicitly.
- When a mandatory invariant cannot be upheld, block the incompatible commit. When optional observations cannot be served, throttle, return a qualified result, or report unavailable.
- When a module cannot meet a deadline, report the missed service and apply only explicitly authorized degradation. Never change authoritative simulation because a debugger consumed its budget.

Example: an attempted wall removal opens a flooded room. If the new topology and displaced contents cannot yet be represented, the edit is not partially committed. This is independent of how quickly flooding is calculated after a successful edit.

## 6. Realistic consequences and fictional causes

The application defines rules such as magical creation, shrinking cargo, time acceleration and abstract recipes. The relevant enabled modules enforce those rules using the same channels, contributions, resource operations and constraints used by ordinary sources. A fictional rule is not a numerical correction; authorized creation or destruction is distinct from reconciliation. Light and sound are simulation observations where enabled, not authoritative merely because they are displayed or played.

## 7. Governance and definition of a successful change

Before promoting a design candidate, identify the capability scope; identify authoritative state and owners; enumerate relevant invariants and unsupported cases; demonstrate a minimal baseline and alternatives; record tests, accuracy and costs; document compatibility and migration obligations. A decision record may settle an implementation mechanism but must not silently weaken master requirements. If a master-level rule must change, revise the master deliberately, reconcile its companion documents and record the reason.

Keep measurements, experimental results and transient implementation status outside foundational requirements. An idea is not validated by being present in a design document. The [verification plan](Verification_and_Benchmarking.md) defines how evidence is collected and the [decision register](Architecture_Decisions.md) records what remains unresolved.
