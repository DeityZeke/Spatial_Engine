# Spatial Engine
## Adaptive Spatial Information, Simulation Engine & Emergent Game World

**Document:** Foundational architecture and game design specification  
**Version:** 0.3 — consolidated conceptual architecture / living specification  
**Date:** December 22, 2026  
**Status:** Proposed; no implementation, benchmarks or finalized technology selection are implied.  
**Revision focus:** Consolidated spatial, observation, topology, transaction and reproducibility contracts; profile-specific requirements and verification.

> **Realistic consequences, not necessarily realistic causes.**
>
> Represent only what must be represented. Begin with the largest sufficient description and refine only where necessary. Simulate at the cheapest fidelity that preserves meaningful information, interactions and consequences.

### How to read this document

This is a standalone specification for a general-purpose spatial information and simulation engine and a reference game world. **Requirements** describe intended capabilities and correctness obligations; **proposals** are candidate architectural or algorithmic choices requiring validation; **future gameplay** describes possible uses rather than mandatory initial features. The reference game is a sandbox concept, not a finalized title, setting or progression design. Implementation language, host engine, storage backends and solver selections remain open. The specification can be implemented incrementally and does not require any other project or implementation.

### Specification scope

The spatial foundation is independently useful without simulation. Optional interaction services and modules extend it into a reactive, persistent world with environmental, industrial, biological and fictional systems. The architecture defines explicit contracts for discovery, evidence, authority, adaptive representation, time, resource continuity and selective computation. All performance figures, numerical tolerances and algorithm selections are examples or proposals unless explicitly designated as requirements. Requirements apply when the corresponding capability is enabled; [§2.2](#22-capability-profiles) defines the configuration scope. The numbered chapters are the canonical locations for contracts; subsystem chapters reference those contracts and add only phenomenon-specific semantics. The document is a conceptual design, not a finished ABI or proof of performance.

## Contents

1. [Vision and scope](#1-vision-and-scope)
2. [System architecture](#2-system-architecture)
3. [Spatial domains and reference frames](#3-spatial-domains-and-reference-frames)
4. [Information authority, evidence and logical world state](#4-information-authority-evidence-and-logical-world-state)
5. [Adaptive spatial storage and field model](#5-adaptive-spatial-storage-and-field-model)
6. [Spatial addressing, discovery, traversal and aggregation](#6-spatial-addressing-discovery-traversal-and-aggregation)
7. [Representation contracts, composition and lifecycle](#7-representation-contracts-composition-and-lifecycle)
8. [Geometry, boundaries and topology](#8-geometry-boundaries-and-topology)
9. [Resources, materials and containers](#9-resources-materials-and-containers)
10. [Conservation, environmental reserves and recovery](#10-conservation-environmental-reserves-and-recovery)
11. [Transport, networks and transformations](#11-transport-networks-and-transformations)
12. [Time, publication and inter-module interaction](#12-time-publication-and-inter-module-interaction)
13. [Simulation runtime and modularity](#13-simulation-runtime-and-modularity)
14. [Process activity, causal scheduling and selective advancement](#14-process-activity-causal-scheduling-and-selective-advancement)
15. [Environmental and gameplay modules](#15-environmental-and-gameplay-modules)
16. [Fluids, reservoirs, pipes and mixed-phase spaces](#16-fluids-reservoirs-pipes-and-mixed-phase-spaces)
17. [Industrial infrastructure](#17-industrial-infrastructure)
18. [Light and spatial acoustics](#18-light-and-spatial-acoustics)
19. [Influences, items and magic](#19-influences-items-and-magic)
20. [The reference game world](#20-the-reference-game-world)
21. [Host integration and developer API](#21-host-integration-and-developer-api)
22. [Precision, correctness and complete workload economics](#22-precision-correctness-and-complete-workload-economics)
23. [Performance, persistence and diagnostics](#23-performance-persistence-and-diagnostics)
24. [Development roadmap and verification](#24-development-roadmap-and-verification)
25. [Open decisions and risks](#25-open-decisions-and-risks)
26. [Glossary and design references](#26-glossary-and-design-references)

### Contract navigation

When a subsystem needs a shared rule, use the canonical section below rather than treating its example behaviour as a separate contract.

| Topic | Canonical section |
|---|---|
| Capability dependencies and standalone routines | [§2.2](#22-capability-profiles), [§2.4](#24-standalone-numerical-libraries) |
| Address ownership, arithmetic and frame conversion | [§3.6](#36-mathematical-addressing-and-coordinate-conversion-contract) |
| Evidence, authority, unavailable data | [§4.1](#41-information-model), [§4.2](#42-evidence-aware-results) |
| Passive observation and authorized fidelity changes | [§4.5](#45-observation-independence) |
| Axis/property independence and accuracy | [§5.1](#51-resolution-hierarchy), [§5.3](#53-channel-independence-and-storage-states), [§5.5](#55-independent-resolution-and-accuracy-dimensions) |
| Discovery and traversal | [§6](#6-spatial-addressing-discovery-traversal-and-aggregation) |
| Preservation, required refinement and lifecycle | [§7](#7-representation-contracts-composition-and-lifecycle) |
| Typed connectivity and boundaries | [§8.2](#82-typed-topological-relationships), [§8.3](#83-phenomenon-specific-boundaries) |
| Reserve safeguards and audit requirements | [§10.2](#102-resource-lifecycle-and-reserve-policy), [§10.5](#105-availability-aware-reconciliation-and-correction-durability) |
| Transfers, reservations and transformations | [§11](#11-transport-networks-and-transformations) |
| Time, contributions, coherent multi-owner commits and reproducibility | [§12](#12-time-publication-and-inter-module-interaction) |
| Activity and causal scheduling | [§14](#14-process-activity-causal-scheduling-and-selective-advancement) |
| Error budgets, priority conflicts and scaling | [§22](#22-precision-correctness-and-complete-workload-economics) |
| Persistence and crash recovery | [§12.4](#124-coordinated-changes-across-authoritative-owners), [§23.3](#233-streaming-and-persistence) |
| Roadmap and verification | [§24](#24-development-roadmap-and-verification) |

---

## 1. Vision and scope

Spatial Engine is proposed as general-purpose, engine-agnostic middleware for maintaining and simulating spatially associated world state. It combines the responsibilities of a spatial database, a topology service, a resource and transport system, and a budget-aware simulation runtime. Environmental simulation is its primary demonstration, not its architectural limit.

The objective is a persistent, reactive game world in which outcomes look and behave plausibly without the cost of globally simulating exact physics. A fire heats a room; smoke accumulates or escapes; rainfall fills barrels; reservoirs equalize through pipes; trees shelter crops from wind; a diverted river changes downstream growing conditions; a fire spell can ignite surrounding grass. These behaviours are consequences of shared data and interactions rather than bespoke scripts for every combination.

### 1.1 Target host games

| Game architecture | Intended support |
|---|---|
| Block voxel worlds (Minecraft-like) | Block occupancy, materials, large editable terrain, chunk-aligned fields where useful. |
| Destructible microvoxel worlds (Teardown-like) | Sparse submillimetre-addressable geometry, changes to boundaries, independent moving bodies. |
| Constructed grids (Space Engineers-like) | Independently transformed ships, vehicles, machinery, grids, tanks, pressure and industrial networks. |
| Conventional terrain and meshes (Valheim / Breath of the Wild-like) | Collider, mesh and heightfield adapters, volumes and surface fields without requiring voxel terrain. |
| Factory and logistics games (Satisfactory-like) | Conveyors, pipes, storage, splitters, mergers, manufacturing and power networks. |
| Other genres | AI influence maps, sound propagation, magic, navigation, sensors and custom spatial systems. |

These games illustrate target experiences only; they are not dependencies or compatibility claims.

### 1.2 Requirements by scope

**Universal spatial foundation requirements** (for a host using the spatial foundation):

- Spatial addressing and queries over arbitrary, non-uniform, overlapping and nested volumes, including independent moving and rotated frames; power-of-two grid scales down to at least 2^-10 m (0.9765625 mm).
- Independent property representations, adaptive compaction and refinement; aggregate inventories, paths, surfaces, volumes, analytical and procedural descriptions as applicable to a provider's declared capabilities.
- Discovery, filtering, directed and regional queries, traversal and aggregation with explicit authority, evidence, completeness, precision and temporal validity.
- Preserve established facts, ownership, structural identity and applicable behavioural guarantees independently of representation, residency, activity and passive observation.
- Explicit conversion, publication and representation contracts; passive queries must not change authoritative evolution.

**Conditional requirements for enabled services:** modular simulation, independent time steps, transactions and coordinated edits, typed topology, capacities and occupancy, transport, transformations, material and substance registries, resource continuity, and configurable reconciliation. Each enabled service must uphold its declared invariants; a spatial-only user does not initialize these services. See [§2.2](#22-capability-profiles) for profiles and [§22.4](#224-contract-precedence-and-budget-failure) for precedence when obligations conflict.

**Reference-world requirements:** a persistent reactive environment with independently selectable systems for air, pressure, heat, moisture, precipitation, surface water, materials, fire, smoke, ecology, light and sound; custom reservoirs and physically occupied pipes; industrial items, power and manufacturing networks; moving constructs; global water/resource accounting, atmospheric recycling, full-reserve bleed-off and empty-reserve deficit repair. The game may enable fictional resource rules, shrinking transport or environmental magic without embedding them in the core. Module scope, gameplay scenarios and initial implementation order are specified in §§15–20 and 24, respectively.

### 1.3 Non-goals

The initial engine is not a renderer, audio mixer, rigid-body physics engine, full scientific CFD solver, general chemistry simulator, or complete game. It does not promise to simulate every millimetre-sized cell continuously or support all optional modules at maximum fidelity simultaneously. It does not impose realism where the host game chooses fictional rules. The aim is believable and controllable outcomes, not engineering-grade predictions.

### 1.4 Foundational design principles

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

The overarching engineering question: given the world state, ongoing processes and permitted interactions, what is the least expensive representation and computation that can still deliver the required service?

## 2. System architecture

### 2.1 Logical layers and dependency direction

Spatial Engine is a family of independently selectable capabilities. The bottom layer is usable as a spatial information/query library on its own. Higher layers add shared interaction services, execution, simulation and game-specific rules. These are dependency boundaries, not a requirement for five binaries or one mandatory manager per service.

```mermaid
flowchart TD
    H[Host game and application: entities, physics, rendering, audio, rules]
    M[Optional simulation modules: environment, industry, propagation, custom]
    R[Simulation runtime: clocks, scheduling, coupling, activation, budgets]
    C[Optional interaction services: fields, topology, resources, transport, transformations, ledger]
    F[Spatial foundation: domains, addressing, providers, discovery, traversal, authority, adaptation]
    S[Storage backends: aggregates, paths, surfaces, volumes, graphs, functions]
    N[Standalone numerical routines: explicit inputs and outputs]
    H --> N
    M --> N
    H --> M
    H --> C
    H --> F
    M --> R
    M --> C
    R --> C
    C --> F
    R --> F
    F --> S
```

Arrows indicate logical dependencies, not ownership of all data or direction of resource flow. Hosts can invoke the foundation directly. The runtime need not depend on unused interaction services. Modules declare their required and optional dependencies; compile, load and allocate only what the selected configuration needs.

| Layer | Responsibilities |
|---|---|
| 1. Spatial foundation | Independent domains and transforms; addressing; geometry and composition; discovery, traversal, filters and aggregation; provider contracts; authority and evidence; adaptive representation; versioned publication and representation lifecycle. |
| 2. Shared interaction services | Typed channels and derived observations; topology, boundaries and portals; resources/containers; transport paths and networks; transactions, conservation and reserves; transformations; influences, contributions and events. |
| 3. Simulation runtime | Optional scheduling, clock and synchronization contracts; dependency management; coupling; process activity, selective advancement, budgeting and persistence coordination. |
| 4. Optional simulation capabilities | Atmosphere, thermal, hydrology, combustion, ecology, weather, logistics, electrical, manufacturing, light, acoustics and custom systems. |
| 5. Application and gameplay | Host integrations, rules, entities, procedural generation, survival, construction, industry, exploration and fictional mechanics. |

The core remains phenomenon-neutral. It need not know about fire, windmills, weather or spells. Common infrastructure exposes channels, spatial support, capacity, connectivity, transactions and provider contracts; modules implement the laws and approximations; the host defines which mechanics exist and how they are presented.

### 2.2 Capability profiles

A requirement on the product's overall design is not necessarily a dependency of every configuration. The following profiles are examples of selectable capabilities, not mandatory product editions. R = required capability in that profile (engine- or host-provided where supported); O = optional; — = not needed. An enabled service obeys its contracts regardless of profile.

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

The environmental profile requires at least the environmental capabilities chosen by the host, not every listed environmental module. The full reference-world design targets the indicated services over its development lifetime; an early prototype uses a much smaller subset. Global repair policy can be disabled for verification or configured at deployment even when the reference game's normal mode requires a reserve and repair capability. A scheduler is not required if the host advances the selected modules through their contracts. Independently reusable numerical calculations may operate without even the spatial foundation (see [§2.4](#24-standalone-numerical-libraries)).

### 2.3 Service and representation independence

Use a common API rather than forcing every system to share a single storage structure or solver. A lake can be a stored water mass plus a capacity curve, a smoke plume a sparse scalar field, a conveyor a path of items, and light a collection of sources and cached probes. They remain discoverable through space-aware interfaces without allocating identical voxels. Authoritative state has one designated owner per fact/resource and scope. Derived representations, visual particles, indexes and cached samples do not independently own the same resources. Modules publish contributions or transactions rather than arbitrarily overwriting each other's state.

The implementation should start with simple, credible backends and small vertical slices. The full architecture describes extension points and correctness obligations; it does not mandate that speculative optimizations, every representation form or all modules be implemented before the first useful build.

### 2.4 Standalone numerical libraries

Where practical, separate mathematical kernels and constitutive models from their integration adapters. A caller should be able to calculate heat exchange, hydrostatic pressure, hydraulic flow, gas pressure, capacity-curve inversion, material-property evaluation or routing with explicit inputs and outputs, without constructing a spatial domain, registering channels, allocating a ledger or initializing a scheduler. An integrated module resolves world data, invokes the numerical routines and submits authoritative changes under §§11–13; the routines themselves should not depend on global singletons, renderer state or hidden world clocks.

Pure or explicitly stateful numerical interfaces make controlled verification, benchmarking and alternative solvers easier. Some numerical algorithms require a mesh, local array, graph or boundary conditions, but those data can be passed directly rather than obtained through a mandatory global world. Standalone usage does not implicitly conserve world resources: its caller is responsible for integrating the result. This is a packaging and dependency design objective, not a demand that all numerical functions be stateless or that every algorithm become a separate library.

## 3. Spatial domains and reference frames

### 3.1 Independent coordinate spaces

A **Spatial Domain** is a local spatial reference frame with independently managed data. It may be fixed, moving, rotated, nested or disconnected from other domains. The world is itself a domain, not a privileged grid to which every object must snap.

```text
World domain
├── Terrain and regional atmosphere
├── Stationary factory domain
│   ├── Reservoir domain
│   └── Industrial networks
└── Aircraft domain (moving and rotating)
    ├── Cabin air / interior geometry
    ├── Fuel tank domain
    ├── Electrical and plumbing networks
    └── Cargo hold
        └── Barrel domain (independently oriented)
```

A domain may own channels, geometry, topology, resources and local simulation settings, but should allocate them lazily. A simple source or object does not need an entire private grid. Domain identity is stable across motion and serialization.

### 3.2 Transforms and precision

Proposed baseline: rigid transforms with translation and orientation, represented in explicitly declared units. A domain-local point is transformed through its parent chain to a common world frame. A world query first identifies candidate domains using spatial bounds and then evaluates the query in each candidate's local coordinates. Vectors and normals must be transformed appropriately, not treated as positions. Velocity conversion also accounts for domain translation and rotation when relative flow matters.

Use high-precision world positions (e.g. double precision or integer region coordinates plus local offsets) and compact local numeric representations. At 1 mm scale, large world-coordinate floats alone are insufficient. Moving a ship updates its transform and broad-phase bounds rather than resampling unchanged local data. Mathematical addressing, conversion guarantees and scale handling are defined in §3.6.

### 3.3 Overlap, ownership and boundary exchange

Independent bounds may overlap without implying multiple physical occupants at a point. A barrel's water displaces the cabin air; the cabin's atmosphere replaces the outside atmosphere within its enclosed free space. The world may store background values even where they are masked by another domain.

Each channel declares its overlap rules: exclusive ownership, precedence, blending, addition, maximum, or multi-result query. Temperature is medium-specific; light contributions may sum; fluid mass must not double count. Return domain and medium identity with samples where ambiguity matters.

Cross-domain exchange uses explicit interfaces: ports, contact surfaces, apertures, exposure regions and shared boundaries. The engine must account for relative motion, collision/contact updates, spatial ownership changes and finite transfer capacity. A leak from a moving car transfers water into the stationary world; spilled water no longer travels with the car. Docking a ship can connect networks without merging its coordinate frame. Breaking a structure can create new domains and partition geometry and resources conservatively.

### 3.4 Gravity and motion

Local grid Y is not necessarily up. Settled liquid follows gravitational potential; in a moving body, approximate effective gravity includes frame acceleration. Rotating or accelerating containers may require slosh or spill models; zero gravity requires another representation. Gravity can be supplied by the host or a custom field (including artificial gravity). Cached elevation-capacity curves must be invalidated or replaced when orientation or gravity changes materially.

### 3.5 Domain queries and ownership across changing transforms

Domain broad-phase bounds are conservative acceleration descriptions, not proof of occupancy. Resolve candidates in their local frames, using compatible transform and geometry revisions. Parent/child transforms do not imply shared resource ownership or identical clocks, and independent domains can overlap without being nested in the transform hierarchy. Use explicit links for cross-domain transport, contact and observation. Inactive or unavailable domains remain represented by the applicable bounds, persisted facts and inventories; never assume an unavailable domain is empty. Domain splitting/merging must preserve identities or explicitly remap them. Coordinated publication with ownership and topology changes follows §12.4.

### 3.6 Mathematical addressing and coordinate conversion contract

The public spatial model distinguishes a **point** (a position in a named frame with declared units), a **cell address** (domain, integer index per axis, resolution/extent and provider where needed), a **region** (a shape with spatial support), and a **boundary** (possibly zero-volume geometry). A cell ID identifies a bounded region, not the exact point at its center. An address identifies a logical location even when no explicit record has been allocated. A stable object ID is separate from its current spatial address.

For the baseline dyadic aligned grid with local origin `o`, index vector `i` and positive per-axis cell sizes `s`, cell support is the Cartesian product of the half-open intervals

```
C(i,s) = product over axes a of [o[a] + i[a]*s[a], o[a] + (i[a]+1)*s[a])
index[a] = floor((point[a] - o[a]) / s[a])
center[a] = o[a] + (i[a] + 1/2)*s[a]
```

The lower face belongs to the cell; the upper face belongs to its positive neighbor. At origin zero and size 1 m, -1 m belongs to cell -1, a point immediately below zero belongs to cell -1, zero belongs to cell 0, and 1 m belongs to cell 1. Use mathematical floor, not truncation toward zero or implementation-dependent signed shifts. Apply the same rule in point lookup, grid insertion, compaction, traversal, region membership and coordinate conversion. At finite domain boundaries an out-of-domain point reports outside scope rather than wrapping or clamping unless the domain explicitly defines such behaviour.

For same-origin aligned dyadic subdivisions, coarsening axis `a` by `k >= 0` levels maps `i[a]` to `floor(i[a] / 2^k)`. Refining one axis by one level yields child indices `2*i[a]` and `2*i[a]+1`; use a Cartesian product for all refined axes. The parent is unique only for a specified coarsening direction/scale. Rectangular, arbitrary-shaped and non-grid providers may expose different internal address models, but must map their support into the shared frame and declare their ownership and intersection semantics. Independent axis scales are specified in §5.1.

Cell ownership differs from geometric contact: neighboring half-open cells can touch without sharing positive occupied volume. A ray starting on a face and moving toward the negative side enters the negative cell immediately after its start. The origin's point ownership remains as above. Ray/sweep contracts must declare whether zero-distance contacts, face/edge tangencies, inside-start hits and simultaneous axis crossings count, and resolve equal-distance hits by a documented stable rule when a unique answer is required. For region queries, distinguish positive-measure overlap, any contact and full containment; partial intersections use actual clipped support or a labeled conservative bound. Do not infer exact volume or material traversal length from boundary-only contact or broad-phase bounds.

**Conversions:** every cross-frame or quantization operation states its units, source/destination frames and revisions, rounding rule and guarantee.

| Policy | Meaning |
|---|---|
| Exact | Return a lossless supported representation or report that conversion is not exact. |
| Nearest | Round to nearest representable value; specify tie handling and error bound. |
| Conservative outward | Produce a bound containing the true transformed support, suitable for candidate discovery. |
| Conservative inward | Include only verified interior support; may omit actual occupied portions. |
| Bounded approximation | Accept only within the declared spatial/directional error for the operation. |
| Rejected / unavailable | Report unsupported units, invalid transform, nonfinite values, overflow or an unachievable guarantee. |

Use checked index/extent arithmetic, including child multiplication and end-coordinate calculations. Define supported range, intermediate precision and overflow behaviour per provider; never silently wrap, alias, saturate or cast out-of-range coordinates. Candidate implementations include integer grid indices, fixed-point interchange, double precision world positions and hierarchical region/local offsets. A dyadic cell of 2^-10 m is exactly 0.9765625 mm; it is not exactly 1 mm. An integer interchange representation able to express both values may be useful, but no specific scale or type is selected. Cell-center representation may need an additional fractional bit or equivalent representation. Address precision need not equal minimum grid size.

Rigid transforms are the initial default. An optional independently scaled domain must explicitly declare its local-to-world length scale and units, and its supported transform semantics; arbitrary affine transforms are not a baseline requirement. An exact local integer coordinate does not generally transform to an exact world-grid coordinate after arbitrary rotation. Keep continuous transformed geometry or conservative bounds as appropriate rather than snapping a domain to the world lattice. Convert directions, normals, lengths, areas, volumes and relative velocities consistently; for uniform positive scale `s`, lengths scale by `s`, areas by `s^2`, volumes by `s^3`. A physical transform or change of size must not silently change mass, capacity or ownership; an actual resizing operation follows the applicable resource and coordinated-edit contracts. Non-uniform scaling or shear needs explicit support and validation. See [§6](#6-spatial-addressing-discovery-traversal-and-aggregation) for discovery and [§5.5](#55-independent-resolution-and-accuracy-dimensions) for the distinction between address precision and information accuracy.

## 4. Information authority, evidence and logical world state

### 4.1 Information model

The engine distinguishes a fact from the representation used to store, discover or communicate it. A wall may have authoritative construction geometry, an exact compacted occupancy description, an approximate airflow proxy, a conservative bounding box, a collision mesh and a distant rendering mesh. Their spatial extents may be similar; their guarantees are not interchangeable. Only the designated authority establishes the applicable fact. Indexes, caches and presentations can be discarded without deleting the fact or its resources.

Information metadata should use independent dimensions, not a single enum that mixes unrelated concepts:

| Dimension | Meaning and examples |
|---|---|
| Authority | Primary state, delegated authority or derived view; owner and scope. |
| Representation purpose | Primary storage, acceleration index, cached evaluation, presentation, analytical/procedural description. |
| Accuracy | Exact for a declared operation, conservative bound, bounded approximation, estimate. |
| Availability | Accessible, partially accessible, unavailable, uninitialized or unsupported. |
| Temporal validity | Snapshot time, revision, valid interval, historical or predicted status. |
| Coverage | Spatial support and subset for which a claim is established. |
| Provenance | Provider, input revisions, rules and dependencies needed to validate the claim. |

A procedural rule may be authoritative; an exact historical observation may be unavailable; a conservative cached bound may be valid for broad-phase rejection but not for an actual collision. A representation transition can change the storage provider without changing ownership. A delegated authority must have an explicit transfer of responsibility; overlapping providers cannot implicitly own the same quantity twice.

### 4.2 Evidence-aware results

A point with no allocated record is not necessarily empty. A request may establish presence, verified absence, an interval bound, partial coverage, or no answer. Keep the following outcomes distinct:

| Outcome | Meaning |
|---|---|
| Present / absent | Verified presence or absence within the requested scope and validity. |
| Unresolved | State has not been established at the requested detail or evidence is insufficient. |
| Unavailable | Applicable state exists or is expected but cannot currently be accessed. |
| Uninitialized | Provider exists but has not established the requested state. |
| Outside scope | Provider has no authority for the requested domain, medium or region. |
| Unsupported | Provider cannot implement the requested operation. |
| Partial | Some of the requested coverage or results are established; the remainder is identified. |
| Approximate / historical / predicted | Qualifiers on evidence, not synonyms for absence or access failure. |

Example: a ray crosses verified empty space from 0–10 m, an unloaded segment from 10–20 m, verified empty space from 20–30 m, and a verified wall at 30 m. The ray establishes an obstruction at 30 m and therefore the existence of an obstruction. It does not establish that this is the *first* obstruction. A first-hit query must either resolve the missing interval or return an incomplete result with the known hit and uncertainty. An any-hit query may terminate on that verified wall. An acoustic estimate may choose a conservative fallback; a projectile or authoritative edit may require a complete answer.

A consumer declares required coverage, freshness, precision and authority, plus its policy for unresolved results: accept a bound, use an explicitly identified fallback, request preparation, defer, or fail. Never implicitly substitute zero, empty space or a default for inaccessible authoritative state. An implicit known-empty provider may deliberately answer absence. A constant ambient provider may deliberately answer temperature, but it must not masquerade as a current detailed thermal simulation.

A `QueryResult` can expose a value or bound, result status, completeness, coverage, provider/authority, accuracy and time/version information. Do not force every per-cell hot-path sample to carry this envelope: a prevalidated immutable snapshot, provider handle or batch context can establish common guarantees once. Derived caches are keyed by relevant dependency revisions and validity conditions. A stale index must be bypassed, repaired or used only within a proven conservative bound; it may not incorrectly exclude candidates.

### 4.3 Logical existence, residency and obligations

The world that logically exists is distinct from the data physically allocated at any moment. Define independent dimensions of state:

| Dimension | Question |
|---|---|
| Addressability | Can the location, region or object be identified? |
| Definition | Does an established rule or record determine its state? |
| Representation | Is it implicit, analytical, aggregate, explicit or a composition? |
| Resolution | At what independently selected scales and dimensions are properties represented or advanced? |
| Authority | Which provider owns the applicable fact or resource? |
| Residency | Is the authoritative information currently accessible, partially loaded or persisted? |
| Activity | Which processes require advancement, and when? |
| Observation | Can an applicable consumer obtain an answer to its query? |
| Editability | May a consumer change it under the applicable authority and rules? |
| Presentation | Is it rendered, audible or otherwise presented? |
| Persistence | Must its facts and consequences survive unloading, restart or migration? |
| History | Which previous revisions or events must remain available? |

A vast ocean can be addressable, analytically represented, persistent, unrendered and nearly dormant. A small burning workshop can consume much more computation. A region may be observed without being resident at full resolution, or active without any player nearby. Passive observation does not change its authoritative evolution ([§4.5](#45-observation-independence)). Unloading is not destruction, and inactivity is not absence. An unloaded network can retain authoritative inventories and scheduled commitments even when its local presentation and indexes are evicted.

### 4.4 Detail obligations and procedural worlds

Distinguish three classes of detail:

- **Unresolved:** a finer fact has never been established and can be generated consistently with existing constraints, seeds and authoritative aggregates.
- **Established:** a fact, identity, transaction or meaningful consequence has already been committed and must survive representation changes under its preservation contract.
- **Disposable:** information explicitly permitted to be regenerated or discarded (cosmetic particles, reconstructible indexes, visual variations without gameplay significance).

An unvisited settlement can have a known population, water supply, food inventory and climate without having generated the contents of every cupboard. Generation must allocate detail from those established totals, not create a second inventory. A previously visited settlement must retain the sword hidden under a floorboard, a contaminated well, damage to its roof and a blocked irrigation channel. Record seed/generator version and authoritative edits or constraints; changes to the generator must not overwrite established facts. Generate reproducible facts independently of discovery order as specified in §12.5. A compacted approximate record is not an excuse to regenerate lost established detail. The engine cannot promise exact reconstruction of deliberately discarded information.

This separation permits enormous procedurally defined worlds and persistent simulations without materializing everything at world creation. It does not require a procedural world generator to be implemented inside the spatial foundation.

### 4.5 Observation independence

**Required guarantee:** under equivalent committed initial state, world inputs, logical simulation time and explicitly authorized fidelity/configuration history, passive observation, presentation, debugging and historical recording preserve authoritative evolution to the applicable reproducibility contract ([§12.5](#125-determinism-repeatability-and-reproducibility)). A headless run, a player looking at a burning room, a thermal overlay sampling 1,000 times per second and a diagnostic recorder sampling every update must not cause different physical outcomes merely by reading the simulation.

| Operation | Permitted effect |
|---|---|
| Passive observation | Read a committed state, permitted prediction, or historical observation without modifying authoritative evolution. |
| Observation preparation | Build or update derived indexes, cached evaluations, interpolations or read-only materializations; no physical advancement or resource creation. |
| Simulation fidelity request | Explicitly request a change to authoritative solver, step size, representation or other fidelity configuration; apply only within preservation and reproducibility contracts. |
| World intervention | Deliberately change authoritative state or inputs through the relevant transaction, event or influence mechanism. |

A precise query may require an exact read-only evaluation of an existing procedural rule, but it is not permission to instantiate new authoritative detail, advance the simulation or change its solver. If an operation establishes previously unresolved world facts, uses a sensor to drive machinery, or changes gameplay based on a query, that is an explicit world action or simulation input; it is not passive inspection. Read-only generation of deterministic derived information is allowed. Any authoritative materialization must be explicitly committed with its existing inventory/identity obligations. No cache population or query order may consume world-generation randomness or become an implicit physical input.

Player location, ownership, incoming hazards and game-defined relevance can legitimately drive an explicit fidelity policy; a developer's overlay or the number of passive samples cannot silently do so. Preserve sufficient committed source state for readers, or return stale, bounded, partial or unavailable evidence in accordance with §4.2. Separate authoritative advancement budgets from optional observation/presentation workloads. If wall-clock load increases, throttle or defer optional diagnostics; a host may take longer to complete a logical step, but cannot silently change configured authoritative outcomes or discard commitments to serve a read. See §§13.4, 14.3 and 22.4 for scheduling and overload behaviour. Exact cross-platform equality is not implied where the application only promises bounded or statistical repeatability.

## 5. Adaptive spatial storage and field model

### 5.1 Resolution hierarchy

Use power-of-two metric levels within each domain where grid storage is appropriate: cell dimension = 2^level metres. The required minimum supported target grid cell dimension is about 0.977 mm, not a limit on point-address precision or a mandatory simulation cell size. Domain coordinate semantics are defined in §3.6.

| Level | Cell dimension | Example use |
|---:|---:|---|
| +16 | 65.536 km | Broad climate |
| +10 | 1.024 km | Regional weather |
| +6 | 64 m | Local weather |
| +4 | 16 m | Chunk-scale state |
| 0 | 1 m | Block geometry |
| -2 | 25 cm | Local airflow |
| -4 | 6.25 cm | Detailed environmental effects |
| -8 | 3.90625 mm | Microgeometry |
| -10 | 0.9765625 mm | Minimum target voxel scale |

A cubic metre at level -10 contains 1024^3 possible cells (1,073,741,824). A single dense 32-bit scalar would take 4 GiB before metadata. This is why sparse addressing, aggregation and representation selection are fundamental.

**Anisotropic resolution.** A grid-capable provider may select independent axis levels `(lx, ly, lz)`, giving cell dimensions `(2^lx, 2^ly, 2^lz)` metres in the baseline metric frame. Uniform cubes are a special case. Long slabs and columns can preserve a sharp vertical or lateral gradient without subdividing axes that are uniform. Arbitrary non-grid shapes or interval widths need not be dyadic; a provider may compose multiple aligned cells into a larger rectangle or define an analytical volume with non-dyadic dimensions.

| Example support | X | Y | Z |
|---|---:|---:|---:|
| Layered terrain temperature | 64 m | 1 m | 64 m |
| Ceiling smoke layer | 16 m | 0.25 m | 16 m |
| Vertical chimney | 0.25 m | 2 m | 0.25 m |
| Long pipe-aligned region | 8 m | 0.125 m | 0.125 m |

A uniform 16 × 0.25 × 16 m layer can use one rectangular description rather than 4,096 cubic 25 cm cells. Preserve relevant gradients and boundaries along each axis. Not every backend must implement anisotropic subdivision natively: an octree, rectangular grid, run-length/slab provider or analytical representation can satisfy different workloads. The public contract specifies support and guarantees, not one required parent-tree structure.

### 5.2 Representations

| Form | Examples |
|---|---|
| 0D lumped | Total tank contents, battery charge, uniform room air. |
| 1D path | Pipe segments, conveyors, wires, river reaches. |
| 2D / 2.5D surface | Terrain runoff, soil moisture, solar exposure, snow cover. |
| 3D volume | Local smoke, detailed airflow, geometry, volumetric influence. |
| Analytical/procedural | Hydrostatic pressure, ambient temperature, source falloff. |
| Graph | Connectivity of rooms, plumbing, power or logistics. |

A lake may simultaneously have a 0D authoritative inventory, a capacity curve, a 2D surface, an analytical pressure field and a locally refined disturbance region. Those are related representations, not separate inventories.

### 5.3 Channel independence and storage states

Geometry, temperature, moisture, velocity and other properties may each use different resolution, dimensionality and backend, including multiple independently compacted descriptions of the same object. The identity and spatial support of an object do not impose one shared partition on its properties. A change to one channel must not require unrelated properties to subdivide or duplicate their logical state; genuine dependencies (e.g. damage changing occupancy or thermal phase change changing a boundary) can trigger the affected properties through their contracts.

| Property of a large stone foundation | Possible representation |
|---|---|
| Occupancy | One exact solid cuboid |
| Material | One granite descriptor |
| Thermal state | Local tiles, layers or gradient; refine near a fire spell |
| Surface wetness | A surface field |
| Structural damage | Sparse exceptions |
| Conductivity | Derived from material |
| Ownership / edit membership | Independent construction records |

A heat source can refine thermal state and leave unchanged occupancy and material compact. A small impact may add a damage exception; update geometry only when the actual structural rules require it. Correlated channels may share physical storage, index nodes or prepared solver blocks when benchmarks support that choice, provided independent refinement and ownership semantics remain available. Splitting a shared implementation block is not permission to fabricate additional authoritative facts or force unrelated solver resolution. Cross-channel sampling/fluxes must preserve the relevant representation contracts ([§7.1](#71-minimum-sufficient-representation)).

Supported conceptual storage modes: implicit default, uniform tile, analytical gradient, sparse exceptions, dense brick, subdivided region, and custom representation.

A descriptor should define value type and units; domain/medium scope; ownership; defaults; interpolation; aggregation, restriction and prolongation rules; overlap policy; conservation semantics; permissible error; resolution range; and persistence/caching policy. Scalar, vector, categorical, tensor, structured and custom channels are desirable. A derived channel evaluates other state on demand or via cache.

### 5.4 Compaction and refinement

Exact compaction collapses equal compatible data and is reversible with respect to its declared information and operations. Approximate coarsening reduces detail within a channel-specific error tolerance and cannot recover discarded established detail on refinement. Equal values alone are insufficient when identity, topology, ownership or future behaviour differs. Use hysteresis and temporal stability to prevent constant split/merge churn. The representation contracts and lifecycle chapter defines the full preservation rules.

| Channel | Compaction requirement |
|---|---|
| Water / gas / smoke | Preserve mass and required composition. |
| Thermal | Preserve energy and capacity; derive temperature. |
| Wind | Preserve relevant fluxes, gradients and boundary effects to solver tolerance. |
| Material | Exact match or lossless palette/geometry compression for authoritative state. |
| Occupancy | Preserve important walls, openings, capacity and connectivity. |
| Light / sound | Preserve gameplay-relevant directional or spectral information within tolerance. |
| Items | Preserve count, order, timing and unique metadata when gameplay requires them. |

Proposed implementation: a sparse hierarchical brick/tile backend with contiguous active blocks; alternate path, graph, surface and analytical providers. Benchmark against octrees, VDB-like trees, hashed bricks and simpler chunk storage before choosing. A generic point query can dispatch among providers, but hot solver loops should use direct batched access to suitable contiguous representations rather than per-cell virtual dispatch.

### 5.5 Independent resolution and accuracy dimensions

A millimetre-accurate query position does not require a millimetre thermal or fluid solver. Define the following independently for the provider, requested operation and returned result.

| Dimension | Meaning | Illustrative value |
|---|---|---|
| Address precision | Precision of point/frame coordinates | 0.1 mm |
| Geometry resolution | Detail of physical boundaries | About 1 mm |
| Storage resolution | Spatial support of stored property records | 25 cm |
| Simulation resolution | Effective spatial discretization of calculations | 50 cm |
| Observation support / sampling resolution | Point, line, area, volume or sampling footprint represented by the observation | Interpolated point or 1 m³ mean |
| Output precision | Numeric formatting or representation precision | 0.01°C |
| Physical accuracy | Agreement with the declared target model/phenomenon, not numeric formatting | Estimated ±0.5°C |

These are illustrative independent dimensions, not chosen targets; a non-grid provider may report analytical or aggregate support instead of a cell size. A point sample of a coarse field is an interpolation or evaluation under the provider's contract, not proof of fine-scale physical detail. Return the applicable support and error/availability information ([§4.2](#42-evidence-aware-results)); do not infer a small error from many digits. Query requests can specify coordinate precision, support and required accuracy without implicitly requesting authoritative fidelity. The explicit fidelity request and passive observation rules are in §4.5. Temporal resolution and validity are covered by [§12.1](#121-independently-addressed-time); error budgets are covered by §22.1.

## 6. Spatial addressing, discovery, traversal and aggregation

### 6.1 Query services independent of simulation

Spatial discovery is a primary engine responsibility, not merely a convenience wrapper around field sampling. Addressing identifies where information belongs; discovery establishes what relevant information exists; traversal efficiently reaches it; filtering selects qualifying records; retrieval supplies their values; aggregation answers a question without unnecessary enumeration. These capabilities must be useful in a geometry/query-only build without a resource ledger or simulation scheduler.

| Query family | Example operations |
|---|---|
| Point and local | Sample channel, occupancy, medium, owner or boundary at a position; resolve local domain. |
| Directed | First hit, any hit, all intersections in distance order, material traversal length, line of sight, directional exposure. |
| Swept | Shape/volume swept along a path, moving-domain intersection, possible contact over an interval. |
| Regional | Presence/absence, classification, enumeration, coverage fraction, count, min/max, integral, weighted average. |
| Proximity | Nearest qualifying point/record, distance to material, nearest reachable source. |
| Conditional | Find combustible surfaces, water above a temperature, exposed roofs, active simulation regions. |
| Connected | Components, reachable membership, connected capacity, network suppliers/consumers, paths satisfying constraints. |
| Temporal | Query a specific supported revision, interval contributions, historical or predicted support where available. |

A query descriptor defines geometry (point, ray, segment, swept shape, arbitrary region or path), coordinate frame, channels or record kinds, filters, intended operation, observation support, coordinate/accuracy requirements, authority, time/revision, result limit and completeness requirement (§§3.6, 5.5). A passive query cannot implicitly authorize simulation refinement or advancement ([§4.5](#45-observation-independence)). It may supply a budget or deadline; a budget exhaustion must be reported, not converted into a negative answer. Return stable identity and spatial support for each result when required. A connected query must declare its connectivity semantics; geometric proximity alone does not establish hydraulic, electrical or navigational reachability.

### 6.2 Coarse-first traversal and conservative summaries

Begin with the largest available description that can prove the required result. A verified empty region can be skipped by a ray; an exact uniform region can return a temperature sample or integral without descending into children. A conservative bounds hierarchy rejects disjoint domains or geometry before narrow-phase intersection. Refine traversal only when a larger description cannot answer to the requested guarantee.

Potential summaries include occupancy class, material set or conservative presence mask, scalar min/max, uniformity, integrated extensive quantities, component IDs, boundary flags, revision and process activity. A bound used to reject a candidate must be conservative for the relevant query. For example, an average temperature does not justify rejecting a search for hot points; an upper bound can. An exact total for a region is not automatically exact for an arbitrary subregion. Overlapping descriptions must be unioned or resolved according to channel semantics before counting or integrating.

```mermaid
flowchart TD
    Q[Query with required guarantees] --> B[Find candidate domains and regions]
    B --> S{Can coarse description prove result?}
    S -->|Yes| A[Accumulate or terminate as allowed]
    S -->|No| D{Finer evidence available?}
    D -->|Yes| N[Traverse relevant children or provider]
    N --> S
    D -->|No| U[Report partial evidence or request preparation]
    A --> R[Return result with coverage and validity]
    U --> R
```

Use broad-phase bounding indexes for independent moving domains and provider-specific traversal for local geometry. Candidate algorithms include grid DDA, hierarchical traversal, bounding-volume trees, analytical ray/shape intersections, surface/mesh acceleration and graph search. These are alternatives, not a mandatory universal algorithm. Validate first-hit ordering in world distance across differently transformed providers. Swept queries must account for relative motion or explicitly state a static snapshot approximation. Distance to a bounding box can be a lower bound for nearest search, not a substitute for actual geometry.

### 6.3 Aggregation and service semantics

Distinguish count of stored records, count of represented cells, count of distinct entities and occupied physical measure; they are different queries. Integrating water over a region must count each authoritative mass once and handle partial overlap, phase, medium and unresolved coverage. Weighted averages must declare their weighting (volume, mass, capacity, area or another measure). Return lower/upper bounds for incomplete aggregate queries when available rather than inventing a total. Directional exposure and visibility may query phenomenon-specific boundary properties, not merely binary occupancy.

Indexes, summaries and caches are optional and workload-driven. They cost construction, edit propagation, memory and synchronization. Keep provider-native batched queries and resolved handles for dense solver loops, avoiding a global index traversal per cell. Measure whether additional summaries reduce end-to-end cost; a simpler direct query may win for small or highly dynamic datasets.

### 6.4 Typical consumers

A spell finds available moisture and reachable sources without scanning empty space. A light solver discovers exposed surfaces and opaque intersections. A fluid system asks for connected capacity and spill points. An AI system queries audible or hazardous regions. A construction tool checks verified occupancy before committing an edit. A scheduler queries regions with pending work. All use a shared discovery vocabulary; the actual query implementation and correctness requirements remain provider-specific.

## 7. Representation contracts, composition and lifecycle

### 7.1 Minimum sufficient representation

A compact record is useful only if it provides the required service. Representation selection is not simply a search for the smallest byte count: preserve the necessary observations, operations, resource totals and subsequent behaviour at the lowest complete cost. A representation can support some operations exactly and others approximately or not at all. Declare guarantees per provider/channel and operation, not merely a global LOD number.

| Preservation contract | Required guarantee |
|---|---|
| Inventory | Conserved amounts, composition and relevant quantities remain accountable. |
| Observational | Supported queries yield equivalent values or declared bounds/accuracy. |
| Structural | Identity, ownership, membership, connectivity, topology, editability and constraints remain valid. |
| Evolutionary | Supported future interactions preserve behaviour within specified tolerances and time horizons. |

Example: two rooms contain equal total air mass. One contains equal-mass layers at 10°C and 50°C; the other is uniformly at 30°C. Both have the same thermal inventory assuming equal specific heat capacity and a common reference. Their ceiling vents, floor openings and convection will respond differently. A single average preserves inventory but not temperature queries or future ventilation behaviour. Two layer records preserve the stratification economically; an analytical gradient may preserve a smooth directional variation without a dense grid.

Evolutionary guarantees must be bounded by declared operations, conditions, error tolerances and relevant time horizons; identical responses to every conceivable future edit are not realistic. Structural invariants such as unique item identity and the connectivity of a sealed room may be categorical rather than approximate. A representation must refuse or prepare for an operation it cannot preserve. A coarser solver can be authoritative for an intentionally approximate state; a proxy that is only suitable for a visualization cannot overwrite it.

### 7.2 Composable descriptions and overlapping geometry

Represent applicable geometry or fields with primitive shapes, explicit grids, surfaces, functions and bounded compositions. Common operations include union, intersection, difference, replacement, translation, rotation, masks, additive contributions, restrictions to connected regions and resource/phase transformations. A procedural mountain with subtractive caves, mineral deposits and sparse excavations may answer many queries directly; only materialize editable or solver-specific detail where necessary.

Exact overlapping cuboids are a candidate for compacting regular voxel constructions. Two intersecting beams can describe a solid union cheaply without enumerating every cell. A conservative bounding box around a perforated wall is not an exact occupancy description. Preserve operation order, ownership, source identity and editable membership; replacing a window or removing one beam must not remove an unrelated overlapping structure. For categorical fields, union occupancy and material precedence are distinct operations. For additive fields, contributions must have unique identities and a declared combination rule. Avoid double counting volumes and resources when representations intersect. Material/medium partitions may require clipping or explicit ownership resolution.

An unbounded constructive expression chain or growing exception layer can make queries expensive. Compile or locally flatten compositions into canonical tiles, cached indexes, exact cuboids, sparse masks or another suitable backend when the cost is justified. Maintain a mapping to independently editable identities when needed. Validate output against the representation contract before retiring the original description. Support custom shapes/providers without requiring a general constructive geometry engine in the first prototype.

| Type of overlap | What is actually shared |
|---|---|
| Geometric | Physical shape support intersects; may require collision resolution. |
| Representational | Multiple exact or approximate descriptions cover the same facts. |
| Hierarchical | Conservative index bounds intersect or nest. |
| Semantic | A location belongs to a room, settlement, watershed or other classification. |
| Environmental | Multiple source influences cover a location. |
| Observational | Providers offer potentially different views of a quantity. |
| Physical | Multiple phases or constituents coexist subject to occupancy rules. |
| Temporal | Validity intervals overlap. |
| Administrative | Subscriptions, ownership scopes or processing responsibilities overlap. |

Overlap alone implies neither interaction, shared ownership, connectivity, additive behaviour, duplicated inventory nor permission to merge or exchange resources. Composition, topology, authority and transfer contracts decide those matters.

### 7.3 Required refinement and predictive preparation

Before committing a consequential operation, ensure its destination representation can preserve the new information. For example, a concentrated smoke plume entering a room represented as a uniform aggregate must not be averaged away if its local concentration and arrival time affect gameplay. Prepare a finer region, preserve an explicit plume overlay, or use another representation that satisfies the receiving contract. The same principle applies to flood fronts, thermal pulses, ice growth, explosions, item batches, moving boundaries and short-lived effects.

Required preparation is a correctness mechanism. It can be fulfilled by changing representation, adding a sparse exception, recording a pending contribution, or refining the affected support. If a budget or unavailable provider prevents safe completion, follow contract precedence and failure handling in [§22.4](#224-contract-precedence-and-budget-failure) (e.g. retain a reserved transfer in a valid pending state). Never commit a transfer whose essential information has already been discarded. Refinement after lossy averaging cannot reconstruct the incoming plume.

Predictive preparation is optional: estimate an advancing front, swept domain or approaching edit; prepare relevant receiving data before demand; expire unnecessary speculative work. Anticipated passive observations can justify read-only preparation, not a hidden authoritative fidelity change ([§4.5](#45-observation-independence)). Use bounded lookahead, hysteresis and budget limits. Compare useful predictions, missed events, false preparations, memory and actual latency improvements. Do not make full predictive simulation a dependency of required refinement.

### 7.4 Representation lifecycle and maintenance

A description has a lifecycle: construct or resolve → index/publish → observe/advance/edit → refine or compact → rebuild or retire. Persistent edits can fragment storage long after their original causes disappear. A stone mountain that is excavated, filled and restored may still have thousands of sparse exceptions or fragmented tree nodes.

Measure fragmentation (allocated versus useful nodes, redundant exceptions, run lengths, index depth/quality, query work and retained revisions). Support incremental compaction, local rebuilding, deferred maintenance, redundant override removal, cache eviction and revision retirement under bounded budgets. Keep previous valid state available until replacement is published atomically; do not expose a partially rebuilt index as complete. Preserve snapshots referenced by active readers or persistence transactions, then reclaim them according to policy. Avoid indefinite history retention and expensive global rebuilds on minor edits.

A stress workload should start with a uniform large world, perform a million seeded scattered changes where practical, reverse those changes, then measure memory, query latency, edit latency and rebuild cost against the original compact baseline. Test both exact restoration and edited worlds whose physical complexity remains high. Define the allowed residual overhead and maintenance time from measured baselines, rather than assuming every edit can be reversed at zero cost.

## 8. Geometry, boundaries and topology

Geometry answers *where*; topology answers *what connects*. A wall, window, tree canopy, valve and doorway have spatial shapes, but their effect depends on which phenomenon is moving through them.

### 8.1 Geometry adapters

The host supplies block occupancy, microvoxels, mesh/collider queries, terrain heightfields, surface normals, material identifiers, dynamic transforms and geometry edit notifications. The engine caches solver-specific occupancy, signed distances, face fractions, permeability, contact area, portals or surface capacity as needed. A traditional mesh game need not convert its entire world into voxels.

Thin barriers must remain meaningful on coarse fields. A millimetre glass pane can seal a room even if airflow cells are 25 cm wide. Preserve impermeable faces and connected components rather than merely averaging solid occupancy.

### 8.2 Typed topological relationships

Geometry answers where things are; topology describes relationships such as adjacency, reachability, attachment or permitted exchange under a particular rule set. One geometric opening is not necessarily a connection for every phenomenon. A sealed glass door blocks walking and bulk air exchange, transmits visible light, conducts heat and may transmit attenuated sound. Painting the glass opaque changes optical behaviour without necessarily changing hydraulic or structural connectivity.

| Topology type | Example relationship |
|---|---|
| Geometric | Contact, adjacency, intersection or enclosure boundaries. |
| Structural | Attached parts, load paths and independent construction membership. |
| Atmospheric | Gas exchange through rooms, vents and permeable faces. |
| Hydraulic | Liquid paths, stage-dependent spills, ports and valves. |
| Thermal | Contact/convection/radiative exchange links as applicable. |
| Optical | Transmission and visibility relationships, including openings. |
| Acoustic | Direct, portal, diffraction, reflection and structure transmission paths. |
| Electrical | Conductive circuits, terminals and insulated separations. |
| Logistical | Allowed item routes and connection direction. |
| Navigational / gameplay | Traversable links, access permissions and game-defined connections. |
| Numerical coupling | Which quantities must be advanced together. |
| Activity / observation dependency | Which edits, inputs, reads or commitments invalidate or activate particular work. |

These are semantic types, not a requirement to maintain twelve separate graphs. A shared typed graph, specialized graphs, spatial queries and derived on-demand links may coexist. Relationships can be directed, conditional, weighted, capacity-limited, medium-specific and time/revision-dependent. Adjacency alone does not imply reachability; one connection type does not imply another. Light and sound can use visibility and path queries without representing every possible pair as an edge.

Reusable structures include enclosures and connected components (rooms, basins, tank interiors); portals (doors, holes, vents, spillways); paths/networks (route geometry, ports, junctions); and contact boundaries (exchange without bulk matter passage). Cache only useful connectivity. Geometry or material edits invalidate the affected relationship types and supports; destruction can split or merge enclosures and change capacity. When authoritative ownership or immediate structural invariants change, use the coordinated edit contract ([§12.4](#124-coordinated-changes-across-authoritative-owners)).

### 8.3 Phenomenon-specific boundaries

| Boundary | Air / water | Light | Sound | Heat |
|---|---|---|---|---|
| Closed opaque wall | Blocks bulk flow if sealed | Blocks direct visible light | Attenuates; structural transmission possible | Conducts according to properties |
| Glass window | Blocks bulk flow if sealed | Transmits/reflects | Partial transmission | Conduction and radiation |
| Open door | Allows flow | Direct and indirect passage | Portal propagation | Convective exchange |
| Forest canopy | Porous drag / rainfall interception | Shade and scattering | Frequency-dependent attenuation | Shade, moisture and heat exchange |
| Insulated pipe wall | Retains contents | Usually opaque | Material dependent | Reduced heat exchange |

Boundary coefficients depend on geometry, thickness, substance, direction and sometimes frequency. Use simplified coefficients when accuracy is not needed. A single geometry event should invalidate the relevant caches for all subscribed modules, without those modules knowing about each other's implementations.

### 8.4 Geometry evidence and localized invalidation

Authoritative geometry, conservative bounds, collision approximations and per-phenomenon boundary caches are distinct. A conservative obstruction proxy may be suitable for broad-phase rejection or a fallback, but it cannot prove exact enclosure capacity or replace a thin sealed boundary. Geometry queries state whether they can establish occupancy, exact contact, open/closed connectivity or only an approximation. Rebuild affected typed topology and provider summaries after edits. Immediate authoritative invariants and publication follow [§12.4](#124-coordinated-changes-across-authoritative-owners); derived caches may be marked incomplete or invalid until rebuilt. An edit's dependency support can extend beyond its own bounds through connected rooms, networks or downstream terrain.

## 9. Resources, materials and containers

### 9.1 Distinct concepts

A **material** describes geometry or substance properties. A **substance** represents matter or a mixture with a phase and properties. A **resource** is a general tracked quantity: matter, energy, item count, mana or another game-defined measure. A **field** describes a spatial property, not necessarily a conserved quantity. A **container** owns contents with admission and capacity rules, and may have a physical volume or be purely logical.

Proposed registries are extensible and versioned. Materials may define density, heat capacity, conductivity, emissivity, absorptivity, permeability, drag, combustibility, strength, electrical conductivity, optical and acoustic properties. Substances may define phase, density, viscosity, compressibility, miscibility, heat capacity, phase transitions, reactions and transport permissions. Unique items retain identity and host-defined metadata; compatible fungible items may aggregate.

### 9.2 Containers and occupancy

Physical containers include lakes, barrels, cauldrons, caves, fuel tanks, rooms and pipes. Logical containers include inventories, batteries, mana crystals and global reserves. A container may be manually declared or discovered from geometry, and can contain multiple compatible resources. Its geometry may be defined in an independent domain, arbitrary shape, or by multiple connected non-uniform subvolumes.

Separate physical volume, effective volume, mass limit, item slots, energy storage, pressure rating and throughput. A capacity policy determines which constraints are binding. Multiple phases share available physical volume; gases occupy remaining space and may compress. Mixed fluids may be modeled as single mixtures or separate phases according to module fidelity. Do not assume all resources consume physical space: a signal or mana value can use a logical capacity rule.

When a container shrinks, rotates, breaks, spills or changes material, its contents must be transferred, retained, compressed (where applicable) or explicitly transformed; never silently discarded. Opening, sealing and venting change gas exchange conditions.

## 10. Conservation, environmental reserves and recovery

### 10.1 World Resource Ledger

When enabled (profiles in [§2.2](#22-capability-profiles)), a world-level ledger tracks expected and accounted quantities of selected conserved resources. Water is tracked by mass across liquid, ice, atmospheric vapour, soil, groundwater, organisms (if modeled), tanks, inventories and transport paths. Display liquid-water-equivalent volume when useful. Pressure and temperature are derived states, not conserved resources: track gas mass, energy, volume and appropriate constitutive properties instead.

For a transfer of 100 L of liquid water (approximately 100 kg at ordinary conditions):

| Destination | Liquid-equivalent quantity |
|---|---:|
| Connecting pipes | 15 L |
| Receiving reservoir | 70 L |
| Leakage onto ground | 10 L |
| Evaporated into atmosphere | 5 L |
| Total | 100 L |

Every transfer subtracts from one authoritative owner and credits another exactly once. An explicit transformation may change resource type while conserving the configured underlying quantity. Recipes, magic and external boundary conditions may intentionally create or remove resources if permitted by the world rules. Use incrementally maintained totals per region/domain and resource, with periodic audits against saved and active state; do not scan every voxel every tick.

### 10.2 Resource lifecycle and reserve policy

The environmental reserve is an actual non-spatial inventory, not merely an error counter or infinite source. It represents accounted resources not currently assigned a precise spatial location. Regional reserves may be used before the global reserve. For water, atmosphere naturally draws from the reserve and introduces it into the water cycle, allowing vapour to move, condense, precipitate and accumulate.

```mermaid
flowchart TD
    W[Authoritative world resources] -->|Normal transfers| W
    W -->|Cannot preserve precise location| L[Local or regional recovery]
    L -->|Recovered locally| W
    L -->|Unallocated| R[Environmental reserve]
    R -->|Rate-limited uptake| A[Atmosphere / ecosystem]
    A --> W
    R -->|Full: overflow| O[Configured bleed-off destination]
    O -->|Closed world: redistribute| W
    O -->|Open world: recorded export| X[Outside modeled system]
    Q[Global audit: expected minus accounted] -->|Empty reserve and confirmed deficit| R
```

**Three safeguards, in priority order:**

1. **Recover and recycle.** Preserve resources at their original location wherever possible; otherwise move them into a coarser local field, regional reserve or global reserve. Atmospheric uptake or other eligible ecological sinks draw from the reserve at controlled rates. A simulation representation can disappear; its contents cannot silently disappear with it.
2. **Full-reserve bleed-off.** If reserve capacity is exhausted, excess follows a configured overflow policy. The preferred closed-world policy routes it to eligible environmental stores (e.g. broad atmospheric moisture or ocean/groundwater sinks), rather than deleting it. If the world allows external loss, record that deliberate export and reduce the expected total. If all eligible closed-world destinations are saturated, retain pending overflow in an explicitly accounted emergency buffer or defer the transfer; do not pretend a finite full system has unlimited capacity.
3. **Empty-reserve deficit reconciliation.** When the reserve is completely empty and a consistent global audit confirms an unexplained deficit, inject exactly the missing difference into the reserve, then redistribute naturally. This is a repair entry, not legitimate new production. Record the original discrepancy, resource, time, known affected domains and applied correction. If the deficit exceeds reserve capacity, stage the repair through an accounted correction buffer or apply capacity/overflow rules. Never inject the same deficit twice.

The final safeguard requires the reserve to be empty; while it contains resources, normal recovery/release and diagnostics remain active. A large persistent deficit is an error even if the repair gate is not yet met. A separate optional emergency policy could be considered, but must not silently bypass the empty-reserve gate in the reference-world policy.

### 10.3 Audit semantics

Expected total = initial total + authorized imports/creation − authorized exports/destruction, with appropriate transformation accounting.

Accounted total = all authoritative active and unloaded inventories + in-transit contents + regional/global reserves + pending buffers. Caches and ghost cells are excluded. Take a consistent snapshot or use transaction sequence numbers so in-flight transfers are not falsely reported missing.

For a confirmed deficit, the correction increases accounted mass without increasing the expected total. For an excess, correct the extra quantity from eligible stores rather than silently raising the expected total. Suspect inventory can be quarantined pending investigation, but remains accounted until a committed excess correction or authorized removal actually changes the total. Use absolute/relative tolerances, rate limits and escalation for unexplained discrepancies. Record corrections separately from ordinary sources/sinks so bugs remain visible. Numerical noise and explicit magical conjuration must not be confused.

| Resource | Conservation target | Recovery or boundary policy |
|---|---|---|
| Water | Mass across phases | Atmosphere, soil, surface water, global reserve |
| Air / gases | Mass by species where modeled | Ambient atmosphere, gas reserve, explicit space venting |
| Thermal energy | Energy, not temperature | Surrounding matter, thermal reserve, radiative boundary export |
| Smoke / particulates | Mass or configured proxy | Air, deposits, transformations |
| Items | Count, type, identity where unique | Inventory, physical drop, explicit recovery storage |
| Electrical energy | Energy through work, storage and losses | Battery, useful work, waste heat, declared losses |
| Mana | Game-defined units | Ambient mana reserve if enabled |
| Pressure, temperature, light level, AI influence | Not independently conserved | Recompute from underlying state or source fields |

Light and acoustic energy need not be globally conserved in low-fidelity gameplay models. Resource policies must distinguish physically conserved quantities from deliberately abstract game resources.

### 10.4 Redistribution strategy

Uniform global release is an available low-cost policy, weighted by eligible area/volume rather than number of allocated cells so refinement does not change the distribution. More believable modes weight by climate, saturation, regional source proximity, capacity, elevation or other conditions. Atmospheric moisture uptake should not instantly create rain everywhere; release gradually and let ordinary precipitation rules determine local results. If the atmosphere module is disabled, use a configured cheap evaporation/rainfall provider or retain the resource until an eligible sink is available.

### 10.5 Availability-aware reconciliation and correction durability

A missing record is not evidence of missing mass. Unloaded, inaccessible, uninitialized or unresolved stores must be accounted through authoritative persisted inventory summaries or treated as incomplete audit coverage. If a consistent audit cannot establish the accounted total (or a sufficient proof of the exact discrepancy), the empty-reserve injection gate must remain closed. Do not treat an unavailable provider, evicted pressure field or absent rendering representation as a lost resource. A complete audit must include committed transfers, reserved amounts exactly once, in-flight ownership, pending overflow/correction stores and all active/unloaded authoritative owners at compatible revisions. A reserve balance of zero must itself be established authoritatively.

Durably identify each reconciliation entry by resource, audit revision and transaction ID so retrying or reloading cannot repeat the injection. If a previously missing record later reappears, reconcile the excess explicitly instead of creating a second permanent inventory. Reconciliation restores global accounting, not necessarily the original spatial distribution or correct local behaviour: retain diagnostics, prefer local recovery and investigate significant discrepancies. For closed-world water, the reserve and its environmental bleed-off destinations must remain in the accounting scope; any permitted open-world export must adjust the expected total once. Excess handling and failure escalation are configurable and cannot be hidden by routine atmospheric release. Automatic repair and corrective redistribution must be disabled in raw numerical conservation benchmarks; report the uncorrected local/global residual. Test the reserve, overflow and repair mechanisms separately with controlled fault injection, including negative discrepancies, incomplete evidence and replay. Deployment may enable or disable automatic repair per resource/profile; the full reference game normally enables the three safeguards in §10.2.

## 11. Transport, networks and transformations

### 11.1 Generalized transport pathway

A pathway has a spatial shape, local frame, ports, length, orientation, allowed contents, physical/effective capacity, occupancy policy, throughput, speed, direction, resistance, driving force, mixing, exposure and routing rules. It can itself contain resources in transit. Cross-domain ports connect without requiring grid alignment.

| Transport | Allowed payload | Movement model |
|---|---|---|
| Conveyor | Discrete items | Ordered lanes, speed, spacing, backpressure |
| Liquid/gas pipe | Allowed fluids/gases | Pressure/head, conductance, capacity and phase state |
| Pneumatic tube | Small items/capsules and carrier gas if enabled | Driven transport with occupancy constraints |
| Compact/shrink conduit | Configurable items, fluids or both | Effective occupancy transformation and custom drive |
| Electrical wire | Electrical energy / circuit state | Network-specific voltage, current and resistance |
| River/channel | Water and optional sediment | Gravity, stage, discharge, storage |
| Magical conduit | Mana or configured payloads | Game-defined rules |

A graph describes connectivity; a spatial path describes where the contents exist. A filled pipe is not a magical teleportation edge. Simplified transfer-only modes may be offered for games that explicitly choose them, but physical occupancy is the intended default for meaningful fluid transport. Fluid networks, item logistics and electrical networks reuse infrastructure, not a universal mathematical solver.

### 11.2 Transfer constraints and transactions

A transfer request identifies source, destination, resource, quantity, time and optional path. Validate admissibility, available source amount, destination capacity, in-transit capacity, reservations and rate constraints. Commit atomically or reject/partially fulfill according to policy. Network cycles, simultaneous requests and competing consumers require deterministic or explicitly defined arbitration ([§12.5](#125-determinism-repeatability-and-reproducibility)). Prevent double spending, negative inventory and duplication. Transfers that also alter structural ownership or geometry follow the coordinated commit contract in §12.4.

Backpressure means a destination cannot accept all offered contents, but its meaning varies: fluid pressure, full item belt, occupied output buffer or network load. Generic transfer interfaces expose accepted amount and rejection reasons. Hydraulic flow direction can reverse; item routing may be strictly directional. Do not force fluid-style rules on electrical or logistical networks.

### 11.3 Transformation interface

A process defines inputs, outputs, environmental conditions, duration, energy or mana costs, by-products, capacity and cancellation/failure behaviour. Reserve required inputs before consuming them. Define whether partial progress retains intermediate state and what happens if outputs are blocked. Example: smelting consumes ore, reductant and energy, producing refined material, slag, waste heat and exhaust; game recipes may use abstract quantities rather than exact chemistry.

Phase changes, combustion, freezing, metallurgy, cooking, manufacturing, plant growth and magic can share transaction semantics while retaining their own kinetics. Solidification can modify geometry and topology; e.g. ice reduces a pipe's free cross-section. Track latent heat where the chosen thermal fidelity requires it.

### 11.4 Transport state versus flow solution

A solved network and its moving contents are separate states. Stable pressure/head or belt speed may allow the driving solution to remain cached, but in-transit contents, composition, item order, heat and delivery times must still advance analytically, by events or numerically. A pathway can represent a queue, ordered intervals or explicit positions under its preservation contract. Re-evaluate blocked destinations and reservations when capacity, ports or topology changes. If a receiving provider cannot preserve incoming contents or timing, prepare it before transfer commit or retain the contents in an accountable upstream/in-transit buffer.

## 12. Time, publication and inter-module interaction

### 12.1 Independently addressed time

Every observation has a spatial scope and may have a temporal scope. Simulation time indicates when state was advanced; logical world time is the application's clock (including game-day scaling); observation time is when a consumer requests information; publication time is when a state becomes visible; presentation time is when it is rendered or played; scheduled event time is when an operation is due. Historical and predicted validity intervals describe what an older or forecast record actually supports. Distinguish clock units and mapping explicitly, especially when time is paused, accelerated or regions are unloaded.

A projectile operating at 5 ms intervals may sample a smoke field published every 100 ms, while thermal state advances every 500 ms, weather every 10 s and ecology every game hour. The passive query contract determines whether to use the latest committed sample, interpolate compatible snapshots, extrapolate within a declared prediction bound, or report staleness. If advancement is required, submit a separate explicit advancement operation; passive observation never implicitly advances authoritative state ([§4.5](#45-observation-independence)). Never treat an extrapolation as a verified future state. Capture transforms, geometry and relevant channels at compatible times to avoid querying a moving ship at one time against its occupancy at another.

Time-aware APIs do not require a universal four-dimensional voxel array or unlimited historical state. Use per-provider retention policies: current snapshot only, previous/current interpolation pair, rolling event window, checkpoints, or extended history where justified. Publication revisions and dependency versions support consistent reads. Define how time and ordering survive save/load, time scaling and module disable/enable. A slow process catching up may need past inputs, not just the current weather or current electricity availability; use retained contributions, scheduled events or a documented aggregate approximation. If necessary inputs are unavailable, report or bound the gap rather than inventing a precise replay.

### 12.2 Communication contracts

Sampling alone cannot support all interactions between independently scheduled systems. A heat source producing 8 kW for 200 ms supplies 1,600 J, even if a thermal module sampling once per second observes zero power at both endpoints. A dirty notification also does not establish the energy delivered.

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

Contributions carry units, interval, spatial support (including swept or time-varying support for moving sources), producer and unique identity. Aggregate them only if the consumer's required spatial distribution, ordering and time resolution survive. A heat pulse can be integrated as energy; an on/off valve transition may need its exact order and duration because flow changes with pressure. Rainfall can accumulate as depth/flux; item deliveries need count, ordering or identity as appropriate. Event delivery and transaction replay must not duplicate contributions. Deduplication/acknowledgement and retention may use sequence numbers and committed checkpoints; exactly-once effects are the invariant, not a promise that transport never retries.

Define owner, producer, consumer, fallback, revision compatibility, ordering, time interval and units at the interface. Use explicit source terms instead of direct cross-module writes. The resource service arbitrates transfers and reservations; the runtime coordinates coupled stepping. A disabled or delayed consumer may accept an aggregate contribution, preserve it in an appropriate accountable pending buffer, or follow a configured fallback; it must not silently drop conserved quantities.

### 12.3 Publication and synchronization

Modules may calculate against immutable snapshots, versioned buffers or other concurrency mechanisms selected after profiling. Commit coherent results and their ledger effects at defined boundaries. Publish invalidations when input changes affect dependent representations, including transform, topology or provider changes. Readers that require a consistent multi-channel view select a snapshot set with compatible revisions and times. Avoid mandatory global barriers for every unrelated local operation; synchronize only where dependencies or correctness require it. A provider may expose a fast resolved read path for known-valid batches.

For strong interactions (pressure and gas volume, fire and oxygen, thermal phase changes), lagged contributions may introduce instability. Use stable substeps, bounded coupling iterations or a dedicated combined solver for the relevant subset. Explicitly model transport delay when significant; do not confuse a source's publication delay with actual material travel time.

### 12.4 Coordinated changes across authoritative owners

An operation can alter multiple authoritative facts at once. A hull breach can remove geometry, change enclosure topology and capacity, establish a water/air interface and alter ownership obligations; later water entry changes pressure and buoyancy. A reader, a save operation or another writer must not treat a mixture of incompatible committed revisions as a coherent new state. Scope coordination to the participating authorities and immediate invariants, not every subsystem or region.

| Must be coherent at structural commit | Can advance after commit under its own time contract |
|---|---|
| Applicable geometry and open/closed boundary state | Hydraulic flooding and gas equalization |
| Required typed topology and ownership/identity mappings | Heat exchange, sound/light propagation |
| Displaced/retained/transferred resource accounting and valid capacity or explicitly pending resolution | Sloshing, buoyancy updates as quantities move |
| Host collision revision or an explicit barrier preventing inconsistent gameplay access | Derived indexes, rendered meshes and nonessential caches |
| Required reservations, contribution/event positions and revision dependencies | Optional refinement and maintenance |

For a capacity-reducing edit, prepare a valid destination or explicitly accounted pending/displacement representation before the commit; do not leave an impossible authoritative inventory in the new container. Immediate validity does not require a final hydrostatic equilibrium. An unavailable derived graph can be marked invalid and rebuilt later only if required immediate separation, capacity and connectivity constraints are still enforced (or affected operations are blocked until resolved).

```mermaid
flowchart TD
    A[Proposed edit or multi-owner operation] --> B[Discover required participating authorities]
    B --> C[Prepare changes, reservations and compatible revisions]
    C --> D{Validate immediate invariants and dependencies}
    D -->|Failure or conflict| E[Abort or defer without partial commit]
    D -->|Success| F[Commit coherent revisions and durable operation identity]
    F --> G[Publish compatible snapshot and invalidate caches]
    F --> H[Schedule subsequent simulation consequences]
```

A proposed implementation may use immutable staged state, optimistic version checks, a small participant lock set or a transaction journal. Choose only after measuring conflict frequency, latency and host integration. Prepare and validate before publishing; revalidate changed dependencies, reserve capacity where necessary, and make commit/replay idempotent. Failed preparation leaves the old committed state intact, or an explicitly valid pending transaction with its resource reservations; it does not expose half-applied geometry. Readers obtain a consistent snapshot, a provider's explicitly compatible revision set or an explicit incomplete result. Old readers may retain an older coherent snapshot until retirement ([§7.4](#74-representation-lifecycle-and-maintenance)).

Persistence must recover either the prior committed operation or its complete committed result, using durable commit boundaries or equivalent transactional replay. Effects already committed must not execute twice. External host-owned collision, geometry or physics systems may not support the same atomic transaction API; in that case the integration must coordinate an applicable barrier/staged handoff, withhold incompatible authoritative access or reject unsupported atomic operations. Do not claim global atomicity across arbitrary external systems. Follow [§23.3](#233-streaming-and-persistence) for persistence scope and [§22.4](#224-contract-precedence-and-budget-failure) for failure precedence.

### 12.5 Determinism, repeatability and reproducibility

Specify guarantees per application, module and operation rather than promising bitwise-identical physics everywhere. Establish what counts as equivalent initial state, ordered input history, logical time, configuration, platform/solver version and observation policy. Distinguish requirements that must be exact from numerical results that may differ within measured tolerance.

| Guarantee | Meaning |
|---|---|
| Input repeatability | Recorded commands, events, timing and configuration can be replayed. |
| Structural determinism | Equivalent edits produce equivalent authoritative geometry, identity and ownership. |
| Transactional determinism | Competing requests follow a stable, specified arbitration rule when required. |
| Numerical repeatability | Computed values agree within declared tolerances on a specified configuration. |
| Bitwise determinism | Identical bits under specified platforms/builds/execution rules; opt in only when needed and proven. |
| Behavioural reproducibility | Supported gameplay outcomes agree within defined conditions and time horizons. |
| Statistical reproducibility | Distributions and long-term aggregate behaviour agree within specified statistical bounds. |

For example, committed unique items, construction facts and transaction ownership require exact logical integrity; a host may require identical routing arbitration and replay on the same build. Wind gusts, turbulence and clouds may only require bounded or statistical reproducibility, while established watershed geometry and player edits require stable facts. A server-authoritative host can publish committed results instead of requiring deterministic lockstep across all hardware. If lockstep or rollback is selected, its stricter contracts must be validated. Floating-point reduction order, concurrency, time-step selection, approximation transitions and solver versions can change numerical trajectories. Control or record them at the appropriate guarantee level; statistical agreement does not excuse a categorical ownership or connectivity failure.

**Randomness and procedural generation.** World facts must not depend on the order in which passive queries or unrelated regions consume random numbers. Candidate keyed random inputs include world seed, stable domain/region address, phenomenon or feature identifier, generation version and logical event identity. Use deterministic key/stream derivation or equivalent independent streams rather than a single global sequential generator whose state is changed by exploration, diagnostics or thread scheduling. Keys for genuinely sequential processes can include their committed event counter; persist that counter or equivalent state. Cross-region generation must share consistent boundary constraints and canonical feature identities when a feature spans regions. Version the key scheme and generator, and retain established facts/edits across migration ([§4.4](#44-detail-obligations-and-procedural-worlds)). Unresolved detail may be produced later only within established constraints and resource totals; visual randomness may be independent and non-authoritative.

Define expected repeatability for each test, compare committed state and event history rather than renderer output, and record all seeds, input logs, module/solver versions, fidelity changes and relevant execution settings. A meaningful observation-independence test ([§4.5](#45-observation-independence)) holds authoritative inputs and fidelity policy fixed while varying query count, ordering, presentation and diagnostic load.

## 13. Simulation runtime and modularity

### 13.1 Module contracts

Every module declares required services, owned channels/resources, optional inputs, outputs, default providers, supported fidelity levels, update cadence, wake/sleep conditions, cost estimate and serialization schema. A module must be able to operate when optional inputs are absent by using a documented fallback, not by silently inventing full simulation state. Modules can be compiled or loaded independently where practical.

| Combination | Example result |
|---|---|
| Fire only | Conventional timed or fuel-driven fire; cosmetic smoke/light possible. |
| Fire + thermal | Surroundings heat up and cool down. |
| Fire + aerosols | Smoke rises by a cheap buoyancy approximation and accumulates below ceilings. |
| Fire + aerosols + airflow | Smoke follows actual flow, escapes through openings, disperses. |
| Fire + thermal + airflow + fuel/moisture | Coupled spread, updraft, wet-fuel behaviour and oxygen effects if enabled. |
| Wind + dust | Suspended and transported dust; dust-storm conditions emerge. |
| Rain + hydrology | Collection, accumulation, runoff and reservoir filling. |
| Hydrology + ecology | Moisture affects growth and long-term environmental change. |

Enabling a module mid-game requires a documented state initialization and reconciliation policy. Disabling a module transfers authoritative resources into surviving providers or reserves rather than losing them. Cached or cosmetic data can be discarded. Optional dependency fallback changes should not cause uncontrolled jumps in conserved state.

### 13.2 Scheduling and coupling

Use fixed or adaptive module time steps independent of render frame rate. Modules consume stable snapshots, produce transfers/fluxes or source terms, then commit at synchronization points. Fast modules may substep; slow ones accumulate integrated contributions. Use bounded exchange and coupling iterations where strong feedback exists (e.g. combustion, oxygen and buoyancy). Use time-step stability constraints appropriate to the solver; an arbitrary lower update rate is not always safe.

A proposed tick sequence: apply geometry edits and transforms; update topology; evaluate external sources and boundary conditions; solve active module regions/networks; exchange fluxes and resolve transactions; commit state and ledger; update caches, adaptive resolution and notifications; publish presentation snapshots. Exact ordering is configurable based on declared dependencies. Cyclic dependencies are resolved by previous-state sampling, coupled iterations or a dedicated combined solver, not an arbitrary module order.

### 13.3 Fidelity controls

Independent controls include solver cell size, time step, solver complexity, representational dimensionality, numerical precision and explicit relevance/fidelity policy. Address and observation precision are separate ([§5.5](#55-independent-resolution-and-accuracy-dimensions)); only an authorized fidelity change may alter authoritative solver detail ([§4.5](#45-observation-independence)). Example airflow hierarchy: analytical ambient field → coarse directional field with obstacle effects → room/portal pressure model → local fluid solver. These can coexist, exchange fluxes and switch with hysteresis. A tank can use a lumped volume even at close camera distance; its rendered water surface need not require a dense solver.

### 13.4 Runtime profiles and safe degradation

The runtime is optional for foundation-only use. For active modules, distinguish required service contracts from optional input providers and scheduler hints. Apply contract precedence ([§22.4](#224-contract-precedence-and-budget-failure)) when required preparation, transactions or solver deadlines conflict with budgets; passive workloads must remain observation-independent ([§4.5](#45-observation-independence)). Fallbacks must declare their scope, authority, error and accounting policy. A module can publish a constant or analytical field, use a simplified local solver, or be disabled entirely; other modules must distinguish these intentionally provided values from inaccessible data. The time and process-activity chapters specify publication, contributions, event delivery, independent execution modes and causal scheduling in more detail.

## 14. Process activity, causal scheduling and selective advancement

### 14.1 Independent activity dimensions

Storage resolution, residency, movement, process activity, observation and presentation are independent. A stationary pipe may have a stable pressure/velocity solution while composition, thermal energy, contaminants and deliveries continue moving. A moving spacecraft may retain unchanged local material data while its cross-domain exposure changes. A uniform thermal tile can be actively heated; detailed geometry can remain asleep.

| Work category | Example trigger or reason to continue |
|---|---|
| Geometry maintenance | Construction, destruction or deformation. |
| Topology maintenance | Door state, damage, connection or ownership change. |
| Flow solution | Pressure, conductance, gravity or boundary change. |
| Material/advection | Existing velocity, scheduled passage, contents or composition gradient. |
| Thermal exchange | Flux, source, temperature difference or moving contact. |
| Transformation | Available reactants, valid conditions, recipe progress. |
| Observation preparation | Read demand, stale cache, required query precision; isolated from authoritative evolution. |
| Publication | Changed state, pending consumer visibility or commit. |
| Presentation | Camera, listener or host visual/audio relevance. |
| Persistence/maintenance | Checkpoint, dirty state, fragmentation or revision retirement. |

Use per-process/channel activity descriptors or compact activity masks rather than a universal active flag. Do not conflate sleeping with unloading or with a constant observable.

### 14.2 Equilibrium, steady state and execution modes

A tank receiving and releasing 100 L/s has a steady 1,000 L inventory, not a dormant hydraulic system. A tank with no exchange and no relevant forcing may sleep. In the steady-flow case, contaminants can still arrive downstream, heat can be transported and a new input can change composition without changing volume. The same distinction applies to ventilation, electrical networks, conduction, rivers, conveyor belts and industrial production. A stable pressure or temperature field is not proof that all underlying processes can stop.

| Execution mode | Intended behaviour |
|---|---|
| Dormant | No required change until a documented wake condition or scheduled event. |
| Analytical | Evaluate a valid solution from elapsed time or integrated forcing. |
| Event-driven | Advance at arrival, completion, state transition or another scheduled event. |
| Periodic | Run at a stable fixed cadence. |
| Adaptive | Select time step based on error, stability and changing state. |
| Coupled | Advance interacting processes together where independently stepping them is inadequate. |

A constant-speed unobstructed conveyor can derive item position from entry time, path distance and speed, with scheduled arrival rather than per-frame updates. If a buffer blocks, the analytic segment ends and the arrival schedule is revised while preserving spacing, order and commitments. A steady filled pipe can reuse a hydraulic solution while its contents and energy move through ordered intervals. An isolated tank can use analytical cooling under valid constant ambient conditions. These shortcuts need explicit validity and wake rules; they do not apply when unmodeled dependencies change. Sleep decisions require both a state check and a process/commitment check.

### 14.3 Causal relevance beyond proximity

Allocate work by dependencies, consequences and deadlines as well as physical distance. A dam 20 km away supplying a town, a wildfire advancing toward it or a remote generator powering a pump may be more relevant than nearby decorative grass. A distant unrelated stream can remain coarse. A sealed nearby room may sleep.

Candidate authoritative relevance signals include connected supply/demand, declared dependencies, direction and speed of transport, estimated time until impact, transfer capacity and outstanding commitments, player ownership, potential consequence magnitude, explicit gameplay fidelity policy and maintenance obligations. Passive observation demand may prioritize derived read-only preparation, but not authoritative advancement/fidelity ([§4.5](#45-observation-independence)). Modules can publish bounded influence/dependency summaries and urgency hints to the runtime. Prefer existing topology, event queues, field bounds and simple local estimates over a comprehensive speculative causal graph. Use priority classes and fairness/starvation protection; conservation, scheduled deliveries and authoritative deadlines are not merely cosmetic work that can be dropped.

The scheduler establishes maximum permitted staleness or approximation per process and exposes degraded-service status. Use the overload policy in [§22.4](#224-contract-precedence-and-budget-failure); do not suppress an active hazard or factory merely because it leaves the camera view.

### 14.4 Distinct extents of a phenomenon

A source's geometry is not a sufficient scheduling region. Represent or derive the following supports as needed:

| Extent | Campfire example |
|---|---|
| Physical | Fuel and flame geometry. |
| Source | Region in which heat, smoke or light is emitted. |
| Potential influence | Conservative region where a change may require reconsideration. |
| Actual affected | Regions whose relevant state has actually changed. |
| Dependency | Air/oxygen, adjacent fuel, weather or boundaries that affect burning. |
| Observation | Positions and regions queried by players, AI or other modules. |
| Active simulation | Subregions requiring numerical or analytical advancement. |
| Persistence | Residual hot materials, smoke, consumed fuel or ignited vegetation after source removal. |

Supports can be disjoint, directional, time-dependent, domain-local, topology-constrained or expressed as a swept path. A moving fire sword takes its source with it but leaves heated rocks, smoke and ignited grass behind. A door can affect a room graph far beyond the edited geometry bounds. Invalidation should identify relevant dependencies and potential support; do not assume all phenomena share one fixed sphere. Avoid maintaining every extent explicitly for every source: compute cheap bounds or reuse provider information as needed.

## 15. Environmental and gameplay modules

The following module catalog is the proposed long-term scope. It deliberately distinguishes optional simulation modules from core services. The table specifies cheap baseline behaviour and richer coupling; detailed algorithms are candidates, not commitments. “Publishes / owns” identifies candidate responsibilities, not permission for multiple modules to own the same resource: e.g. atmospheric gas/vapour inventories have a designated owner and moisture/weather publish transfers or contributions to it. Climate baselines are distinct from local authoritative thermal state. Ownership and publication follow §§4.1 and 12.

| Module | Publishes / owns | Cheap baseline | Optional interactions |
|---|---|---|---|
| Climate | Ambient temperature, seasonal/day cycles, background humidity | Procedural geography, elevation and time functions | Weather, vegetation, water bodies, light |
| Atmosphere / wind | Air velocity, gas inventory, pressure or pressure perturbation | Constant/procedural wind, drag and gusts | Buoyancy, pressure exchange, rooms, thermal, terrain |
| Thermal | Energy, medium-specific temperature | Source falloff, lumped exchange | Conduction, convection, radiation, phase changes, material storage |
| Moisture | Atmospheric vapour, surface wetness, soil moisture as configured | Local reservoirs and evaporation | Wind, humidity, heat, infiltration, transpiration |
| Weather / precipitation | Rain/snow rates, cloud influence | Regional procedural weather | Moisture transport, condensation, hydrology, sunlight attenuation |
| Hydrology / liquids | Water or other fluid mass, stage, depth, flow | Containers, level curves, directed runoff | Pressure networks, flooding, infiltration, erosion, phase changes |
| Combustion | Fuel consumption, heat, gases, light/emission events | Timed or fuel-driven fire | Oxygen, wetness, heat-driven spread, wind, aerosols |
| Aerosols / suspended matter | Smoke, dust, fog droplet or pollutant mass | Rise, diffusion, decay/deposition | Airflow, rain scavenging, optical attenuation, inhalation |
| Ecology | Vegetation cover, biomass, growth state | Suitability from climate/moisture | Soil, nutrients, light, water uptake, wind resistance, fire |
| Light | Incident light, visibility, optional spectral/directional data | Ambient + local sources | Geometry, smoke, clouds, materials, plants, solar panels |
| Acoustics | Source events, audibility, paths, frequency bands | Distance attenuation | Occlusion, portals, reflection, medium and structure transmission |
| Electrical / power | Voltage, current, power, energy storage | Supply-demand graph | Wind/water generation, wire heating, pumps, motors, solar |
| Logistics | Item occupancy, batches, arrivals | Graph/path transport | Filters, splitters, congestion, item properties, storage |
| Manufacturing | Process state, resource transformations | Timed recipes | Power, heat, fluids, waste, process conditions |
| Gravity / force provider | Gravity or effective acceleration field | Host constant gravity | Moving domains, artificial gravity, buoyancy, runoff |
| Gameplay/custom fields | Threat, scent, visibility, radiation, mana, etc. | Analytic or coarse fields | Any registered inputs, propagation and resource rules |

### 15.1 Climate, atmosphere and wind

Begin with a region/time/elevation-based baseline temperature, humidity and prevailing wind. Local weather modifies the background. Atmospheric pressure differences drive flow; hot air generally rises when buoyant relative to its surroundings and cooler denser air sinks relative to warmer air. Use low-cost relative buoyancy forces rather than simulating microscopic gas motion. A portal graph can approximate pressure exchange between rooms and vents; local solver regions handle more detailed obstruction and circulation.

Wind can use deterministic procedural gusts, terrain exposure, shelter, directional porous drag and obstacle deflection. A row of trees acts as an agricultural windbreak through canopy resistance. Removing vegetation reduces drag and may increase local wind exposure; it does not guarantee globally stronger wind. Airflow also changes evaporation and character heat loss. Wind chill belongs primarily in heat-transfer/exposure calculations rather than as a direct ambient-temperature subtraction.

### 15.2 Thermal and material exchange

Use conserved thermal energy where appropriate, with temperature derived from heat capacity and state. Model conduction as contact exchange, convection as transfer to/from flowing media, radiation as geometry-aware source exposure with distance and material absorption, and material thermal mass as lumped or spatial storage. A stone wall can warm during the day and release heat at night; an insulated cabin retains heat; a metal pipe conducts heat into nearby materials.

Cheap modes may use equilibrium temperatures and exponential relaxation, richer modes local fluxes and advection. When exchanging energy, both donor and receiver must agree on the integrated amount. A high-detail fire next to a coarse wall must not lose energy merely because resolutions differ.

### 15.3 Water cycle, moisture and weather

The water cycle links atmosphere, precipitation, surface water, soil, groundwater, vegetation, snow and ice, artificial storage, and environmental reserves. Atmospheric vapour condenses when conditions support it; cloud/rain models can be coarse and stochastic while respecting available water inventory if conservation is enabled. Evaporation transfers mass from a wet surface to air, depending on temperature, relative humidity, exposed area and airflow. Condensation reverses the transfer; latent energy is optional at low fidelity and tracked at richer fidelity.

Rain may collect in open containers, wet surfaces, infiltrate soil, flow downhill and accumulate in basins. Snow can accumulate, drift, compact and melt. Water flows downstream, recharges or drains groundwater and eventually returns to the atmosphere or ocean. Global weather need not use a full 3D atmospheric CFD simulation: layered maps, coarse cells and regional fluxes are sufficient candidates.

### 15.4 Combustion and aerosols

A fire consumes fuel, publishes energy/light and emits optional gases and smoke. Minimal fire uses game-defined lifetime and fuel; rich fire responds to oxygen, moisture, temperature, wind and material ignition. Heat creates buoyancy, smoke follows air velocity and deposits or disperses, fire can spread into compatible dry fuel. A smoke cloud can accumulate under ceilings when ventilation is poor. Use generic advection/diffusion/source/sink operators for smoke, dust, scent and atmospheric species where applicable, with resource-specific buoyancy, settling and reactions.

Dust storms can arise from dry exposed ground, wind lifting particles and airborne transport. Firestorms require sufficiently intense sustained combustion and coupled airflow, not heat and wind alone. Fog can form from condensation; its droplets attenuate light and may supply extractable water. Event classification (dust storm, dense smoke, flood) should describe the state instead of being the only cause of that state.

### 15.5 Ecology and land change

A cheap ecology module uses suitability curves for moisture, temperature, light, soil and time. More advanced modes track nutrients, seed availability, biomass, infiltration, evapotranspiration and disturbance. Vegetation supplies aerodynamic resistance, shade, rainfall interception and fuel. Over longer timescales a region's biome classification can emerge from these conditions, rather than a fixed biome label imposing all conditions.

Damming or diverting rivers can reduce downstream water availability, causing drought, vegetation decline and potentially desertification under sustained adverse conditions. Irrigation can restore soil moisture and encourage plants to return if climate, fertility, salinity, drainage and seeds permit. Avoid unconditional biome replacement: water alone does not guarantee forest growth. Long-term outcomes can be accelerated for gameplay while retaining causal relationships.

### 15.6 Shared secondary consumers

AI can sample threat, temperature, shelter, smoke, light and sound. Wildlife can follow scent or flee noise. Sensors can read pressure, water level, flow, voltage or temperature. Characters can evaluate exposure via thermal balance rather than scripted immunity. Navigation can use traversability and hazards. These consumers should not be required to use the environmental modules: they can publish their own arbitrary spatial channels and use the same query interface.

## 16. Fluids, reservoirs, pipes and mixed-phase spaces

### 16.1 Settled liquids and irregular containers

Represent a settled liquid using an authoritative mass, density model, container geometry and gravity-relative elevation-capacity curve. For a connected basin under uniform gravity, define cross-sectional free area A(h) at elevation h. Cumulative capacity is V(h) = integral of A(s) ds from the lowest point to h. For known liquid volume, invert V(h) to find the free surface. Piecewise constant horizontal slices, non-uniform volume unions or cached piecewise curves are inexpensive options. Calculate union volume without double-counting overlaps.

Example: an irregular reservoir contains five 1 m tall connected layers with areas 20, 40, 80, 100 and 120 m² from bottom to top. Total capacity is 360 m³. At 100 m³ stored, the first two layers consume 60 m³ and the remaining 40 fills half of the third layer: surface elevation is 2.5 m, not 100/360 × 5 m. The resulting surface can be rendered by intersecting a plane with the container interior. Sample occupancy by testing whether a point is within connected filled space and below the surface.

A lake may contain many disjoint slices and basins. A ridge separating two pools prevents equalization until a spill elevation or connection is reached. Maintain basin topology, spill points, independent inventories and possible connectivity changes with level. Terrain edits invalidate affected curves and topology, not every lake globally. In a tilted barrel, compute elevation along effective gravity, not the barrel's local Y axis.

### 16.2 Hydrostatic pressure and flow

For a constant-density liquid in hydrostatic equilibrium:

```text
P(point) = P_surface + density × gravity × depth
H = elevation + (pressure - reference_pressure) / (density × gravity)
```

Use a common pressure datum and elevation datum for head comparisons in a single constant-density fluid under uniform nonzero gravity; gas pressure differences at free surfaces contribute to head. Freshwater adds about 9.81 kPa per metre of depth under Earth gravity. Pressure can be sampled analytically instead of storing a separate value per voxel. The gas pressure above the liquid is a boundary condition; it need not be atmospheric pressure. For stratified liquids, integrate the weight of overlying layers instead of using one density.

A simple quasi-steady filled-pipe approximation is Q = K × sign(ΔH) × sqrt(abs(ΔH)), where K is an effective conductance with units chosen to yield volume/time. Use a resistance law appropriate to the regime; highly viscous laminar flow can behave closer to linear in head difference. Pumps add head, valves modify conductance, fittings create resistance, and check valves constrain direction. Clamp transfers to physically available source/destination volumes and integrate stably to prevent overshoot and oscillation.

For two open connected reservoirs with the same liquid, flow generally slows as free-surface elevations approach one another. When a receiving outlet is exposed, downstream gas pressure is relevant; after submergence, downstream hydrostatic backpressure rises. Reaching the receiving inlet height does not necessarily stop flow; hydraulic head equalization does. Outlet elevation, pipe priming, trapped air, siphons and pump conditions can change results. The first prototype may support only vented reservoirs with primed pipes, documenting these assumptions.

### 16.3 Pipes contain actual resources

A pipe's interior is a finite container, even when the visual model is simplified. A cylindrical pipe 10 m long with 0.1 m inner diameter has approximately 78.54 L of internal capacity. If full, a break can release existing contents as well as subsequent upstream flow. Pipe contents can remain when a valve is closed, freeze, boil, leak or exchange heat through the wall.

Suggested representations:

| Mode | State retained | Use |
|---|---|---|
| Aggregate filled | Fluid identity, mass, temperature, pressure/network state | Long uniform pressurized runs |
| Segmented / plug flow | Ordered contents, partial fills, arrival times, local thermal state | Transport delays, mixed streams, air pockets |
| Detailed local | Spatial interfaces, localized flow and disturbances | Visible leaks, complex junctions or special effects |

Long uniform compatible segments can compact. Refinement recreates a physically plausible distribution subject to the retained information; it cannot reconstruct lost mixing history. Partial filling must account for the pipe's gas displacement or compression. An empty pipe cannot transport liquid to its far end instantaneously unless the selected simplification explicitly permits it. Flow speed and pressure propagation are distinct phenomena. Support multi-fluid mixtures, immiscible layers, viscosity, temperature and material compatibility at appropriate fidelity. Honey moves differently from water; lava exchanges heat and may solidify; steam can condense; smoke may be transported as an aerosol in gas.

### 16.4 Rain collection, runoff and surface flow

Rain collection volume is rainfall depth × exposed collection area × efficiency. With 10 mm/h rain, a 1 m² exposed opening and two hours of rainfall, the ideal collection is 20 L. A roof blocks direct rainfall; a gutter redirects roof runoff into a tank. A full barrel spills excess onto the terrain. Collection must debit atmospheric precipitation or an explicit external rain source when conservation is enabled.

For broad land areas, use terrain surface cells or heightfields with stored water depth and downhill flux (e.g. simplified shallow-water or local volume exchange). River reaches can be 1D networks with stage/discharge relationships, linked to basin inventories and 2D floodplains. Local 3D fluid detail is reserved for waterfalls, splashes, narrow passages or important scenes. Infiltration, groundwater, erosion and sediment transport are optional layers. Flooding and spill transfer should preserve integrated quantities across dimensional boundaries.

### 16.5 Mixed-phase spaces, pressurized rooms and moonpools

A room, diving bell, submarine or underwater habitat may contain both gas and liquid. Liquids displace gas; a trapped gas pocket can compress, increasing pressure and resisting flooding. A simple ideal gas model uses absolute pressure P, available gas volume V, amount n and absolute temperature T: PV = nRT. The liquid boundary pressure and gas pressure are solved together (quasi-static equilibrium at low fidelity, transient exchange at higher fidelity).

A moonpool is an underwater opening connected to a trapped or maintained air pocket. Its internal free surface depends on external water pressure, gas inventory, temperature and geometry. Puncturing the enclosure can release air and allow more water in; a compressor can force water out; a door may isolate or reconnect chambers. Air and water volumes must not independently occupy the same free space. Optional gas mixing tracks oxygen and other species for survival gameplay. A spacecraft vent to vacuum can transfer mass out of the domain or world according to boundary policy.

### 16.6 Moving and destructible containers

A barrel or cauldron may have a custom local grid or analytic shape, rotated arbitrarily relative to terrain. For a sealed moving container, preserve liquid mass and derive a new surface relative to effective gravity; for an open one, determine spill height and transfer excess into the receiving domain. Low fidelity uses equilibrium; medium uses approximate slosh; high fidelity uses local transient dynamics. A hole in a wall or tank changes topology and exposes a new outlet; use head at the hole to estimate discharge where appropriate. If a tank splits, partition contents using geometry and fill state, not an arbitrary half-and-half allocation.

## 17. Industrial infrastructure

### 17.1 Components and networks

The engine should support expanded industrial transportation inspired by constructed-grid and factory games: sources, extractors, conveyors, tubes, pipes, splitters, mergers, filters, sorters, storage, buffers, pumps, valves, manufacturers, consumers, generators, sensors and controllers. Components attach to arbitrary domains and expose typed ports, spatial locations, accepted payloads, available capacity and transfer rules.

A typical factory graph: extractor → belt → splitter → two manufacturers → merger → storage. It may also have fluid inputs, power, exhaust, waste, recirculation and conditional logic. Routing modes include round-robin, priority, filtered destinations, overflow, demand-driven dispatch and explicit player configuration. A blocked manufacturer causes upstream queues to fill and production to stop as buffers saturate. Items remain accounted for.

### 17.2 Item transport and occupancy

Conveyor items occupy ordered lane intervals with position, spacing, speed, metadata and destination where needed. A full belt exerts logistical backpressure, not hydrostatic pressure. A conveyor's throughput is distinct from its storage capacity. Item tubes may accept only small items, use capsules, or transport items and carrier gas subject to combined occupancy rules.

Compaction can group identical adjacent items into batches or retain aggregate quantity plus arrival schedule. Unique objects, durability, enchantments, nested inventory, temperature and exact order must survive when gameplay uses them. Arrival time, blockage and production rate should remain consistent as representation changes. Near-player rendering can reconstruct visual item instances without creating new authoritative items.

### 17.3 Fictional transport: shrink technology

The transport type may redefine effective occupancy independently of physical dimensions. A compacting pipe can shrink payloads on entry, transport them in small conduits and restore them on exit. If every linear dimension shrinks by factor s, effective volume is original volume / s³ under uniform shrinking. At s = 10, effective volume is 1/1000 of original; this is an illustrative game rule, not a throughput guarantee.

Identity and original properties persist. The game decides whether effective mass changes, whether mana/power is consumed, and whether fluids can share the conduit. If the destination cannot accept the restored item, retain it or reject transfer; do not expand it through solid geometry. A destroyed conduit needs explicit recovery or spill rules for compacted payloads. Similar abstractions support bags of holding and dimensional storage without requiring them in the initial engine.

### 17.4 Electrical power and mechanical generation

Model generators, conductors, switches, loads, batteries, motors and power converters as a graph with electrical-specific laws. A minimal solver allocates supply/demand under capacity constraints. Richer modes solve voltage/current/resistance, cable losses, storage charge/discharge limits and failures. Electrical signals and electrical energy are not the same resource; a wire's current rating is not equivalent to a tank's contents capacity.

Windmills and waterwheels sample local flow and convert an available portion into mechanical or electrical power. Engines consume fuel or another resource. Solar panels sample incident light. Batteries buffer energy. Bare wires may connect through conductive contact and produce shorts; insulated wires restrict unintended electrical connections. Optional waste heat, fire and material damage respond to the relevant modules. Simplified power extraction may use external energy boundary accounting; richer models debit the driving flow/energy where enabled.

### 17.5 Manufacturing and environmental coupling

Manufacturers consume materials and energy to produce items, fluids, gases, waste and heat. Process requirements can include minimum temperature, pressure, coolant, time, input availability and output capacity. A smeltery can use stored lava as a heat source, a boiler turns water into steam, a turbine drives a generator, a radiator rejects heat, a pump moves water. Machinery can emit noise and exhaust. Hot items on belts can exchange energy with surroundings. Industrial irrigation can reshape ecosystems and a leaking pipe can flood a room. Modules can be disabled so machines still function as ordinary game recipes when environmental coupling is unnecessary.

## 18. Light and spatial acoustics

### 18.1 Light as simulation data

Separate rendering from authoritative gameplay illumination. A light module provides source intensity, direction, colour or spectral bands, exposure, occlusion and approximate indirect illumination. It can use the host renderer's data when available, but AI, plants and sensors should not require a visible camera to operate.

Candidate fidelity ladder: global ambient/daylight → analytical local sources with distance falloff → direct visibility rays → room/portal transmission and approximate bounce → cached directional probes and volumetric attenuation → optional advanced host integration. Opaque walls block direct light; open doors admit it; reflected light illuminates some areas outside direct line of sight. Do not use unrestricted diffusion that leaks through sealed walls. Glass transmits light while blocking bulk air and liquid flow. Smoke, clouds, fog and water attenuate or scatter light; surface absorption can contribute energy to thermal state.

Light data may use a scalar gameplay brightness, photometric illuminance, radiometric irradiance or multiple channels. Do not assume lux and W/m² are interchangeable: solar/thermal modules need radiometric energy or a declared approximation. Ecology may use a photosynthetically relevant band. For efficient updates, use static cached geometry, dirty source regions, portals, coarse probes and batch visibility queries. Gameplay can sample lighting for stealth, crop growth, solar generation, magical darkness and exposure.

### 18.2 3D spatial sound

The acoustics module publishes sound events, paths, directional information, attenuation and optional frequency bands and delays, distinct from actual waveform playback. Baseline sound uses distance and source position; richer modes include geometry occlusion, material transmission/muffling, portal propagation, diffraction approximations, reflections, reverberation, medium-specific speed and attenuation, Doppler and structural transmission.

Unlike light, acoustic propagation needs a medium and can travel through solids and around obstacles; vacuum blocks ordinary airborne sound. A player closing a door changes the path and muffling of a machine sound; enemies may still hear a quieter sound through a wall or via an open corridor. An underwater sonar event uses water rather than air propagation. Compute acoustic power/intensity or band energies in linear units before converting to decibels, not by summing decibel values directly.

Prefer events plus listener/region queries and cached propagation paths to a continuously updated dense 3D waveform field. Support AI audibility, threat detection, animal response, noise masks, sensors and acoustic spells. The host audio system handles panning/HRTF, mixing and playback. Share ray traversal, material intersections, room graphs, cache invalidation and spatial indexing with the light module, but keep acoustic and optical solvers distinct.

## 19. Influences, items and magic

### 19.1 Spatial operations

A source or sink may be attached to an entity, item, projectile, surface, path, volume or domain. Its descriptor includes position/orientation, shape, target channel/resource, strength/rate, falloff, duration, occlusion rules, motion, ownership and resource budget. It may publish continuous influence or request a one-shot transfer/transformation. The same interface supports a campfire, radiator, magic sword, fan, pump, sunlight, rainfall emitter and pollution source.

### 19.2 Game-defined causes with shared consequences

| Mechanic | Engine operations and natural consequences |
|---|---|
| Fire sword (Link-like) | Attached radiative heat source; warms wielder and nearby objects, potentially melts snow or ignites fuel. |
| Ice arrow | Removes thermal energy, freezes available water or conjures configured ice; solid ice modifies geometry and flow. |
| Firewall spell | Emits heat/light and initially sustains combustion; drives buoyancy, may ignite dry grass and produce smoke depending on fuel. |
| Water ball | Extracts ambient liquid/vapour/soil moisture, moves it into a projectile or creates additional mass if allowed. |
| Rain spell | Transfers atmospheric/reserve water or explicitly conjures precipitation, which fills containers and wets terrain. |
| Silence spell | Modifies acoustic source or propagation rules; does not have to affect airflow or light. |

The engine must not assume spells are physically possible. It enforces the declared game rules, then computes their consequences using whatever modules are active.

### 19.3 Future resource-dependent magic

This is an optional game design direction, not a required core feature. Spells may require environmental resources and mana. A water ball in dense mist is easier than in a dry desert because more extractable water is present; repeated extraction depletes nearby moisture. A designer may choose pure manipulation (fail or weaken when insufficient water), conjuration (pay mana for the missing mass), or a hybrid. Extraction from vapour and fog droplets may have different costs and thermal effects; maintain resource accounting if the game tracks the water cycle.

A firewall can have an initial magical budget that sustains it for X seconds. After that, it consumes eligible surrounding fuel at a rate defined by combustion, or needs a continuing mana supply. On bare stone it goes out; on dry vegetation it may persist and spread; wet grass resists ignition. Magic-supplied energy or fuel is explicitly registered, not a numerical loss or untracked resource. The engine provides source lifetimes, resource transactions, transformations and sampling; the host decides spell balance, costs, limits and presentation.

### 19.4 Source discovery and persistent effects

Magic uses the phenomenon support model ([§14.4](#144-distinct-extents-of-a-phenomenon)), swept/interval contributions ([§12.2](#122-communication-contracts)), evidence-aware discovery (§§4.2, 6) and transfer reservations ([§11.2](#112-transfer-constraints-and-transactions)). For example, a water spell first establishes accessible extractable moisture; if the search is incomplete, it cannot treat inaccessible matter as freely available. A moving fire sword leaves emitted heat, smoke and established ignition in the affected world, rather than carrying those consequences away. Conjuration is an explicit game-defined source ([§19.3](#193-future-resource-dependent-magic)).

## 20. The reference game world

### 20.1 World concept

The proposed reference game is an open-ended, reactive world where players can survive, build, engineer, explore and modify their surroundings. It combines environmental simulation, construction and destructibility, industrial transport, long-term ecological consequences and optional resource-based magic. A working title, visual style, camera, player progression, combat system and narrative have not been selected. Voxel-like construction and traditional mesh-based play are both valid host implementations; the reference prototype should demonstrate the same core working with both.

The world should reward understanding rather than memorizing a separate rule for every object. A sheltered room feels warmer because airflow and radiation differ. Water runs downhill and seeks equilibrium. A pipe remains full when closed. Smoke travels through an opening. An object can carry its own local spatial state. The player can use both realistic engineering and fictional abilities to produce meaningful changes.

### 20.2 Gameplay pillars

| Pillar | Player experience |
|---|---|
| Reactive survival | Shelter, warmth, water, breathable air, exposure, light and smoke matter. |
| Construction and engineering | Build walls, barrels, reservoirs, dams, pipes, factories, vehicles and independently moving structures. |
| Industrial automation | Collect, route, store, transform and consume resources; design networks with bottlenecks and capacity. |
| Environmental agency | Deforest, restore, irrigate, flood, drain, divert or shelter land; observe long-term effects. |
| Elemental/magical interaction | Use items and spells as legitimate sources of environmental change, with optional environmental resource costs. |
| Discovery and systems mastery | Combine existing mechanics to invent solutions; inspect and learn the world's cause-and-effect rules. |

### 20.3 Example play scenarios

**Early shelter.** A player builds a cabin and lights a fire. Temperature rises, wood and stone store heat, smoke accumulates near the ceiling. Opening a window changes ventilation, heat loss, light and sound. Windbreak trees reduce exposure. A barrel outside collects rain; a roof and gutter increase collection. With a minimal module set the same scene still works as an ordinary survival-game shelter.

**Hydraulic engineering.** A player builds an irregular reservoir out of blocks, pipes it to a lower tank, and watches water levels equalize according to pressure and elevation. Pipes hold water. A valve can isolate a segment; a leak spills onto terrain. A wind-powered pump lifts water uphill. A freezing night can restrict a pipe; heat thaws it. A dam retains water, and an irrigation channel redistributes it to farmland.

**Factory and smeltery.** Players extract ore, split belts into manufacturers, supply water and lava from custom reservoirs, store energy in batteries and route products through mergers and storage. Waste heat warms nearby rooms; smoke needs ventilation; a blocked output creates upstream congestion. A fictional shrinking conduit may carry unusual cargo. Machinery can create light and sound that are detectable by gameplay systems.

**Mobile construction.** A player builds a vehicle or aircraft on its own grid. Fuel tanks, a barrel, cabin atmosphere and conveyors use local domains. Turning or moving changes relative airflow and effective gravity. A damaged water tank leaks into the world and the water remains behind. Opening a cabin door exchanges air, light, sound and heat without aligning its grid to the world. A docked vehicle connects ports while retaining its domain.

**Underwater habitat.** A sealed air pocket above a moonpool stays partly dry through gas pressure. The player uses a compressor, pumps and sealed walls to maintain habitability. A puncture vents air and changes the water level. Light is attenuated underwater; sound travels differently in water and air.

**Ecological change.** Clearing a forest reduces shelter, shade and moisture retention. Diverting a river may produce downstream drought and vegetation decline over time. A player can reroute water to wasteland and enable gradual recovery when the growing conditions are suitable. Ecological feedback should be noticeable at game timescales but configurable to avoid unwanted world collapse.

**Magic and environment.** Carrying a heat-emitting sword enables cold-region travel without an immunity flag. Water magic is easier near humid air and water sources. Ice arrows can create solid ice where resources and rules permit. A firewall may ignite dry fields and create smoke/updrafts; sustained burning needs mana or fuel. Rain can suppress ignition or replenish resources. The game may use fictional causes, but their environmental outcomes follow consistent shared rules.

### 20.4 Player feedback and accessibility

Expose visual and audio cues for temperature, wind, wetness, flow, pressure, light, smoke and machinery status. Water surfaces must correspond to authoritative stored quantity and capacity; moving items should reflect transport state; smoke should follow the chosen fidelity's airflow. Optional inspection tools show tank fill, pipe contents, pressure, flow, power, resource cost, blocked routes and environmental trends. Not every value needs a numerical HUD: visible outcomes and clear failure reasons matter. Provide settings that tune simulation complexity, speed of ecological change and survival difficulty independently of visual quality where possible.

### 20.5 World-scale persistence

The player should find that distant reservoirs, networks and ecology have retained meaningful state and advanced under their configured causal/temporal obligations. Apply the independent existence and residency model ([§4.3](#43-logical-existence-residency-and-obligations)), process execution contracts ([§14](#14-process-activity-causal-scheduling-and-selective-advancement)), and persistence requirements ([§23.3](#233-streaming-and-persistence)). World scale, offline catch-up, game-day length and multiplayer remain design choices, not reasons to tie gameplay existence to camera visibility.

### 20.6 Persistent world generation and player agency

The reference world may begin with procedural terrain, regional resource budgets, watersheds, climate and ecological conditions, without instantiating every item, tree or voxel upfront. Use the detail obligations in [§4.4](#44-detail-obligations-and-procedural-worlds) and generation-order reproducibility in §12.5. A village left behind can remain connected to operating water and power networks even if its interiors are not resident. Players' dams, buried items, pollution and altered landscapes remain established facts within their configured preservation contracts.

Long-distance consequences follow causal pathways ([§14.3](#143-causal-relevance-beyond-proximity)): upstream water supplies a settlement; pollutants travel along water and air routes; wildfire affects downstream or downwind regions; a redirected river can change land suitability. The host chooses persistence obligations, setting, progression and the degree of ecological change. The engine provides the contracts and accounting to make these sandbox opportunities possible.

## 21. Host integration and developer API

### 21.1 Integration boundary

The host owns game entities, construction rules, player inputs, collisions, rigid-body physics, rendering, audio playback and gameplay presentation. Spatial Engine owns registered simulation state, resource transactions, domain transforms as supplied by the host, queries and module outputs. Ownership of actual geometry is configurable; for host-owned geometry, maintain only necessary simulation caches. Geometry changes carry versions and affected bounds and must participate in coordinated commits when immediate invariants cross owners ([§12.4](#124-coordinated-changes-across-authoritative-owners)).

A host adapter supplies world/domain transforms, geometry queries, material IDs, gravity, time, simulation activation interests, external boundary conditions, and lifecycle events. It consumes snapshots, source/flow events, geometry-change requests (e.g. ice formation, combustion damage), and diagnostics. Define which side authoritatively applies an edit to avoid feedback loops or divergence.

### 21.2 Conceptual API

The following is language-neutral C++-style pseudocode, not an implemented ABI or final interface.

```cpp
DomainId ship = CreateDomain(parent = world, transform = shipPose);
DomainId barrel = CreateDomain(parent = ship, transform = barrelPose);

RegisterChannel(Temperature, thermalDescriptor);
RegisterSubstance(Water, waterProperties);
RegisterResource(Mana, manaPolicy);

SampleResult sample = Sample(Temperature, WorldPoint(position), medium = Air);
SampleResult level = Sample(LiquidOccupancy, LocalPoint(barrel, position));
BatchSample(AirVelocity, positions, output);
QueryDomains(worldBounds);
QueryBoundaries(domain, region);
Integrate(WaterMassDensity, domain, region);

ContainerId tank = RegisterContainer(barrel, interiorShape, occupancyPolicy);
PathId pipe = RegisterPath(pathGeometry, transportPolicy);
Connect(tankOutlet, pipeInlet);

TransferRequest request { source, destination, resource, amount, path };
TransferResult result = SubmitTransfer(request);
SubmitTransformation(recipe, inputs, outputs);

InfluenceId heat = PublishInfluence(ThermalEnergy, movingSourceDescriptor);
UpdateInfluence(heat, newSourceTransform);
RemoveInfluence(heat);

SubmitWorldEdit(edit, expectedRevisions); // coordinated when needed
NotifyGeometryChanged(domain, bounds, committedGeometryVersion); // notification, not a second edit
RequestSimulationFidelity(domain, Temperature, region, fidelityRequirements);
Subscribe(domain, region, channel, callback);
GetResourceLedger(Water);
```

Queries specify coordinate space, channel and optional medium/ownership filters. Return validity, resolution, time/version and provenance when relevant so consumers can distinguish live, approximate, missing or fallback values. Expose direct typed batch access for performance-critical modules. A query may request a specific observation support or accuracy and prepare a derived read representation, but cannot implicitly request authoritative refinement. `RequestSimulationFidelity` explicitly requests a configuration change, with acceptance/defer/reject semantics under §§4.5 and 7.3.

### 21.3 Suggested data descriptors

```text
SpatialDomain: ID, parent, rigid transform, bounds, geometry provider,
               data providers, simulation policy, resource/topology references
Channel:       ID, type, unit, owner, medium, defaults, interpolation,
               merge/refine policy, error bounds, overlap policy
Resource:      ID, unit, conservation key, accounting policy, recovery policy,
               composition/identity semantics
Substance:     ID, phase, density, viscosity, capacity, transitions, material links
Container:     ID, domain, shape, ports, contents, occupancy/capacity policy
Path:          ID, domain(s), geometry, ports, allowed contents, movement policy,
               contents in transit, throughput, resistance, routing
Influence:     ID, owner, shape, pose, channel/resource, rate, duration, budget
Module:        ID, version, owned state, required/optional inputs, fallbacks,
               solver tiers, update contract, persistence and debug hooks
```

IDs should remain stable across saves; descriptors and schemas need versioning. Resource units and conversion rules must be explicit. Avoid allowing every module to mutate all data; use scoped access and transaction APIs.

### 21.4 Discovery, temporal and representation contract API

Additional conceptual calls illustrate the information model. Names and types are placeholders; a real implementation may expose provider-native handles, iterators and typed batches rather than one generic result structure.

```cpp
QueryRequirements exactFirst = {
    operation: FirstHit, authority: Authoritative,
    completeness: Complete, time: committedTime,
    onUnavailable: ReportPartial
};
HitResult hit = TraceRay(worldRay, Occupancy, exactFirst);
RegionResult water = QueryRegion(bounds, WaterMassDensity,
    filter = AccessibleWater, aggregate = SumMass, requirements);
ConnectedResult supply = FindConnected(containerPort, WaterNetwork, requirements);
NearestResult fuel = FindNearest(origin, CombustibleMaterial, requirements);
BoundsResult possibleHeat = QueryBounds(region, Temperature, requirements);

SnapshotHandle snapshot = AcquireSnapshot(channels, domains, timeRequirements);
BatchSample(snapshot, Temperature, positions, output);
PrepareObservation(snapshot, Temperature, region, queryRequirements);
ReleaseSnapshot(snapshot);

PublishContribution(HeatEnergy, support, interval, joules, contributionId);
PublishOrderedEvent(ValveChanged, time, sequence, payload);
ReservationId reservation = ReserveTransfer(request, capacityRequirements);
PrepareResult prepared = EnsureRepresentation(receiver, requiredGuarantees, support);
CommitTransfer(reservation, prepared);

EditPreparation preparedEdit = PrepareWorldEdit(edit, participatingOwners, expectedRevisions);
CommitWorldEdit(preparedEdit); // or Abort/Defer on failure
ReportDependency(module, sourceSupport, affectedSupport, revision);
ReportActivity(processId, executionMode, nextDeadline, relevanceHints);
RegisterRepresentationProvider(channel, capabilities, preservationContract);
```

`EnsureRepresentation` may return ready, pending, unsupported or an acceptable alternative, not simply force allocation of smaller voxels. Preparation and resource commit must remain valid at the same destination revision or be revalidated. Publication and transaction calls carry unique IDs and interval/order semantics where needed. Queries distinguish known absence, unsupported, unavailable, unresolved, partial and valid approximate answers. A provider advertises supported operations and guarantees; a caller can require specific accuracy/coverage/time and choose an explicit fallback. `QueryRegion` aggregates authoritative amounts without counting derived indexes as inventories. These examples do not prescribe a language or synchronous versus asynchronous host implementation.

Conceptual descriptors extend the earlier schemas:

```text
QueryRequirements: operation, spatial/observation support, domain/frame, filters, authority,
                   coordinate conversion, coverage/completeness, accuracy, time/revision,
                   budget, fallback (passive by default)
Observation: value/bound, support, provider/owner, coverage, availability,
             applicable storage/simulation resolution, accuracy, revision,
             simulation time, validity interval
RepresentationContract: supported operations, inventory/observational/structural/
                        evolutionary guarantees, error limits, valid conditions,
                        preparation/refinement and retirement rules
Contribution: producer, target, units, integrated amount, spatial support,
              interval, identity, sequence, acknowledgement/retention policy
ProcessState: activity category, execution mode, validity, last/next advancement,
              wake conditions, commitments, relevance and budget hints
CellAddress: domain, provider if needed, signed indices, axis levels / extents
WorldEdit: operation ID, participating authorities, expected revisions,
           staged changes, reservations, immediate invariants, commit status
ReproducibilityContract: logical inputs/time, configuration/versions,
                         required equality or tolerances, scope and horizon
```

Share invariant metadata at the descriptor, snapshot or provider level when possible; do not attach a large universal metadata object to every scalar in a dense kernel. Standalone numerical calls can accept explicit physical values, arrays or graphs without any world handle ([§2.4](#24-standalone-numerical-libraries)).

## 22. Precision, correctness and complete workload economics

### 22.1 Explicit error and service budgets

Choose approximations by their effects on required services. Error may be bounded in several independent dimensions. Some conditions require categorical correctness rather than small average numerical error.

| Error or guarantee | Example measurement or requirement |
|---|---|
| Spatial | Surface position or intersection distance error. |
| Temporal | Event ordering, arrival error or maximum staleness. |
| Magnitude | Temperature, pressure or concentration error. |
| Directional | Wind, flux or light direction error. |
| Conservation | Absolute and relative mass/energy drift, local and global. |
| Topological | Correct separation, connectivity and permitted routes; no accidental sealed/open transition. |
| Structural | Exact resource ownership, committed identity and edit membership. |
| Evolutionary | Bounded divergence under supported actions over a defined horizon. |
| Statistical | Stable aggregate rainfall, growth or turbulence distribution under refinement. |
| Transactional | No double spending, duplication, negative inventory or duplicate committed effects. |

Numerical tolerance depends on channel, representation, operation and consumer. An illustrative temperature tolerance might be 0.5°C and a surface tolerance 1 cm, but neither is a selected target. A thin window can seal a room even if its thickness is below solver resolution; a small average geometric error that closes an opening is unacceptable for that topology contract. An average wind error can hide the loss of a protected calm region. Use targeted tests for critical local behaviour, not just mean error. For unverified or unavailable geometry, correctness may require a partial answer or deferred edit rather than a guess.

Track guarantees across cross-resolution exchange, representation conversion and coupled modules. Accumulated error over repeated transitions and long runs matters more than a single round trip. Where a reduced model intentionally changes the physics, document its accepted gameplay behaviour rather than claiming numerical equivalence to full physics. Separate authoritative correctness tests from visual plausibility checks.

### 22.2 Complete information lifecycle cost

All represented information has a cost to create, discover, access, update, invalidate, publish, synchronize, persist, reconstruct, advance and retire. Storing a value can be cheaper than recomputing it; an analytical rule can be cheaper than storing it; a coarse summary can eliminate both work and enumeration for a particular query. More compression can be worse if it makes edits, traversal or reconstruction costly.

A conceptual workload cost is:

```text
C_total = C_construct + C_index/discover + C_query + C_modify
        + C_advance + C_publish/synchronize + C_persist/restore
        + C_maintain/retire
```

Treat memory, tail latency, frame-time spikes, accuracy, correctness and capacity as separate constraints; normalize or report costs in compatible units rather than summing unlike quantities. Record workload frequency and amortization horizon. Evaluate costs of maintaining an optimization as well as the queries it accelerates. A representation should be chosen for the complete workload and required service, not a single benchmark number.

Compare credible baseline implementations: dense arrays for small active regions, ordinary chunks, sparse bricks, hierarchical uniform tiles, exact cuboids/compositions, analytical providers, path intervals and specialized graphs. Benchmark uniform, mixed, highly fragmented, query-heavy, update-heavy, moving-domain and long-running workloads. Include cache cold/warm states, streamed regions, rebuild/compaction spikes, concurrent readers, cross-domain traversal and serialization. Profile CPU and GPU transfer/synchronization overhead, not just kernel time. Measure predictive preparation and summary/index maintenance against equivalent on-demand approaches. Avoid universal mandates for a storage backend, traversal algorithm, metadata envelope, predictive strategy or solver until measured evidence supports them.

### 22.3 Resource and fidelity budgets

Set independent host-configurable budgets for active cells, path records, memory, publication retention, geometry/topology work, query latency, simulation work and maintenance. Give providers inexpensive estimates and measured feedback for selecting representation. A high-fidelity visible region may be cheaper than a distant complicated network; allocate by obligations and workload, not arbitrary global subdivision. Prevent churn using hysteresis and minimum residency/representation lifetimes where appropriate. When budgets are exceeded, degrade only services that permit it and expose the result. The architecture permits efficient implementations but does not establish a performance result until benchmarked.

### 22.4 Contract precedence and budget failure

When obligations conflict, the application selects service priorities within its declared correctness contracts. A frame target or optimization cannot silently relax a required invariant. The following default ordering describes which classes of obligation may be sacrificed first when no solution satisfies every preference; it does not authorize breaking a lower-ranked *hard* requirement to satisfy a higher-ranked one. All required guarantees are constraints on an accepted commit.

| Priority | Obligation |
|---:|---|
| 1 | Authoritative integrity, ownership, identity and committed transactions. |
| 2 | Required conservation and categorical structural/topological correctness. |
| 3 | Required observational and behavioural guarantees, including passive observation independence. |
| 4 | Required temporal/numerical bounds and simulation deadlines. |
| 5 | Performance goals and preferred fidelity. |
| 6 | Optional speculative preparation and maintenance. |
| 7 | Cosmetic presentation quality and optional diagnostic detail. |

Applications may reorder discretionary work, choose different valid approximations and configure their required service levels. They may not override a committed guarantee by labeling it low priority. For example, if a receiver needs refinement before accepting a water transfer and memory is exhausted, preserve the source or an accountable pending inventory and reservation; do not debit the source and lose the quantity, discard the required plume shape or fabricate a complete observation. Select an alternative representation only if it meets the applicable contracts.

When a required deadline or guarantee cannot be met, attempt a cheaper valid method, drop/throttle discretionary reads or speculative work, defer a permissible operation, stall logical advancement where the host supports it, or reject the unsupported request/configuration and expose explicit degraded-service status. Keep a previously coherent state available when possible. Do not pretend that a deferred event happened, consume simulation input time without accounting for it, or silently continue with incompatible revisions. Configure and measure separate CPU/GPU/memory budgets for authoritative simulation, read/diagnostic preparation, presentation, and maintenance; isolation may be logical rather than dedicated hardware. If strict real-time timing and required correctness cannot both be supported, the host must explicitly handle that failure. See [§4.5](#45-observation-independence) for observation independence, [§7.3](#73-required-refinement-and-predictive-preparation) for required preparation and [§12.4](#124-coordinated-changes-across-authoritative-owners) for coordinated commits.

### 22.5 Independent scaling dimensions

Addressable extent and actual represented population are different costs. A huge unallocated world can be cheap; a tiny heavily edited world can be expensive. Benchmarks must vary these independently rather than extrapolating from address capacity alone.

| Dimension | Vary while controlling other relevant dimensions |
|---|---|
| Logical extent | Size of addressable space, with identical local state and workload. |
| Represented population | Allocated records, unique objects and editable regions. |
| Domain population and motion | Number of independent frames, transform changes and overlap density. |
| Active process population | Active solvers, scheduled deliveries, couplings and event rates. |
| Query workload | Sample volume, filters, ray length, result selectivity and read concurrency. |
| Edit workload | Edit rate, locality, topology changes and coordinated-owner conflicts. |
| Connectivity | Number of nodes/edges, graph cycles, split/merge churn and cross-domain links. |
| Property complexity | Number and resolution of independent channels and cross-property accesses. |
| Interaction density | Contributions, transfers, contention, required preparation and publications. |
| Fragmentation | Repeated edits, restored uniformity, index degradation and retained exceptions. |
| History / residency | Retained snapshots, persistence records, streamed/unavailable data and reload cost. |

For extent-only workloads, expand unused space while holding resident records, active work, query geometry/result size, coordinate representation and necessary index configuration fixed as far as practical. Report any overhead of addressing or hierarchy depth separately; no proportional allocation is expected solely from logically empty space. For population workloads, deliberately increase records/domains or active processes and report memory, latency, throughput and maintenance scaling. Distinguish output-sensitive costs (e.g. a query returning a million hits) from traversal overhead. Use controlled baseline comparisons and target hardware; no universal asymptotic or constant-time claim is made. See [§24.3](#243-benchmark-method-and-targets-to-define) for the benchmark method.

## 23. Performance, persistence and diagnostics

### 23.1 Optimization strategy

The canonical optimization criteria are in §§7, 14 and 22: minimum sufficient representations, selective advancement and total lifecycle cost. Implementation candidates include sparse/implicit tiles, contiguous active bricks, analytical providers, path intervals, surface and portal models, batched native queries, SIMD kernels and optional GPU acceleration. Profile CPU/GPU synchronization and transfer costs before adopting hardware-specific approaches. Apply per-service budgets and failure precedence from [§22.4](#224-contract-precedence-and-budget-failure); prepare/rebuild outside critical paths where safe, keeping a valid published snapshot until replacement is committed ([§7.4](#74-representation-lifecycle-and-maintenance)).

### 23.2 Candidate scheduling ranges

These are initial experimentation ranges, not performance promises or universally stable numerical steps. A solver may need internal substeps.

| System | Candidate update cadence |
|---|---|
| Broad climate | 10–60 seconds |
| Regional weather | 0.2–2 Hz |
| Slow material temperatures | 0.2–5 Hz |
| Local thermal exchange | 1–10 Hz |
| Local wind / room exchange | 2–15 Hz |
| Smoke and aerosol transport | 5–20 Hz |
| Active water flow | 5–30 Hz |
| Local detailed fluid regions | 15–60 Hz or more substeps if required |
| Ecology | Game hours/days, or aggregated growth steps |
| Logistics / manufacturing | Events, scheduled arrivals, or fixed network ticks |
| Lighting / sound | Source/geometry events; query demand for derived read-only caches; configured authoritative cadence where applicable |
| Presentation | Render/audio cadence with interpolation |

Execution modes, wake conditions and validity of analytical catch-up are defined in §14.2. Candidate cadences above are not permission to violate numerical stability or change authoritative behaviour due to passive observation ([§4.5](#45-observation-independence)).

### 23.3 Streaming and persistence

Persist domain IDs, transforms, channel state, topology/geometry references, authoritative inventories, in-transit contents, timestamps, pending transfers and reservations, contribution/event positions, module configuration and fidelity history as required, reserve totals, ledger checkpoints, reproducibility metadata, established edits, detail obligations, generator and schema versions. Cache reconstruction should not create resources. Save at a coherent commit boundary or journal transactions, including multi-owner edits and durable operation identities ([§12.4](#124-coordinated-changes-across-authoritative-owners)). A chunk or moving domain can be unloaded without deleting its inventory; the global ledger includes both loaded and unloaded state. On load, reconcile data migrations and rebuild derived caches.

For multiplayer (if selected), a server-authoritative host is a candidate; clients may interpolate or predict cosmetic effects. Networking, bandwidth and rollback policies remain open. Required repeatability and deterministic lockstep limitations are defined in [§12.5](#125-determinism-repeatability-and-reproducibility); no networking implementation is assumed.

### 23.4 Debugging and observability

Build a spatial debug viewer early. It should visualize local domain axes and overlap ownership; adaptive tiles/bricks and resolutions; channel values and vector fields; portals and network graphs; material boundaries and leaks; fluid level/capacity curves; item positions and queues; sources and sinks; light and sound paths; active/sleeping regions; and CPU/GPU/memory cost by module.

A resource inspector reports expected, accounted, active, unloaded, in-transit, reserve and pending quantities, plus explicit creation/destruction, corrections and overflow history. A transfer trace answers where a missing litre or item went. A dependency viewer shows which modules supplied inputs and which fallbacks were used. Capture replayable test scenes and transaction logs for reproducible bugs ([§12.5](#125-determinism-repeatability-and-reproducibility)). Diagnostic reads and recording obey §4.5.

### 23.5 Operational observability and maintenance

Expose per-provider query counts and traversal work, rejected/partial/unavailable results, stale observations, preparation requests, cache and index maintenance cost, active processes versus resident/presented regions, scheduled commitments, fragmentation, retained snapshots and prediction effectiveness. Inspect why a process is awake, what it is waiting for, which fallback is being used, and which causal dependency makes it relevant. Report time validity and authoritative versus derived data in the spatial debugger. Show required preparation failures and budget degradation separately from ordinary sleeping. Checkpoint requirements are in §§12.4, 12.5 and 23.3; reconstructible indexes and disposable visual information need not be saved.

## 24. Development roadmap and verification

### 24.1 Proposed implementation phases

The roadmap is organized around small vertical slices rather than implementing every abstraction before any simulation exists.

| Phase | Deliverable | Exit condition |
|---|---|---|
| 0 — Contracts and benchmark harness | Units, IDs, half-open cells, negative coordinates, conversion policies, frames, provider/authority/query contracts, capability profiles, preservation/reproducibility requirements and simple baselines | Addressing and conversion oracles, query/edit/traversal workload definitions, passive observation tests and repeatable scenes. |
| 1 — Spatial foundation | Independent transforms, nested domains, sparse fields, uniform tiles, property-independent and anisotropic representations, evidence-aware discovery, traversal, aggregation and revisioned publication | Foundation works without runtime; rotated/moving grids, negative boundaries, incomplete queries and independent compaction pass; extent/population scaling measured. |
| 1b — Interaction/runtime contracts | Required preparation, integrated contributions, ordered events, time/validity, independent process activity, basic analytical/event execution and isolated observation workloads | Short pulses and scheduled deliveries survive mixed cadences; queries do not change authoritative evolution; no state loss under preparation, publication or unloading. |
| 2 — Resource and geometry foundation | Occupancy, composable shapes or equivalents, materials, typed boundaries/topology, containers, transfers, coordinated world transactions, ledger/reserves | Resources survive split/merge, movement, unloading and injected faults; multi-owner failures and interrupted persistence recover coherently; thin barriers preserved; unavailable owners do not trigger repair. |
| 3 — First hydraulic slice | Standalone hydraulic kernels, irregular reservoirs, rain collection, filled pipe transport, valves, leaks, level display | Independent numerical tests and integrated equalization, pipe capacity, spill and uncorrected mass tests pass. |
| 4 — First thermal/air/fire slice | Standalone thermal/gas calculations, heat sources, material exchange, rooms, vents, wind, buoyancy, smoke | Cabin reacts to doors, fire and geometry with each module combination; conservation and observation independence verified at declared fidelity. |
| 5 — Industrial slice | Conveyors, storage, filters, splitters, mergers, recipes and basic power | Factory runs under congestion and unloaded/compacted state without duplication. |
| 6 — Moving and mixed-phase integration | Rotated containers, cross-domain leaks, mobile networks, gas/liquid exchange | Mobile vehicle and moonpool tests pass. |
| 7 — Light and sound | Geometry-aware light, basic indirect contribution, acoustic paths and events | Open/closed doors change sampled illumination and audibility. |
| 8 — Regional environment | Weather, evaporation, runoff, soil moisture, vegetation, reserve redistribution | Watershed responds to dams, irrigation, tree removal and recovery. |
| 9 — Reference game integration | Host adapters, construction, player feedback, items and optional magic | Player can combine modules in a cohesive sandbox demonstration. |
| 10 — Hardening | Profiling, edit/restore stress, persistence, representation maintenance, selective advancement, measured optional prediction/optimization, documentation | Agreed end-to-end workload, correctness and recovery budgets pass on target hardware. |

Independent domains, resource ownership and boundary representation should be designed early. Motion/rotation support in the foundation need not wait for advanced moving-fluid solvers. Light and sound can be developed in parallel once geometry and topology contracts stabilize. Actual order may change based on prototype results.

### 24.2 Subsystem acceptance tests

| Test | Setup / action | Expected result |
|---|---|---|
| Domain movement | Rotate and move a barrel nested in a vehicle | World/local observations remain compatible; no global resampling of unchanged local geometry. Coordinate arithmetic and conversion policies are tested separately in §24.4. |
| Overlap ownership | Place sealed tank and cabin inside atmosphere | No double-counted gas or liquid; physical occupancy respects boundaries. |
| Exact compaction | Uniform temperature over many cells | Compacts and refines to identical values and conserved state. |
| Approximate coarsening | Non-uniform thermal/water field | Integrated mass/energy preserved to configured tolerance; lost detail is not falsely reconstructed. |
| Mixed resolution | Flow crosses fine/coarse interface | Same integrated transfer debited and credited; no gaps or double counts. |
| Thin barrier | Thin pane within coarse air grid | Sealed airflow remains blocked; light can transmit when enabled. |
| Irregular tank | Five layers totaling 360 m³; add 100 m³ | Surface reaches 2.5 m; pressure and rendered fill agree. |
| Basin connectivity | Two basins separated by ridge | No premature shared surface; spill occurs at connecting elevation. |
| Pipe inventory | Fill 10 m × 0.1 m pipe, isolate and break it | Up to ~78.54 L available from pipe itself; mass transferred to environment. |
| Hydraulic head | Connect two vented tanks with unequal levels and primed pipe | Net flow toward lower head, decreases as heads equalize, no oscillatory mass creation. |
| Rain capture | 10 mm/h × 1 m² × 2 h, perfect efficiency | 20 L collected; roof blocks direct rain; overflow accounted. |
| Tilted barrel | Rotate sealed partly full container | Surface follows gravity and quantity stays fixed; open variant spills if above outlet. |
| Moonpool | Submerged air pocket, then open air leak | Gas and water pressure interact; flooding increases as air escapes. |
| Reserve recovery | Deactivate detailed liquid/smoke region | Contents transferred into valid coarser field or reserve, not lost. |
| Full reserve | Add recovery quantity exceeding capacity | Explicit overflow/bleed-off, no unlogged deletion or endless reconciliation loop. |
| Empty reserve deficit | Inject known missing mass into audit scenario with empty reserve | Exactly one repair entry restores expected accounted total, then gradual redistribution. |
| Excess and concurrency | Inject duplicate amount; run simultaneous transfers | Excess detected/corrected; no double spending or negative inventory. |
| Disabled modules | Toggle thermal, smoke, atmosphere independently | Documented fallbacks; surviving state remains valid and conserved. |
| Fire/ventilation | Fire in closed cabin; open vent; change wind | Heat/smoke follow enabled module behaviour and boundary changes. |
| Light and sound | Source behind wall; open door | Direct occlusion, indirect light and acoustic paths change appropriately. |
| Factory congestion | Stop downstream manufacturer | Belt and buffers fill; upstream production blocks; items remain accounted. |
| Shrink transport | Send unique item through compact conduit | Effective occupancy changes; identity and original properties preserved on exit. |
| Moving leak | Break a tank on moving vehicle | Water enters world space and remains behind while vehicle moves. |
| Persistent state | Unload, save, reload active transport network | In-transit contents, timing, ledger totals and identifiers remain consistent (see coordinated-edit fault tests in [§24.4](#244-foundational-acceptance-tests)). |
| Ecology | Remove forest or divert irrigation | Local drag/moisture/growth respond over time without hardcoded biome conversion. |
| Resource magic | Extract water from mist vs dry air; cast timed firewall | Mana/resource costs follow rules; local water is debited; fire persists only with allowed supply. |

Test each module alone and in combinations. Include seeded transfer/edit sequences, adversarial topology splits/merges, high-velocity motion and long-duration drift. Measure raw conservation with automatic reconciliation disabled, then test reserve policies independently with deliberate fault injection ([§10.5](#105-availability-aware-reconciliation-and-correction-durability)). Verify invariants after every transaction in debug builds; profile optimized builds separately.

### 24.3 Benchmark method and targets to define

Establish target hardware, software builds, numeric tolerances, fidelity configurations and workloads before making performance claims. The independent scaling axes are specified in [§22.5](#225-independent-scaling-dimensions); measure the complete lifecycle cost in §22.2. For each benchmark, record setup/seed, input ordering, platform and versions, data population and active population, cache cold/warm conditions, correctness oracle, error budget, observation configuration, reconciliation setting, and repeat count. Compare candidate adaptive representations against credible simple baselines (dense grids, direct traversal, ordinary chunks or explicit reference transport as appropriate). Include both steady-state throughput and costly transitions such as edits, rebuilds, fidelity changes, save/load and failures.

Report query throughput and latency distributions, memory per useful represented/active record, compression ratio, edit/topology rebuild and cross-domain costs, CPU/GPU and synchronization time by module, ledger overhead, active-region/container/edge/item limits, save/load cost, numerical drift, categorical invariant failures and optional preparation cost/benefit. Measure repeated runs and variability; report missing data and limitations rather than hiding failed workloads. Define required behaviour/tolerance by operation, not one global average. Separate performance runs from diagnostic-heavy runs, and test observation independence deliberately rather than assuming instrumentation is free. Record raw conservation residuals with repair disabled. No specific throughput, memory or latency budget is finalized here.

### 24.4 Foundational acceptance tests

These complement the subsystem scenarios above and centralize foundational acceptance tests. They are proposed tests, not completed experiments. Define precise workloads, reproducibility level and tolerances during implementation; preserve categorical invariants regardless of the chosen numerical budget.

| Test | Setup / action | Expected result |
|---|---|---|
| Standalone foundation | Build and query geometry with all simulation and accounting modules absent | Discovery and supported editing work without mandatory runtime or environmental allocations. |
| Standalone numerical routines | Calculate heat exchange and hydraulic flow with explicit inputs; no world handle | Correct results against simple analytical references, no required spatial/ledger/runtime allocation ([§2.4](#24-standalone-numerical-libraries)). |
| Half-open boundaries | Query exact positive/negative faces, points immediately below zero, ray origins and simultaneous crossings | Mathematical floor and declared contact/tie semantics agree across traversal, edits and aggregation ([§3.6](#36-mathematical-addressing-and-coordinate-conversion-contract)). |
| Coordinate conversion and overflow | Convert rotated/scaled domains, exact dyadic indices, centers and out-of-range positions | Exact or explicitly bounded/rounded/rejected results; no silent wrap or aliases ([§3.6](#36-mathematical-addressing-and-coordinate-conversion-contract)). |
| Anisotropic resolution | Compact a uniform thin smoke layer and refine one axis only | Required gradients/support survive; no unnecessary axis subdivision ([§5.1](#51-resolution-hierarchy)). |
| Property independence | Heat one corner of an otherwise uniform solid | Thermal detail changes; occupancy/material remain logically compact unless genuine dependency requires change ([§5.3](#53-channel-independence-and-storage-states)). |
| Resolution mismatch | Sample a coarse thermal field at a submillimetre address | Interpolation/support and accuracy reported; precise coordinates do not imply finer physics or trigger simulation change ([§5.5](#55-independent-resolution-and-accuracy-dimensions)). |
| Passive observation and query order | Replay identical initial state/inputs with zero, ordinary and heavy reordered queries | Equivalent committed history and resources under declared reproducibility contract ([§4.5](#45-observation-independence)). |
| Diagnostic stress | Add recording/overlay load while holding inputs and fidelity policy fixed | Optional read work may throttle or stall logical progress; no hidden authoritative numerical change (§§4.5, 22.4). |
| Generation order | Resolve same seeded regions in different orders, including shared borders | Established features, resources and edits agree; unrelated queries do not change random streams ([§12.5](#125-determinism-repeatability-and-reproducibility)). |
| Multi-owner edit failure | Inject failure after staging one participant in a hull breach | Previous coherent committed state or valid pending operation; no half-applied change ([§12.4](#124-coordinated-changes-across-authoritative-owners)). |
| Interrupted multi-owner persistence | Interrupt save/commit at each durable stage; reload/replay | Old or fully committed new state; no duplicate transfer or event ([§12.4](#124-coordinated-changes-across-authoritative-owners)). |
| Typed topology | Paint glass opaque, open door, then break it | Only affected relationship types change; airflow, light, sound and navigation obey separate rules ([§8.2](#82-typed-topological-relationships)). |
| Required work under exhausted budget | Deny receiver preparation or a required commit dependency | Preserve ownership, reservations and required invariants; explicit defer/reject, no silent loss ([§22.4](#224-contract-precedence-and-budget-failure)). |
| Any-hit vs first-hit | Ray crosses an unavailable segment before a verified wall | Any-hit can establish existence; first-hit reports uncertainty and does not falsely verify the wall as nearest. |
| Coarse-first discovery | Search a large uniform or empty region with localized qualifying exceptions | Skip proven irrelevant regions, find all required matches with correct completeness; compare cost to baseline. |
| Regional aggregation | Overlapping occupancy descriptions and distinct resource providers | Exact union coverage and authoritative inventory counted once, or explicit bounded/partial answer. |
| Provider authority | Evict a derived pressure cache and recreate it | No water mass is recovered, lost or duplicated. |
| Unavailable audit owner | Unload a tank; make its inventory summary unavailable while reserve is empty | No deficit injection until complete authoritative audit; diagnostic indicates incomplete coverage. |
| Representation guarantees | Equal-energy stratified vs uniform rooms; open high/low vents | Preserve applicable gradients or reject/refine; demonstrate declared observational/evolutionary accuracy. |
| Composed edit identity | Intersect two independently editable beams; remove one, then restore | Remaining beam unchanged, union correct, ownership/edit identity preserved. |
| Required preparation | Concentrated plume enters a coarse aggregate room | Preserve required concentration/support before commit; if preparation fails, accountable pending state remains. |
| Short contribution | 8 kW heat pulse for 200 ms between 1 s thermal observations | 1,600 J delivered exactly once under configured accounting; no lost pulse. |
| Ordered transitions | Brief valve opening and closure between slow consumer steps | Correct ordered interval behaviour or declared approximation; no lost/duplicated transfers. |
| Time and snapshot compatibility | Sample moving domain with stale geometry/topology/inventory revisions | Valid compatible snapshot selected, bounded fallback reported or request deferred; no unmarked inconsistency (§§12.1, 12.4). |
| Steady transport | Tank inflow equals outflow; add contaminant upstream | Level constant while contaminant and energy transport continue; pressure solve may be reused. |
| Analytical advancement | Constant-speed belt; block output then unblock | Correct arrival times/spacing, schedule invalidation and preserved item order. |
| Source extents | Move heat source through terrain and remove it | Source moves; previously emitted contributions and established heated/ignited state persist. |
| Causal relevance | Distant dam supplies active town while nearer unrelated region is idle | Required supply continues within its service guarantees; irrelevant work may sleep. |
| Predictive preparation | Compare approaching front with/without bounded lookahead | Required transfer accuracy remains; measure wasted preparation and net cost/latency, adopt only if justified. |
| Procedural detail | Resolve unvisited village, then save edits and unload/revisit | Generated detail consistent with established totals; committed hidden items, damage and contamination preserved. |
| Edit/restore fragmentation | Seeded large scattered edits, reverse them, perform bounded maintenance | Physical state restored exactly where required; measure recovery of storage and query performance. |
| Error localization | Protected calm region or localized high gradient under coarse solver | Targeted error checks detect significant local deviation despite good global averages; categorical boundary tests are in §24.2. |
| History retirement | Hold snapshot across rebuild, then release and retire | Old reader sees coherent state; stale data cannot masquerade as current; memory reclaimed per policy. |
| Repeated representation switching | Alternate valid fine/coarse forms under the same inputs for many cycles | Bound cumulative error and raw resource drift; preserve declared identity/order and behavioural guarantees (§§7.1, 22.1). |
| Expanded empty world | Increase logical unused extent with unchanged resident population and local workload | Measure address-only overhead separately; no proportional allocation solely from empty extent ([§22.5](#225-independent-scaling-dimensions)). |
| Represented/active population scaling | Increase actual records, domains or processes while holding extent fixed | Report independent scaling curves, memory, throughput and tail latency against baseline ([§22.5](#225-independent-scaling-dimensions)). |
| Audit idempotency | Replay a completed correction after save/restart | Same correction not applied twice; total and repair history remain consistent. |

Benchmark procedure and reporting are defined in §24.3. Include full, partial and unavailable cases, not just freshly built resident worlds. Tests here and in [§24.2](#242-subsystem-acceptance-tests) are a proposed acceptance catalog; selected profiles run only applicable tests.

## 25. Open decisions and risks

### 25.1 Major design decisions still open

| Topic | Proposed direction / unresolved question |
|---|---|
| Implementation language and host engines | No language, engine integration or target platform selected. |
| Storage backend | Benchmark hierarchical sparse tiles/bricks, octrees, VDB-like structures and hashed chunks. Avoid premature commitment. |
| Coordinate representation | [§3.6](#36-mathematical-addressing-and-coordinate-conversion-contract) defines ownership/conversion semantics; choose numeric types, ranges, world origin strategy, scaled-domain support and disconnected-space handling. |
| Physical overlap | Decide ownership/masking representation and conservative exchange at moving interfaces. |
| Solver choices | Choose low-cost conservative approximations for each module; no universal solver. |
| Reserve overflow | Required bleed-off; proposed default is closed-world environmental redistribution, with explicit open-world export option. Decide exact caps, release rates and emergency buffering. |
| Reconciliation | Empty-reserve gate accepted; define audit intervals, tolerances, excess correction, severe-error policy and eligibility. |
| Atmosphere/world boundary | Decide finite atmosphere/ocean inventory, external sunlight/space radiation, planet vs flat world, and closed/open resource policies. |
| Geometry edits | Decide how enclosure discovery, dynamic destruction and transfer ownership interact with host physics. |
| Fluid fidelity | Define initial support for partial pipe fills, gas pockets, mixing, slosh, siphons and pressure transients. |
| Multiplayer | Single-player first vs server-authoritative from outset; choose application-specific reproducibility/lockstep/rollback requirements ([§12.5](#125-determinism-repeatability-and-reproducibility)). |
| Game design | Title, setting, progression, camera, construction representation, magic restrictions and difficulty remain open. |
| Ecosystem scope | Decide depth of groundwater, soil, salinity, erosion, nutrients and plant reproduction. |

### 25.2 Principal technical risks

- **Cross-resolution and cross-domain exchange:** fluxes and geometry may not align; use conservative transfer interfaces and explicit ownership.
- **Topology churn:** repeated destruction or moving domains can make enclosure detection expensive; bound rebuilds, cache and use versioned dirty regions.
- **Strong feedback and unstable solvers:** fire/oxygen/heat/air, gas/liquid and hydrology/ecology loops need bounded coupling and stable time steps.
- **Resource ledger hiding bugs:** repair can preserve global totals while local behaviour remains wrong; log discrepancies and test local conservation separately.
- **Lossy coarsening changing gameplay:** preserve item order, arrival schedules, barriers and relevant gradients; clearly define what may be approximated.
- **Unbounded simulation scope:** use vertical slices and avoid implementing every future module upfront; reserve high fidelity for justified cases.
- **Excessive generalization:** share interfaces and reusable mechanisms, not one storage structure or solver for every domain. Prefer small implementations proven by real workloads.
- **Visual/simulation divergence:** ensure visual water levels, smoke, lighting and conveyor items represent authoritative state or clearly declared cosmetic approximations.

### 25.3 Specification limits

No numerical solver, storage structure, performance benchmark, material database or working engine has been implemented or verified as part of this document. Equations and example quantities illustrate proposed mechanics under stated assumptions. Reference games identify intended experiences, not factual claims about their internal technology. Exact module boundaries, API names, scheduling intervals, closed-world overflow defaults, roadmap order and proposed reference-game pillars are synthesized design recommendations rather than finalized implementation decisions. The optional resource-dependent magic and shrink technology are future game mechanics, not required core laws.

### 25.4 Foundational architecture decisions to validate

| Decision | Candidate direction / unresolved detail |
|---|---|
| Query contracts | Exact/partial/bounded result model; which query families are mandatory in the first provider; deadline behaviour. |
| Authority and publication | Choose snapshot/transaction mechanisms, revision granularity, participant coordination and retained-reader strategy implementing §§4 and 12.4. |
| Observation isolation | Choose independent budget enforcement, read-only preparation and explicit fidelity policy ([§4.5](#45-observation-independence)). |
| Anisotropic and independent properties | Choose provider layouts, shared hot blocks and cross-property sampling strategy ([§5](#5-adaptive-spatial-storage-and-field-model)). |
| Reproducibility | Define per-module equality/tolerance, random key scheme, reduction ordering and replay metadata ([§12.5](#125-determinism-repeatability-and-reproducibility)). |
| Capability packaging | Determine library/module boundaries, standalone numerical interfaces and host-supplied scheduling ([§2](#2-system-architecture)). |
| Spatial composition | Exact cuboids, constructive geometry, masks and exceptions; flattening thresholds and editable-identity retention. |
| Preservation | Supported operations, error and evolution horizons per channel; categorical invariants and refinement gates. |
| Temporal retention | Clock mapping, event ordering, integration intervals, history/checkpoint budgets and unloaded catch-up semantics. |
| Process execution | Analytical/event validity, wake conditions, coupling strength, scheduling deadlines and fallback behaviour. |
| Causal relevance | Start from explicit dependencies and bounded hints; validate benefit before building wider prediction graphs. |
| Predictive preparation | Candidate optimization, not a correctness dependency; establish cost/benefit and speculation budget. |
| Representation maintenance | Fragmentation metrics, incremental rebuild/retirement thresholds and long-term stress budgets. |
| Procedural detail | Which facts are established versus unresolved/disposable, generator migration rules and allocation from aggregates. |
| Workload economics | Select hardware, workloads, independent scaling axes, service thresholds and failure handling ([§22](#22-precision-correctness-and-complete-workload-economics)); avoid unvalidated universal backend and metadata requirements. |

The primary new risks are over-generalized APIs, expensive index maintenance, unbounded metadata/history, speculative preparation overhead and treating uncertain evidence as definite state. Mitigate with a minimal implementation, explicit contracts, provider-specific fast paths and measured expansion. The architecture defines intended guarantees; it does not assert they have already been implemented.

## 26. Glossary and design references

| Term | Meaning |
|---|---|
| Spatial domain | Independent reference frame with local spatial state, optionally nested/moving. |
| Field/channel | Typed spatial property exposed through a common interface. |
| Medium | Physical or fictional substance/region to which a sampled property applies. |
| Topology | Connectivity and separation relationships independent of grid alignment. |
| Portal | Opening or connection between regions. |
| Resource | A trackable quantity or identity with units and accounting rules. |
| Container | Owner of contents with capacity and admission constraints. |
| Pathway | Spatial transport route with ports, movement rules and optional contents. |
| Flux | Quantity transferred per unit time or across an interface. |
| Restriction/prolongation | Transfer of representation between fine and coarse resolutions. |
| Environmental reserve | Accounted non-spatial inventory awaiting natural redistribution. |
| Reconciliation | Explicit repair of an audited difference between expected and accounted totals. |
| Fidelity | Spatial, temporal, numerical or representational detail. |
| Emergence | Higher-level behaviour arising from interactions of simpler rules. |
| Authority | Designated source of a fact or resource within its scope. |
| Evidence / coverage | What a query establishes, for which support and with what completeness. |
| Representation contract | Declared observations, inventory, structural and supported behavioural guarantees. |
| Logical existence | State defined by records or rules independent of allocation/residency. |
| Established detail | Committed facts and consequences that must be retained. |
| Unresolved detail | Finer facts not yet established; can be generated within existing constraints. |
| Disposable detail | Explicitly regenerable or discardable information. |
| Steady state | Stable observable quantities despite potentially ongoing processes. |
| Contribution | Integrated influence over an interval and spatial support. |
| Publication | Exposing a committed state/revision to consumers. |
| Required preparation | Establishing sufficient representation before an operation commits. |
| Predictive preparation | Optional lookahead to prepare likely future work. |
| Causal relevance | Importance arising from dependencies, movement, commitments or consequences rather than proximity alone. |
| Fragmentation | Overhead of a representation accumulated through edits or lifecycle churn. |
| Passive observation | A read that does not change authoritative evolution ([§4.5](#45-observation-independence)). |
| Observation support | Point, line, region or footprint to which a returned value applies. |
| Anisotropic resolution | Independently selected cell dimensions along axes. |
| Half-open cell | Region that includes lower boundaries and excludes upper boundaries for unique grid ownership. |
| Coordinated world transaction | A coherent commit across participating authoritative owners and immediate invariants. |
| Typed topology | Connectivity relationships with distinct phenomenon- or rule-specific semantics. |
| Capability profile | Selected set of services with configuration-specific requirements. |
| Reproducibility contract | Declared equality, numerical/behavioural tolerances or statistical guarantees under specified inputs/configuration. |

### 26.1 Technologies worth evaluating during implementation

These are candidate technical references, not adopted dependencies or a verified comparative study. They may be studied during implementation; no external library or project is required by this specification.

- [OpenVDB](https://www.openvdb.org/) — sparse hierarchical volumetric representation, uniform tiles and related data structures.
- [AMReX](https://amrex-codes.github.io/amrex/) — adaptive mesh refinement and multilevel simulation infrastructure.
- [EPANET](https://www.epa.gov/water-research/epanet) — hydraulic network models, tanks, pipes, pumps and valves.
- [HEC-RAS](https://www.hec.usace.army.mil/software/hec-ras/) — hydraulic and watershed modeling concepts including storage areas and flow.
- [Steam Audio](https://valvesoftware.github.io/steam-audio/) — spatial acoustic propagation and host audio integration.

Game inspirations include Minecraft and its transport/industrial mod ecosystem (including RedPower/BluePower and XyCraft), Space Engineers, Teardown, Satisfactory, Valheim and The Legend of Zelda: Breath of the Wild. No external compatibility or novelty claim is made.

---

**Foundational design rule:** a unified spatial interface is not a single world grid, a single solver or a single data representation. It is a contract that lets independent representations and independent systems coexist, exchange resources and produce consistent, believable consequences.

**End of specification v0.3.**
