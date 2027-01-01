# Verification and Benchmarking

**Companion specification:** revision 0.2 · aligned with master v0.3

**Status:** proposed design; not an implemented or validated specification.  
**Scope:** Acceptance catalog, reproducible experimental method, performance baselines and implementation exit gates.

**Authority:** [Spatial Engine master v0.3](Spatial_Engine_Design_v0.3.md) remains the overarching design reference. This document elaborates its applicable contracts; it does not supersede them. Any new implementation choices, example limits, interface shapes or algorithms here are proposals unless recorded through [Architecture Decisions](Architecture_Decisions.md).

**Master coverage:** [Master §22.1](Spatial_Engine_Design_v0.3.md#221-explicit-error-and-service-budgets), [Master §22.2](Spatial_Engine_Design_v0.3.md#222-complete-information-lifecycle-cost), [Master §22.3](Spatial_Engine_Design_v0.3.md#223-resource-and-fidelity-budgets), [Master §22.4](Spatial_Engine_Design_v0.3.md#224-contract-precedence-and-budget-failure), [Master §22.5](Spatial_Engine_Design_v0.3.md#225-independent-scaling-dimensions), [Master §23.4](Spatial_Engine_Design_v0.3.md#234-debugging-and-observability), [Master §23.5](Spatial_Engine_Design_v0.3.md#235-operational-observability-and-maintenance), [Master §24.1](Spatial_Engine_Design_v0.3.md#241-proposed-implementation-phases), [Master §24.2](Spatial_Engine_Design_v0.3.md#242-subsystem-acceptance-tests), [Master §24.3](Spatial_Engine_Design_v0.3.md#243-benchmark-method-and-targets-to-define), [Master §24.4](Spatial_Engine_Design_v0.3.md#244-foundational-acceptance-tests).

## 1. Evidence status and method

No test or benchmark has been executed as part of these design documents. This file is the test plan, not a results report. It contains the master's 64 proposed acceptance scenarios, with stable proposed IDs for linking future test code and result artifacts. Each implemented capability must pass the applicable categorical invariants and agreed numerical/behavioural budgets. An unsupported optional capability is not a passing implementation. Record not run, blocked, pass or fail explicitly in individual run records, not in this design catalog.

Use a small independently understandable oracle, fixed inputs and a credible baseline before optimizing. Distinguish correctness (including raw conservation), reproducibility, performance and visual plausibility. A successful global ledger audit cannot prove local flow correctness. A convincing render cannot prove occupancy or conservation. A faster approximate method is not a fair replacement for an exact method unless their required service is equivalent.

## 2. Acceptance criteria and controls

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

Hard invariants (such as no duplicate committed effects, correct declared connectivity, ownership and item identity) are pass/fail. Numerical targets must be selected per test, operation, profile, time horizon and units before evaluation. A value such as 0.5°C in the master is an illustration, not an accepted tolerance. Measure localized error as well as means. Repeated fine/coarse transitions and long runs require cumulative-error checks. Compare authoritative history and commitments, not presentation output, for observation-independence tests.

### Proposed test case record

```yaml
case_id: F-08
capability_profile: to_be_defined
implementation_revision: to_be_defined
inputs_and_seed: to_be_defined
initial_state_and_versions: to_be_defined
logical_time_and_horizon: to_be_defined
fidelity_and_observation_policy: to_be_defined
oracle: to_be_defined
required_invariants: []
metrics_and_tolerances: []
fault_or_variation: to_be_defined
expected_result: to_be_defined
```

Define setup, action, oracle, required result and controlled variables. For optional module combinations, explicitly state missing-input/fallback policy. For persistence, capture committed history, outstanding commitments, and recovery state after injected interruption. For conservation, disable automatic repair during numerical tests and report local and global residuals before any correction; use separate intentional fault scenarios to test reserve safeguards.

## 3. Foundational acceptance catalog

The F-series retains the 38 scenarios of master §24.4 in their existing order. Numerical values in the master are example fixture parameters. The [first executable checks](../tests/README.md) cover parts of selected scenarios. Full scenario acceptance remains open.

| ID |  Test | Setup / action | Expected result |
|---|---|---|---|
| F-01 | Standalone foundation | Build and query geometry with all simulation and accounting modules absent | Discovery and supported editing work without mandatory runtime or environmental allocations. |
| F-02 | Standalone numerical routines | Calculate heat exchange and hydraulic flow with explicit inputs; no world handle | Correct results against simple analytical references, no required spatial/ledger/runtime allocation ([§2.4](Spatial_Engine_Design_v0.3.md#24-standalone-numerical-libraries)). |
| F-03 | Half-open boundaries | Query exact positive/negative faces, points immediately below zero, ray origins and simultaneous crossings | Mathematical floor and declared contact/tie semantics agree across traversal, edits and aggregation ([§3.6](Spatial_Engine_Design_v0.3.md#36-mathematical-addressing-and-coordinate-conversion-contract)). |
| F-04 | Coordinate conversion and overflow | Convert rotated/scaled domains, exact dyadic indices, centers and out-of-range positions | Exact or explicitly bounded/rounded/rejected results; no silent wrap or aliases ([§3.6](Spatial_Engine_Design_v0.3.md#36-mathematical-addressing-and-coordinate-conversion-contract)). |
| F-05 | Anisotropic resolution | Compact a uniform thin smoke layer and refine one axis only | Required gradients/support survive; no unnecessary axis subdivision ([§5.1](Spatial_Engine_Design_v0.3.md#51-resolution-hierarchy)). |
| F-06 | Property independence | Heat one corner of an otherwise uniform solid | Thermal detail changes; occupancy/material remain logically compact unless genuine dependency requires change ([§5.3](Spatial_Engine_Design_v0.3.md#53-channel-independence-and-storage-states)). |
| F-07 | Resolution mismatch | Sample a coarse thermal field at a submillimetre address | Interpolation/support and accuracy reported; precise coordinates do not imply finer physics or trigger simulation change ([§5.5](Spatial_Engine_Design_v0.3.md#55-independent-resolution-and-accuracy-dimensions)). |
| F-08 | Passive observation and query order | Replay identical initial state/inputs with zero, ordinary and heavy reordered queries | Equivalent committed history and resources under declared reproducibility contract ([§4.5](Spatial_Engine_Design_v0.3.md#45-observation-independence)). |
| F-09 | Diagnostic stress | Add recording/overlay load while holding inputs and fidelity policy fixed | Optional read work may throttle or stall logical progress; no hidden authoritative numerical change (§§4.5, 22.4). |
| F-10 | Generation order | Resolve same seeded regions in different orders, including shared borders | Established features, resources and edits agree; unrelated queries do not change random streams ([§12.5](Spatial_Engine_Design_v0.3.md#125-determinism-repeatability-and-reproducibility)). |
| F-11 | Multi-owner edit failure | Inject failure after staging one participant in a hull breach | Previous coherent committed state or valid pending operation; no half-applied change ([§12.4](Spatial_Engine_Design_v0.3.md#124-coordinated-changes-across-authoritative-owners)). |
| F-12 | Interrupted multi-owner persistence | Interrupt save/commit at each durable stage; reload/replay | Old or fully committed new state; no duplicate transfer or event ([§12.4](Spatial_Engine_Design_v0.3.md#124-coordinated-changes-across-authoritative-owners)). |
| F-13 | Typed topology | Paint glass opaque, open door, then break it | Only affected relationship types change; airflow, light, sound and navigation obey separate rules ([§8.2](Spatial_Engine_Design_v0.3.md#82-typed-topological-relationships)). |
| F-14 | Required work under exhausted budget | Deny receiver preparation or a required commit dependency | Preserve ownership, reservations and required invariants; explicit defer/reject, no silent loss ([§22.4](Spatial_Engine_Design_v0.3.md#224-contract-precedence-and-budget-failure)). |
| F-15 | Any-hit vs first-hit | Ray crosses an unavailable segment before a verified wall | Any-hit can establish existence; first-hit reports uncertainty and does not falsely verify the wall as nearest. |
| F-16 | Coarse-first discovery | Search a large uniform or empty region with localized qualifying exceptions | Skip proven irrelevant regions, find all required matches with correct completeness; compare cost to baseline. |
| F-17 | Regional aggregation | Overlapping occupancy descriptions and distinct resource providers | Exact union coverage and authoritative inventory counted once, or explicit bounded/partial answer. |
| F-18 | Provider authority | Evict a derived pressure cache and recreate it | No water mass is recovered, lost or duplicated. |
| F-19 | Unavailable audit owner | Unload a tank; make its inventory summary unavailable while reserve is empty | No deficit injection until complete authoritative audit; diagnostic indicates incomplete coverage. |
| F-20 | Representation guarantees | Equal-energy stratified vs uniform rooms; open high/low vents | Preserve applicable gradients or reject/refine; demonstrate declared observational/evolutionary accuracy. |
| F-21 | Composed edit identity | Intersect two independently editable beams; remove one, then restore | Remaining beam unchanged, union correct, ownership/edit identity preserved. |
| F-22 | Required preparation | Concentrated plume enters a coarse aggregate room | Preserve required concentration/support before commit; if preparation fails, accountable pending state remains. |
| F-23 | Short contribution | 8 kW heat pulse for 200 ms between 1 s thermal observations | 1,600 J delivered exactly once under configured accounting; no lost pulse. |
| F-24 | Ordered transitions | Brief valve opening and closure between slow consumer steps | Correct ordered interval behaviour or declared approximation; no lost/duplicated transfers. |
| F-25 | Time and snapshot compatibility | Sample moving domain with stale geometry/topology/inventory revisions | Valid compatible snapshot selected, bounded fallback reported or request deferred; no unmarked inconsistency (§§12.1, 12.4). |
| F-26 | Steady transport | Tank inflow equals outflow; add contaminant upstream | Level constant while contaminant and energy transport continue; pressure solve may be reused. |
| F-27 | Analytical advancement | Constant-speed belt; block output then unblock | Correct arrival times/spacing, schedule invalidation and preserved item order. |
| F-28 | Source extents | Move heat source through terrain and remove it | Source moves; previously emitted contributions and established heated/ignited state persist. |
| F-29 | Causal relevance | Distant dam supplies active town while nearer unrelated region is idle | Required supply continues within its service guarantees; irrelevant work may sleep. |
| F-30 | Predictive preparation | Compare approaching front with/without bounded lookahead | Required transfer accuracy remains; measure wasted preparation and net cost/latency, adopt only if justified. |
| F-31 | Procedural detail | Resolve unvisited village, then save edits and unload/revisit | Generated detail consistent with established totals; committed hidden items, damage and contamination preserved. |
| F-32 | Edit/restore fragmentation | Seeded large scattered edits, reverse them, perform bounded maintenance | Physical state restored exactly where required; measure recovery of storage and query performance. |
| F-33 | Error localization | Protected calm region or localized high gradient under coarse solver | Targeted error checks detect significant local deviation despite good global averages; categorical boundary tests are in §24.2. |
| F-34 | History retirement | Hold snapshot across rebuild, then release and retire | Old reader sees coherent state; stale data cannot masquerade as current; memory reclaimed per policy. |
| F-35 | Repeated representation switching | Alternate valid fine/coarse forms under the same inputs for many cycles | Bound cumulative error and raw resource drift; preserve declared identity/order and behavioural guarantees (§§7.1, 22.1). |
| F-36 | Expanded empty world | Increase logical unused extent with unchanged resident population and local workload | Measure address-only overhead separately; no proportional allocation solely from empty extent ([§22.5](Spatial_Engine_Design_v0.3.md#225-independent-scaling-dimensions)). |
| F-37 | Represented/active population scaling | Increase actual records, domains or processes while holding extent fixed | Report independent scaling curves, memory, throughput and tail latency against baseline ([§22.5](Spatial_Engine_Design_v0.3.md#225-independent-scaling-dimensions)). |
| F-38 | Audit idempotency | Replay a completed correction after save/restart | Same correction not applied twice; total and repair history remain consistent. |

## 4. Subsystem acceptance catalog

The S-series retains the 26 scenarios of master §24.2 in their existing order. Physical examples should be checked under their stated assumptions (e.g. settled freshwater, vented tanks, primed path). The [clearing tests](../tests/README.md) exercise early subsets. Full scenario acceptance remains open.

| ID |  Test | Setup / action | Expected result |
|---|---|---|---|
| S-01 | Domain movement | Rotate and move a barrel nested in a vehicle | World/local observations remain compatible; no global resampling of unchanged local geometry. Coordinate arithmetic and conversion policies are tested separately in §24.4. |
| S-02 | Overlap ownership | Place sealed tank and cabin inside atmosphere | No double-counted gas or liquid; physical occupancy respects boundaries. |
| S-03 | Exact compaction | Uniform temperature over many cells | Compacts and refines to identical values and conserved state. |
| S-04 | Approximate coarsening | Non-uniform thermal/water field | Integrated mass/energy preserved to configured tolerance; lost detail is not falsely reconstructed. |
| S-05 | Mixed resolution | Flow crosses fine/coarse interface | Same integrated transfer debited and credited; no gaps or double counts. |
| S-06 | Thin barrier | Thin pane within coarse air grid | Sealed airflow remains blocked; light can transmit when enabled. |
| S-07 | Irregular tank | Five layers totaling 360 m³; add 100 m³ | Surface reaches 2.5 m; pressure and rendered fill agree. |
| S-08 | Basin connectivity | Two basins separated by ridge | No premature shared surface; spill occurs at connecting elevation. |
| S-09 | Pipe inventory | Fill 10 m × 0.1 m pipe, isolate and break it | Up to ~78.54 L available from pipe itself; mass transferred to environment. |
| S-10 | Hydraulic head | Connect two vented tanks with unequal levels and primed pipe | Net flow toward lower head, decreases as heads equalize, no oscillatory mass creation. |
| S-11 | Rain capture | 10 mm/h × 1 m² × 2 h, perfect efficiency | 20 L collected; roof blocks direct rain; overflow accounted. |
| S-12 | Tilted barrel | Rotate sealed partly full container | Surface follows gravity and quantity stays fixed; open variant spills if above outlet. |
| S-13 | Moonpool | Submerged air pocket, then open air leak | Gas and water pressure interact; flooding increases as air escapes. |
| S-14 | Reserve recovery | Deactivate detailed liquid/smoke region | Contents transferred into valid coarser field or reserve, not lost. |
| S-15 | Full reserve | Add recovery quantity exceeding capacity | Explicit overflow/bleed-off, no unlogged deletion or endless reconciliation loop. |
| S-16 | Empty reserve deficit | Inject known missing mass into audit scenario with empty reserve | Exactly one repair entry restores expected accounted total, then gradual redistribution. |
| S-17 | Excess and concurrency | Inject duplicate amount; run simultaneous transfers | Excess detected/corrected; no double spending or negative inventory. |
| S-18 | Disabled modules | Toggle thermal, smoke, atmosphere independently | Documented fallbacks; surviving state remains valid and conserved. |
| S-19 | Fire/ventilation | Fire in closed cabin; open vent; change wind | Heat/smoke follow enabled module behaviour and boundary changes. |
| S-20 | Light and sound | Source behind wall; open door | Direct occlusion, indirect light and acoustic paths change appropriately. |
| S-21 | Factory congestion | Stop downstream manufacturer | Belt and buffers fill; upstream production blocks; items remain accounted. |
| S-22 | Shrink transport | Send unique item through compact conduit | Effective occupancy changes; identity and original properties preserved on exit. |
| S-23 | Moving leak | Break a tank on moving vehicle | Water enters world space and remains behind while vehicle moves. |
| S-24 | Persistent state | Unload, save, reload active transport network | In-transit contents, timing, ledger totals and identifiers remain consistent (see coordinated-edit fault tests in [§24.4](Spatial_Engine_Design_v0.3.md#244-foundational-acceptance-tests)). |
| S-25 | Ecology | Remove forest or divert irrigation | Local drag/moisture/growth respond over time without hardcoded biome conversion. |
| S-26 | Resource magic | Extract water from mist vs dry air; cast timed firewall | Mana/resource costs follow rules; local water is debited; fire persists only with allowed supply. |

## 5. Detailed fixture plans for early work (proposed)

| Fixture | Catalog IDs | Oracle and controlled variants |
|---|---|---|
| Dyadic and rotated addressing | F-03, F-04, S-01 | Exact small-grid half-open oracle, floor on negatives, corners/faces, nonzero origins, per-axis levels, overflow cases; compare continuous local-frame intersections and conservative world bounds. |
| Incomplete traversal | F-15, F-16, F-17 | Brute-force exact ray/region reference with an explicit missing segment; compare first vs any hit and union coverage. |
| Independent property and representation | F-05, F-06, F-20, F-21, F-35, S-03, S-04 | Uniform slab/cuboid, temperature gradient and distinct edit identities; compare direct samples, integral and edit membership before/after transitions. |
| Observation replay | F-08, F-09, F-10 | Same committed input log, seed and authorized fidelity history; vary passive query frequency/order and recording load; compare state and events at equal logical times, not equal wall-clock elapsed time. |
| Pulse and ordered delivery | F-23, F-24, F-26, F-27 | Analytical energy integral, valve event history, steady-throughflow contaminant movement and constant-speed arrival; block/unblock receiver. |
| Cross-owner interruption | F-11, F-12, F-14, F-25, S-24 | Inject failure at each chosen staged/commit/publication/durable boundary; assert old or full new revision, no partial structural state or duplicated effect. |
| Hydraulic slice | S-07–S-13, S-23 | Capacity curve, hydrostatic equilibrium/pressure, known pipe capacity, rain volume and simplified trapped gas model; hold chosen assumptions constant. |
| Resource repair | F-18, F-19, F-38, S-14–S-17 | Known initial inventory, controlled missing/excess quantity, incomplete audit, full/empty reserve, replay and recovered owner; measure raw errors before repair. |
| Long-run and scaling | F-32–F-37 | Seeded edit/restore, retained snapshot readers, representation switching, logical extent and separate population workloads. |

Fixture plans extend the catalog without adding a claimed passing test. When implementation defines exact data types or solver equations, replace fixture sketches with executable tests linked to these IDs. Test profiles independently and in combinations; regressions must preserve previous hard guarantees.

### Shared opening fixture

Proposed extension of F-03, F-08, F-15, F-16, F-25, F-34 and S-01 for the [two games](Reference_Game_Design.md#two-reference-games). Exercise the same first-hit service with voxel geometry, triangle surfaces and a moving mesh shutter over a voxel opening. Use independent plane and rectangle intersections as the oracle.

1. In metres, aim rays from `(x, 1, 0)` along +Z. The wall front at `z = 2` spans `x = −1…1`, `y = 0…2`. Cut a through opening spanning `x = −0.25…0.25`, `y = 0.75…1.25`. The closed shutter has the opening's footprint and starts at `z = 1.875`. The target at `z = 4` spans the full wall footprint. Give all three a thickness of 1/16 m along +Z. Use the declared ownership and contact rules at edges.
2. Translate the shutter 1 m along +X, then restore it. At `x = 0` expect shutter at 1.875 m, target at 4 m, shutter at 1.875 m. At `x = −0.5` expect wall at 2 m throughout. Verify owner IDs against the scene mapping and re-read the retained closed snapshot.
3. Reopen the shutter and move the right jamb inward by `1/1024 m`. At `x = 0.25 − 1/2048` the hit must switch from target to wall, even if a coarse occupancy mask remains unchanged. Test exact edges under declared contact and tie rules. Translate the scene and rays together into negative coordinates. In a separate open-centre run, mark the segment from 2.5 to 3 m unavailable. Any-hit can confirm the target, but first-hit cannot certify it as nearest.
4. Repeat with no display, changed camera distance, graphics settings, overlays and heavy reordered reads. Compare committed histories at equal logical times. For S-06 and S-20 add independently specified sealing and transmission properties. Reject unsupported volume claims for a surface-only provider.

## 6. Benchmark workload design

For [variable world extents](research/World_Extents.md), apply F-03, F-08, F-36 and F-37 independently. Change width while holding the coordinate frame, generation seed, physical feature sizes, local samples and committed edits constant. Then vary population and edit concentration at fixed width. Use exact point samples, deep material controls and edit receipts. Distinguish a rejected recipe, a provider-only query and a complete connected session. Record traversal length, startup, retained bytes, publication and display separately. [Initial WS1 controls](../benchmarks/world_extents.cpp) cover only part of this matrix.

[Native asset inspection](../tests/README.md#native-asset-inspection) adds a display workload for F-09 and F-37. Hold camera and light fixed for repeated placement sweeps. Compare primary coverage and normals against independent surface construction, preserve authored pitch and shape orientation, and track private placement writes separately from shared and allocated bytes. Report identical consumer paths as replication. Check functional geometry, material and thermal equivalence separately before connecting an asset to gameplay.

For the [R3 surface comparison](../tests/README.md#surface-comparison), use direct traversal as the first-hit control and retain the separate Field Lab check. Report per-view silhouette, common-hit depth and normal differences and whole-frame lighting differences. Include all resident sources, attachments, placements, hierarchy and derived surfaces in cost comparisons. Separate shared preparation, upload, GPU work, present waits and local reconstruction. Compare changed patches and untouched neighbours against full regeneration. A CPU patch check alone leaves GPU replacement, isolation of concurrent edits and streaming unverified.

For [R4](../tests/README.md#stove-yard), log logical placements, resident placements, shared allocation, private pages, incremental writes and resolved edit-file bytes separately. After changing one instance, compare the unchanged neighbour, evict the edited instance, reload and compare its original edited view under the same path. Include full reconstruction and restoration controls and force a capacity failure. Distinguish arithmetic decoding of resident data, file reads served through the OS and measured storage device traffic. Only the first two have evidence here.

For [independent movement scheduling](../benchmarks/README.md#independent-movement-scheduling), cover F-06, F-08, F-20, F-23, F-33 and S-19. Measure cold, held and invalidated regions at the same physical times. Check actual donor amounts, both sides of a structural event, independent remote activity, cumulative drift, restart, response latency and pressure spikes. Check the [standalone prefix experiment](../benchmarks/README.md#spatial-prefix-experiment) against F-03 and F-04 using floor-based oracles, signed boundaries, checked motion and round trips.

For [block-owned atmospheric scheduling](../benchmarks/README.md#block-owned-atmospheric-scheduling), cover F-06, F-20, F-23, F-33 and S-19. Compare equal-rate transfers and physical histories with indexed mixing. Check a passive neighbour, balanced through-flow, geometry changes, restore and failed publication. Derive slow-boundary credits independently for each heat direction. Separate scheduler cost from complete advancement, and count actual samples as well as due owners. Keep subcycled approximation error distinct from conservation.

For [configurable atmospheric advancement](../benchmarks/README.md#configurable-atmospheric-advancement), cover F-06, F-20, F-23, F-33 and S-19. Replay the same timed inputs, including events between appointments. Verify the clock, substep receipts, rollback and restart. Check local responses and spatial growth separately from integrated conservation. Record complete CPU and serial elapsed cost per simulated second, including retries, and distinguish coarse CPU timer resolution from high-resolution elapsed measurements.

For [independent oxygen storage](../benchmarks/README.md#independent-oxygen-storage), cover F-06, F-20, F-33 and S-19. Check full and partial parents, axes and boundaries, changing receivers, deferred joins, rejected transactions and restart. Compare all sampled half-metre concentrations against fixed transport separately from the extensive combustion and export balance. Distinguish per-merge error, accumulated redistribution, source response, retained capacity and serial timing.

For [sparse atmospheric transport](../benchmarks/README.md#sparse-atmospheric-transport), cover F-06, F-20 and S-19. Compare indexed and reference transfers, inventories and checkpoint histories through wind, openings, edits and relighting. Separate temporary workspace from retained records. Measure smoke centre and spread plus fixed-volume heat probes in still and moving air. Include implicit neighbours when bounding reconstruction error. Distinguish potential scalar savings from measured storage and runtime.

For [local atmospheric mixing](../benchmarks/README.md#local-atmospheric-mixing), cover F-06, F-20 and S-19. Compare signed heat and nonnegative soot against analytical transfers at equal and unequal resolutions. Test bidirectional partial openings, sealed panels, delayed activation, deferred settlement, restart and failed proposals. Measure retained inventory and processing cost with and without mixing, both for a weak isolated pulse and for a sustained plume.

For [atmospheric boundaries](../benchmarks/README.md#atmospheric-boundaries), cover F-08 and S-19. Check an internal transfer against independent receiver heat, compare observed and unobserved states and distinguish internal cuts from exterior receipts. Hold the lab fixed while varying width, height, pressure padding and explicit mixing separately. Compare gas in the common volume, the remaining world, construction and export against the same source or seed. Check soot separately. Report the pressure limit and unsupported sizes.

For [adjustable openings](../benchmarks/README.md#adjustable-openings), cover F-06, S-19 and S-24. Require complementary open and film areas, preserve panel energy through motion and restart after a paused edit. Compare signed flow in each direction, oxygen, fuel use and available heating. Reconcile thermal input with panel storage, gas and exterior export, then repeat cooling from matching initial inventories.

For [Air Lab materials](../benchmarks/README.md#air-lab-materials), exercise F-06, S-19 and S-24. Check a known film transfer, preserve the same aperture geometry, and compare heat uptake, return, soot and draft under the same burn. Separately seed the same energy in the installed stock with ambient gas. Reject incompatible profiles across a coordinated save. A threshold used to measure draft duration must stay outside the solver.

For [three playable atmospheres](../benchmarks/README.md#three-playable-atmospheres), exercise F-08, F-14, S-19 and S-24. Cycle views while comparing against the untouched pair and an independently advanced experimental branch. Reject a stale branch and an invalid final material binding without partial publication. Save on the boundary between an edit and the next solve. Compare signed crossing at fixed probe height during cooling, capping and relight. Report model costs and total step cost separately.

For [matched Air Lab replay](../benchmarks/README.md#matched-air-lab-replay), compare identical construction and weather commands with independent fuel and thermal owners. Track local oxygen, whole-field and enclosed tracer, shaft response and the separate gas and lining budgets. Fork initially ambient air with hot walls and hot air with insulated walls. Check exact quantities on load, then measure later differences against uninterrupted advancement. Exercise a deferred hold separately from an eager chamber. Compare cold and reconstructed pressure fits, reject inconsistent geometry and report additional bytes.

For [local shelter and remote activity](../benchmarks/README.md#local-shelter-and-remote-activity), run the same edit history with and without remote activity and replay the remote sources alone. Check individual face flows, gas and oxygen samples, film and fuel histories, ledger closure and actual reuse. Edit one of two apertures and distinguish an identical recompile from a changed opening. Require settlement on affected contact, rollback on rejected heating and global wake on wind. Compare the stock experimental profile with indexed and globally invalidated controls. Record which pressure backend actually ran.

For [atmospheric optimization consolidation](../benchmarks/README.md#atmospheric-optimization-consolidation), test input retention and rate sharing alone and together with identical pressure, timing and source policies. Require unchanged quantities, local flow, fuel and exports. Measure address lookup, setup, transport, publication, memory, stalls and eligible reuse. Use separate comparisons for pressure resolution and renewal cadence, including physical differences.

For [sparse atmospheric evolution](../benchmarks/README.md#sparse-atmospheric-evolution), separate the effects of holding transfer rates from deferring publication. Compare the same sparse plan applied eagerly, the prior combined path and indexed movement. Track first arrivals, occupancy, early and full costs, ledger balance, local deviations, settlement on interruption and retained snapshots. Include states with absent oxygen demand and absent soot.

For [connected pressure solves](../benchmarks/README.md#connected-pressure-solves), compare the same fine operator with CG and manufactured solutions. Include all open and sealed side combinations, failed corrections, panel changes and interrupted transactions. Preserve pressure across cold gaps. Report setup, fresh solves, CG rows, direct attempts, residuals, exterior balance and missed deadlines separately. Sample every face and local gas property at joins and later solves.

For [equivalent pressure regions](../benchmarks/README.md#equivalent-pressure-regions), compare predicted execution with and without immutable sharing. Include translated supports, exterior contacts, panel changes, different strengths, failed proposals and independent restarts. Check cells and faces as well as ledgers. Count requested projections separately from builds, fresh solves, pressure row iterations and matches. Split instrumented timings from ordinary latency measurements.

For [fire scale and distribution](../benchmarks/README.md#fire-scale-and-distribution), separate the number of active sources, the number of pressure regions and actual heat in the gaps. Track per-step costs at ignition, simultaneous solves, region joins and relight. Record budget refusals as incomplete histories. Retain physical checks when testing an expanded budget. Verify the count of deferred records in each phase before attributing any improvement to deferred execution.

For [R10t](../benchmarks/README.md#deferred-atmospheric-evolution), compare eager and deferred values at the same logical age. Exercise periods 8 and 32, retained copies, unread branches, threshold crossings and a rejected interruption. Settle before contacts, joins, relight or wind. Check physical exports once per tick against independent ledgers. Measure recurring writes, settlement, guard scans, renewal spikes, observation costs and memory separately.

For [R10s](../benchmarks/README.md#incremental-atmospheric-routing), compare identical physical and scheduling histories while changing only routing. Pair an insertion with the following bind. Count tile lookups, retained boxes, adjacency work, ranks moved, abandoned donors and whole-step time as the quiet population changes. Compare both the same slow tick numbers and independent percentiles. Preserve first-arrival reductions through wind, new contacts, joins and failed writes.

For [R10r](../benchmarks/README.md#distributed-regional-renewal), profile scheduled expiry separately from entry, loss of validity, new pressure responses, address changes and retries. Compare simultaneous and offset shutdowns against their own indexed controls. Record percentile distributions, work per physical second, memory, peak renewal count and size. Check insertion and reader independence, age limits, failed publication, new inputs and geometry, coupled relight and return. Separate clock and publication [research](research/README.md#scheduling-and-publication-research) from the fixed-step evidence.

For [R10q](../benchmarks/README.md#regional-atmospheric-cadence), isolate pressure reuse from holding initial transport rates. Compare against indexed every-tick advancement using identical stocks. Measure window age, declines, coverage, live bytes, preparation, whole ticks and tails on both driven and cooling workloads. Audit every published tick. Compare local fields after a gust, re-ignition, confinement and venting, including the time to a combustion threshold and first upward draft. Report numerical differences separately from conservation error.

For [R10p](../benchmarks/README.md#prepared-atmospheric-transfers), compare selective neighbour lookup, cached destination slots and optional same-step fraction sharing. Include address construction, shared workspace, allocation peaks, complete tick cost and phase times. Sample directed face counts independently from occupied centres and published flux. Separate actual outgoing faces from distinct interior targets and world exits. Require immediate response to a blocked opening, reversal or relighting with a warm cache. Check unequal gas and oxygen populations, ordered retries and held snapshots.

For [R10o](../benchmarks/README.md#selective-atmospheric-publication), separate slots cleared and published from accepted moving donors and stored population. Include full replays and layout changes. Compare physically identical active fires with increasing quiet histories. Test writes into a retained address, a reader held across rejection and successful retry. Measure the additional effect of splitting gas columns with identical selective traversal, alternating method order and charging for growth as well as steady steps.

For [R10n](../benchmarks/README.md#localized-atmospheric-execution), compare local execution with the original scan at equal source history, boundaries and pressure policy. Check the recorded inventories, exports, errors, probes, population and projection decisions. Vary quiet population with no movement and with the same active fire. Include address maintenance, memory growth and rollback. Distinguish true idle returns from a donor that skips movement but still participates in publication.

For [R10m](../benchmarks/README.md#coupled-atmospheric-histories), preserve both finite stocks through relocation. Compare equal ignition schedules over two and twenty stops, including return to origin, and contrast heating structures left behind with structures carried along. Track material heat, boundary export, inactive records and active supports independently. Use one hour of cooling to distinguish pressure retirement from the cost of continuing to publish unchanged gas. Include a raised upper boundary as a sensitivity check.

For [R10l](../benchmarks/README.md#two-way-wall-heat-in-shared-air), compare equal-area timber, stone and copper surfaces. Test both signs, fractional overlap, multiple solids sharing a receiver, newly reached air and a retained gradient after relocation. Check combined energy and the solid ledger independently through ventilation changes, shutdown and reheating. Compare draft with identical starting air and isolated walls. Track pressure and transfer time separately for two distant chambers.

For [R10k](../benchmarks/README.md#combustion-feedback-in-shared-air), audit fuel, soot, air heat and oxygen deficit independently through ignition, restricted supply, exhaustion and recovery. Alternate shaft and inlet access, compare one and two fires, and check opening size from identical starting state. Record time to half power and recovery as well as local oxygen. Measure steady burning, relighting, rebuilds and cooldown separately for distant sources.

For [R10j](../benchmarks/README.md#independent-movement-resolution), vary pressure spacing with the inventory grid fixed. Integrate projected flow on the consuming tiles and verify each tile balances after reconstruction. Reclose an aperture, block a remote duct and repeat smoke release across moving supports. Record pressure unknowns, rebuilds and transfer cost alongside local temperature, rise, arrival and cooldown. Reject a solution that preserves energy by eliminating the path for buoyancy.

For [R10i](../benchmarks/README.md#analytical-smoke-transport), compare analytical position, concentration and width every step through reversal. Use a whole-leg clock for very short ticks. Verify both partial and full handoff, geometry appearing over an occupied support, a thermal projection, sealed and open passage, overlapping contributions, rejected steps and outward-only world loss. Report numerical and analytical records separately. Distinguish target recovery from conservation over the entire domain.

For [R10h](../benchmarks/README.md#compact-atmospheric-storage), cross fixed and adaptive inventories with reference, packed direct and local-slot direct execution. Compare each direct path to the reference at its own resolution. Verify distant slot stability across ordered insertions, changes in occupied lanes and retirement. Count local run edits separately from full rebinds. Include spare capacity, live memory and whole-tick tails when assessing memory savings.

For [R10g](../benchmarks/README.md#persistent-atmospheric-addressing), require identical contents, pitches, transfer ledgers and movement work against full adaptive rebuilding during changing forcing, topology and failed proposals. Count dirty summaries, reused requests, new and retired parents, rebinding, combined layouts and ordered publication. Compare one local edit with cooling where many values change without repartition. Measure complete steps, stage costs, retained bytes and allocation calls separately. Include both moving fronts and a stable layout.

For [R10f](../benchmarks/README.md#adaptive-atmospheric-inventory), remove predefined detail around sources, apertures and destinations in adaptive runs. Check exact full-step translation, spatial moments under fractional steps, tagged return, opening a single tile inside a parent, opposite signs and repeated split/merge cycles. Report both local fine agreement and absolute dispersion from analytical translation. Charge summary construction, readdressing, projection, transfers and publication to the tick. Measure pressure shrink delay independently of the thermal threshold. Repeat separated heating and cooldown.

For [R10e](../benchmarks/README.md#shared-exterior-atmosphere), distinguish gross transfers between pitches from cumulative exports through the world perimeter. Compare equal-pitch local and extended projections before varying inventory pitch. Isolate smoke already inside the receiving chamber at reversal to distinguish re-entry from residue. Repeat with a sealed receiver. Include the full travel time at 384 m in both directions. Report peak arrival, spatial concentration, inventory plus exports and growth in weak records independently. Count activation, region merges and graph rebuilds during sustained heating.

For [R10d](../benchmarks/README.md#continuous-thermal-feedback), isolate acceleration error with both a fresh solve on the same inventory and an independently evolving fresh trajectory. Compare a heated one-cell reservoir with its analytical solution. Check exterior balance, sealed faces, withdrawal limits, late input failure, reversal, source shutdown and stored inventory plus exports. Measure iteration work, pattern reuse and tail times alongside temperature and draft errors. Treat Series as a different physical model. Keep the shaft, isolated pair and common-exterior claims separate.

For [R10c](../benchmarks/README.md#independent-atmospheric-movement), distinguish background queries, construction preparation, fresh projection, maintained movement and full passive transport. Vary numerical margins and donor pitch independently. Check through-flow at both ends of a long duct after inserting a plug, exact blockage, bypass, local mass balance, donor limits and inventory after retirement. Measure distant population and overlapping disturbances separately. Prescribed thermal inputs do not establish sustained coupled fire performance.

For [R10b](../benchmarks/README.md#regional-pressure-invalidation), compare one disturbance with a simultaneous unchanged branch at several unrelated populations. Compare solver behaviour separately with full Series under the same disturbance. Record propagation, regrids, inspection, memory and end-to-end cost alongside pressure rows. Require exact replay for behaviour-preserving variants across changed support, blocked interfaces and cache eviction. Treat positive tolerances and shorter solves as separate numerical policies. Report failed prefixes explicitly.

For [R10a](../benchmarks/README.md#atmospheric-pressure-reuse), compare against a fresh full solve from the same starting state and against an independently advancing full history. Test eviction, changing forcing, structural edits, expiry, late participant rejection and uninterrupted physical transfers during reuse. Include validation, misses, rebuilding, retained bytes, pressure work, total tick cost and signed aperture errors. Distinguish cold checkpoint windows from continuous evolution.

For [R9c](../benchmarks/README.md#atmospheric-material-exchange), check analytic contact energy in both directions of resolution mismatch, including partial tiles. Reverse a hot face and verify that the heated side changes. Retain every layer through parking, translation and restart. Reject unsafe exchanges or mismatched ticks before publication. Compare sealed heating with insulated walls, then isolate stored heat using a fresh atmosphere without combustion and a cold control. Report net shaft flow and external heat losses separately.

For [R9b](../benchmarks/README.md#air-lab), compare both histories with standalone evolution under identical inputs while changing which is observed. Preserve independent fuel accounts across paired restart. Check opposing face transfers, paired failure handling and a cross-provider continuation. Separate paired step costs from face queries and presentation.

For [R9a](../benchmarks/README.md#adaptive-cabin-boundaries), compare against the panel-capable control and independently integrate the contents of a resealed enclosure. Require zero transfer through covered tiles including a patch seam. Check the clear fraction analytically with overlapping providers and no carrier payload. Probe both halves of a breach, reverse the wind and separate soot crossing the external boundary from indoor clearance. Distinguish material heat from gas heat, check restart with resupplied geometry, and compare each client's construction edits without spending the original charge.

For [R8o](../benchmarks/README.md#atmospheric-patch-storage-and-activity), require exact storage changes to preserve checkpoint continuation. Compare optional pressure work with the complete per-step budget on its own support. Measure reactivation, retained state, peak additional allocation and inventory drift independently. Cross-check a source insertion against direct projection, then compare repeated and new sites at equal delivered energy. Distinguish a short relocation test from a long-term bound.

For [R8n](../benchmarks/README.md#wood-fire-and-atmospheric-scale), vary population, spacing and source strength independently. Compare each solver on identical fuel and tracer conventions. Check overlap, oxygen, heat and tracer inventories against fixed-grid endpoints. Run series continuously through stationary, relocation and cooldown phases. Verify restart across both shutdown and a return to a previously heated location. Distinguish loaded timings from separate replays and retained storage from peak allocation. Check [playable fuel changes](../tests/README.md#wood-fire-and-atmospheric-scale) separately on panel-capable transport.

For [R8m](../benchmarks/README.md#boundary-heat-and-recovery), check the pressure contribution against a single-cell recurrence and verify signed boundary accounting independently of approximation error. Compare repeated heating, cooldown time, smoke clearance and oxygen recovery against fixed support and matched geometry controls. Report costs, cumulative offsets and outcomes on both small and historically active fields. Keep the original regression thresholds. Judge a new approximation by the [consequences](../benchmarks/results/README.md#boundary-heat-and-recovery) relevant to its intended use.

For [R8l](../benchmarks/README.md#fuel-mass-and-thermal-refinement), check reference mass, extra water, oxygen, soot and all energy destinations against an independent calculation. Vary fuel rate, oxygen demand and soot yield separately. Compare against both adaptive and fixed supports. Retain the old tracer regression in its original units. Measure late boundary export from identical initial inventories with sources disabled. Separate numerical conservation, probe agreement and physical calibration in the [report](../benchmarks/results/README.md#fuel-mass-and-thermal-refinement).

For [R8k](../benchmarks/README.md#plume-accuracy-and-transfer-maps), compare aligned and independently adapted smoke on identical sequences of air transfers. Verify equality of the input masses and all signed face exchanges at every tick. Separate carrier discretization error from tracer error by replaying the coupled layout. Retain the previous comparison limits. Report [threshold sensitivity, clipped relocation and late history](../benchmarks/results/README.md#plume-accuracy-and-transfer-maps) separately. Require byte parity between mapping methods and count shared storage once.

For [R8j](../benchmarks/README.md#independent-smoke-transport), vary smoke independently of the carrier. Check equal and mismatched grids in both directions, clipped area weights, nonnegative donor limits, boundary exports and split-owner restart. Compare continuous histories against the coupled controls and replay identical starting states in alternating order. Report [reference differences](../benchmarks/results/README.md#independent-smoke-transport) separately from ledger closure. Keep the R8h comparison limits visible when an experiment misses them.

For [R8i](../benchmarks/README.md#atmospheric-history-and-local-graphs), record the same phase of repeated source cycles as well as the stationary limit. Separate physical inventories from support counts. Attribute blocked merges to individual channels, overlapping triggers, source preparation, descendants and hysteresis. Compare held graph allocations, same-state reconstruction, exact checkpoint continuation and [phase timings](../benchmarks/results/README.md#atmospheric-history-and-local-graphs). A finite run cannot establish a long-term bound.

For [R8h](../tests/README.md#variation-driven-condensation), distinguish implicit background, guard support, weak departures and overlapping causes of residency. Require condensation of a warm uniform volume, conservation across clipped interfaces, source movement and exact same-policy replay. Compare near and distant probes and cumulative exports against R8g. Time [independent scalar and coupled runs](../benchmarks/results/README.md#variation-driven-condensation) separately, including cooldown and relocated sources.

For [R8g](../tests/README.md#local-pressure-scheduling), replay four transport calculations on frozen supports and profile complete live steps. Compare an explicitly approximate calm-air pressure policy with the full regional control. Report resident and advanced populations independently, record cumulative transport differences and verify that weak inventories remain queryable during sleep. Repeat under sustained heating, cooldown, wind changes and restart. Include [extent and capacity](../benchmarks/results/README.md#local-pressure-scheduling).

For [R8f](../tests/README.md#independent-air-pages), compare a generic regional directory against an ordered map. Hold readers over splits and retirement. Require stable addresses for unaffected supports even when local indices change. Check actual distant allocation reuse and rejection without partial publication. Compare complete steps and explicit preparation separately. Audit per-tick residuals and require identical final checkpoints and thermal aggregates in the [paired arrays](../benchmarks/results/README.md#independent-air-pages).

For [R8e](../tests/README.md#local-air-topology), request one identical split with increasing unrelated population. Compare local maintenance against complete reconstruction from the same input. Require equal ordered interfaces, inventories, pressure results and checkpoint continuation on the paired fixtures. Check retained topology through index shifts, page retirement and failed proposals. Separate reconstructed and retained counts, local loop timing, packing and complete step time. Repeat [wide fields and matched arrays](../benchmarks/results/README.md#local-air-topology). Keep physical reach fixed.

For [R8d](../tests/README.md#multiscale-air), compare the same sources and time steps with sparse 1 m and adaptive 0.5 m controls. Track integrated smoke export, local oxygen and temperature, stored energy and the four inventory residuals independently. Check cross-resolution face coverage, wake-up, rollback and exact next-step replay. Report [regrids, pressure costs, retained bytes and scratch](../benchmarks/results/README.md#multiscale-air) alongside mean and tail latency.

For [R8c](../tests/README.md#sparse-atmosphere-and-summaries), require no stored siblings for absent information. Test one occupied corner, removal of its last value, zero versus unavailable, extrema replacement and conservative clipped queries. Compare temperatures and transport with dense controls and the earlier [48 trials](../benchmarks/results/README.md#open-fire-scaling). Separate extent, resident pages, numerical work, summaries, scratch space and regrid timings. Report persistent activity after shutdown and any regression in [steady costs](../benchmarks/results/README.md#sparse-atmosphere-and-summaries).

For [R8b](../tests/README.md#atmospheric-propagation-and-cooldown), compare the entire smoke export curve and time to a fixed cumulative quantity against the uniform fine run. Keep the earlier reactive strategy as a control. Check recovery after shutdown with conservation at every tick. Compare quiet and awakened evolution with exhaustive work and patched geometry against rebuilt faces. Report [retained storage and tail costs](../benchmarks/results/README.md#atmospheric-propagation-and-cooldown) alongside numerical agreement.

For [R8](../tests/README.md#adaptive-atmosphere), use the same local source and stock in open, enclosed, perforated, vented and capped layouts. Test air and tracer accounting, heat crossing a barrier which retains smoke, coarse/fine fluxes, wind reversal and both sides of the oxygen recovery cycle. Compare equal simulated times on fixed and adaptive partitions. Report spatial error and boundary export separately. Include the [measured scale and frame costs](../benchmarks/results/README.md#adaptive-atmosphere).

For [R7b](../tests/README.md#structural-heat-exchange), compare cached conduction with the direct pairwise solver and independently calculate a three-layer case. Heat a room, move its panel outdoors, cool both faces and return it to the same opening. Track mass, heat transfer in both directions and whole-system energy including exports. Check checkpoint continuation, invalid coupling and failed updates. Compare the same 20-lot workload against the original shell.

For [R7](../tests/README.md#removable-wall), move the same material owner between supported placements. Require exact inventory and heat preservation, rejection without mutation, and matching saved state on reload. Compare local and remote edits, walking clearance, ray obstruction, ventilation, rain capture, smoke, room temperature and light. Report changed instance and scene bytes separately.

For [R5b](../tests/README.md#regional-fields-and-visibility), distinguish elimination of redundant values from skipping candidate groups. Check exact cell counts, edits and retained snapshots at different property resolutions. Exercise thin and straddling supports and compare regional rendering against complete draws, including repeated captures of the same pose.

For [R6](../tests/README.md#direct-lighting), hold geometry, time and visibility constant while changing the source search. Include off-camera lights, closed openings and cross-plot receivers. Compare images, shadow work, saved state and total frame cost. Report isolated CPU source counts separately from simultaneous rendered and simulated capacity.

For [R5](../tests/README.md#modular-village), compare a complete primary draw list with CPU and GPU frustum selection at fixed detail. Require identical images and saved state. Exercise an all-visible and an empty view. Report distant simplification differences separately. Record candidates, accepted pieces, submitted triangles, shared geometry, changed instance bytes, GPU timestamps and total presentation cost. Keep occluders, atmospheric exchange and physical residency independent of primary visibility.

The [paired presentation replay](../tests/README.md#renderer-foundation) checks F-08 and F-09 on both games at equal logical ticks. Separate host preparation, GPU execution, synchronization, present call, explicit allocation and transferred bytes. Compare saved state and unscaled scene pixels. Keep scripted capture and paced live play distinct. Extend F-37 using the [detailed fixtures](../tests/README.md#detailed-asset-checks) with independent shared geometry and edited populations. Retain the headless village sweep as a separate control.

Vary independent axes while holding other factors fixed as far as practical:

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

Measure full useful work: construction, index/discovery, queries, edits, numerical advancement, publication/synchronization, persistence, maintenance and retirement. Record workload frequency and amortization horizon. Do not add bytes to milliseconds; report time, memory, accuracy and capacity separately. Separate logical extent from represented, domain and active populations. Include output-sensitive costs such as enumeration of many actual matches.

### Population accounting

For each phase report the following separately with units, scope, resolution, logical interval and counting convention. Distinguish unique records from repeated visits and peak residency from cumulative traffic. Mark unknown or inapplicable quantities explicitly.

| Quantity | What to count |
|---|---|
| Logically addressable | Possible sites at stated scale and extent, where applicable |
| Occupied | Verified occupied sites or physical measure with coverage and uncertainty |
| Explicitly represented | Individually specified elements, exceptions or primitives by kind |
| Stored | Actual records and bytes by representation, including indexes and retained versions |
| Resident | In-memory records and bytes by host and device |
| Active | Independently advanced elements, processes and due events |
| Queried or traversed | Requests, tested records, skipped support, returned matches and gaps |
| Modified | Logical edits, changed records, rebuild work and bytes rewritten |
| Published | Descriptions, records and bytes visible to each consumer per revision |
| Rendered | Visible instances, primitives or particles by kind and frame |

For the [uniform 10 m cube](Spatial_Information_and_Representation.md#3-independent-spatial-domains-and-property-layouts), full occupancy can coexist with one solid description and zero individually stored cells. Count the actual metadata and indexes. For a mesh, report triangles and instances directly. Never convert a possible cell count into throughput or imply every represented site is resident, active or visible.

### Supplemental workloads

These proposed variants supplement the catalog. The listed IDs identify related checks. Record variants separately and evaluate each conditional service only when enabled. Use the [research questions](research/README.md) to choose comparisons.

| Experiment | Controlled comparison and adverse case | Checks and measurements |
|---|---|---|
| [Governed waterwheel](../benchmarks/results/Governor.md) (F-02, F-37, S-10, S-24) | Continuous load and bounded gate with radial weights and spring | Compare fixed opening, short rack, load removal, stall, pin, reversed head, closure, delay and numerical controls. |
| [3D rigid motion](../benchmarks/results/Rigid_Body.md) (F-02, F-37, S-24) | Analytical solids, known witnesses and swept spheres | Check spin, restitution, force, friction, energy, rest, fast collisions, axis choice, rejection and restart. |
| [I2a](../benchmarks/results/Terrain_Water.md) (F-08, F-11, F-12, S-08, S-10, S-24) | Open and return a lip. Divert a second route, edit a landing, change observation schedules, inject a failed save and restore during a fall. | Reconstruct mass from bed and water heights plus reserve, transit and collector. Compare [saved and uninterrupted bytes](../benchmarks/results/Terrain_Water_Replay.md) and report the cost of resampling. |
| [I2b · connected pools](../benchmarks/results/Twin_Pools.md) (F-08, F-11, F-18, S-08, S-10, S-24) | On the same natural divide vary the receiving level, close and bypass the first cut, try a return without enough space and deepen the landing. | Compare signed crossing rates, settled levels against independent terrace discovery, stock, mass and sensible heat. Match [both client schedules](../benchmarks/results/Twin_Replay.md) to uninterrupted geological and water bytes after restart and a distant visit. |
| [I2b · regional unload](../tests/twin_pools.cpp) (F-11, F-12, F-25, S-24) | With a drop in flight, unload both hydraulic halves in either order. Try edits, advancement and joint save while incomplete. Supply corrupted, stale and duplicate payloads. | Reject incompatible operations, reload both ways and require identical checkpoints immediately and after 720 further steps. Keep this in-memory control separate from durable write interruption and client view eviction. |
| [I2c · stepped reach](../benchmarks/results/Ridge.md) (F-08, F-11, S-08, S-10, S-24) | Vary the tail, return two blocks, reopen or divert and edit the downstream sill. Change regional current encoding during flight. | Check dry flux, delayed arrival and backwater, compare balances for 600 s and [client checkpoints](../benchmarks/results/Ridge_Replay.md) against continuous owners. Reject stale and partial work. |
| [G3 and G4 · oak](../benchmarks/results/Oak_Stock.md) (F-11, F-20, F-32, S-24) | Intersect cuts, issue a packet, restart, attempt a return, unpack and retry. Vary placement, storage and display. | Compare integrated volume with the independent extracted surface, check stock through failures and compare [allocation and captures](../benchmarks/results/Oak_Allocation.md). |
| [G2 · shaped spill](../benchmarks/results/Cap_Water.md) (F-18, S-07, S-08, S-10) | Cut and replace a wedge in a sloping dish. Vary the receiver's area and initial fill. Try repair when the resulting volume would be too small. | Check displaced volume, first-step flow, free discharge against an inverse-time solution, equalization, reversal, heat, rejected edits and replay. |
| [G2 · editable solids](../benchmarks/results/Sculpting_G2.md) (F-15, F-20, F-31, F-32, S-24) | Hold each authored arch or trunk fixed. Compare face merging, two separated cuts, full rebuild, restore and restart. | Check ray hits, packed vertex records, retained patch locations and oriented volume against cubes, wedges, rounded shoulders and independently integrated slopes. Separate CPU rebuild, edit, mask and staging costs. |
| [Survey light and coverage](../benchmarks/results/Terrain_Light.md) (F-20, S-20) | Repeat the ridge, entrance, chamber and flight. Switch lamp and exact display, identify coal by material and check for missed lip crossings. | Measure clipped pixels, luma, repeated captures and GPU costs. Compare skyline coverage against a 4 × 4 sample of the same distant surface. Check disagreement with physical geology separately. |
| [G1](../benchmarks/results/Sculpting.md), [heated stock](../benchmarks/results/Mutable_Stock.md) and [REN](../benchmarks/results/Renderer_Comparison.md) (F-15, F-18, F-20, F-31, F-32, F-37) | Hold appearance constant while changing shape or draw input. Promote cold stock before heating. Evict and revisit nested heights. | Compare ray integration, material and heat accounts, restart, matched image bytes and direct fine column probes. Preserve the controls when a sparse description loses support. |
| [C3 and additional wakes](../benchmarks/results/Observation.md) (F-08, F-25, F-29, F-34, F-37) | Direct, dirty, regional and shared transitions with overlap, gaps, teleports and delays. Retire evidence during motion. | Compare deliveries with a producer scan and ACT1 under changed reader schedules. Count retained memory and recovery work. |
| [Dry terrain boundary and paging](../benchmarks/results/Terrain_Refinement.md) (F-10, F-18, F-20, F-31, S-08, S-24) | Compare GEO1 with unrounded relief and triangle caps. Cut a generated lip and revisit through eviction and restore. | Check slab volume, scene rays, one-layer capacity, connectivity, fresh admission, visible transition and GPU cost separately. |
| [Terrain representation](../benchmarks/results/Terrain_Storage.md) (F-03, F-20, F-32, F-37, S-24) | Direct, masked and adaptive records, signed and prefixed cuts, merged faces and intact versus compact stock | Check coverage, orientation, exact queries, return identity, failure and reload. Measure conversion, retained and transient costs. |
| [C2 activation](../benchmarks/results/Activation.md) (F-08, F-25, F-29, F-37, S-24) | Withdraw, move and restore supports, retire history and deliver timed loads with different readers | Compare eager motion, impact time, total reaction, accepted physical time and remote work. Separate first activation, rest, sparse change, simultaneous release and requalification. |
| [Geology](../benchmarks/results/Geology.md) (F-03, F-08, F-10, F-18, F-31, F-32, F-36, S-24) | Resolve signed regions in different orders and compare direct, cached, dense and compact samples | Check materials, unknown coverage, cross-border paths, sealed cavities and conserved transfers after regeneration. Measure edits and recovery at fixed activity over different extents. |
| [Terrain survey](../benchmarks/results/Terrain.md) (F-08, F-18, F-31, S-24) | Visit the same cuts across page replacement and restart in both games | Compare active pages with direct reads. Check stock and rejection independently of smoothing and selection mode. Charge admission, transfer bytes and frame tails. |
| [Moving material](../benchmarks/results/Moving_Material.md) (F-02, F-16, F-18, S-01, S-24) | Mixed stock, rotation, cuts, support removal and landing | Compare centres, both momenta, energy, material and thermal inventories, old snapshots, rejected edits and restart. |
| [Basin and channel](../benchmarks/results/Basin_Channel.md) (F-02, S-07, S-10, S-24) | One signed terminal opening, finite donors and overflow | Compare a longer reach. Audit arrivals, impulse, reversal, temperature, spill, rejection and restart. |
| [Drifting timber](../benchmarks/results/Drift_Log.md) (F-02, F-18, S-01, S-10, S-24) | Three densities, absent and removable screen, hydraulic feedback control | Check grounding, turn, signed drag, flow, accepted inventory, work, release and bounded replay. |
| [Activity](../benchmarks/results/Activity.md) (F-08, F-29, F-37) | Dormant bars and a separate unobserved active reach | Compare physical traces, wake and impact time, held reactions and observation costs against polling. |
| [Rolling](../benchmarks/results/Rolling.md) (F-02, F-16, S-24) | Paired 12° slopes, placed geometry, skid and spin | Compare analytical rolling and plane controls across five rates. Check slip, rotation, impulse balance, pose edits, release, failed steps and replay. |
| [Flotation](../benchmarks/results/Buoyancy.md) (F-02, F-18, S-01, S-02, S-07, S-10, S-24) | Guided material assembly in a finite tank | Clip all fragments independently. Compare draft, lift, grounding, release, spill, heat, retained poses, restart and rejected recipes. |
| [Finite contacts](../benchmarks/results/Finite_Contact.md) (F-02, F-16, F-37, S-24) | Rotated solids, gap support, near misses, redirected drift and 86 launches | Compare to analytical chords and a continuous trajectory. Report wrong first features, arrival errors, energy, activation and replay. |
| [Open channels](../benchmarks/results/Channel.md) (F-02, F-18, S-10, S-24) | Flat and stepped sections, signed motion, gate and imposed tailwater | Measure signal and heat arrival separately. Verify rest, pressure response, reversal, inventory, momentum balance, rejection and restart. |
| [Local support](../benchmarks/results/Local_Support.md) (F-16, F-18, F-37) | Loaded columns, arch, incoming strike, removed material and 100–10,000 bodies | Compare with eager states and reactions. Count seeds, propagated work and unchanged neighbours. Include lost history, unavailable evidence, readback and simultaneous collapse. |
| [Compound mass](../tests/compound_mass.cpp) (F-02, F-18) | Mixed materials, offset cavity and moving frames | Compare mass, centre and angular momentum against volume quadrature after cut, refinement and return. |
| [Natural water](../benchmarks/results/Natural_Water.md) (S-08, S-10, S-24) | Terraces, dam, bypass, two drops and an edited landing | Check level, spill, first arrival, split and merge, sensible heat and total mass including flight. Restore mid-fall and reject mismatched beds. |
| [Shared spatial discovery](../benchmarks/results/Spatial_Discovery.md) (F-16, F-18, F-34, F-37) | Touching bounds, sparse pages, rotated placements, plate separation and moving sphere sets | Compare exhaustive pair sets and final body bytes. Check incomplete coverage, retained snapshots, journal retirement and rejection before publication. |
| [Contact groups and support](../benchmarks/results/Impact.md) (F-02, F-37, S-24) | Opposed strikes, chains, contracting lattices, supported arrays and a pyramid | Compare dense active subsets and exact endpoints. Check momentum, energy, stored order, retained rest, removal, replay and peak tick cost. |
| [Connected spur network](research/Mechanical_Networks.md) (F-02, F-37, S-24) | Opposed drives, branch braking and a closed loop | Check inertia once per axis, distributed work, braking, withdrawal, failed joins, shared layout and replay. |
| [Calendar and pendulum](../benchmarks/results/Calendar_Pendulum.md) (F-02, F-08, S-24) | Two rates, five host cadences and identical physical inputs | Check exact midnight, pause, switching, passive reads, coupled replay and period against quadrature. |
| [Wheel channel](../benchmarks/results/Wheel_Channel.md) (F-02, F-37, S-10, S-24) | Vary travel time, retain immediate control and replay in-flight batches | Compare two physical column inventories against their analytical histories. Check heat, jet and elevation budgets, work after closure, delayed feedback, dry allocation and stop counts across rates. |
| [Waterwheel](../benchmarks/results/Waterwheel.md) (F-02, F-37, S-10, S-24) | A finite jet with load, brake, reverse travel and a gate coupled to the shaft | Check discharge, impulse at stall, useful work bounds, feedback from opposite starts, counterweight edits, combined energy and recovery. |
| [Shared mill profiles](../benchmarks/results/Mill_Matched.md#m1w-shared-relationship-profiles) (F-27, F-37) | Independently built identical rings with different loads | Compare preparation cost, retained bytes and physical checkpoints. Reject a mismatch and release the original owner. |
| [Matched interactions](../benchmarks/results/Mill_Matched.md) (F-08, F-27, F-37) | Branch from the same pose before contact, brake, reversal or insertion | Measure first event and subsequent pushing separately. Include fallback counts, switch peaks and drift over three minutes. |
| [Geared winch](../benchmarks/results/Winch.md) (F-02, F-37, S-10, S-24) | Two gear ratios, finite water, guided blade and shaft brake | Verify reflected inertia, hydrostatic breakaway, zero work at stall, negative work on descent, restart and separate loss accounts. |
| [Phase-dependent crossing](../benchmarks/results/Mill_Phase.md) (F-08, F-27, F-37, S-24) | Loaded windmill across speeds, reversals and support edits | Separate rim treatment from interval choice. Compare unwrapped shaft travel, pitch error, work and individual reconnection outcomes against two detailed bounds. Include setup and fallback costs. |
| [Pressure-loaded sluice](../benchmarks/results/Sluice.md) (F-02, F-37, S-10, S-24) | Two finite columns with a guided blade and opposed weight | Check analytical breakaway and discharge, reverse flow, pin obstruction, dry motion, losses, restore and one wake among 1,000 gates. |
| [Retained crossing](../benchmarks/results/Mill_Retention.md) (F-08, F-27, F-37, S-24) | Loaded mill, intact and edited rings | Compare first impact with the measured rim section, require identical checkpoints at matched steps, track cost, drift and losses separately when interval policy changes. |
| [Mechanical populations](../benchmarks/results/Mechanical_Scale.md) (F-08, F-09, F-37) | Independent machines, healthy and disturbed relationships | Compare isolated checkpoints, activation bursts, resident and active counts, acceleration and later running cost. |
| [Settling and wake](../benchmarks/results/Basin_Spill.md) (F-11, F-37, S-04, S-08, S-24) | Two finite feeds, bed edits, idle and restore | Check projected depth, exact detail, rejection and conservation against W2. Record both retained storage and transition costs. |
| [Primed line](../benchmarks/results/Water_Line.md) (F-02, F-11, S-09, S-10, S-24) | Static, regulated, reversing, isolated and broken | Check trapped stock, heat arrival, falling head, joint rejection and ordered restart. |
| [Guided lever](../benchmarks/results/Guided_Lever.md) and [water loads](../benchmarks/results/Water_Line.md#moving-ends) (F-02, F-11, F-37, S-24) | Slotted arms, variable mass, impacts and port elevation | Compare balanced loads, support forces and stop events. Separate external axle work, hydraulic losses and signed error. |
| [Finite spill](../tests/README.md#finite-spill) (F-02, F-11, F-37, S-08, S-24) | Finite tank, vertical flight, ridge and diverted paths | Check arrival tick, mass and joules, spill threshold, reactivation after rest and identity with full sweep through edits and restarts. |
| [Disc traction](../tests/README.md#disc-traction) (F-02, F-11, F-37, S-24) | Axle force, couple, rough floor, smooth stops | Compare no-slip phase, impact momentum, loss and static limit. Exercise reversal, restart and selective wake. |
| [Translating blocks](../tests/README.md#block-motion) (F-02, F-11, F-37, S-24) | Gravity, floor, contacts, friction, push, pressure, support withdrawal | Verify impulse, energy residual, grip limit, rest and wake under changed forces and replay. |
| [Settled basin](../tests/README.md#settled-basin) (F-11, F-18, S-07, S-08) | Known vented columns and explicit separate pools | Check capacity inversion against dense enumeration, pressure, spill handoff and failure without partial publication. |
| [Moving head transmission](../tests/README.md#moving-head-transmission) (F-02, F-11, S-24) | Spin, steering and stationary-supported output, sliding engagement, lock and brake | Verify one contact against inverse inertias, recover fixed-head travel, account for work on all axes and test blocking and restart. Check rolling inertia and follow a tread point through contact in both directions. |
| [Free yaw](../tests/README.md#nested-bearings) (F-02, F-11, S-24) | Two intersecting axes, fixed pivot, offset boards, combined point velocity and a direction change | Compare signed moments and work against hand calculations, reject incompatible mass distributions, preserve both axes on failure and replay steering changes. |
| [Wind-driven rotation](../tests/README.md#surface-pressure) (F-02, S-24) | Moving rectangles, controlled wind, shelter, transmission and stone | Check a known pressure and arm, cancellation, drag, signed work, geometry-bound restart and sensitivity to time step. |
| [Perpendicular shafts](../tests/README.md#oriented-cylinders) (F-02, F-11, S-24) | Two supported axes, unequal boards, finite tips, oblique controls, interrupted delivery and a jam | Verify witness positions and arms, contact loss under shortening, relative support sweep, work balance, reverse and restore. |
| [Peg wheels](../tests/README.md#cylinder-contact) (F-02, F-11, F-14, S-24) | Offset cylinders, tangent discs, irregular layouts, a reversible stall, unequal counts and support motion | Check signed leverage, free separation, interrupted delivery, accumulated turns, energy, edit rejection, step sensitivity and replay. |
| [Rotor trains](../tests/README.md#rotor-trains) (F-02, F-08, F-27, S-24) | Three supported rotors with shared middle inertia, competing impulses, output brake, cuts, release and reversal | Check order independence, signed reactions, work balance, jam recovery, mixed retention and checkpoint continuity. |
| [Adaptive gear contact](../tests/README.md#adaptive-gear-contact) (F-02, F-08, F-27, S-24) | Loaded, cut, interrupted and reversing spur pairs plus independent batches | Check witness requirements, full swept arc, projected work, lost energy, returned authority, precision sensitivity and restored decisions. |
| [Tooth contact](../tests/README.md#tooth-contact) (F-02, F-08, F-27, S-24) | Masked versus exhaustive profile pairs, ideal baseline, missing teeth, separation and reversal | Check unwrapped phase, unilateral impulse, moment arms, passive reads, step losses, recovery from a jam and restored trajectories. |
| [External gears](../tests/README.md#external-gears) (F-02, F-08, F-27, S-24) | Equal, reducing and increasing ratios under balanced load, stall, separation and recapture | Check phase and tooth clearance, reflected resistance, per-shaft kinetic energy, work cancellation, capture heat and restored readers. |
| [Supported shaft](../tests/README.md#supported-shaft) (F-02, F-08, F-27, S-24) | Fixed and analytical rotation with signed drive, passive stop, reversal, between-step edits, variable observation and restart | Check closed-form angle, speed, input and returned work, exported load work, heat, held readers and rejected refits. Time intervention and publication separately. |
| Extent and local edits (F-04, F-06, F-16, F-32, F-36) | Grow empty space with fixed work. Separately fill an aligned 10 m cube and larger cubes by compact rule. Cut one interior cell, restore, then scatter and reverse seeded cuts. Refine only heat nearby. | For a single cut expect exactly one fewer occupied cell and unchanged remote samples. Check overflow, storage growth, fragmentation, rebuild time and remaining overhead after bounded maintenance. |
| Population and batches (F-05, F-07, F-37, S-01) | At fixed extent increase resident records, active subset, moving domains, overlap and batch size independently. Mix nonuniform volumes, thin layers, columns and rotated frames. | Compare scalar and large prepared batches with equal output. Record preparation, traversal, memory, throughput and tail latency against actual populations. |
| Traversal under edits (F-15–F-17, F-25, F-32) | Trace across a uniform mountain, sparse landscape, thin vegetation, partly occupied and unavailable regions. Toggle height bounds or other summaries. Alternate destructive bursts with long read runs, including mixed geometry. | Compare to direct traversal. Count false positives, missed matches, uncertified gaps, stale reads, index degradation and total upkeep through the first read after each edit. No false rejection is acceptable. |
| Destruction and harvest (F-11, F-12, F-22, F-35, S-23) | Release increasing transient populations in bursts. Compare stationary rewrites, moving local shapes, explicit particles and compatible parcels. Settle, collect, unload and replay, including a full receiver and a unique item. | Check each owner and deposit after every transition, raw mass, composition and energy residuals, identity, arrangement and pending quantities. Measure write volume, peak memory and recovery time. |
| Conditional motion (F-08, F-24, F-27, S-21, S-24) | Compare per-step reference with analytical motion and scheduled arrivals. Insert a platform mid-flight, change gravity or airflow, block a belt, change speed and restart just before an event. | Check first contact, timing, order, exactly one delivery or deposit, and cancellation of stale events. Track recomputations, fallback steps and invalidation cost. |
| Publication (F-08, F-09, F-25, F-34) | Replay one change stream using full per-record updates, incremental changes and descriptions such as independent transforms. Vary consumers, held snapshots and burst sizes. Drop a delta and resynchronize. | Verify reconstructed state, freshness and history. Measure mutation, indexing, serialization, CPU-to-GPU bytes, GPU execution, synchronization, replication traffic where enabled, reconstruction and end-to-end latency. Include a headless control. |

**Geometry comparisons.** Run the shared opening fixture first. Extend it to sealed rooms and destructible walls (F-13, S-06, S-19), light through openings and acoustic propagation (S-20), irregular reservoirs (S-07), moving vehicles (S-01, S-23), forest windbreaks (F-33, S-25) and terrain runoff (S-08, S-11). Compare meshes, voxels, hybrid scenes and applicable analytical or terrain providers using equal physical dimensions, boundary rules, stimuli and requested guarantees. Check leakage, hit order, transmission, fill level, wind shelter or routed quantities as appropriate. Report gameplay differences, unsupported services and each provider's full costs independently. Include conversion and preparation when used.

Measure steady periods, bursts, adverse conditions and recovery separately. Vary reads per edit to find where upkeep outweighs savings. Report failures and variability alongside gains. A cheap isolated query, large logical extent or amortized frame average cannot establish playable capacity.

### Voxel asset comparisons

Proposed variants for [voxel assets and local damage](research/Voxel_Assets_and_Damage.md). Use the [workshop yard](../examples/voxel_scale/README.md) as a visual reference. Its current renderer traces opaque cells at a single pitch per scene. It has no dynamic damage, smoothing or adaptive storage path.

| Variant | Control and change | Evidence to collect |
|---|---|---|
| Bucket, roof and wire (F-06, F-07, S-06) | Compare nominal 8 and 4 mm with cube faces, shared normals within selected edges and fitted slants. Repeat with local 4 mm detail, half-cell offsets, rotations and moving cameras. | Compare silhouettes, crisp lips, seams, wire continuity and gaps across resolutions. Check collision and seals independently where promised. |
| Export and promotion (F-14, F-18, F-22, F-34) | Export the same hollow log with an internal knot as a mesh, partitioned editable data and source blocks with a shell index. Load just the surface and cut into the knot. Repeat with missing interior data and a retained reader. | Match the full reference for supported operations. Check explicit refusal for unsupported cuts, no invented material and no partial commits. Report file bytes by source, index and cache, resident bytes, first-cut tail latency and reloading costs. |
| Repeated chopping (F-11, F-12, F-21, F-32, S-01, S-25) | Use two instances of one tree. Cut across a block seam in one trunk, hit an existing void, save, reload and finish severing. Compare full rebuild, local mesh updates and direct traversal over a removal mask. | Check fresh faces, first hits, collision, support, wood accounting, unchanged second instance and eventual shelter changes. Record affected cells, remeshing, upload bytes, frame spikes and recovery after many cuts. |

**Small exact oracle.** Begin with a solid 5 × 5 × 5 opaque grid surrounded by known air. Remove cells `(2,2,z)` in order from `z = 0` through `4` with zero-based indices. Compare local face changes to full enumeration after every cut and restore in reverse. Count unit faces before merging. This uses the six-neighbour shell including cavity walls.

| Cells removed | Occupied | Shell | Interior | Exposed unit faces |
|---:|---:|---:|---:|---:|
| 0 | 125 | 98 | 27 | 150 |
| 1 | 124 | 98 | 26 | 154 |
| 2 | 123 | 102 | 21 | 158 |
| 3 | 122 | 106 | 16 | 162 |
| 4 | 121 | 109 | 12 | 166 |
| 5 | 120 | 108 | 12 | 168 |

As a separate case, remove only the centre cell. Six inward faces now border a sealed cavity. Opening a path to the outside changes exterior reachability even for cavity faces far from the new opening. Verify that each query declares which boundary it needs.

### Environmental comparisons

Test the [emergent world scenarios](Environmental_and_Resource_Systems.md#emergent-world-scenarios) using paired worlds with the same initial state, weather inputs and seed. Change one cause per comparison and measure the response at equal logical times. These are proposed workload variants. Apply the referenced catalog checks where relevant. Specify the model, thresholds, expected direction, acceptable uncertainty and observation horizon before running.

| Comparison | What would demonstrate the interaction? |
|---|---|
| Cabin and fire (F-13, F-20, S-06, S-19) | Compare a closed cabin, one window, opposed openings, a hot flue with a low inlet, then a blocked flue. Measure signed flows, layer temperatures, oxygen where enabled, smoke at breathing height, exposure and exhaust. Reverse wind and vary opening height. Repeat with an equivalent improvised shaft. |
| Shelter and sailing (F-33, S-01, S-25) | Measure wind and character heat exchange upwind, behind trees and indoors. Fell trees and reverse wind. Compare identical boats in the lee and in open water across headings, trim and gusts. Record apparent wind, acceleration and speed. |
| Torches, wildfire and dust (F-23, F-28, S-19) | Move a torch past dry and wet fuel. Vary ignition, moisture, fuel continuity and wind independently. Check persistent heat, spread, burnout and induced inflow. Compare dry loose soil with wet or covered ground for uplift, visibility and deposition. |
| Rain and drainage (S-08, S-11, S-25) | Change rainfall rate over exposed and sheltered buckets. Track runoff, cave level, spill and drainage. Dam, divert and reopen the river. Measure upstream storage, downstream discharge, soil moisture and delayed growth with and without viable seeds. Audit water with repair disabled. |
| Severe weather (F-08, F-29, F-33) | Compare mist, light rain, downpour and convective conditions. Record precipitation, gusts, lightning, runoff and local shelter. Compare straight-line gusts with a surface vortex and sustained ocean-fed circulation. Remove a driving condition and observe decay or a change in formation probability over repeated seeds. |

Keep prescribed forcing tests separate from formation tests. For emergence, record the causal inputs and evolving fields before classification. Disabling labels, visual particles and camera observation must preserve the trajectory within its reproducibility contract. Repeat with a distant watershed and an unloaded cabin. Distinguish missed local hazards from good regional averages.

### External comparison candidates

Use [Lithium research notes](research/Lithium.md) to select hypotheses for existing workloads. First compare the current implementation with a simple independent oracle. Then change one mechanism at a time. At fixed physical extent, test 1/1024 m addressing and the nominal 2, 4, 8 and 16 mm pitches. Vary surface complexity, fragmentation, uniformity and edit rate. Include conventional and mixed geometry and independent property resolutions. Repeat with no observer and changing viewpoints. Check equivalence before timing.

Report total CPU and GPU work, memory including scratch and history, dirty propagation, communication, synchronization, rebuilds, eviction, recovery and tail latency. Include setup and amortization for accelerators. Record upstream measurements separately with revision and conditions. A reference or proposed comparison is not a local result.

For environmental transport, retain the [standalone chamber and regression comparisons](../tests/README.md#independent-environment-tests). Compare linear segment probes with indexed probes, charging index construction after edits and staging copies for coupled publication. Stress both quiet rooms and many active clouds, including failure with unavailable geometry.

### Candidate baselines

| Workload | Credible baseline | Candidate to evaluate |
|---|---|---|
| Exact local occupancy/query | Small dense array or direct brute-force traversal | Hierarchical tiles, sparse bricks, cuboids/composition |
| Sparse edits / restore | Ordinary chunk representation | Exceptions, local rebuild, compacted regions |
| Moving domains | Direct candidate-domain iteration | Conservative indexed broad phase and local queries |
| Property access | Independent simple arrays | Shared prepared hot blocks vs separate providers |
| Transport | Explicit per-item or per-segment reference | Ordered batches, analytical/event execution |
| Prepared observations | On-demand evaluation | Cached/indexed read view; include invalidation cost |
| Predictive refinement | Required on-demand preparation | Bounded lookahead; include false-positive/waste cost |
| Environment | Small explicit numerical reference or analytical fixture | Aggregate, layered or coarse solver with declared guarantees |

Run cold/warm caches, uniform and fragmented scenes, read-heavy and edit-heavy cases, concurrency, high topology churn, streaming and failures. Measure CPU/GPU synchronization/transfer where applicable. Benchmark optimized builds without heavy diagnostics, then measure diagnostics separately. Record correctness failures even if a method is fast; do not omit failed workloads.

## 7. Run protocol and results schema

1. Define question, hypotheses, profiles, service guarantees, baselines, independent variables and measurement budget.
2. Record code/configuration revisions, hardware/OS/compiler/runtime, solver/provider versions, units, seed, logical input history, fidelity settings, observation configuration, repair setting and data population.
3. Run correctness oracle first. Establish warmup policy, repeat count and measurement intervals before comparing results. Log timeouts, unavailable results and failed invariants.
4. Measure latency distributions (median, tails and maximum with sample count), throughput, peak/steady memory, edit/rebuild spikes, allocation, synchronization, save/load, raw drift and error distributions. Report repeated-run variability; do not claim universal asymptotic scaling from a few points.
5. Store raw data and runnable reproduction instructions in `benchmarks/results/` (or equivalent tracked artifact location). Write a short analysis with limitations. Link relevant result IDs from a decision record, not from the foundational rules.

```yaml
run_id: TBD
case_ids: []
code_revision: TBD
master_revision: '0.3'
profile_and_configuration: TBD
hardware_and_software: TBD
workload_seed_inputs: TBD
variant_and_controlled_axes: TBD
population_counts_units_and_interval: TBD
phase_costs_and_recovery: TBD
baseline_and_candidate: TBD
warmup_repeats_sample_count: TBD
observation_policy: TBD
reconciliation_enabled: false # raw numerical conservation runs only
oracle_and_acceptance_bounds: TBD
raw_data_location: TBD
results: TBD
status: not_run
limitations: TBD
```

This schema is a proposal for a future run record. Start with the [initial benchmark host](decisions/Initial_Project_Direction.md) and capture actual run settings. Throughput goals and lower-end hardware targets remain open.

## 8. Proposed delivery gates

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

The roadmap is not a schedule. Complete a small vertical slice with exact invariants and credible performance comparisons before extending scope. Early work should settle minimum coordinate/query contracts, independent domains and publication, not implement every storage backend or environmental module. Motion support in the foundation need not await moving-fluid physics; optical/acoustic work can proceed once boundaries are reliable. Reorder phases only with recorded dependency and acceptance reasoning.

## 9. Maintenance and decision feedback

Maintain executable tests under `tests/`, workloads under `benchmarks/`, illustrative integration scenes under `examples/` and game consumers under [games](../games/README.md). Keep results and implementation status out of the master and this conceptual catalog. When an experiment justifies a mechanism, record its alternatives, costs, applicability and consequences in [Architecture Decisions](Architecture_Decisions.md) and link evidence. A failed hypothesis may warrant a simpler candidate or a deliberate master amendment. Keep catalog IDs and meanings stable.
