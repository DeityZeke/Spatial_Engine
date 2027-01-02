# Spatial Information and Representation

[G1f](Modular_Shared_Botanical_Geometry.md#g1f-continuous-preview) combines a carved field, socket-relative analytical tapers and instanced native clipped cells. The seed and embedded source determine placement. Field axes persist for parenting even when geometry is rendered in another frame. Joint overlaps and scaled display instances provide no material accounting or bond guarantee.

[G1e](Modular_Shared_Botanical_Geometry.md#g1e-sculpted-preview) retains woody endpoints and attachment fractions, separate twig assemblies and complete Maker sources. The sparse bark and crown field, local blade sections and rendering placement each have their own scale. A visual overlap or an index into a shared spray cannot establish a physical connection or identify an item of stock.

[G1d plants](Modular_Shared_Botanical_Geometry.md#g1d-implemented-subset) retain parent sockets and metric local sections. Uniform placement scale and yaw are independent of cell pitch. The prepared hierarchy supplies bounds for visual rays. The [seven new native objects](Asset_Library.md) continue to use ordinary MVX occupancy and game bindings.

[G1c surface contract](Material_Appearance.md) · A local sample coordinate is derived from the exact hit and object frame. Pitch controls occupied geometry. Repeat and detail control appearance. Both the [vessel profile](Make_Voxel_Object.md#profiles-and-material-detail) and rock strokes compile to the existing oriented cells. A cut changes occupancy and its new appearance is sampled at the resulting surface.

**Companion specification:** revision 0.2 · aligned with master v0.3

**Status:** proposed design; not an implemented or validated specification.  
**Scope:** Provider model, authority, storage choices, independent properties, spatial composition, preservation and lifecycle.

**Authority:** [Spatial Engine master v0.3](Spatial_Engine_Design_v0.3.md) remains the overarching design reference. This document elaborates its applicable contracts; it does not supersede them. Any new implementation choices, example limits, interface shapes or algorithms here are proposals unless recorded through [Architecture Decisions](Architecture_Decisions.md).

**Master coverage:** [Master §3.1](Spatial_Engine_Design_v0.3.md#31-independent-coordinate-spaces), [Master §3.3](Spatial_Engine_Design_v0.3.md#33-overlap-ownership-and-boundary-exchange), [Master §4.1](Spatial_Engine_Design_v0.3.md#41-information-model), [Master §4.3](Spatial_Engine_Design_v0.3.md#43-logical-existence-residency-and-obligations), [Master §4.4](Spatial_Engine_Design_v0.3.md#44-detail-obligations-and-procedural-worlds), [Master §5.1](Spatial_Engine_Design_v0.3.md#51-resolution-hierarchy), [Master §5.2](Spatial_Engine_Design_v0.3.md#52-representations), [Master §5.3](Spatial_Engine_Design_v0.3.md#53-channel-independence-and-storage-states), [Master §5.4](Spatial_Engine_Design_v0.3.md#54-compaction-and-refinement), [Master §5.5](Spatial_Engine_Design_v0.3.md#55-independent-resolution-and-accuracy-dimensions), [Master §7.1](Spatial_Engine_Design_v0.3.md#71-minimum-sufficient-representation), [Master §7.2](Spatial_Engine_Design_v0.3.md#72-composable-descriptions-and-overlapping-geometry), [Master §7.3](Spatial_Engine_Design_v0.3.md#73-required-refinement-and-predictive-preparation), [Master §7.4](Spatial_Engine_Design_v0.3.md#74-representation-lifecycle-and-maintenance), [Master §8.1](Spatial_Engine_Design_v0.3.md#81-geometry-adapters), [Master §8.4](Spatial_Engine_Design_v0.3.md#84-geometry-evidence-and-localized-invalidation), [Master §23.3](Spatial_Engine_Design_v0.3.md#233-streaming-and-persistence).


## Reusing evidence in SX1

A [typed evidence slot](../engine/spatial/evidence.hpp) covers one declared support, domain and set of dependent channels. The serialized owner pairs the current journal with a lineage token. Give every fork, reload or provider replacement a fresh token. Workers read immutable source cuts. Only the owner can accept their results. A superseded or evicted ticket cannot publish. A newer revision can accept an earlier result only if the covered changes exclude every dependency on both the old and new support. Missing history requires fresh evidence.

Local geometry can remain valid through a pose change. Include pose for world coverage and use world bounds. A result with nonlocal reach needs its full dependency region or a separate validator. Holding an earlier result keeps it available for that cut. Revalidate before using it on a later cut. Cache residency confers no permission to postpone simulation. [Measurements and limits](../benchmarks/results/SX1.md#when-to-rebuild)

## Bounded shaped support in the survey

The [terrain scale policy](Terrain_Scales.md) uses a 250 mm standard block, 62.5 mm fine landscaping and 7.8125 mm precision sculpting. A block is a reference length for tools. The provider can retain one large rock description with a single small cut. Charge inventory against the occupied intersection of the working shape and the current material.

[GEO2](../benchmarks/results/Gorge.md) tests one way to give shape and occupancy the same owner. In the 64 m square at X [−128, −64), Z [544, 608), starting at Y −12 m, the chart answers both solid and empty space. A cavity in this support remains empty even when the earlier generator would place rock there. Below the base or outside the footprint, the survey queries GEO1. A metre cache returns unknown for overlapping partial supports. Wet sites and gully wind still request GEO1 at their separate locations.

A chart interpolates ordered heights on a common triangulation. Each column owns [bottom, ground) and optionally [soffit, crest). Equal heights collapse unused intervals. Faces shared by touching intervals are internal. A change to one interior height modifies the incident prisms. Their projected areas determine each affected material's contribution to stock. Queries and changes use the provider revision. The GPU copy and the closed shell used for integration can both be discarded. This trial supports a base and one roof. More complicated caves require a richer provider or explicit decomposition. No world-wide coordinate or pitch choice follows from the test.

### Connected charts and subtractive geometry

[Red Basin](../benchmarks/results/Red_Basin.md) extends the bounded trial. The two local chart owners meet on a locked row of identical coordinates. Positive Z owns the seam. Open rows may carry rock above a void all the way to the boundary. A closed volume mesh for independent measurement can include accounting caps there. A walk, pick or visibility query must traverse the open interface. A missing decoded chart yields unavailable even inside a known passage.

Both native assets and [passage sections](../game/terrain/rock_passage.cpp) read the same [unit cell planes](../engine/geometry/cell_shapes.hpp). Translation, scaling and reflection preserve each selected planar constraint. A five-plane shoulder remains faceted. A shaped terrain knot describes a boundary with interpolation over a triangle. It does not encode an arbitrary cell or guarantee lossless conversion of a whole object. Joined charts, a local subtraction and conventional meshes retain distinct representations.

Within the district, resolve the chart and subtract the selected passage before reporting material. A solid point uses the highest horizontal bed base at or below its elevation. An edit intersects all crossed beds even if the face centroid lies in just one. The initial voids are excluded from retained inventory. The shared cut is charged once, separately from each chart's ordinary excavation stock. [Integration and limits](../benchmarks/results/Rock_Beds.md) describe the dry case. Fluid consumers would still need complete connected volumes, clipped boundary areas and revision-coherent transfer on edits.

### Adjustable excavation and dry capacity

[GEO2c](../benchmarks/results/Seam.md) treats a preview as a query. A single accepted edit records a section, a displacement along Z, a sill and a cross slope. In section coordinates, subtract the offset from Z, then subtract the sill and the slope times local Z from Y. This shear preserves volume. Stock must still be clipped in world space against both owners, each bed and any existing void. The low point of the section and its volume below a plane are properties of this cut. They say nothing by themselves about downstream connectivity.

A [dry depression](../game/terrain/strata.cpp) has a different contract. For a seed knot on one open floor, find the lowest level at which its submerged component can escape to the chart perimeter. Integrate positive depth within that component just below escape. Reject a missing knot, a seed with no storage or an overlapping roof. The chart edge is an explicit outlet assumption. A wider catchment would need evidence across its neighbours.

The client can retain a distant rendering after retiring both decoded charts. The accepted checkpoint remains available. Point queries within retired support return unknown until readmission. Visual interpolation can use incident faces from both owners, while each chart keeps its own inventory. This experiment supports a single guarded wall and synchronous publication.

## Inclined beds and shared floor edits

[GEO2d](../benchmarks/results/Geography.md) gives a bedded [Strata layout](../game/terrain/strata.hpp) a common pair of gradients. In chart coordinates the i-th interface is `y = base[i] + dipX*x + dipZ*z` for i > 0. The first rock fills down to the fixed chart bottom. Query material at a point. A height alone cannot identify an inclined bed. Use zero gradients for the existing horizontal contract. Transform the gradients and plane intercept when placing a world-fixed bed in a local frame.

Subtract the rise from **all** integration limits including the bottom. The vertical shear preserves volume and maps each face to a plane. Clip each surviving solid interval against the resulting horizontal beds. For a [passage](../game/terrain/rock_passage.cpp) express those interfaces in its section coordinates, including reflection and displacement. Changing the layer orientation alone leaves the exterior envelope and total occupied volume unchanged.

The [inspector](../game/terrain/geography.cpp) opts two roofless, bedded owners into matching edits on opposite open Z edges. The outer rim stays fixed. A shared station describes one surface position. Each side accounts only for the adjacent solid it owns. Validate both expected owners, build the changed copies, then publish together. A local edit reuses the untouched owner. Earlier readers keep their snapshots. Save the chosen recipe and ordered edits. Replaying a different sampling grid would change the shape and amount excavated, so each grid has a distinct history. The joined display buffer and its normals can be regenerated from the two owners.

## Fixed boundaries and local station placement

[GEO2e](../benchmarks/results/Fit.md) keeps the address of a chart knot independent of its position in X. An optional [Strata patch](../game/terrain/strata.hpp) records absolute X coordinates on part of successive, fixed Z rows. The first and last rows and columns stay fixed. Strict order on every row also orders the edges between rows by linear interpolation. Outside the patch, use the original X axis. A cell touching one changed vertex can extend beyond the patch by one interval.

An optional mask chooses the diagonal for each cell rooted inside the patch. With A and B on the lower Z row and C and D on the upper row, the normal split joins A to D. A reversed cell joins B to C. Use the same choice for all vertical intervals, surface connectivity, point and ray queries, incident edits and volume. A triangle's projected area is half its **own** row width times the separation of the rows. Its mate can have a different area. Spatial queries search interpolated side edges or conservative bounds from both rows. Original regular-grid addresses alone cannot bound the affected triangles.

[The survey](../examples/basin_site.hpp) creates fitted geometry only for a fresh recipe. The saved version regenerates station placement and splits before the region verifies its signature and replays vertical changes. Never carry a knot edit to a different surface merely because its indices match. The material interfaces stay in the district frame. The [renderer](../client/renderer/shaders/chart.glsl) derives traversal and shading from the placed knots, with no second terrain surface or additional authority for materials.

## Intersecting floors

[GEO2f](../benchmarks/results/Joint.md) preserves one crossing of two linear contributors on each supporting triangle. Use the **upper envelope** for the union of two solids rising from a common bottom. Use the **lower envelope** for their intersection. [Strata](../game/terrain/strata.hpp) accepts this on bedded, roofless joined charts and on validated interior patches of a bedded chart.

1. The knot stores the selected height. A sorted, unique `Fold` entry stores the signed difference A − B. An absent difference means the two contributors coincide there. The [generator](../examples/formation.hpp) can discard a nonzero difference if that knot touches no edge with opposite signs. Every triangle containing both signs keeps all its nonzero differences. Select on the whole support before splitting shared rows.
2. For coefficients interpolated with the original triangle weights, let P be the interpolation of positive differences and N the interpolation of negative magnitudes. Subtract min(P, N) from the interpolation of the selected heights for the upper envelope. Add it for the lower. This recovers the change of slope between stations.
3. Clip the horizontal footprint at A = B. Both owners evaluate each crossing from the positive end. Emit the visible part of each plane, keeping the orientation and original three edit handles. Include crossing points in perimeter walls, vertical bounds and change support. No interior partition wall carries material.
4. Choosing a cut uses the original station weights, even at a new vertex. A cut lowers **both** contributors by the same interpolated displacement. Their difference, crossing line and adjacent edge profiles survive. Integrate each non-overlapping footprint against the inclined beds. Reject cuts that would reach the base, including at a crossing hidden between the knots. Return and reload use the same operation. Signatures bind the sparse differences and envelope to the recipe. Unmodified layouts preserve their earlier signatures.
5. A disposable Geography projection reuses the roof slots for both contributors and two normal fans. The shader checks the selected plane at each ray contact. Shading, materials and cross-sections sample this geometry. Smoothing has no effect on support. The client stages both sides of a seam and publishes after validation.

One triangular support can yield three exposed triangles. This is a local surface partition. It does not introduce independently editable substations or a general solid subtraction operation. A folded floor returns no `pocket` result because spill connectivity needs crossing vertices. The restriction applies to the whole chart including local folds. Independent GPU retirement remains open.

[GEO2g](../benchmarks/results/Tower.md) reserves the four incident cells of each stored difference. Their corners must lie inside the chart, be roofless and use regular station positions. The outer edge of a patch has zero difference, so it agrees with its ordinary neighbours. Reject overlaps with roofs, fitted stations or the chart rim before admission. A cut at a shared corner moves the collapsed levels together and rejects an adjoining roof. Only the reserved cells interpret the two extra heights as contributors. A flag in the existing projection selects that interpretation. Roofs and aligned geometry elsewhere retain their own meaning.

In the [shape inspector](../examples/shape_inspector.hpp), corner heights, diagonal, bend and segment count define piecewise planar support. Compile it onto a conforming chart before admitting edits. Neighbours agree along a whole edge, including bend breakpoints. Changing those source parameters creates another specimen. [Vertical clipping](../benchmarks/results/Stack_Fit.md) instead partitions already accepted planes. Derived pieces have no independent inventory, revision or save authority. Re-evaluating a curve with more segments can change the solid.

[GEO2h](../benchmarks/results/Chisel.md) adds a sparse subtraction to a bounded part of a survey. [StrataCell](../game/terrain/strata_cell.hpp) clips the accepted floor and the horizontal beds to a box. It returns transient pieces and their per-material amounts. Discard the pieces after preview or admission. The recorded exception is the empty box within this owner's support. Occupancy is the original solid less the union of admitted boxes. Only their occupied intersections move into chip stock.

The [site](../examples/basin_site.hpp) protects the incident stations, rejects overlapping tools and rebuilds the ledger from the recipe and ordered cuts. This permits independent replay of unrelated station edits. Direct reads of the original station chart still describe the uncut substrate. Use site queries for current material, including undercuts. A retired chart yields unknown until readmission even where an edit is known. The GPU projection, picked face and transient clip have no authority to mint stock.

### Regional generation and accepted surfaces

[WQ6](../benchmarks/results/Regions.md) keeps the underlying geological recipe and stores the mountain profile in the SRVB survey envelope. The frozen profile indexes a generation table. Future changes to accepted output require new keys or retained historical readers. The uplift grid, downstream choices and area estimates are temporary authoring information. The result is accepted once at the same 4 m stations as the earlier sheet. Grading, containment checks, surface queries and projection use those stations with the same ordered edits. Atlas biomes and habitat classes remain derived.

[WQ5](../benchmarks/results/Watershed.md) keeps the generation recipe with the regional seed. GEO1 recipe 3 drives the overlapping western relief, habitats and eastern Reed Hollow. SRVA checks that recipe before restoring edits and wet triangles. Recipe 2 remains available through SRV9. Generation gives a potential climate and habitat at the supplied surface elevation. The eastern sheet can supply that elevation independently of the underlying broad relief. Only the terrain provider owns rock and voids. A habitat name, atlas pixel or candidate drainage route grants no material, fluid or atmospheric state.

The [WQ4 plan](../benchmarks/results/Territories_CPU.md) assigns a stable slot in a 4 × 4 template, a seed and blended weights to each location. The [regional scale policy](Terrain_Scales.md#regional-scale) governs recognizable width. These weights guide the western provider only on its assigned footprint. The eastern station sheet, protected moving reach and earlier local charts retain their own authority. A named territory never substitutes for a material query.

[Western geology](../game/generation/territories.cpp) composes the upper surface with a roofed void and a shaft. The highest boundary alone cannot answer an underground support or visibility query. Material, excavation and the saved stock share the existing metre cells. The regional seed participates in column identity and replay. The far horizon and the 8 m survey map can be regenerated without owning a single parcel. See [restart during a diversion](../benchmarks/results/World_Replay.md).

The [eastern trial](../benchmarks/results/Landscape_CPU.md) gives each placement an address within a seed and version. A placement suggests relief. Only the assembled, rounded station heights and cover determine material. Tile shortlists may change evaluation work if they reproduce the full field, including each boundary. A station shared by several tiles has one height and one edit record. Half-open cells own volumes. The two planes in each cell meet along its low-coordinate to high-coordinate diagonal.

The survey keeps one 385 × 385 array while nearby. Each vertical column contains up to four metres of cover over the original sloping granite interface. A grade removes a weighted wedge from each incident face. At an interior station a drop of 0.25 m removes six times 8 m² times 0.25 m divided by three, or 4 m³. [The host](../game/terrain/uplands.cpp) derives mass and sensible heat by the material of each affected cell. Restoring a cut returns that parcel to its original support. The outer rim and a halo around the [hydraulic support](Environmental_and_Resource_Systems.md#water-in-generated-hollows) exclude this tool.

The terrain and liquid owners retain recipes, grades, inventory and measurements separately. Retiring the array invalidates detailed reads. Its last projection can still shade the horizon. [Checks](../benchmarks/results/Eastern_Replay.md) require the same continued flow and reconstructed terrain through retirement and restart. The survey uses one surface in this region. Multi-layer cave charts elsewhere retain their own contracts.

[WQ3](../benchmarks/results/Regional_CPU.md) gives the eastern survey two reproducible terrain versions. Outside the tarn window the CPU station packet preserves the province in the four bits used for triangle owners inside that window. A return can decode the original height, cover and province locally. Apply the saved lowering and pass edits once. Cold loads still reconstruct from the recipe. [Checks](../benchmarks/results/Fork_Replay.md) compare recovery with fresh evaluation of both versions. The channel and its margin exclude ordinary grades.

The older metre pages have a separate [corner projection](../benchmarks/results/Caves.md) to accelerate rendering. Samples crossing an 8 m tile edge depend on neighbours. Recompute the affected masks after a source update, preserving the exclusions for shaped charts. These words are disposable. Material queries, collision, storage and saves still read their original providers.

### Measuring an edited chart

[measureSpace](../game/terrain/strata_space.cpp) intersects a finite box with the current [Strata](../game/terrain/strata.hpp) footprints. For each projected triangle, clip against its three vertical sides and split at the accepted floor, soffit and crest. The chart supplies clipped triangles for folded floors. Intersect occupied fragments with current [cut support](../game/terrain/excavation.hpp) and any open portions of the [passage](../game/terrain/rock_passage.hpp). Each outside fragment belongs to the first cutter plane it fails. Only rock inside the subtraction becomes additional free space. Then split remaining rock along bed planes, including inclined beds, or retain the material of the owning cell.

Use [BasinSite::space](../examples/basin_site.hpp) for survey reads. It includes the baseline galleries, adjustable web, current stations and active box and wedge exceptions. A single query crossing Z = 672 m is unsupported. Split at the join and pass both results to the [graph](Spatial_Addressing_and_Query_Contracts.md#edited-space-queries). A retired chart in `BasinRead` cannot supply a new result. A previously measured region retains its old data. No read advances history or changes stock.

The [chamber observer](../examples/chamber.hpp) holds three partitions for one site. When given the exact bounds of a single accepted edit or undo it reuses unaffected interiors and rejoins the result. A gap in revisions, a changed chart or a missing change bound forces new measurements. A stage change preserves the partitions and currently rebuilds the graph. Repeated identical readings reuse the report. Retiring the live district or loading a save discards this observer.

The [wet owner](../examples/chamber_water.cpp) keeps two [capacity curves](Spatial_Addressing_and_Query_Contracts.md#submerged-connectivity) and a set of aperture bands. First measure both interiors and their surroundings. For a pinned change, reuse the certified empty interiors and remeasure the two halves of the wall. A disjoint outcrop stroke can advance the stamp alone. A new publication identity distinguishes equal revision numbers on separately edited copies. Only the host can certify an unchanged archive on readmission. Reconstruct curves and bindings from saved support before accepting a [wet resume](../benchmarks/results/Wet_Replay.md). A cached view cannot substitute for this validation.

Limits per read are 8,192 convex pieces, 8,192 intersecting excavation supports and a work counter of 1,048,576 for chart faces, cutter candidates and bed splits. The graph bounds input to 65,536 regions and 65,536 parts, 128 faces per part, 256 vertices per face, 4,194,304 candidate pairs and 67,108,864 face comparisons. Floating-point clipping uses plane-relative tests. The [checks](../tests/strata_space.cpp) cover closed roof stacks, dipped beds, warped and folded surfaces, changed floor stations and a graded shared opening. The existing excavation writer still requires its protected substrate. New read coverage does not extend which edits it can accept.

### Sloped excavations

[GEO2j](../benchmarks/results/Wedge.md) extends the overlapping tool with one plane from [native template 2](../engine/geometry/cell_shapes.hpp), substituting local Z for X. The remaining slope is [profile 12](../examples/shape_profiles.hpp). Inside half-open bounds the ramp removes points where `y - lo.y >= z - lo.z`. The inclined boundary belongs to the cavity. X width can vary in the service. Y and Z spans must match. The survey uses cubes for both tool envelopes.

Within intersecting bounds each tool removes the interval above a constant threshold of `y - z`. A box has no lower limit. The lower threshold wins the union. Only the strip below the old threshold and above the new one can yield material. [StrataCell::deriveBand](../game/terrain/strata_cell.hpp) clips that strip against each accepted bed prism. It splits the footprint where the active top or floor changes. Each resulting triangle has affine thickness. Multiply projected area by mean corner thickness to get volume. Use `Piece::floorAt(z)` for the bottom of a sloped piece. The floating point contact test treats offsets within two machine epsilons times the coordinate scale as coincident.

[CutSupport](../game/terrain/excavation.cpp) keeps rectangular and inclined pieces in separate sparse maps by page. Clipping a wedge leaves at most two full strips and one ramp per rectangular fragment. Merge ramps only along X with matching cross sections. Both maps participate in contact, point membership, movement, snapshot reads and undo. A box by itself retains the earlier clipping path. No second material store is created. Only the union and its per-material totals must agree across edit orders. The subdivision and the individual receipts can differ.

The survey's recipe 7 records the wedge flag in bit 31 of the width word. The derived GPU piece uses bit 21 of the extent word. V6 and earlier saves keep their original rules. The parallel-plane property is essential to this trial. A second direction, a rounded tool or a moving substrate needs its own intersection and conservation evidence.

### Overlapping excavations

[GEO2i](../benchmarks/results/Union.md) extends that outcrop with overlapping cuts. Let S be occupied support in the protected chart, U the union of past cutters and B the proposed cutter. Only `S ∩ (B ∖ U)` can change ownership. Partition B by affected pages and use the engine's exact [aligned box difference](../engine/spatial/spatial.cpp) against the current disjoint cover. Integrate each residual against the accepted slope and material beds. Empty results, unavailable support and rejected limits leave history, stock and geometry unchanged.

[Excavation](../game/terrain/excavation.hpp) prepares replacement vectors for touched pages. Within each page, clip the previous cover away from B, insert the full tool portion and merge boxes sharing a complete face until no pair joins. This procedure is lossless for the accepted subtraction. It need not find a minimum cover or identical partitions for different histories. Page boundaries can stop a merge. Unoccupied pages have no entries. The survey chooses half-metre pages in a local frame. The service accepts rectangular grid boxes and stores inverse changes in 16-bit offsets from the domain origin at the engine pitch. Each axis of that domain must fit 65,535 increments and a whole number of pages.

Each stroke retains per-material increments, previous volumes and a reversible difference between sorted covers. Undo restores only that stroke and can leave a player or lamp in an older recess. Current queries use the page directory. A captured reader copies current geometry without the full undo list. Saved survey commands rebuild support and receipts under the recorded recipe. The commands and the expanded cover describe the same changes. Neither may be counted as a second supply of rock.

The bounded recipe keeps the chart under the edits fixed. It does not address moving tools across owners, changing the underlying material while a hole exists, or spending recovered stock before undo. [Measurements](../benchmarks/results/Union_CPU.md) distinguish geometry memory from the cost of keeping each operation reversible.

## 1. Information model

A domain establishes a frame and a space in which providers can describe information. A provider implements particular services over a support (shape, region, path or object membership). A channel names a typed property; a medium or owner can qualify a channel. An object identity is stable independently of the shape, current address or storage layout used to describe it. Resource ownership, where enabled, is a separate obligation.

The provider's authoritative facts, indexes, caches, procedural rules and approximate descriptions may describe the same space. Their authority, purpose, accuracy, availability, coverage, provenance and temporal validity are independent dimensions, not a single enumeration. A procedural rule can be primary and exact for a declared operation. A cached pressure estimate can be derived, bounded and historical simultaneously. An evicted derived pressure cache has no water mass to recover.

Proposed logical record boundaries (not physical structures):

| Descriptor | Responsibilities |
|---|---|
| Domain | Stable ID; parent transform; frame revision; bounds; optional providers and interaction links. |
| Object / support | Stable identity where needed; shape or membership; ownership and edit obligations. |
| Channel | Value type; units; medium; provider/owner; overlap; interpolation and aggregation; allowable errors. |
| Provider | Supported operations; representation form; scope; dependency revisions; publication and lifecycle policies. |
| Representation contract | Inventory, observation, structural and evolutionary guarantees; applicable conditions; supported transitions. |
| Snapshot / resolved handle | Validity, common provenance and dependency set for many observations without per-sample metadata duplication. |

Expose the semantics without mandating a particular class hierarchy, serialization format or metadata overhead. [Addressing and queries](Spatial_Addressing_and_Query_Contracts.md) owns point/region/contact semantics. [Interaction contracts](Interaction_and_Simulation_Contracts.md) owns coherent publications, atomic changes and observation isolation.

## 2. Select representation by the service required

| Representation | Economical workload | Limit or preparation trigger |
|---|---|---|
| Implicit default or procedural | Known empty sky, unvisited terrain, ambient baseline | Overrides, unavailable input or unsupported query require explicit handling. |
| Uniform scalar or aggregate | Room air, tank inventory, constant material | Cannot preserve required internal gradients or distinct connected regions by itself. |
| Analytical support | Pressure with depth, source falloff, linear gradient | Breakpoints, barriers, invalid model assumptions or heavy repeated evaluations. |
| Cuboid / slab / column | Regular walls, stratified air, elongated uniform regions | Local damage or independent identities need exceptions or partitions. |
| Ordered intervals / paths | Pipe contents, conveyor batches | Preserve order, occupancy, transport timing and unique properties. |
| Surface / heightfield | Runoff, exposure, wetness, snow | Overhangs, multiple levels and fully volumetric motion may need other forms. |
| Sparse exceptions | Edited procedural terrain, localized damage | High exception density or expensive repeated composition may justify rebuild. |
| Dense brick / grid | Active numerical stencil or localized intensive edits | Memory, allocation and migration cost; avoid dense world-wide deployment. |
| Hierarchical tiles / graph | Sparse multiscale queries or connected components | Index maintenance, fragmentation, edge invalidation. |

These are candidate provider forms, not required separate implementations. The master requires a shared public contract and the ability to adapt, not universal support for every form inside one backend. A lake can have an authoritative 0D inventory, a capacity curve, a surface and derived pressure. A graph describes connections; it is not a second lake.

### Geometry providers

Uniform and adaptive voxels, triangle meshes, analytical primitives, constructive solid geometry, heightfields, signed distance fields, implicit or procedural shapes, point clouds, splines, paths, compounds, abstract volumes and surface or volumetric fields can coexist. Each provider declares the supported operations and limitations, authority, coverage, accuracy and [evidence](Spatial_Addressing_and_Query_Contracts.md#5-evidence-aware-results) for each service. Allow native discovery, traversal, intersection, indexing, aggregation and editing, including specialized fast paths and prepared batches.

| Supplied geometry | What the provider might establish | What needs separate evidence |
|---|---|---|
| Open triangle surface | Ray crossing and surface material | A watertight solid, inside classification or tank capacity |
| Heightfield | Terrain elevation over covered positions | Undercuts or overlapping caves |
| Occupancy cells | Exact occupied support under grid rules | Item ownership or optical transmission |
| Sampled points | Observed positions within tolerance | Empty space between samples |

Prefer a direct query when economical. Reuse a valid derived view, prepare an index or bounded approximation, then materialize local detail only as the service requires. Retire views whose upkeep outweighs reuse under §7. Meshes can participate without voxelization and voxels without mesh extraction. Rendering, collision, environmental boundaries, thermal contact and navigation may each use different shapes. Record the source, owner, revision compatibility, allowable error and invalidation or handoff for each. A simplified draw mesh cannot decide that a room leaks.

## 3. Independent spatial domains and property layouts

The [thermal field experiment](../engine/README.md#independent-thermal-regions) exercises this separation on the movable 16 m solid. A field revision identifies a local partition and its values within one history. Placement has a separate revision. A retained body keeps both snapshots together. A finer query returns the covering region and its support without refining it. [Accuracy and recovery measurements](../tests/README.md#independent-thermal-field) distinguish geometric pitch, thermal spacing and the error after compaction.

The [first domain implementation](../engine/README.md#independent-domains) binds stable IDs and nested transforms to retained local obstacle indices. Each snapshot publishes the transform graph and its discovery bounds together. Parentage controls placement. Inventory ownership and cross-domain transport remain explicit. The [ridge](../games/clearing/README.md#move-the-uphill-cabin) demonstrates this distinction with attached indoor air and detached outdoor smoke.

A transform change updates frame state and conservative external indexes while preserving unchanged local geometry. A nested barrel may carry its own tank representation, material and thermal state through vehicle motion. World-space atmosphere and cabin atmosphere must not both own the same air mass. Parent transforms do not imply parent ownership or clocks. A leak publishes water into the stationary world. Once transferred, it is no longer cargo.

The same structure may retain one solid occupancy cuboid, one material descriptor, many thermal regions, a surface wetness field and sparse damage. A thermal update does not subdivide unchanged occupancy. When a phase change creates ice or a structural edit removes matter, the real dependency may require occupancy/topology changes; coordinate those under the interaction contract. Co-locating commonly sampled data in a prepared block is permitted without forcing their logical resolutions to become identical.

For dyadic grids, independent axis levels `(lx,ly,lz)` yield `(2^lx,2^ly,2^lz)` metre cells. At the minimum target level -10, a metre contains 1024 cells along each axis; a cubic metre would contain 1,073,741,824 cells, requiring 4 GiB for one densely stored float32 channel. A 16 × 0.25 × 16 m uniform smoke layer instead needs one slab description or 4,096 cubic 0.25 m cells. Use native rectangular descriptions or an alternate provider as appropriate; an octree need not support all anisotropic partitions natively.

At `2^-10 m = 0.9765625 mm`, an aligned 10 × 10 × 10 m cube spans `10,240³ = 1,073,741,824,000` possible cells. An empty region and a single uniform solid can each admit one description under suitable contracts, despite opposite occupancy. A local cut should require only the affected detail and dependent updates. Avoid materializing the rest of the cube. A separate identity, gradient or interaction at every site would change the workload fundamentally. Report [actual populations](Verification_and_Benchmarking.md#population-accounting) before claiming capacity.

### Transferring a filled region

The [material transfer experiment](../engine/README.md#material-transfer) uses an explicit partition of filled support. Each fragment retains its source material identity. A new domain initially shares the parent's pose, then moves independently. Its local field remains addressable throughout. Any owner can supply another cut. A change in box count alone never creates a moving body. On return, [exact recovery](../engine/README.md#exact-support-recovery) tests the current disjoint support separately for each source within that owner. A full lattice cuboid can become one box even after out-of-order joins. The thermal field retains its distinct temperatures across the former seams. [Repeated cut measurements](../tests/README.md#fragmentation-and-recovery) count domains, geometry and property records separately.

## 4. Composable descriptions and overlaps

Geometry and property support can be expressed with union, intersection, difference, replacement, masks, translation, rotation, restriction and channel-specific combination. A wall with a window can be an exact wall-minus-opening-plus-glass composition. Intersecting construction beams can share geometric occupancy while remaining independently editable. A conservative bounding cuboid enclosing a wall and window is not exact occupancy.

| Overlap | Resolution obligation |
|---|---|
| Geometric / representational | Count union support once for occupancy; preserve object/edit membership separately. |
| Hierarchical / indexed | Bounds are acceleration evidence, not authoritative matter. |
| Semantic | Multiple labels may apply without physical interaction. |
| Environmental | Channel-specific additive, maximum, weighted, precedence or other composition. |
| Physical | Resolve medium, free volume and exclusive accountable inventories; mixed phases follow their capacity rules. |
| Temporal / observational | Compare compatible revisions and validity; do not sum alternative estimates of one fact. |
| Administrative | Subscriptions/interest overlap without sharing ownership. |

Unrestricted operation trees can become expensive. Candidate strategies include local simplification, spatial indexing, compiled tiles, exact union compaction and sparse edit layers. Preserve construction identity and edit order where meaningful; no automatic destructive flattening of established facts. Derived conservative indexes may overlap without affecting resource totals. A provider must expose whether composition is exact, conservative or approximate for the requested operation.

## 5. Preservation contracts and transition procedure

Four guarantees may apply independently: inventory (quantities), observation (current answers), structure (ownership, identity, connectivity, editable membership) and evolution (subsequent behaviour for declared operations, conditions, tolerances and horizon). Equal mean temperatures are not sufficient to merge a stratified room with a uniform room if opening a high vent must yield a different temperature. A two-layer representation may be enough; a dense room-wide solver is unnecessary if it adds no required service.

| Property | Required preservation when applicable | Candidate transition |
|---|---|---|
| Liquid/gas/particulate | Mass and composition, connected support, required boundary fluxes | Conservative restriction; reconstruct only supported detail. |
| Thermal | Thermal energy, capacity and relevant gradients | Weighted/layered or analytical reduction; account for phase state. |
| Wind | Required flux, direction, protected calm regions and boundaries | Coarse field plus boundary/gradient support. |
| Material/occupancy | Authoritative occupancy and relevant barriers; identity | Exact palette, cuboid or exception composition. |
| Light/sound | Required direction, band, attenuation and source timing | Cached probes or propagation summaries. |
| Items | Count, order, arrival schedule and unique state where required | Contiguous batches or explicit identities. |

Proposed transition protocol:

```text
1. Identify source revision, support, authoritative owner and applicable contract.
2. Identify the intended query or physical operation and its service requirements.
3. Construct a candidate description; compute its error/coverage bounds and inventory.
4. Validate structure, observations and required future operations; check resource delta.
5. Stage publication against compatible revisions. Commit or retain old state.
6. Invalidate dependent views; retire old storage when readers and persistence permit.
```

Exact compaction must be reversible with respect to the declared information and operations; approximate coarsening cannot promise to recreate lost established detail. If an operation requires information the current form cannot retain, prepare a suitable receiving representation before committing. A concentrated smoke front entering a single-value room may need a layer or local field. If preparation fails, defer/reject or preserve pending contents without silently averaging away required support. Optional prediction may prepare early, but correctness cannot depend on a successful prediction.

Example descriptor (proposal):

```yaml
representation: layered_room_air
support: connected_room
preserves:
  inventory: [gas_species_mass, thermal_energy]
  observations: [layer_mean_temperature, total_inventory]
  structure: [room_identity, open_port_membership]
  evolution: [declared_vent_exchange_model]
valid_conditions: [settled_layers, compatible_geometry_revision]
error_limits: assigned_by_profile
on_unsupported_operation: prepare_or_defer
```

## 6. Detail obligations and persistence

The [material checkpoint](../engine/README.md#material-checkpoints) retains the current thermal support and ordering, even where the geometry has been recombined. Its authoritative values remain independent of [experimental GPU encoding](research/GPU_Rendering.md). A reload reconstructs display data from the retained descriptions.

Unresolved details may be generated consistently with already-defined facts, seeds and aggregate quantities. Established facts (hidden sword, contaminated well, damage, ownership, scheduled deliveries) must survive. Disposable cosmetic detail and reconstructible indexes may be discarded under policy. Generating fine inventory from an existing aggregate is allocation, not additional production. Generator version changes do not authorize overwriting established state.

Persist authoritative representations or sufficient reconstruction records, their identities, schemas, dependencies and outstanding commitments; do not require persistence of every derived cache. Loading may reconstruct a read-only description without changing physical evolution. An unloaded region can retain compact authoritative summaries and scheduled commitments. Save/load and cross-owner publication requirements are in [Interaction contracts](Interaction_and_Simulation_Contracts.md).

## 7. Representation lifecycle and maintenance

```mermaid
flowchart TD
  A[Define or load authoritative description] --> B[Resolve and publish]
  B --> C[Read or edit]
  C --> D{Current representation sufficient?}
  D -->|Yes| B
  D -->|No| E[Prepare candidate and validate]
  E -->|Valid| B
  E -->|Not valid| F[Retain old or pending state]
  B --> G[Monitor fragmentation and maintenance cost]
  G --> H[Compact or rebuild locally]
  H --> E
  B --> I[Retire obsolete revision after obligations]
```

Track allocated versus useful records, exception density, tree depth, index overlap, lookup cost, retained snapshots and rebuild churn. Trigger bounded compaction only when expected service savings justify its cost; use hysteresis and change-rate thresholds to avoid oscillation. On edit/restore workloads measure both physical equivalence and recovery of memory/query performance. Old readers must see coherent old state until release, not a mutated mixture of revisions.

The [voxel asset study](research/Voxel_Assets_and_Damage.md#one-source-with-several-views) applies these lifecycle rules to optional face, shell and interior views of a destructible asset. The approach is specific to that workload. Other providers retain their own storage and editing strategies.

The [stove yard](../tests/README.md#stove-yard) uses a stable placement ID and a fingerprint of one immutable source. Removal masks describe the private change. Native lookup, surface extraction, aim and shadow rays consume the same masks. The derived GPU directory and triangle ranges can be discarded and rebuilt. Crossing a display boundary leaves the saved record intact. This is a bounded display experiment. A gameplay cut would also need to coordinate material inventory, detached matter and physical fields under the applicable transaction contract.

[Independent pages](../engine/README.md#independent-air-pages) illustrate a storage choice for independently resizable regional data. A provider supplies stable spatial keys and chooses its own local representation. One directory can hold a compact uniform description at one key and dense arrays at another. Missing keys allocate nothing. Each provider defines what absence means. The air trial supplies implicit ambient values and records only actual heat contributions. A spatial address survives relocation, while a reader's snapshot determines which version occupies that address. Page shape, key width and subdivision policy remain provider choices.

[R8h](../engine/README.md#variation-driven-condensation) tests whether finer supports contribute meaningful variation. A large uniform temperature departure can need one record. A small sharp discontinuity can need many. Extensive quantities sum on merge and split by overlap volume under a uniform reconstruction. Preserve missing information as absence and count numerical receivers separately. The trial uses dyadic subdivision with clipped edges. Other providers remain free to choose other partitions.

## 8. Implementation candidates and minimum vertical slice

**G1b implementation example.** [Shaping and finishing](../benchmarks/results/g1b/README.md) have separate ownership. The section clipper commits ordinary occupied words with their palette slots. The physical scene integrates occupied fractions with explicitly bound material density. Optional side finish lives on the authored definition and changes the display normal only. The geometric normal governs intersection, picking and shadow offsets. The finish grants no change to contact, friction, permeability or material quantity. A later geometric edit clears the affected treatment. Diegetic crafting would additionally require an authoritative transaction and explicit recovery of removed material.

**G1a implementation example.** The [profile study](../benchmarks/results/g1a/profiles/README.md) distinguishes a target radius, an oriented piece of a convex polygon, an occupied area and its display faces. An assembly can have twice as many cells without gaining another exterior direction. Occupied cells partition space. Coincident end faces within a continuous extrusion carry no extra material. Repeated [part placement](Component_Library.md) uses a prepared definition during assembly. Saving the result materializes cells at one pitch. Only the game retains shared immutable definitions across live instances and a distinct local removal history per placement. Keep linked source edits, arbitrary scaling and adaptive refinement open.

**C3i implementation example.** [Authored workshop objects](../game/gameplay/Authored_scene.md) reuse immutable occupied geometry. Each placement has its own local change history. A bound material takes the exact admitted fraction of a shaped cell. Geometric fit error is measured separately against the requested profile. The [owner checks](../benchmarks/results/c3i/scene/README.md) exercise removal, transfer and reconstruction. Bounds accelerate discovery and a constrained dynamics proxy supplies the floor response. Neither replaces occupied geometry. This example leaves the general provider contract unchanged.

Start with a small exact provider (uniform regions plus explicit or sparse exceptions), a credible dense/reference provider, independent channels and a conservative domain index. Add direct typed batch access when supported. Use the same query corpus and revision/ownership semantics for every candidate. Layered and path providers follow when their workloads justify them. Compare memory, edit/query throughput, maintenance, transition costs and accuracy; do not choose the backend in advance.

Exit criteria: verify moved/rotated domains; overlapping editable beams; uniform compaction; anisotropic support; independent thermal refinement; unknown vs absent; raw conservation at a mixed-resolution transfer when resource services are present; old-snapshot retirement; repeated coarsen/refine and edit/restore workloads. See [Verification](Verification_and_Benchmarking.md) for the full acceptance catalog. Storage and composition decisions remain open in [Architecture Decisions](Architecture_Decisions.md).
