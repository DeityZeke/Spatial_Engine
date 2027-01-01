# Spatial Addressing and Query Contracts

**Companion specification:** revision 0.2 · aligned with master v0.3

**Status:** proposed design; not an implemented or validated specification.  
**Scope:** Mathematical addressing, frame conversions, spatial discovery, query evidence and consumer-facing semantics.

**Authority:** [Spatial Engine master v0.3](Spatial_Engine_Design_v0.3.md) remains the overarching design reference. This document elaborates its applicable contracts; it does not supersede them. Any new implementation choices, example limits, interface shapes or algorithms here are proposals unless recorded through [Architecture Decisions](Architecture_Decisions.md).

**Master coverage:** [Master §3.2](Spatial_Engine_Design_v0.3.md#32-transforms-and-precision), [Master §3.5](Spatial_Engine_Design_v0.3.md#35-domain-queries-and-ownership-across-changing-transforms), [Master §3.6](Spatial_Engine_Design_v0.3.md#36-mathematical-addressing-and-coordinate-conversion-contract), [Master §4.2](Spatial_Engine_Design_v0.3.md#42-evidence-aware-results), [Master §4.5](Spatial_Engine_Design_v0.3.md#45-observation-independence), [Master §5.5](Spatial_Engine_Design_v0.3.md#55-independent-resolution-and-accuracy-dimensions), [Master §6.1](Spatial_Engine_Design_v0.3.md#61-query-services-independent-of-simulation), [Master §6.2](Spatial_Engine_Design_v0.3.md#62-coarse-first-traversal-and-conservative-summaries), [Master §6.3](Spatial_Engine_Design_v0.3.md#63-aggregation-and-service-semantics), [Master §8.4](Spatial_Engine_Design_v0.3.md#84-geometry-evidence-and-localized-invalidation), [Master §21.4](Spatial_Engine_Design_v0.3.md#214-discovery-temporal-and-representation-contract-api).

## 1. Public address types

A position is a point with declared units and frame; a cell address identifies a bounded region in a provider's addressing scheme; a region describes a spatial support; a boundary may have zero volume. An object's stable identity is distinct from its address. Queries accept named frames and compatible transform revisions; they do not require that a moving domain align with world-grid cells.

Proposed interface vocabulary (language-independent, no ABI implied):

```text
Point: frame, coordinates, unit
CellAddress: domain, provider (if needed), signed indices, axis levels or extents
Region: frame, shape, support, contact/containment mode
Ray: frame, origin, direction, parameter interval, contact policy
QueryRequirements: operation, target channel, filters, scope, time, required evidence,
                   accuracy, completeness, conversion policy, fallback and budget
```

The storage provider may use another internal address scheme. It must still map support and guarantees into this contract. Coordinates outside a finite domain report outside scope unless the domain explicitly defines another behaviour.

## 2. Aligned grid ownership

[SX1](../benchmarks/results/SX_Address.md) verifies the optional directed cell mapping, inherited offsets and signed endpoint checks. Zero belongs to [0,1) in index units. The negative flag with stored magnitude zero selects [−1,0). Displacements use ordinary signed distance. The direction flag describes which side owns a cell.

The [survey scale table](Terrain_Scales.md#exact-sizes) expresses tool widths in engine increments. The standard 250 mm block spans 256 increments along each axis. The 62.5 mm landscaping step spans 64, and the 7.8125 mm sculpting step spans eight. Changing a tool preserves existing addresses and the provider's ownership rules.

For local origin `o`, positive axis sizes `s`, and signed integer indices `i`:

```text
C(i,s) = product over axes a of [o[a]+i[a]*s[a], o[a]+(i[a]+1)*s[a])
index[a] = floor((point[a]-o[a])/s[a])
center[a] = o[a]+(i[a]+1/2)*s[a]
```

Dyadic levels use `s[a]=2^level[a]` metres in the baseline metric frame. The minimum target grid scale is `2^-10 m = 0.9765625 mm`, distinct from exactly 1 mm. Position precision may be finer than that. A cell center may require an additional fractional bit or equivalent representation. For same-origin aligned refinement of one axis, child indices are `2*i` and `2*i+1`; coarsening by `k` levels yields `floor(i / 2^k)`. Combine child indices by Cartesian product across the chosen axes. A parent is defined by its selected coarsening directions, not unique for arbitrary anisotropic partitions.

### Reference cases (origin 0 m, size 1 m)

| Coordinate x | Owner index | Cell support |
|---:|---:|---|
| -2 | -2 | [-2,-1) |
| -1.0001 | -2 | [-2,-1) |
| -1 | -1 | [-1,0) |
| -0.0001 | -1 | [-1,0) |
| 0 | 0 | [0,1) |
| 0.9999 | 0 | [0,1) |
| 1 | 1 | [1,2) |

Use mathematical floor, not truncation toward zero. For example, the level-0 parent of a level--1 cell with index -1 is index -1, not 0. Use checked arithmetic for indices, products, child operations, extent endpoints and intermediate representations; reject overflow and nonfinite values. Integer bit shifts alone do not constitute a portable signed-floor contract. Exact, rounded and conservative conversions must be distinguished.

The [hexadecimal spatial addressing note](research/Hexadecimal_Spatial_Addressing.md) records a deferred encoding experiment for aligned supports. The ownership rules above apply independently of any future storage choice.

## 3. Reference frames and conversion

The [placement index](../engine/README.md#independent-domains) can accelerate world rays across many shared local shapes. The independently movable query field accepts already resolved world poses. The caller must update affected descendants and coordinate publication with authoritative state. A bounds refit changes query acceleration only. A closed point or regional candidate count includes touching enclosures and reports unavailable coverage explicitly.

The initial proposed baseline uses rigid translation/orientation. For child local point `p`, a candidate convention is `p_parent = R*p+t`, with a documented rotation representation and multiplication order. Compose parent transforms at a compatible time/revision; transform an incoming query into a provider's local frame before evaluating exact local support. Positions include translation; directions do not. Normals need the correct transform. If optional uniform positive scale is supported, lengths, areas and volumes scale by `s`, `s²`, `s³` respectively. Resizing a physical object is not a mere coordinate conversion and must preserve resource/ownership obligations. Arbitrary affine transforms are not a baseline requirement.

Relative velocity between world and local medium includes frame translation and rotation; for a rigid body with origin velocity `v0` and angular velocity `omega`, the world frame velocity of a fixed local point is `v0 + omega × (p_world - origin_world)`. A fluid solver sampling relative wind must use a consistent time and frame. The host supplies motion; the engine need not implement rigid-body dynamics.

| Requested conversion | Result contract |
|---|---|
| Exact | Lossless result or explicit unsupported/rejected status. |
| Nearest | Rounding and tie rule plus error bound. |
| Conservative outward | Enclosure of true support, suitable for candidate retrieval. |
| Conservative inward | Verified subset, not necessarily complete. |
| Bounded approximation | Meet requested error in applicable quantities, or reject. |

A rotated barrel may have no exactly grid-aligned world representation. Keep local support and use conservative world bounds; do not round away a thin wall. Candidate numeric formats (fixed point, signed indices, double coordinates, region/local offsets) remain open. Each provider must document representable range and units, overflow handling, and conversions between types.

### Implemented rigid frames

The [standalone foundation](../engine/README.md#independent-domains) uses a right-handed orthonormal basis stored by columns. Axis angles are in radians, positions and displacements in metres. `parent.compose(child)` applies the child transform first. For a rigid pose, points use Rp + t, directions, displacements and normals use Rv and inverse conversion applies the transpose after any origin subtraction. Relative transforms subtract origins before rotating. The code rejects scale, shear and reflection. It checks squared column lengths, orthogonality and the right-handed cross product to tolerance 1e-12.

Frame arithmetic uses binary64. Each supplied or composed translation, including a requested relative transform, must have finite length at most 2^40 m. The exact local grid index range is unchanged. A world point rounded at large coordinates can lose local precision. Prefer relative origins and retain local cell addresses. The [controlled tests](../tests/README.md#domain-motion-and-detachment) use a 5 µm round-trip tolerance near 2^34 m and 1e-10 m intersection tolerance in a small scene. They establish fixture-specific error bounds. Arbitrary boundary classification at those tolerances remains unverified.

World bounds project the local box half-extents through the absolute basis and add a per-axis guard of `8e-12 × (1 + |origin| + |lo| + |hi|)` in metre coordinates. The guard accommodates basis tolerance and rounding, growing deliberately loose at large offsets. The local query remains authoritative. Finite, well-formed local primitives are required. This implementation offers approximate transformed intersections with exact floating-point tie comparison. It provides no certified exact conversion for rotated contacts or globally aligned cell ownership.

## 4. Contact, intersection and traversal semantics

Cell ownership is not geometric contact. Adjacent half-open cells have unique point ownership but can touch. Define whether a query includes zero-distance contacts, inside starts, tangencies, simultaneous axis crossings, boundary-only intersections or positive-measure overlap. A ray at x=0 heading left immediately enters cell -1 after its origin; the origin belongs to cell 0. A ray along an exact cell face needs a declared contact policy, not accidental results from iteration order. Stable tie-breaking is required when the operation promises a unique ordered result.

For two-sided triangle surfaces, the CPU first-hit query projects ray-relative endpoints onto the plane perpendicular to the dominant coordinate axis along the ray. Both triangles sharing an edge test the same endpoints. Reversing the edge reverses its sign, and either side accepts zero. Exact distance ties retain the existing ID rule. The [decimal panel tests](../tests/foundation.cpp) cover vents and narrow gaps on the tested floating-point build. Near-degenerate triangles, extreme scales and alternative floating-point contraction modes have no exactness guarantee.

| Operation | Required meaning |
|---|---|
| First hit | Closest qualifying intersection under the declared contact and tie policy; certify no unresolved closer candidate. |
| Any hit | At least one verified qualifying hit; no closest-hit claim. |
| All hits | Ordered qualifying intersections under the requested coverage; mark gaps or unresolved segments. |
| Traversal length | Actual clipped segment length through applicable material; bounds only when labeled. |
| Swept shape | Intersection or conservative possible contact of a shape along a trajectory over the declared interval. |
| Region coverage | Positive-measure overlap, contact, or containment as requested; union overlap rather than double-counting. |
| Nearest qualifying | Distance definition, candidate filter, and proof that unresolved closer support cannot invalidate a complete result. |

### Contact candidates

[Bounds queries](../engine/geometry/bounds_query.hpp) use closed overlap for possible contact, including tangencies and flat bounds. Half-open cell ownership and positive-volume material intersection keep their own rules. The caller supplies conservative bounds over the full interval in a common frame. Each unordered pair is reported once using input slots. Slots and traversal order have no persistent meaning. The response stage must verify contact using the underlying shapes.

[Domains::candidates](../engine/spatial/spatial.cpp) queries a retained snapshot through the existing placement hierarchy and geometry pages. The result carries domain IDs and local primitives. Conservative transforms can add false positives. An empty complete list excludes candidates in the queried region. Overlapping unavailable coverage withholds the list. A result over budget fails before returning a partial list. No snapshot alone proves an interval clear of moving arrivals.

For reuse across revisions, check affected frames and channels, including old and new supports, swept motion and topology changes. A retired cursor needs new evidence. [Current integration and limits](Physics_and_Spatial_Services.md).

## 5. Evidence-aware results

Separate query outcome from accuracy, temporal validity, coverage, provenance and authority. A present or absent result can be verified only within the support established. Unresolved, unavailable, uninitialized, unsupported and outside scope are not zero. Partial results identify what has and has not been established. Approximate, historical and predicted are qualifiers, not replacements for availability.

Example: 0–10 m empty, 10–20 m unavailable, 20–30 m empty, verified wall at 30 m. Any-hit succeeds. First-hit returns a known hit at 30 m with unverified earlier support, unless the gap can be resolved. A projectile that needs an exact first intersection must not pass through or hit as if the missing region were empty; an acoustic estimate can use an explicitly selected conservative fallback.

```text
Observation / QueryResult (logical fields)
  value_or_bound, outcome, coverage, completeness
  applicable_support, domain, medium, provider, authority
  time, revision, validity_interval, provenance
  accuracy_and_resolution, conversion_guarantee, fallback_used
```

A resolved read handle may carry common metadata for a typed batch. It does not grant access beyond its declared support or revision. A stale or incomplete index can be used only if it still gives conservative evidence or is bypassed/repaired. Unknown data must not be pruned as if known empty. An implicit procedural provider may establish verified absence or a value where its rules actually define it.

### Edited space queries

[GEO2k](../engine/geometry/space_query.hpp) measures a bounded region in metres. A provider supplies non-overlapping convex parts in one frame. `SpaceRegion::occupied(material)` counts solid volume in m³, optionally filtered by material. `capacity(y)` counts free volume below absolute elevation Y across **all** components. A known zero is a valid answer. Unknown coverage, invalid inputs, unsupported geometry and exhausted work limits have distinct statuses and provide no usable volumes or routes.

To join regions, keep their storage alive and immutable for the life of a `SpaceGraph`. Inputs must belong to one accepted history. Adjacent boxes may share faces. Their interiors must be disjoint. The graph checks finite positive volumes, total volume closure to 1e−8 relative error and matching chart and edit revisions within each owner. A nonzero group also requires a common edit generation across owners. The provider guarantees convexity, outward winding and a complete interior partition. Equal revision numbers cannot identify forks. Discard derived graphs when changing sites or histories. Node numbers and component labels are local to a graph.

- `links` carry convex free-to-free intersections oriented from node A to B, with minimum and maximum elevations. `walls` carry material and a normal from solid into free space. A shared edge, vertex or disjoint pair of openings gives no positive-area connection.
- `aperture(i,j,y)` sums areas in m² on the common interface strictly below Y. It can include multiple unrelated passages. It measures the interface, independent of how far a passage continues.
- `path(p,q)` asks about two points within the supplied supports. An endpoint outside coverage, on a solid or ambiguous between components gives no result. A known disconnected pair has infinite spill. Otherwise the spill value is the infimum stage reaching both probes via positive-area links. It includes both probe heights. A level **above** that value admits a route. A mere touch at the sill passes no area. Use low probes to find an outlet sill.
- Convexity survives clipping below a horizontal plane. Sorting links by their lowest elevation and joining components in order finds the lowest pass even if the shortest route goes higher. The [detour test](../tests/space_graph.cpp) finds a 375 mm saddle in a 64 × 64 field with an 875 mm direct crest in both input orders.

These are bounded geometric answers. They imply neither finite-body clearance nor any particular discharge, pressure, permeability or material transport. The [two-pool trial](../benchmarks/results/Wet.md) qualifies a fixed control surface through a measured wall. Arbitrary control volumes remain open. See the [chart adapter](Spatial_Information_and_Representation.md#measuring-an-edited-chart) and [chamber experiment](../benchmarks/results/Space_CPU.md).

#### Submerged connectivity

Use [reachableCapacity](../engine/geometry/reachable.hpp) for a finite elevation and a free seed below it. Include only parts joined to the seed through **positive shared area strictly below the elevation**. A path over a sill does not join the wet regions at equality. Sum the clipped pieces of the seed component once. A dry, ambiguous or solid seed, incompatible publication, missing region or unsupported query gives no answer. [Two 125 L pockets](../tests/reachable.cpp) illustrate the difference. At half depth with a closed web, the aggregate is 125 L while the seed reaches 62.5 L. The same distinction holds just at the tip of the opened wedge.

[CapacityCurve](../engine/geometry/reachable.cpp) certifies one settled pool. Immediately above each distinct floor, all parts with positive volume must be joined. As the level rises between floors, links can only be gained. Failure at any floor requires separate pools or a different solver. Integrate quadratic horizontal areas between vertex heights into cubic volume bands. Inversion uses a linear or quadratic solution where available and 56 bisections otherwise. Endpoints saturate for geometric queries. The liquid owner must reject overfill separately. Both measurement and construction consume current, compatible [edited space](#edited-space-queries).

## 6. Discovery and aggregation strategy

The query dispatcher resolves candidate domains/providers, checks supported operation and evidence requirements, uses safe coarse summaries to eliminate irrelevant support, and descends only where needed. A min/max summary can reject a temperature threshold if its bounds prove no match; material-presence summaries can eliminate regions without qualifying fuel. Maintain summaries only when measured savings justify invalidation and storage costs. Query execution does not have to traverse a tree if a direct analytic or aggregate answer suffices.

```mermaid
flowchart TD
  A[Resolve query scope, requirements and snapshot] --> B[Find conservative candidates]
  B --> C{Summary sufficient and valid?}
  C -->|Proves absence or complete answer| D[Accumulate result or prune]
  C -->|Not sufficient| E[Inspect provider support or refine read view]
  E --> F{Evidence adequate?}
  F -->|Yes| D
  F -->|No| G[Record uncertainty or apply explicit fallback]
  D --> H[Resolve completeness, ownership and ordering]
  G --> H
  H --> I[Return result with applicable guarantees]
```

For sums, define whether a quantity is intensive or extensive. Integrate density over actual support, rather than summing cell values. Weight averages by the specified measure (area, volume, mass, capacity or application rule). Count each authoritative inventory once even when several indexes or descriptions overlap. Counts distinguish identities, cells at a requested scale and occupied measure; they are not interchangeable. Connected queries specify the topology type, port/filter rules and revision rather than inferring connectivity from spatial adjacency alone.

### Conservative summaries

Start with the largest economical description that can establish the requested result. A direct intersection may already suffice. Otherwise a provider may skip verified empty spans, reject whole regions or use a prepared index before inspecting finer evidence. Preserve the same filters, contact rules, world-distance ordering and coverage on native, prepared and batched paths.

Summaries can be extended and maintained independently. For each summary declare the predicate or bound it supports, authority and source, spatial and channel coverage, frame, revisions, valid interval, invalidation triggers and fallback. Reuse it only for a claim it proves.

| Candidate summary | Safe use under its stated coverage | Limit |
|---|---|---|
| Minimum and maximum occupied height | Skip a ray interval wholly above or below all covered terrain and vegetation in the same frame | Terrain alone cannot exclude a tree or passing vehicle. Include tangency per §4. |
| Occupied bounds, occupancy mask, material or boundary presence | Reject disjoint support or a proven missing class | A positive mask may require a finer test. Separate flags do not prove co-location. |
| Field extrema, maximum speed, conservative distance lower bound | Exclude a threshold, bound reach over a valid interval, or prune a farther candidate | Average values and instantaneous speeds without future bounds cannot prove these exclusions. |
| Quantity total or optical transmission bound | Answer a covered integral or test a transmission threshold for a supported path | A whole-region total does not determine a clipped integral. |

Apply these tests to material discovery, lighting, acoustic paths, hydrology or thermal radiation only where the phenomenon's own rules support the inference. False positives may add work. A rejection must never hide a required match or evidence gap. After an edit or motion, publish a safe bound, invalidate and bypass it, or qualify the result under §5. Measure construction, maintenance, memory, publication and query savings [together](Verification_and_Benchmarking.md#supplemental-workloads).

## 7. Resolution and observation support

| Dimension | Meaning | Illustrative value |
|---|---|---|
| Address precision | Precision of point/frame coordinates | 0.1 mm |
| Geometry resolution | Detail of physical boundaries | About 1 mm |
| Storage resolution | Spatial support of stored property records | 25 cm |
| Simulation resolution | Effective spatial discretization of calculations | 50 cm |
| Observation support / sampling resolution | Point, line, area, volume or sampling footprint represented by the observation | Interpolated point or 1 m³ mean |
| Output precision | Numeric formatting or representation precision | 0.01°C |
| Physical accuracy | Agreement with the declared target model/phenomenon, not numeric formatting | Estimated ±0.5°C |
| Rendering fidelity | Visual detail selected for presentation | Distant simplified mesh |
| Temporal resolution | Time step or sampling cadence for a named service | 100 ms between field publications |

The table's values are illustrative, not accuracy targets. A millimetre-addressed point inside a 50 cm thermal simulation can yield an interpolated sample; the output may have many digits without any corresponding physical accuracy. If the requested observation accuracy is unattainable, return a qualified answer or unsupported/unavailable. Explicit simulation fidelity requests use [Interaction contracts](Interaction_and_Simulation_Contracts.md), not a hidden side effect of a high-precision query.

## 8. Proposed API families and failure behaviour

```text
ResolveFrame / ConvertPoint / ConvertSupport
AcquireSnapshot / ReleaseSnapshot
Sample / BatchSample / QueryRegion / QueryBounds
TraceRay / Sweep / FindNearest / FindConnected
Integrate / Count / Classify / Enumerate
PrepareObservation(snapshot, channel, support, requirements)
RequestSimulationFidelity(...)  # explicit configuration operation, not a query
```

Each family states the supported filters, ordering, result lifetime, units and revision compatibility. A deadline does not turn a partial nearest hit into a verified one. A consumer may request a stricter answer, accept an explicitly bounded estimate, defer, or reject. Preparation of an index or read-only materialization is passive; authoritative detail establishment, physical advancement, and configuration changes are separate operations.

## 9. Validation and first implementation

Build a brute-force reference over small exact grids and shapes. Compare optimized traversal to that reference for negative positions, exact boundaries, rays in both directions, tangencies, simultaneous crossings, region clipping and ties. Generate seeded random coordinates and transform cases, including large offsets and rejected overflow. Test missing/unloaded providers, overlapping domains and revisions, and compare point, regional and directed answers under the same support semantics. Repeat passive queries in different orders; committed histories and random streams must remain equivalent.

Before selecting a numeric type or traversal algorithm, set target coordinate extent, supported shape/contact policies, precision bounds and an initial provider capability matrix in [Architecture Decisions](Architecture_Decisions.md). Use [Verification](Verification_and_Benchmarking.md) for measured pass/fail criteria. No numeric storage format, ray algorithm or global coordinate range is finalized here.
