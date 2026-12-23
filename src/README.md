# Source code

The C++20 spatial target has no host, GPU or simulation dependency. [spatial.hpp](spatial.hpp) exposes metre coordinates, signed cell indexing, half-open grid regions, box subtraction and a linear reference ray query over boxes, grid boxes and triangle surfaces. [exchange.hpp](exchange.hpp) provides independent lumped heat, ventilation and collector calculations. The optional [Vulkan preview](preview.hpp) consumes scene geometry. The [games](../games/README.md) own their interaction and presentation rules.

The [experiment](../docs/decisions/Foundation_Experiment.md) uses value copies for retained scenes. Ray directions are normalized. A query can report a known hit beyond an unavailable box with incomplete nearest evidence. Inside starts return the outgoing surface, zero-distance crossings count and equal distances choose the lowest ID. Parallel box faces follow half-open ownership, isolated grazing contacts are excluded, and noncoplanar triangles include their edges. This is per-primitive surface traversal. It does not merge touching solids into one shell. Geometry inputs are expected to be finite and well formed.

## Independent domains

[Domains and Rigid](spatial.hpp) belong to the standalone spatial library. A domain record holds a caller-assigned 64-bit ID, parent ID, local transform and optional immutable obstacle index. Zero is the identity world. The application keeps IDs stable across moves and storage changes. It owns revision numbering, object lifetimes and material inventories. IDs are independent of the primitive labels returned inside a domain.

Build a new `Domains(revision, records)` before swapping the shared snapshot. Supply a fresh nonzero revision on each publication, including geometry edits. The [constructor](domains.cpp) resolves parents in any order and rejects duplicate or reserved IDs, missing parents, cycles, malformed poses and overflow. The snapshot retains its geometry by shared ownership. `world(id)` resolves the full transform. `relative(from, to)` maps between local frames. Keep the snapshot alive for the lifetime of returned references. Concurrent publication still requires caller synchronization.

`snapshot.obstacles().first(origin, direction, reach, offset)` takes world axes and a query origin relative to the optional world offset. It tests conservative instance bounds, then transforms the ray into each candidate's immutable local hierarchy. The query returns the nearest known hit in metres and a completeness flag. Exact ties choose the smallest domain ID then primitive ID. Unavailable space at or before that hit makes the result incomplete, even when an index contains only unavailable space. The strict distance and line-of-sight APIs reject incomplete positive-length segments.

[Domains](domains.cpp) builds a hierarchy over placement bounds for snapshots with at least 64 input records. Smaller snapshots keep the direct scan. Both reuse immutable local indexes. This threshold is a tuning choice. For stand-alone fields, `ObstacleField::indexPlacements()` opts into the same hierarchy. `Obstacles::candidates(box)` counts local primitive enclosures touching a closed query box or point and returns no count if unavailable bounds touch. Triangle enclosures give broad-phase candidates only.

For repeated motion in a single-writer field, call `prepareMotion()` once with unique placement IDs, then `relocate(id, resolvedWorldPose)`. The caller resolves hierarchy and owns invalidation, synchronization and publication. A successful move updates one placement and refits its path. Missing IDs or invalid poses fail before mutation. Copy the field to hold an older observation. Appending a bounded placement invalidates preparation. Large displacements can reduce pruning quality. Rebuild a fresh field if needed. For retained readers, see [immutable publication](#incremental-immutable-publication). See [conversion](../docs/Spatial_Addressing_and_Query_Contracts.md#3-reference-frames-and-conversion) and [population tests](../tests/README.md#represented-and-active-populations).

### Incremental immutable publication

Use [Obstacles::publish](spatial.cpp) for local geometry with stable page slots. Supply a positive slot count, sorted unique replacements and optionally a previous paged index of the same size. Missing slots start empty. Each replacement supplies **all** its items and unavailable boxes. Empty spans clear the slot. The input spans need only survive the call. An unchanged slot keeps its local BVH. Each affected branch recomputes its bounds and unknown coverage from its two children, including after an extreme is removed. A complete replacement builds from scratch. Empty subtrees consume no storage below the root.

The slot is an internal address chosen by the producer. One page can hold multiple primitives with identical hit labels, and labels may repeat across pages. Replacing a page retains no per-primitive handles. `PageWork` counts supplied slots including clears, reused occupied slots, incoming primitives and rebuilt branches. `storageBytes()` counts reachable array capacity and child objects, excluding the root object and control blocks. Two snapshots can count the same storage.

Use [Domains::paged](domains.cpp) for independent moving objects when nearby IDs tend to be near each other in space. Pass complete domain records to insert or replace and IDs to remove. This example assumes a shared pointer `current` and a batch prepared against revision `expected`.

```cpp
auto shape = Obstacles::publish(slotCount, edits, current->get(id).geometry);
Domain records[]{{id, 0, newPose, shape}, {otherId, 0, otherPose, otherShape}};
auto next = current->updated(expected, records, retiredIds);
current = std::move(next); // under application synchronization
```

The expected revision must match the receiving snapshot. Success advances it by one. Reserved or repeated IDs, removing an absent ID, stale revisions, overflow and invalid transforms fail before handoff. Submit one final edit per ID. Checking the revision on a private snapshot cannot arbitrate concurrent writers. The application must keep a single writer or recheck the live base and synchronize the swap. Readers retain a shared pointer. No predecessor chain or background collector is required. The last owner pays for release.

The [placement directory](placement_tree.hpp) splits at differing ID bits and packs up to 16 world children per leaf. Unchanged branches retain exact poses, bounds and geometry. An uninterrupted range of upserts covering every old ID bypasses old storage. `DomainWork` counts affected leaves, records in shared subtrees and rebuilt branches. Its `full` flag marks complete replacement or full resolution. Hierarchies and ordinary nonempty snapshots take the full path on update. This checks final parent relationships and resolves all descendants. A resulting set of independent placements is eligible for paging. Keep using the ordinary constructor for spatially scattered IDs with many reads. See the [measured tradeoffs](../tests/README.md#immutable-publication). Exclusive motion preparation rejects a field copied from a paged snapshot.

## Change journal

[Journal](changes.hpp) is a small, synchronous spatial library service. One history has one writer. `stage(expected, origin, changes)` returns a new value at the next revision. Supply the current revision and an application-defined operation origin. Stage any dependent changes before publishing. A stale base, revision overflow, empty commit, missing domain, malformed bounds or a pose without both supports fails. The original journal is unchanged. Retain the journal value alongside a compatible domain snapshot if a reader needs the old history.

Each change names a stable domain and channel. `Support` pairs local bounds with a conservative world enclosure at the corresponding pose. Supply old support for removal, new support for insertion and both for movement or replacement. Include moved children whose consumers need world invalidation. Bounds describe the changed information. Consumers decide how far consequences propagate.

Use `affects(cursor, domain, channels, region)` to test a cached observation, including an empty observation. A named domain compares local bounds. Domain zero searches all world bounds. Omit the region for a whole-domain dependency. Contact with either extent counts. The last 32 commits are retained, with variable numbers of changes per commit. Older cursors require a refresh, future cursors fail. Keep cursors within one history. This in-memory record of invalidations cannot replay payloads or undo edits.

[comparePart](changes.cpp) compares complete, ordered scenes for one editable part at a fixed pose. It strips equal prefixes and suffixes and bounds the remaining runs. It recognizes a colour-only update when IDs and shapes agree. A combined shape and colour edit uses the geometry channel, so visual consumers subscribe to both. Unavailable input rejects the comparison. Providers with exact edit knowledge may report a tighter support directly.

The [ridge](../games/clearing/ridge.cpp) assigns domain 404 to the screen under the uphill cabin. It stages new boards, journal, measured bands and a new shared placement snapshot before publishing. A colour edit retains the physical frame revision. A pose edit leaves all local indices intact. The preview consumes pending changes before drawing and uploads only the screen hierarchy for a board or finish edit. Reset establishes a new baseline. The implementation still scans the small placement list and replaces a complete edited part. General topology propagation, persistent history and concurrent publication remain open. See [edit verification](../tests/README.md#localized-edits).

## Independent thermal regions

[PropertyView](property.hpp) describes a disjoint, half-open partition in local metres with a domain ID, field revision, typed values and per-region activity. Point sampling returns the covering record or null outside support. It uses a linear scan with piecewise constant values. The view and sample pointers borrow storage. Retain a copy of the owning body before an update to keep old data alive. Providers can use `refineRegions` on a staging vector with their own split rule. It bisects the longest axis only where the focus overlaps. Other channels can choose different partitions or storage.

[ThermalBody](thermal.hpp) in `spatial_environment` takes a stable domain, immutable placement snapshot, disjoint **filled** material boxes and reference temperature. Supply actual occupied volumes, including decomposition around voids. The constructor checks availability, bounds, overlap and material parameters. It cannot infer interiors from triangles or prove agreement with arbitrary geometry. A body copy shares immutable geometry, materials and thermal storage. `place` requires a newer domain snapshot with the same obstacle index. It publishes pose alone. Direct geometry replacement is rejected. Use [material transfer](#material-transfer) to change ownership of a filled cut.

The [solver](thermal.cpp) uses constant coefficients. Capacity in J/K is occupied volume times density times specific heat. The primary value is joules above the reference, so temperature is reference plus energy divided by capacity. Splitting divides both extensive values by volume. A step distributes total source watts over occupied overlap, optionally refining the source plus one requested spacing of halo. Faces elsewhere are insulated except for the optional distributed bath term.

- Each pair sharing a face exchanges equal and opposite joules from the old temperatures. Conductance in W/K is shared area divided by the sum of each half thickness over its conductivity. Zero conductivity insulates. Coordinates of touching planes must match exactly.
- The bath receives `dt * exchange * capacity * (temperature - bath)` joules. A step rejects `dt * (exchange + sum(conductances) / capacity) > 1` for any region. The caller chooses the timestep. Net change over 1e-7 K per step marks activity for diagnostics.
- `compact()` merges all descendants of an original material box only at equal sampled temperatures. An explicit positive tolerance admits peak-to-peak spread in kelvin up to that limit. Summed energy and capacity give the weighted temperature. The method returns the greatest spread discarded. This bounds the immediate temperature change only. Subsequent diffusion can differ on the coarser partition. Refining again starts uniform. The lab refines on input and considers merging every half second only during cooling.
- A staged update checks finite state and the absolute ledger residual against `1e-9 * (1 + |initial| + |input| + |export| + |transfer|)` in joules before replacing live data. The per-body [journal](changes.hpp) reports physical temperature changes separately from representation maintenance. An approximate merge reports both. Its conservative box may cover unchanged neighbours. Pose changes leave the field revision intact. Use one writer with external synchronization.

This bounded experiment checks all pairs of up to 1,024 regions. There is no gradient tracker away from the source, cached adjacency, phase change or coupling to cabin air. The [lab](../games/clearing/README.md#thermal-lab) uploads a separate display buffer when the field revision changes. The shader samples that copy after intersecting the original scene, and has no authority over simulation. See [measurements and limitations](../tests/README.md#independent-thermal-field).

## Physical surface exposure

The standalone [surface query](surfaces.hpp) takes a positive axis-aligned box and explicit neighbouring supports in the same metre frame. `faceContact` returns an optional planar rectangle with the axis and outward direction of the first box. Give it valid disjoint interiors. Only exact coplanarity and positive area count. Both [thermal conduction](thermal.cpp) and the exposure query use this rule.

`surfaceExposure` starts with all six faces. For each touching neighbour, remove the contact rectangle from the remaining patches. Duplicate or overlapping masks therefore remove each point once. Penetration into the target, nonfinite bounds or degenerate boxes fail. The result retains disjoint open rectangles by face, total and exposed areas in m². `above(y)` clips vertical strips at a horizontal plane. A horizontal patch exactly at the boundary uses its outward side. The remaining area lies below.

Callers supply a complete local neighbourhood and decide which medium touches each side. A free patch in a sealed void can have no path to outdoor air or light. Do separate connectivity and visibility queries for those effects. This small-set implementation scans neighbours and remaining patches. Fragmentation can increase work. See [the tests](../tests/README.md#surface-exposure-and-copper) and the [clearing consumer](../games/clearing/hearth.cpp).

## Contact between material owners

[`advanceContacts`](transfer.cpp) takes immutable assembly handles, source watts per owner, elapsed seconds and an optional shared bath temperature and coupling in W/K per body. This small-group solver supports one intact uniform box per unique domain, translated with exactly representable extents. Supply the physical supports explicitly. Rotation, fragmentation, refinement, overlapping solids, duplicate IDs and unstable steps reject the group before handle replacement. A retained input handle continues to expose the old state.

For each unordered pair, intersect the two transverse axes at an exactly coincident plane. Gaps, edges and points conduct nothing. Positive area divided by the sum of half-thickness over conductivity gives W/K. A zero conductivity insulates. Each pair uses the same old temperatures for both ends. The existing thermal step receives the equivalent coupling and bath, checks that conductance times elapsed seconds fits the heat capacity and journals temperature changes.

`advanceContacts` accepts optional `localDegrees` and `localWattsPerK` spans in owner order. Each nonempty span must have one value per owner. Each empty span independently selects its shared default. Zero coupling insulates a body from the bath while solid conduction continues. Callers that own a finite medium must apply the signed exchange to that medium as part of the same step.

Per-owner signed exports include exchange with neighbours. These cancel in the aggregate within rounding. The step reports external supply, signed bath export and absolute internal throughput separately. Only supply minus bath export changes total energy. The [mixed-provider oracle](../tests/transfer.cpp) and [playable checks](../tests/README.md#movable-hearth) cover partial area, separation, restart and movement. Discovery scans all pairs and stages changed assemblies. A larger population will need a measured alternative.

## Selective heat network

[HeatNetwork](heat_network.hpp) is an optional environment service for fixed undirected contacts. Every store starts at the same fixed bath temperature, with zero excess joules. Supply a shared capacity C in J/K, a conductance G per contact and bath coupling B in W/K, and fixed seconds dt. Parallel contacts add. Reject invalid indices, self contacts and steps with dt × (degree × G + B) / C above one. Changing contacts or coefficients requires a new network. Adaptive [ThermalBody](thermal.hpp) remains the material solver.

[Each step](heat_network.cpp) reads prior energies E. For store i, subtract dt × B × Eᵢ / C and add dt × G × (Eⱼ − Eᵢ) / C per neighbour j, then add all pulses at i. Pulse values are finite, nonnegative joules for this tick. The caller supplies continuing sources every tick. The command returns visited counts, directed contact reads, supplied and exported heat. Caller-owned ledgers can sum these deltas.

Changed sites, their neighbours and all pulse sites are scheduled for the next step, even when a pulse exactly offsets a loss. New pulses wake their destinations before evaluation. Unchanged inputs give the same stationary result until one of these dependencies changes. There is no temperature threshold or visibility test. Forcing a full sweep preserves the wake list semantics. All sites scheduled also triggers a sequential sweep.

This single-writer value reserves adjacency, queue, flags, input, next energy and last edits at construction. An evaluation budget failure or arithmetic rejection leaves energies, schedule and prior change list intact. Borrowed spans are current until the next mutation. Copy to retain a snapshot. The game accumulates visual changes across steps and clears them after upload. In the [array view](../games/clearing/README.md#heat-array), float samples reuse the preview field allocation. Full publication initializes each generation. Indexed writes validate all offsets before writing. The host owns generation changes. The synchronous renderer waits for prior GPU use to finish.

## Material transfer

The standalone [partition operation](partition.cpp) accepts authored, disjoint filled boxes and a fully occupied local cut. All faces must lie on the 1/1024 m lattice, even for the mesh example. Integer counts check complete coverage of the cut within a 64-bit count budget. Subtraction produces up to six retained slabs per original box. Each fragment carries its original box index for independent property consumers. Empty, partially missing, overlapping or unsupported input fails. No implicit interior discovery or per-site traversal occurs.

[MaterialAssembly](transfer.hpp) builds a closed experiment with a root and independently owned pieces. Supply explicit material boxes, a reference temperature, a root ID and pose, and choose grid boxes, triangulated boxes or analytical boxes. All input must be available. Copy the assembly to retain a coherent snapshot. Part pointers and field views are borrowed. Synchronize readers and writers externally.

1. Use `cut(local, newId)` on the root or `cutFrom(owner, local, newId)` on any participant with a fresh ID greater than the previous high-water mark. The new owner and donor start with identical local axes and world placement. The [transfer](transfer.cpp) clips each thermal region against matching destination fragments, preserving temperature by scaling capacity and joules by overlap volume. This may split a thermal region along a retained slab boundary outside the cut.
2. The assembly prepares replacement owners, local indexes, journals and the shared placement snapshot before publication. Inserting a new owner is the last fallible step and has the strong exception guarantee. Checks cover each material's volume, mass, capacity and energy, full region coverage, participating budgets and storage limits. The root journal reports both domains on transfer and records piece motion. Independent temperature updates appear in each body's journal. Observe each field revision separately. Snapshot and journal revisions belong to their own histories.
3. Use `place(id, pose)` on an individual piece, or on the root when intact. A conservative bound in the other owner’s frame rejects possible overlaps and can reject valid close fits. Use `advance(id, heating)` independently for each owner. There is no conduction across owners, even before moving apart. For each owner, stored joules equal initial plus supplied plus signed net material transfer minus bath export. All owners use one reference temperature.
4. Call `join(id)` to return a piece to its material coordinates in the root, including a piece cut from another piece. Its ID retires. Call `reattach()` only when exactly one loose piece remains. A join combines current thermal records and external heat accounting. Conduction resumes across the join on the next step.

### Localized transaction preparation

The first cut builds a paged placement snapshot. Subsequent edits submit changed owners and retirements together. For 64 or more original material sources, at least 32 current scene items and ordered groups, the local query index groups 32 source labels per page. A comparison of complete old and new groups detects shape changes even when occupancy and bounds stay fixed. Small or unordered scenes use a full BVH. `TransferWork::retainedIndex` and `detachedIndex` report page work for each destination. Flat builds leave these counters zero. There is still a linear pass over the changed owner's fragments and display items. Field staging, placement validation, display uploads and checkpoint reconstruction have separate costs. Checkpoints store no page layout or trusted acceleration data.

[Transfer](transfer.cpp) stages only changed owners. A nested cut also stages the root journal. Placement preparation reads the proposed participants in stable ID order, accounts for everyone and tests any pair involving a changed owner. Unmodified pairs have the same validated poses and support. A projected fragment that misses the other body's local enclosure cannot touch any of its fragments. Matching transforms use the established disjoint partition. Decode validates every pair from scratch. A successful commit replaces the shared frame pointer on every participant. Old snapshots keep their immutable indexes and field arrays.

Recovery groups destination fragments by source. A prefix table narrows heat clipping to that source without changing contributor order. For each participant the engine accumulates volume, mass, capacity and signed energy in field order, then combines per-source totals across owners. Each heat region must be fully distributed. The [support validator](support_validation.hpp) tests small collections directly. Above 16 boxes it sorts references by the lower endpoint on the axis with the smallest average relative interval length. It stops each scan at the first nonoverlapping interval and checks all three axes on candidates. Shared boundaries are legal. Crowded intervals can still require quadratic work.

`TransferWork` reports partial staging bytes, split counts and optional stage timings in microseconds on success. The [profiles and failure tests](../tests/README.md#localized-material-transactions) include full operation times, allocation counters and prolonged edit sequences.

### Exact support recovery

[Recovery](partition.cpp) operates on the **current disjoint supports**. Each source material keeps its identity. Subtract exact occupied lattice counts from that group's bounding cuboid. A zero remainder proves the union fills the cuboid, even when no two boxes share an entire face. Otherwise merge equal cross-sections along touching faces in each axis and repeat to a fixed point. Partial shapes can retain a nonminimal partition. No edit reversal, original shape lookup or thermal approximation is used to decide geometry merges.

One domain can own many fragments. A fragment split alone allocates no domain. Explicit cuts create identities. Thermal records can cross cut planes and are clipped conservatively. Rejoining preserves their detail. Use `compact(id, 0)` separately for a uniform thermal field. Positive tolerances remain opt-in. The [lab](../games/clearing/README.md#divide-and-rebuild) and [checks](../tests/README.md#fragmentation-and-recovery) exercise varied cuts, detached recuts and different return orders.

The default ceilings are 32 domains including the root, 1,024 support boxes, 4,096 thermal records in total and 1,024 per body. `EditBudget` can impose lower admission limits on a cut or join. The 1 MiB staging check counts prepared destination fragment and thermal vector capacities. It is checked before publication and excludes transient allocation peaks, source tables, geometry, journals and indexes. Exceeding a limit rejects the edit. Rebuild the changed owners' indexes and the common placement snapshot. The implementation still rebuilds each affected owner’s full geometry and can scan many fragments belonging to one source. It has no automatic fracture, physical connectivity test, transit collision, general mesh Boolean operation, arbitrary construction pose, deletion accounting or phase change.

## Material checkpoints

[Binary record helpers](records.hpp) handle little-endian fields, bounds and checksums for material and cabin records. The SPMT layout is unchanged. The [cabin codec](../games/clearing/cabin_save.cpp) owns a separate format. `Plumes::writeStationary` and `readStationary` support a stationary source with stable port ordering. Save active clouds, pending emissions and emission timing. Supply the rebuilt obstacle field when restoring.

[MaterialCheckpoint](checkpoint.hpp) captures an assembly by value at a completed operation or tick boundary, a caller-defined tick counter and a bounded application payload. Encode off that snapshot. [Decode](checkpoint.cpp) returns a new value. Validate the application payload and provider before replacing the live object. Treat a successful load as a new observation history, drop old cursors and republish all derived views even if revision numbers match. There is no outstanding material transaction at a supported save point.

The v2 layout is little-endian with unsigned counts and IEEE binary64 physical values. Lengths are bytes. It is intentionally specific to this solver and transfer model.

| Section | Contract |
|---|---|
| Header | SPMT magic, version, SI units with binary grid exponent 10, total size, 32-bit FNV-1a payload checksum, geometry provider (1 grid, 2 triangulated, 3 analytical). The checksum covers the provider onward and detects accidental damage only. |
| Assembly | Ticks, common domain revision, root ID and ID high-water mark, material and owner counts, reference °C. One to 32 independent world children. Other parents are rejected. |
| Materials | Original source indices, explicit filled supports in metres, density, specific heat, conductivity and initial temperature. The definitions supply coefficients and a coverage check. Current ownership is explicit. |
| Owners | Length, ID, parent, matching placement revision, journal head, local field revision, rigid basis and origin, signed ledger, fragment and region counts. Each 52-byte fragment gives its source material and actual local support. Each 72-byte region contains a fragment index, activity, support, capacity and joules. The saved ordered regions replace construction defaults. |
| Application | Length and up to 64 KiB of host data. [HeatLab](../games/clearing/heat_lab.cpp) v2 includes the selected slot, size and each piece’s pose controls. It uses 60 Hz ticks, including phase within a three-tick thermal step, remaining pulse steps, bath, pause, placement controls, view mode, orbit and merge readout. |

The reader independently validates the original definitions, disjointness and initial energy before constructing indexes only for the current supports. It checks local fragment containment, exact source cell totals, disjointness across owners, heat region coverage and the restored world poses. No serialized cache supplies validation evidence.

The reader also accepts v1 and recovers its original single-cut slab order before loading those heat records. The next save uses v2. Earlier readers cannot open v2. Unsupported versions fail before replacement.

Bounds, placement compatibility, disjoint region coverage, capacities, exact ordered energy sums, ledger balance and opposite transfer commitments are checked before publication. Geometry indexes, collision structures and GPU buffers are reconstructed. Bounded change history is discarded. IDs advance from the saved high-water mark on this branch. Loading an older slot rolls back that branch and does not reserve IDs across unrelated timelines.

[File publication](save_file.cpp) limits the slot to 1 MiB. The single writer flushes a same-directory pending file and publishes by replacement. Windows uses `_commit` and `MoveFileExW` with replacement and write-through. The POSIX path uses file sync, rename and directory sync. Only the committed name is read. The [interruption tests](../tests/README.md#checkpoint-recovery) cover local Windows process exits. Power failure, concurrent writers, network or sync filesystems, cross-platform repeatability and migrations beyond v1 remain unverified.

## Passage measurements and air exchange

`Scene::passages` returns disjoint clear boxes across a supplied panel. It merges clear tiles into runs and joins adjacent runs with identical spans. A nonrectangular opening may yield several rectangles. An empty list means no through path. Missing coverage returns no list. The clearing scans four wall panels this way and uses `opening` for the flue.

`Scene::opening` measures projected clear area and centroid across a supplied straight channel. The caller chooses a Cartesian axis and places both ends in air. It partitions the cross section at projected blocker bounds and queries each tile centre against local geometry. This reference method targets axis-aligned boxes and complete rectangular mesh panels. A single oblique triangle, a bent duct or a highly fragmented scene exceeds its guarantees. Overlapping unavailable coverage returns no measurement. A measured area of zero means blocked. The caller ignores the centroid in that case.

`balanceAir` takes opening areas in m² and external pressure divided by density in m²/s². It solves for one room pressure by bisection with a common discharge coefficient of 0.62. Signed volume rates in m³/s sum to zero within numerical tolerance. The optional environment module can derive pressure terms from host-supplied wind, opening geometry and layer temperatures. The solver assumes constant density for flow balance.

[LayeredAir](layers.hpp) advances two internally mixed volumes and a thermal lining with one explicit transport step. The caller supplies separate incoming and outgoing flows per layer, heat, tracer source, circulation and mixing rates. The solver moves heat and tracer at donor concentrations and redirects excess volume across the interface at either volume limit. It reports net heat lost to the environment and tracer carried out. Unbalanced inputs and unstable transport steps are rejected before publication. The caller adds any incoming tracer after this step.

Each layer stores an oxygen volume fraction. Multiply it by current layer volume to get the oxygen inventory in equivalent m³ at the model's fixed density. Inflows carry the specified exterior fraction. Outflow and internal transfers use the donor's old fraction. The caller supplies per-layer consumption rates and receives integrated oxygen input, output and use. Untracked reaction products replace consumed oxygen at equal volume. The update rejects invalid fractions, negative use or overdraft before publishing either layer. The [clearing](../games/clearing/README.md#oxygen-and-fire) owns ignition, source parameters and gameplay responses.

## Analytical parcels

[Parcel](parcels.hpp) represents a finite, positive-radius sphere of nonnegative tracer. Its concentration falls as the square of one minus squared relative distance and integrates to the parcel inventory. `collect` samples concentration times incoming volume for all destinations together. If demand exceeds a parcel's inventory, each request receives the same fraction of its demand. The function debits the parcel and adds to the caller's receipts. Start with zero receipts each step and accumulate across source pools in a common coordinate frame.

The optional `collectFiltered` experiment bounds groups of six adjacent samples in each source frame. Candidate parcels still use individual density and visibility tests and compete in the original order. The [comparison](../tests/README.md#parcel-filter-comparison) retains all-pairs `collect` as the runtime default.

## Environmental module

The [build](../CMakeLists.txt) exposes `spatial_environment`, an optional C++20 library linking only `spatial`. The [standalone chamber](../tests/environment.cpp) is a complete example. Build just the engine and its tests with a C++20 compiler and CMake.

```sh
cmake -S . -B build-engine -DSPATIAL_CLEARING=OFF -DSPATIAL_PREVIEW=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-engine --config Release
ctest --test-dir build-engine -C Release --output-on-failure
```

The foundation already provided geometry, passage measurement, pressure balancing, layer transport, oxygen accounting and parcel collection. The following functions move the clearing's reusable mechanisms behind public interfaces.

| Interface | Responsibility |
|---|---|
| [react](environment.hpp) | Given ignition, a normalized supply, an oxygen fraction and two thresholds, scale power in W, smoke units/s and oxygen use in equivalent m³/s together. No room or player required. |
| [planBurn](environment.cpp) | Estimate demand in joules at the starting oxygen fraction. Limit it to available energy and return the remaining joules, effective reaction and supply fraction. Pass that fraction to the atmosphere source once. Commit the inventory only after successful advancement. |
| [airflow](environment.cpp) | Derive wind pressure and integrated buoyancy per vent, solve signed rates, route each band across the layer interface and calculate capture, export and inlet samples. Each receiving layer uses three positions across and two heights. |
| [Atmosphere and Region](environment.hpp) | Hold room, cloud and cumulative budgets per participant. Supply a profile, shell, circulation, exterior conditions, vents, optional exhaust index, source settings, dispersion and local obstacles. Bind a domain snapshot or use a translation for standalone fixtures. |
| [Plumes](aerosol.hpp) | Batch emissions per band, move existing clouds, grow and disperse them, account for retired mass and query local concentration. Keep vent ordering stable across steps. |
| [sampleAir and AirSample](environment.hpp) | Blend temperature, oxygen fraction and tracer concentration across the interface. Compute transmission along a uniform path from concentration, extinction and length. The caller selects indoor or exterior samples. |
| [Exposure](exposure.hpp) | Optional integrated dose and bounded strain with caller-supplied severity, buildup and recovery. No player dependency in the solver. |

`lowExchangeWatts` and `highExchangeWatts` add signed external power to each layer. For a single cabin, the room and wall energy change equals the change in `heated + exchanged - lost` in joules. `heated` counts the combustion share reaching the room. `ventilated` reports the part of `lost` due to net air transport. Subtracting both would count ventilation twice.

`advanceAtmospheres` is the synchronous transaction boundary. Submit all competing regions together with distinct state owners and a positive step in seconds. It stages room solves and counters, samples all inlets from pre-existing clouds, credits the receiving layers, then advances the outdoor pools and queues exhaust. New emissions become eligible for collection on subsequent steps. A failed solve, invalid transport or incomplete obstacle query abandons all staged changes. Publication uses nonthrowing moves. The caller must exclude concurrent readers and writers. Direct calls to lower-level mutating kernels do not provide the group guarantee.

## Connected air volumes

[balanceNetwork](pressure.hpp) takes a room count and pressure edges. Room numbers start at one. Node zero is the exterior. A positive rate q flows from `from` to `to`. Pressure and head are divided by density (m²/s²). For an opening of area A in m², the equation is `p_from − p_to + head = q |q| / (2 (0.62 A)²)`. A zero-area edge carries no flow.

The [solver](pressure.cpp) builds a forest, preferring large openings. Each additional edge closes a loop. Bisecting a flow correction around that loop preserves volume balance at every node. Each sealed component has one arbitrary zero pressure. A loop residual above 1e-10 after the sweep limit (512) fails the solve. This approach targets small networks. Large graphs and extreme resistance ratios need separate convergence and cost studies.

At the [atmosphere API](environment.hpp), `networkAirflow(sites, links)` uses **zero-based indices into sites**. Supply each measured internal opening band once as an `AirLink` with positive area in the first site's local coordinates. Omit it from both exterior vent lists. Only exterior vents receive wind pressure. The internal head compares buoyancy on both sides at a common elevation, accounting for vertical translation. The returned room bands count exterior inflow as positive. Link rates are positive toward the second site. Sites without links retain the single-room solve.

Use `advanceAtmospheres(sites, dt, links)` to transport air. Split each internal flow at both rooms' previous layer heights. The donor's outgoing volume supplies the receiving layers with rate-weighted heat, oxygen and smoke through `AirFeed`. Each transfer debits the donor once. It creates no outdoor parcel and cannot travel on through another link in the same step. The same staged publication guarantee applies across the group.

`Atmosphere::returned` and `exhausted` count gross tracer transfers including repeated internal crossings. `collected` is the subset of incoming tracer withdrawn from outdoor clouds. Use current inventories for conservation and `collected` for outdoor uptake. The [ridge trial](../games/clearing/README.md#two-cabins-on-the-ridge) configures fixed volumes and prescribed exterior conditions. See the [bounded checks](../tests/README.md#connected-pressure-on-the-ridge).

### Air and moving frames

Supply the same immutable `Region::snapshot` to every participant, its domain ID and zero legacy translation. The environment checks that each region's obstacle pointer agrees with its domain. A domain may have no geometry, as with the porch nested in the upper cabin. Other domains in the snapshot still block outdoor paths. Domain links also require `peerCentre` in the second frame. The centres must agree to within 1e-7 m. The caller remains responsible for the measured area, orientation and continued physical connection. Overlapping bounds create no links.

Each step assumes stationary poses with world +Y up. Tilted atmosphere frames are rejected. Wind and drift use world axes. The solver resolves wind in local axes, measures buoyancy at the common elevation and transforms inlet samples, exhaust positions and normals. Indoor layers follow their owning region. Motion between steps is a discrete placement change with no inertial or swept collision response.

Each outdoor pool fixes a world-aligned storage origin at its first step. Add `Plumes::storageOrigin()` to a cloud centre for its world position. Pending tracer is already in that frame. A changed emitter pose flushes the old batch separately before accumulating new exhaust. The emitting atmosphere still accounts for the pool. Removing its owner while material survives would require a lifetime or transfer policy. [The ridge](../games/clearing/README.md#move-the-uphill-cabin) keeps both owners alive.

## Shared obstacles

[Obstacles](spatial.hpp) builds an immutable bounding volume hierarchy over a supplied scene, with the same primitive intersections as `Scene::first`. A segment returns the nearest surface distance in metres, no distance on a clear path, or an exception on incomplete coverage before or at the result. After an edit, rebuild the index or replace the affected pages. [Outdoor motion](aerosol.cpp) sweeps the centre horizontally, tries alternate sideways motion on contact and limits rise using measured headroom. Each region supplies its own local snapshot. `ObstacleField` places snapshots by rigid transform and compares the closest hit against the nearest unavailable coverage across all of them. Unknown space behind an established nearer blocker cannot change the answer.

`advanceAtmospheres` uses this same field for centre motion and intake samples. A parcel only contributes if the sample lies within its radius and the straight segment from its centre is unobstructed. Test visibility before summing competing demand. A blocked request cannot withdraw inventory. Occlusion masks the free-space density at a point without rescaling the rest of the kernel. The sum of parcel inventories remains authoritative. Integrating a clipped kernel over space can undercount it.

Use `outdoorDensity(regions, point)` to query all submitted pools at a shared-space point against current geometry, even after a paused edit. `Plumes::density` samples one pool in stationary storage coordinates against the field retained from its last step. The single-argument `Parcel::density` is the free-space reference. Direct paths cannot model diffusion around corners. Clouds can still drift around edges before sampling. Edits enclosing existing centres have no general displacement solution yet.

## Integration limits

The [clearing](../games/clearing/clearing.cpp) adapts authored panels, labels, ignition and tuning to engine inputs. It stages rain collection before atmosphere advancement and applies the bucket changes only after success. It also selects interior bounds, player movement, breathing thresholds and visual cues. These are scenario choices. [Timber](../games/clearing/timber.cpp) uses bounded material cuts and fixed game-specific piece records. Tree harvesting, exterior oxygen depletion, continuous frame motion and automatic discovery of connected enclosures remain open. State copies and per-step allocations suit small fixtures and need profiling before scaling.

The optional Windows `preview` target links the spatial foundation and Vulkan. It handles scene upload, dispatch and readback. Its camera and buffer layout still encode clearing effects. The separate `clearing_host` links the preview and scenario, builds [woodland.comp](../games/clearing/woodland.comp) and owns the window, HUD and input. Both executables use this host. Neither engine library includes or links a game. The preview estimates outdoor occlusion at the midpoint of each visible cloud chord and uses mean smoke for the uphill cabin. It never supplies concentration to gameplay. A portable rendering interface remains exploratory.

See [tests](../tests/README.md) and [query contracts](../docs/Spatial_Addressing_and_Query_Contracts.md) for current coverage and longer-term obligations.
