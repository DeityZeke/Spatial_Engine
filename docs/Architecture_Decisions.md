# Architecture Decisions

**Companion specification:** revision 0.2 · aligned with master v0.3

**Status:** proposed design; not an implemented or validated specification.  
**Scope:** Open decision register, decision workflow and ADR template; separate from architectural requirements and experimental results.

**Authority:** [Spatial Engine master v0.3](Spatial_Engine_Design_v0.3.md) remains the overarching design reference. This document elaborates its applicable contracts; it does not supersede them. Any new implementation choices, example limits, interface shapes or algorithms here are proposals unless recorded through [Architecture Decisions](Architecture_Decisions.md).

**Master coverage:** [Master §2.1](Spatial_Engine_Design_v0.3.md#21-logical-layers-and-dependency-direction), [Master §2.2](Spatial_Engine_Design_v0.3.md#22-capability-profiles), [Master §22.2](Spatial_Engine_Design_v0.3.md#222-complete-information-lifecycle-cost), [Master §22.4](Spatial_Engine_Design_v0.3.md#224-contract-precedence-and-budget-failure), [Master §25.1](Spatial_Engine_Design_v0.3.md#251-major-design-decisions-still-open), [Master §25.2](Spatial_Engine_Design_v0.3.md#252-principal-technical-risks), [Master §25.3](Spatial_Engine_Design_v0.3.md#253-specification-limits), [Master §25.4](Spatial_Engine_Design_v0.3.md#254-foundational-architecture-decisions-to-validate).

## 1. Purpose and status

This register distinguishes the design constraints already stated in master v0.3 from implementation choices that require evidence. No implementation-level architecture decision is marked accepted merely because a candidate appears in the master or a companion document. Recorded [workload results](../benchmarks/results/README.md) inform the open decisions. The decision IDs and priority/order below are proposed organizational choices to help begin development, not finalized selections.

The master remains authoritative for intended guarantees. If a future decision conflicts with a master requirement, either reject it or explicitly revise the master and affected companions through a documented decision. Do not silently redefine a requirement in an ADR. Reference the [verification catalog](Verification_and_Benchmarking.md) for acceptance IDs; store experimental outputs separately under `benchmarks/results/`.

### Repository scope and master v0.3

[Master §25.1](Spatial_Engine_Design_v0.3.md#251-major-design-decisions-still-open) leaves implementation language and host open. The [initial project direction](decisions/Initial_Project_Direction.md) records the owner's choices for this repository and [two reference games](../games/README.md). Those choices preserve the general host contract. ADR-001 originally included managed implementations, then narrowed to C and C++.

The [foundation experiment](decisions/Foundation_Experiment.md) documents the provisional build, addressing, query and rendering choices exercised by the first playable clearing. The production decisions below remain open.

## 2. Stable design constraints (not implementation selections)

| Constraint from v0.3 | What remains undecided |
|---|---|
| Independent rotated/nested/moving domains | Coordinate storage, frame-index representation and numeric types. |
| Unique half-open aligned-grid ownership, negative floor and explicit conversions | Range, bit width, exact interchange representation, algorithms. |
| Minimum target cell size 2^-10 m (0.9765625 mm), not mandatory solver size | Maximum domain extent, native provider types and fine-scale allocation strategy. |
| Independent properties, anisotropic support and service-preserving adaptation | Backend layout, hot blocks, compaction strategy. |
| Evidence-aware reads and observation independence | Snapshot mechanism, cache/policy implementation, budget isolation. |
| Typed topology and coherent immediate edits | Graph layout, enclosure algorithm, host handoff, journal/locks. |
| Resource continuity and configurable three-tier reserve safeguards for reference world | Capacity, release/audit/correction settings, storage and numeric accounting. |
| Modular services and standalone numerical use | C/C++ split, module packaging, host adapters and runtime selection. |
| Realistic consequences and game-defined causes | Fidelity, game rules, progression and fictional mechanics. |

These constraints are master-level commitments for their applicable profiles, not proof of implementation readiness.

## 3. Open implementation decision queue

Each entry still has **open work**. ADR-001, ADR-026 and ADR-027 have agreed scope recorded below. The remaining choices are candidates to investigate. Phase labels refer to master §24.1.

| ID | Decision | Candidate directions / trade-off | Evidence or acceptance IDs | Needed by |
|---|---|---|---|---|
| ADR-001 | Language, toolchain, host and platform | [C++20, optional C, Windows first, Linux portability, custom Vulkan renderer](decisions/Initial_Project_Direction.md). Choose build tools, module boundaries and integration. | Reproducible build + small standalone kernel/query baseline | 0 |
| ADR-002 | Capability packaging and dependencies | Separate libraries, feature flags, optional host scheduler; avoid dependency cycles and mandatory allocation. | F-01, F-02 | 0 |
| ADR-003 | Numeric coordinates and units | Signed dyadic indices, fixed-point interchange, doubles, region/local offsets; choose ranges, checked operations, conversion policies and frame types. | F-03, F-04, S-01 | 0 |
| ADR-004 | Initial provider and storage backend | Dense reference plus ordinary chunks, hierarchical tiles/bricks, cuboid/exception provider or sparse alternatives. | F-05, F-06, F-16, F-32, F-36, F-37; S-03, S-04 | 0–1 |
| ADR-005 | Query service coverage and API | Exact/partial/bounded results, provider capability matrix, filters, contact/tie rules, native batch handles. | F-03, F-07, F-15–F-17 | 0–1 |
| ADR-006 | Authority, ownership and overlap | Exclusive accountable stores, masks, per-channel composition, local/host authority, moving boundaries. | F-17, F-18, S-01, S-02, S-23 | 1–2 |
| ADR-007 | Composition, editing and identity | Exact cuboids/CSG, procedural masks, sparse edits, local flattening; preserve independent edit membership. | F-21, F-32, S-06 | 1 |
| ADR-008 | Independent property layout | Anisotropic rectangular providers, isotropic tree plus slabs, separated channels vs co-located hot blocks. | F-05–F-07; complete workload comparison | 1 |
| ADR-009 | Preservation and refinement | Per-provider supported operations and tolerances; exact vs approximate transitions, required receiving preparation. | F-20, F-22, F-35, S-03–S-05 | 1–1b |
| ADR-010 | Publication and observation isolation | Immutable snapshots, versioned buffers, resolved handles, locks; separate authoritative and optional read budgets. | F-08, F-09, F-25, F-34 | 1–1b |
| ADR-011 | Clock, contributions and retention | Logical-time representation, ordered events, acknowledgement, retention/checkpoints, mixed rates and catch-up. | F-23–F-27, S-24 | 1b |
| ADR-012 | Reproducibility and procedural randomness | Per-service equality/bounds, keyed streams, event counters, reduction order, generator versions and border identity. | F-08–F-10, F-31, F-35 | 0–1b |
| ADR-013 | Activity and causal scheduling | Explicit dependencies, analytical/event/periodic execution, relevance hints, coupling and wake rules. | F-26–F-29 | 1b |
| ADR-014 | Predictive preparation | On-demand baseline vs bounded lookahead; speculation budget and cancellation. | F-22, F-30; measure net latency/cost | 1b+ |
| ADR-015 | Topology and boundaries | Typed graph or derived views; enclosure discovery, thin barriers, material transmission, localized invalidation. | F-13, S-06, S-08 | 2 |
| ADR-016 | Coordinated commits and durable recovery | Staged revisions, optimistic checks, participant locks, journal or equivalent; host collision/geometry handoff. | F-11, F-12, F-14, F-25, S-24 | 2 |
| ADR-017 | Conservation representation and audit | Resource numeric representation, regional summaries, reservation accounting, coherent revisions and tolerance. | F-17–F-19, F-38, S-05, S-17 | 2 |
| ADR-018 | Reserve deployment policy | Closed-world environmental bleed-off proposed; optional recorded export, capacity/rate/audit intervals, pending overflow and excess policy; preserve empty-reserve gate. | F-19, F-38, S-14–S-17 | 2 |
| ADR-019 | Hydraulic and mixed-phase fidelity | Level curves, head-based filled flow, occupied intervals; define partial fills, viscosity, gas pockets, slosh, siphon and transient limits. [W1](../src/README.md#settled-basins) tests a single connected owner with level inversion. [W2](../src/README.md#finite-spill) separately checks falling batches and locally active stepped surfaces. [W2b](../src/README.md#settling-a-spill) qualifies compact owners on request. [W3](../src/README.md#reversible-water-line) displaces ordered contents under a signed head. Keep the fully primed approximation bounded. | S-07–S-13, S-23 | 3, 6 |
| ADR-020 | Thermal/air/fire solver models | Lumped thermal, local gradients, procedural wind, portal pressure, sparse flow, stable feedback and fallbacks. [R10k](../benchmarks/results/README.md#combustion-feedback-in-shared-air) keeps fine movement as the combustion control. Fixed-volume oxygen deficit accounting preserves finite-source feedback. [R10l](../benchmarks/results/README.md#two-way-wall-heat-in-shared-air) shares staged convective exchange across Series and fixed-volume air. [R10m](../benchmarks/results/README.md#coupled-atmospheric-histories) keeps fine as control. [R10n](../benchmarks/results/README.md#localized-atmospheric-execution) selects local routing and exact whole-field inactivity for the headless trial. Keep scan for comparison. [R10o](../benchmarks/results/README.md#selective-atmospheric-publication) uses selective fixed-volume publication with ordered fallback. Retain full traversal and the split gas layout as experimental controls. [R10p](../benchmarks/results/README.md#prepared-atmospheric-transfers) caches six possible gas destinations per projected donor. Same-step fraction sharing remains experimental. [R10q](../benchmarks/results/README.md#regional-atmospheric-cadence) keeps residual airflow and transport cadence opt-in because local errors grow after restart. [R10r](../benchmarks/results/README.md#distributed-regional-renewal) keeps tile-weighted distribution optional. It reduces synchronized interval spikes with limited benefit for offset histories. [R10s](../benchmarks/results/README.md#incremental-atmospheric-routing) retains incremental routing as an option pending better steady tick costs. [R10t](../benchmarks/results/README.md#deferred-atmospheric-evolution) selects predicted checks for further trials with eager distributed incremental as control. Keep indexed as default. [Scale follow-up](../benchmarks/results/README.md#fire-scale-and-distribution) keeps larger pressure budgets opt-in. [R10u](../benchmarks/results/README.md#equivalent-pressure-regions) permits proposal-local sharing of immutable pressure graphs and exact same-input results. Keep inventories and interval schedules independent. [R10v](../benchmarks/results/README.md#connected-pressure-solves) keeps residual-checked separable solves opt-in for large panel-free rectangles. [R10w](../benchmarks/results/README.md#sparse-atmospheric-evolution) retains partial interval coverage as an independent experiment. New receivers relay later and timing gains depend on the workload. [R10x](../benchmarks/results/README.md#atmospheric-optimization-consolidation) selects retained gas membership for further large fine-array tests. Keep common fractions and synchronized appointments optional. [R10y](../benchmarks/results/README.md#local-shelter-and-remote-activity) selects experimental headless CombustionAir with support-local obstruction checks, equivalent pressure, retained membership and distributed predictive dense windows. Keep indexed as reference, larger budgets explicit and playable models unchanged. [R10z](../benchmarks/results/README.md#matched-air-lab-replay) favors restoring thermal pressure inputs for active shelters. Materialize committed quantities and re-evaluate future plans. Retain physical-only checkpoints for comparison. [R11a](../benchmarks/results/README.md#three-playable-atmospheres) runs all three Air Lab histories under shared edits and independent fuel accounting. Preserve legacy pairs. [R11b](../benchmarks/results/README.md#air-lab-materials) assigns material properties at cold setup and carries them with live panel owners. [R11c](../benchmarks/results/README.md#adjustable-openings) clips a sliding panel to its frame for both films and transport, retaining its full thermal mass. Single-tile counterflow remains open. [R11d](../benchmarks/results/README.md#atmospheric-boundaries) keeps mixing controls experimental and separates the pressure footprint, local inventory and world export. [R11e](../benchmarks/results/README.md#local-atmospheric-mixing) keeps interior heat and soot mixing opt-in pending bounded storage and calibration. [R11f](../benchmarks/results/README.md#sparse-atmospheric-transport) reuses fixed inventory links for enabled mixing. Adaptive neighbour checks and independent aggregation remain experiments. [R11g](../benchmarks/results/README.md#independent-oxygen-storage) selects exact oxygen grouping for further headless comparison. Keep the fixed default and limit approximate merges to experiments given accumulated local differences. [R11h](../benchmarks/results/README.md#configurable-atmospheric-advancement) retains 20 Hz as the default and exposes 12 and 10 Hz for matched-duration headless comparisons. [R11i](../benchmarks/results/README.md#block-owned-atmospheric-scheduling) retains indexed mixing by default. Local appointments help sparse tails but impose significant dense overhead. The coverage heuristic and private heat subcycling remain experimental. [R11j](../benchmarks/results/README.md#atmospheric-handoff) keeps bounded velocity reuse selectable with a fresh comparison and preserves launch defaults. | F-20, F-23, F-33, S-18, S-19 | 4 |
| ADR-021 | Industrial transport and power | Explicit items vs ordered batches, routing/arbitration, simple supply-demand vs circuit equations, output reservations. [M1a](../benchmarks/results/README.md#supported-shaft) retains one analytical motion per rigidly mounted shaft between interventions. Sparse reads benefited. With frequent complete reads the fixed control sometimes won. [M1b](../src/README.md#external-gears) reduces aligned spur gears to one coordinate, then resumes independent rotation on separation. [M1c](../src/README.md#tooth-contact) tests compressive contact with independent angles and conservative masks. [M1d](../benchmarks/results/README.md#adaptive-gear-contact) keeps automatic retention opt-in. Intact runs benefited, damaged pairs changed arrival speeds. [M1e](../src/README.md#rotor-trains) solves both interfaces against one middle rotor. Allow each interface to retain its ratio independently on qualified runs. Keep geometric contact as the default pending broader speed and impact checks. [M1f](../src/README.md#cylinder-contact) discovers pushes from attached cylinders. Keep observed ratios diagnostic. [M1g](../src/README.md#oriented-cylinders) rotates contact discovery and signed arms into each bearing frame. Use finite cylinder support when side witnesses fall outside the spans. [M1h](../src/README.md#surface-pressure) keeps the air provider separate from pressure on a moving rectangle. Account for prescribed air as external work. [M1i](../src/README.md#nested-bearings) sums angular velocities before sampling and projects one child moment onto both axes. Restrict constant inertias to compatible mass tensors. [M1j](../src/README.md#moving-head-transmission) solves peg contact in the carrier frame and accounts for load travel at the fixed support. [M1k](../src/README.md#moving-head-transmission) reflects a constrained rolling disc into output inertia. [M2a](../src/README.md#translating-blocks) separately tests translational contact and dormant reactions. [M2b](../src/README.md#disc-traction) tests friction-driven planar rolling and sliding under an axle force and couple. [M2c](../src/README.md#guided-lever) retains ideal pin slots. [M1t](../benchmarks/results/Mill_Retention.md) retains qualified crossing geometry on request. Preserve the detailed control. Larger and local angular intervals change impact timing and remain separate experiments. | F-27, S-21, S-22, S-24 | 5 |
| ADR-022 | Light and acoustic integration | Host data adapter, cached probes, rays/portals, indirect contribution, event propagation and audio integration. | F-13, S-20 | 7 |
| ADR-023 | World/environment boundaries and ecology | Finite/open atmosphere/ocean, gravity/planet model, sunlight/radiation, groundwater, soil, nutrients, seeds and ecological timescale. | S-11, S-14–S-16, S-25 | 8 |
| ADR-024 | Persistence and generation migration | Established/unresolved/disposable detail, schema versions, unloaded obligations, generator update constraints. | F-10, F-12, F-31, F-34, S-24 | 1–9 |
| ADR-025 | Maintenance and workload economics | Fragmentation measures, local rebuild, hysteresis, retirement and amortized maintenance budget. | F-32, F-34–F-37 | 1–10 |
| ADR-026 | Performance budgets and target hardware | [Current workstation first](decisions/Initial_Project_Direction.md). Define workload, latency, memory, failure policy and later low-end targets. [Open fire scaling](../benchmarks/results/README.md#open-fire-scaling) measures the effect of spacing and regrid spikes. [R8c](../benchmarks/results/README.md#sparse-atmosphere-and-summaries) and [R8d](../benchmarks/results/README.md#multiscale-air) keep sparse transport optional. Weigh pressure caching against retained memory and regrid latency. [R8e](../benchmarks/results/README.md#local-air-topology) measures local reconstruction and whole-field packing separately. [R8f](../benchmarks/results/README.md#independent-air-pages) keeps independent regional arrays optional. Local edits retain distant storage, while small workloads can take longer per tick. [R8g](../benchmarks/results/README.md#local-pressure-scheduling) compares an opt-in local pressure approximation against the full solver. Keep the two-fire 0.2–0.227 ms suggestion exploratory. [R8h](../benchmarks/results/README.md#variation-driven-condensation) tests storage selected by spatial variation and keeps the dyadic solver experimental pending locality and cost checks. [R8i](../benchmarks/results/README.md#atmospheric-history-and-local-graphs) shares unchanged patch topology across regrids. [R8j](../benchmarks/results/README.md#independent-smoke-transport) reduces carrier cells at the cost of a separate tracer graph, mapping overhead and measurable approximation error. [R8k](../benchmarks/results/README.md#plume-accuracy-and-transfer-maps) recovers the cold-start limits with oxygen-based refinement and tests reusable face mappings. [R8l](../benchmarks/results/README.md#fuel-mass-and-thermal-refinement) compares physically dimensioned inputs and late cooldown. Better agreement at local probes can coexist with substantial boundary export differences. [R8m](../benchmarks/results/README.md#boundary-heat-and-recovery) favours series mixing for further small-patch trials on cost and recovery behaviour. [R8n](../benchmarks/results/README.md#wood-fire-and-atmospheric-scale) finds similar overlap with 144 fires, expensive spread-out ticks and excess retained heat after prolonged activity. [R8o](../benchmarks/results/README.md#atmospheric-patch-storage-and-activity) keeps exact patch storage and separates experimental pressure scheduling. [R9a](../benchmarks/results/README.md#adaptive-cabin-boundaries) derives shared gas and tracer constraints from construction geometry. [R9b](../games/clearing/README.md#air-lab) advances matched independent histories for inspection. [R9c](../src/README.md#atmospheric-material-exchange) binds independent material owners to the same face geometry and keeps AirField as the reference. Rebuild thermal links when the partition or placement changes. Keep local pressure opt-in. [R10a](../benchmarks/results/README.md#atmospheric-pressure-reuse) tests cross-tick reuse separately. Keep full solves in the clients given variable savings and approximate restart. [R10b](../benchmarks/results/README.md#regional-pressure-invalidation) preserves independent regional traces but incurs substantial storage and refresh cost. Retain eight sweeps. Test exact coefficient preparation separately from approximate reuse. [R10c](../benchmarks/results/README.md#independent-atmospheric-movement) separates steady movement from passive transport. Keep projection experimental given margin sensitivity and costs under changing forcing. [R10d](../benchmarks/results/README.md#continuous-thermal-feedback) supports a 0.5% buoyancy fit for further trials. Gate adoption on shared exterior behaviour and coupled costs. [R10e](../benchmarks/results/README.md#shared-exterior-atmosphere) preserves local exports for re-entry and exposes larger differences from inventory coarsening than response fitting. Retain the extended solve as a control. [R10f](../benchmarks/results/README.md#adaptive-atmospheric-inventory) follows travelling gradients with fewer records than fine local storage but higher measured tick costs. Retain as an experimental control. [R10g](../benchmarks/results/README.md#persistent-atmospheric-addressing) retains optional persistent routing. Pair phase means fell below 200 µs with increased retained memory. Keep full rebuilding and fixed storage as controls. [R10h](../benchmarks/results/README.md#compact-atmospheric-storage) found fixed direct execution fastest on these heated and travelling cases. Compact slot runs reduce sparse metadata at some traversal cost. Keep both policies available. [R10i](../benchmarks/results/README.md#analytical-smoke-transport) retains analytical translation as a headless option for passive smoke in uniform movement. Use the numerical receiver at projected flow. [R10j](../benchmarks/results/README.md#independent-movement-resolution) keeps half-metre pressure as default. Mixed spacing cut plume cost but changed recovery. Uniform coarsening can suppress lift even with balanced inventories. Check coupled workloads before adoption. [Spatial prefix measurements](../benchmarks/results/README.md#spatial-prefix-experiment) favour shared offsets for clustered data and full coordinates for isolated records. Defer format selection. | F-09, F-14, F-30, F-36, F-37 and benchmark baselines | 0 onward |
| ADR-027 | Multiplayer and application integration | [Eventual server authority](decisions/Initial_Project_Direction.md). Decide replication, prediction, replay, rollback and network ownership details. | F-08, F-10–F-12, S-01, S-24 | before production integration |
| ADR-028 | Game identity, progression and fictional mechanics | Title, setting, visual style, camera, difficulty, construction approach, magic costs/shrink technology and player agency. | Reference game scenarios; S-22, S-26 where selected | 9 |

The queue consolidates open areas from master §§25.1 and 25.4. Revisit each entry only when its capability is in scope. Related decisions may be split if independently testable. Keep early choices reversible, including data format/version migration plans where necessary. The implementation should not wait for all 28 entries to be decided before starting bounded tests.

Use the [research questions](research/README.md) and [workload variants](Verification_and_Benchmarking.md#supplemental-workloads) to evaluate provider specialization and summaries (ADR-004, ADR-005, ADR-025), material transitions (ADR-006, ADR-009, ADR-017), conditional advancement (ADR-011, ADR-013, ADR-021) and publication costs (ADR-010, ADR-026). A technique can be economical for one provider and unsuitable for another.

## 4. Principal risks to track

- **Cross-resolution and cross-domain exchange:** fluxes and geometry may not align; use conservative transfer interfaces and explicit ownership.
- **Topology churn:** repeated destruction or moving domains can make enclosure detection expensive; bound rebuilds, cache and use versioned dirty regions.
- **Strong feedback and unstable solvers:** fire/oxygen/heat/air, gas/liquid and hydrology/ecology loops need bounded coupling and stable time steps.
- **Resource ledger hiding bugs:** repair can preserve global totals while local behaviour remains wrong; log discrepancies and test local conservation separately.
- **Lossy coarsening changing gameplay:** preserve item order, arrival schedules, barriers and relevant gradients; clearly define what may be approximated.
- **Unbounded simulation scope:** use vertical slices and avoid implementing every future module upfront; reserve high fidelity for justified cases.
- **Excessive generalization:** share interfaces and reusable mechanisms, not one storage structure or solver for every domain. Prefer small implementations proven by real workloads.
- **Visual/simulation divergence:** ensure visual water levels, smoke, lighting and conveyor items represent authoritative state or clearly declared cosmetic approximations.

Each decision record identifies affected risks, mitigation and evidence. Failure to meet a required invariant is not a performance trade-off. A candidate may be rejected for excessive lifecycle cost even if one hot loop is faster.

## 5. Decision lifecycle (proposed)

| Status | Meaning |
|---|---|
| Open | Problem and alternatives identified; no chosen mechanism. |
| Proposed | A specific candidate with context and a verification plan. |
| Accepted | Explicitly selected for a stated scope with rationale, evidence or clearly acknowledged untested risk and review conditions. |
| Rejected | Candidate evaluated and not selected; rationale retained. |
| Deferred | Capability or decision not currently needed; conditions for revisiting recorded. |
| Superseded | An earlier decision replaced by a linked new record; retain historical rationale. |

A record can be accepted for a narrow experiment without promising production adoption, but state that scope explicitly. Implementation completion is separate from decision status. Store actual experimental evidence in run records, not in the permanent decision rationale as duplicated raw output.

## 6. ADR template

Copy the following when a specific choice is ready for review. Suggested filename: `docs/decisions/ADR-XXX-short-title.md`. Update the queue with status and a relative link. Do not assign an accepted date or result unless actually decided.

```markdown
# ADR-XXX — Title

Status: Open / Proposed / Accepted / Rejected / Deferred / Superseded
Date: YYYY-MM-DD (when recorded)
Scope: capability profiles and affected modules
Master reference: v0.3 §...
Related decisions: ...

## Context and problem
What service is required? Which constraints and invariants apply?

## Options considered
For each option: design, applicability, trade-offs, implementation cost.

## Decision
Chosen option, or explicitly unresolved. Scope and assumptions.

## Evidence
Acceptance IDs, run IDs, code/configuration versions, raw results links.
If untested, state exactly what is not verified and why the decision is provisional.

## Consequences
Performance, correctness, dependencies, persistence, migration, failure modes.

## Review and rollback criteria
Conditions for revisiting, measurements still required, compatibility plan.

## History
Date and changes; superseding decision link if applicable.
```

## 7. Initial sequence recommendation

Before foundation implementation, settle a minimal experiment's language/toolchain, coordinate types/ranges, exact reference provider, supported query operations, invariants, test oracle and workload protocol. Keep arbitrary coordinate scaling, advanced composition, adaptive physics, full environmental reserves and every industrial solver outside the initial experiment unless needed to test a declared contract. The master defines long-term scope; experiments decide economical mechanisms one at a time.
