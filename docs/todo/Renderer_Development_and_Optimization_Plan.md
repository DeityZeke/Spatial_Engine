# Renderer development and optimization plan

**P2 implementation note · 31 December 2026.** [Measured route and limits](../../benchmarks/results/P2_Riverlands.md) · [CPU preparation](../../benchmarks/results/P2_Admission.md) · [source inspection and next tests](../research/GPU_Rendering.md#p2-source-review). The live Vulkan path now retains a single scene image and prepares new terrain and bark in bounded batches. Repeated pictures are cheap. Movement still runs the full shader. Nested asynchronous coverage, reusable lighting during motion and a new hybrid backend remain open.

**Spatial Engine • Deferred research and implementation roadmap**  
Version 0.1 | 25 December 2026 | Proposal, not implementation authorization

## 1. Purpose and architectural direction

[WQ6 CPU window trial](../../benchmarks/results/Regions_Replay.md) compares replacing exposed tiles with rebuilding a window. The fallback reads coarse stations from the same published sheet. Before selecting a live path, test asynchronous publication with version checks, edited details between retained samples, vertical holes, seam blending and whole-frame costs. The current Vulkan terrain path remains the control.

Preserve the renderer discussion, previous optimization research, and the UltraSim sliding-window design in one actionable plan. The long-term goal is a renderer that supports enormous worlds with fine local geometry, independently editable material, conventional meshes, moving domains, dynamic lighting and atmospheric effects, while keeping memory and work proportional to relevant information rather than the world's total logical size.

The original comparison uses Spatial Engine `550e248` (R7b) and UltraSim `1ec876c`. It predates the later atmospheric, mechanical and water experiments. Use [GPU research](../research/GPU_Rendering.md), [current tests](../../tests/README.md#renderer-foundation) and the [integration plan](Consolidation_and_Integration_Plan.md) before selecting work.

**Core principle:** Keep the world authoritative and stationary in its own coordinate system. Slide the presentation, not the simulation. Keep geometry, physical state, visibility, detail, residency and work budgets separate.

### Required invariants

- The microvoxel and traditional 3D reference games share spatial evidence, material identity and physical consequences. Rendering providers may differ without changing physical results.
- A camera move, view change, LOD transition or GPU eviction must not change mass, heat, light's physical influence, atmospheric state, object identity or saved edits.
- Unavailable detail is not empty space. Resolve the required authoritative detail before a physical operation; an explicitly approximate display fallback is permissible.
- Logical sites, represented information, resident information, submitted geometry and visible geometry are different quantities. Measure them separately.
- A condensed region may replace indistinguishable information; a culling group only hides or selects presentation. Neither implies that other property channels have the same partition.
- Keep local coordinates precise before floating-point conversion. Preserve continuous transforms and shaped boundaries; do not snap ordinary motion to a geometry grid.
- Preserve the aesthetic: pixelated, not blocky; three-dimensional texture, deliberate creases, bevels and natural silhouettes. Render simplification cannot change collision or material truth.

### Decisions deliberately left open

Chunk sizes, hierarchy layout, traversal/mesh selection, allocator implementation, streaming schedule, light transport method and device feature paths are hypotheses to test. UltraSim is an owner-provided reference, not a dependency or wholesale port. Use locally written C++20/Vulkan implementations unless a later, explicitly reviewed reuse decision is made.

## 2. Baseline: what exists at R7b

The current renderer has moved beyond the original compute preview. Several successful bounded experiments are not yet integrated into a general streaming architecture. The following results are historical project evidence, not measurements rerun for this brief.

| Stage | Demonstrated capability and remaining scope |
| --- | --- |
| R1 | Direct Vulkan presentation; ordinary scene image readback eliminated (previously 8.29 MB at 1080p); GPU timestamps. One frame in flight; explicit fixed allocations remain. |
| R2 | Native microvoxel intersections, convex partial shapes, orientation and shared instances. Tested 360 shape/orientation combinations. Dedicated curved-shape coverage remains limited. |
| R3 | Six comparison paths: native, empty-block skip, placement tree, exposed surfaces, greedy surfaces and Field Lab surfaces. Hardware rasterization for surface paths. Native won some courtyard views; greedy won close trim. No universal winner. |
| R4 | 100 independently editable stove copies. Shared packed native geometry and mesh pages; persistent sparse private cuts with eviction/reload. Original source stays resident; not general asset streaming. |
| R5 | Modular village: 46 source assets, about 2,300 pieces across 20 houses. CPU/GPU frustum modes, indirect draw and two-level LOD. Secondary effects still use coarse proxies. |
| R5b | Exact rectangular information condensation and independent thermal partition; hierarchical CPU regional rejection. Regional index is rebuilt on changes; separate GPU culling path. |
| R6 | Night village, direct light across plot boundaries, off-camera emitters and spatial light candidate selection. Million-source CPU query experiment, not million rendered lights or global illumination. |
| R7 / R7b | One physical panel per house moves between two poses. Coherent collision, light, airflow, smoke, rain, thermal state and persistence. A move changes a 112-byte instance record; associated plot/index rebuilds remain. |

### Representative evidence (different workloads; do not combine timings)

| Experiment | Recorded result |
| --- | --- |
| R3 surface extraction | 953,226 to 250,662 triangles; 61.95 to 16.39 MiB mesh data in the reported comparison. |
| R4 shared stove | Native source about 3.9 MiB, packed greedy about 2.57 MiB. First private cut about 83.5 KiB. |
| R5 village | Shared kit LODs about 2.93 MiB; 1.337M to about 412k submitted triangles in culling + LOD case. |
| R5b region rejection | 2,301 flat checks to 345 part checks, same 330 visible in the 8 m lane test. |
| R6 CPU light lookup | 1M sources / 64 receivers: 64M exhaustive evaluations to 2,704 candidates; 87.37 ms to 0.0121 ms query time, exact RGB in fixture. Index build about 74.63 ms; source/index about 118.76 MiB. |

The present village rebases the player at 14 m × 16 m plot boundaries and shifts other scene pages relative to that plot; the player is not continuously at zero and all 20 plots remain represented. The stove yard uses a 31 m admission / 33 m retirement hysteresis for its instance working set and evicts private detail, while retaining the original asset. RegionIndex groups by configurable regional pitch; it is not a general streaming world.

These are fixture-specific outcomes. GPU times, frame rates, allocation sizes, load time and simulation cost must be reported independently. In particular, the R6 query speedup excludes index construction and does not certify dense overlap or rendered-light scalability.

## 3. Remaining optimization inventory

Status is relative to the pinned baseline, not a claim about newer work. 'Demonstrated' means a bounded implementation or experiment; 'open' does not mean the technique is necessarily worth adopting. Combine compatible techniques only after individual costs and correctness are established.

| Technique | Status / next question |
| --- | --- |
| Shared geometry, instance transforms, packed bounds | Demonstrated; retain independent edit ownership and compare direct packed builders. |
| Binary occupancy and greedy face merging | Demonstrated locally; test word-level work, column bounds, seams, partial coverage, materials and damage. |
| Native rays, empty-block skipping, placement hierarchy | Demonstrated; uniform interior skipping and general sparse traversal open. |
| Adaptive information condensation | Demonstrated separately; integrate where it benefits residency/traversal without imposing a mandatory octree. |
| Private damage pages, local publication | Demonstrated; source paging, independent shell/interior/property residency and physical integration incomplete. |
| CPU regional and GPU instance frustum culling | Demonstrated in separate modes; incremental hierarchy refit and combined GPU pipeline open. |
| Indexed indirect submission and LOD | Demonstrated; stable multilevel transitions, clipmap-style terrain windows, projected-error and automatic provider selection open. |
| Origin rebasing / sliding windows | Partial: plot-local rebasing and stove-yard private-detail eviction; general terrain/asset admission open. |
| Occlusion and clusters | HiZ, meshlets, spatial/normal-cone cluster culling and mesh shader experiments open. |
| GPU allocation, uploads and synchronization | Fixed buffers, stable slots and bounded pages exist; general pools, asynchronous staging, multiple frames in flight and budget/fragmentation policy open. |
| Lighting | Direct source discovery and shadows exist; cached light pages, selective invalidation, detailed transmission, indirect light and color bleeding open. |
| Vegetation and particles | GPU display of some effects exists; scalable procedural vegetation and broader GPU-generated presentation experiments open. |

### Research backlog and provenance

The external references supplied individual leads, not dependencies or certified local speedups. The project's pinned GPU research notes record source reviews. Revisit relevant files and licenses before adapting any code. No video performance claim substitutes for a local benchmark.

| Reference | Relevant next experiments |
| --- | --- |
| Vercidium / binary greedy meshing | Column bounds, directed runs, padded bitmasks, compact faces, seam-safe partial geometry and local rebuilds. |
| PlanetSmith (video/design lead) | Editable GPU pools, allocation locality, culling and resource retirement; public source not established in prior review. |
| Finding Fortune / voxel-engine videos | Empty bricks, procedural generation, binary CA, vegetation and falling matter; verify exact source/algorithm before attribution. |
| Lithium | Sparse bricks, occupancy invariants, journals, queued cached light pages, traversal and dirty uploads. Do not inherit view-dependent simulation. |
| meshoptimizer / Niagara / Vulkan samples | Indexed surfaces, clusters, meshlets, cone culling, GPU indirect/optional mesh shaders and pass-level timing. |
| VMA | Allocation statistics, heap budget, staging, fragmentation and retirement. |
| Field Lab v0.13 / authored stove | Actual detailed assets, shell/interior separation, shared faces, localized cuts and independent render grouping. |
| SpatialLab / UltraSim | Stable identities, immutable descriptions, local frames, budgeted sliding windows, structural fringe, batching and lifecycle tests. |

Avoid pursuing the oversized single-triangle rectangle trick as a default. Reopen it only with a clear correctness and performance rationale. No optimization is mandatory simply because another engine uses it.

## 4. UltraSim: the reference worth carrying forward

UltraSim's current main at `1ec876c` uses 16 m X/Z chunks, 1 mm authoritative units and signed integer height. It separates the authoritative position, semantic cache handle, transient window offset and private native render slot. The design is not an octree or a general 3D voxel streamer; it is an excellent bounded lifecycle control for our more general problem.

### Coordinate and transformation model

WorldPosition keeps chunk coordinates and local offsets. ClientPresentationWindow.GetRelativeMillimeters subtracts chunk and local coordinates in integer space before float conversion. The player-relative origin is independent of the desired window centre, which can clamp to a finite authored world.

For Spatial Engine, use the existing dyadic addresses and continuous local transforms rather than copying millimetre quantization:

`relative = (objectRegionOrigin - viewOrigin) + objectLocalOffset`

Compute the large-coordinate difference in a sufficiently wide representation first. Compose nested/moving domain transforms consistently for rendering, culling, rays, light and picking. The player origin can remain at zero in render space; the camera eye may have a relative head/third-person offset. Preserve temporal history across rebases.

| Transform layer | UltraSim behavior / proposed Vulkan equivalent |
| --- | --- |
| Common world root | Changes with local player movement. In Vulkan, prefer a small common view-origin constant or high/low origin representation. |
| Chunk root | Retained chunks change relative offsets at boundary crossing; chunk-local geometry stays intact. |
| Object / instance | Changes only when its actual placement changes. Preserve source buffers and private edit identity. |

UltraSim's vertical anchor rebases after a 256 m change from its anchor. The ordinary common-root control recorded zero extra chunk-root writes across 100 local movements. Its direct RID backend can still synchronize group transforms; do not claim every backend has constant total CPU work. Test the shader-based alternative against a naïve per-instance rewrite.

### Sliding membership, not regeneration

ClientPresentationWindow plans Enter, Move/retain and Exit operations with a sorted merge of old and new chunk keys. Same-centre movement skips candidate lookup. Retained resources keep handles and render slots. The current implementation enumerates the full candidate square on a centre change; only the entering fringe needs a new build, not necessarily only fringe CPU bookkeeping. A general incremental frontier is a further experiment.

For a square window with radius r and side n = 2r + 1, active count is n². One cardinal step enters n chunks; one diagonal step enters 2n − 1 = 4r + 1. At r = 16, n = 33 and 1,089 active chunks:

| Movement | Retained | Enter / exit | Retained share |
| --- | --- | --- | --- |
| Straight | 1,056 | 33 each | 97.0% |
| Diagonal | 1,024 | 65 each | 94.0% |

In UltraSim, 4r + 1 spare slots permit admitting an entire diagonal fringe before retiring the old one. With smaller spare capacity it can converge by retiring first. These formulas apply to its square X/Z layout; our 3D/irregular window must measure actual overlap and page bytes.

## 5. UltraSim lifecycle lessons and target working sets

The old system's strongest feature is that desired membership, realized geometry and semantic residency are separate. ClientStructuralResidency prepares a larger structural fringe before window admission. GodotSlidingRenderWindow plans a transition, asks the backend to admit it, and commits only on acceptance; rejection cancels the core plan. GodotWorldRenderer has generation-aware private slots, build/refresh and retirement queues, group preflight and a default budget of two builds and four retirements per frame.

Keep the idea of a transactional transition, but prove atomicity across every failure path in our implementation. A preflight check alone does not guarantee rollback. Keep the last compatible presentation or an explicit fallback if data or GPU resources are unavailable. A move can overtake pending builds; latest desired membership wins. Cancel obsolete work when reversing; reuse a pending retirement when valid. For a distant jump, reset or stage a bounded replacement rather than requiring two complete windows.

### Recorded controls to reproduce

UltraSim T0.8 tests report continuous 15,999 mm to next-chunk crossing, equal small relative coordinates at extreme world locations, bounded long-walk slot reuse, stale-binding rejection, unchanged semantic hashes/cursors, and no window lifetime change from camera rotation. Pending reversal, zero-spare convergence and teleportation also passed. The final hardening record reports full-build p95 3,180.228 µs and public-layer-refresh p95 25.080 µs in a heterogeneous headless fixture. Different operations, not an equivalent-operation speedup or Vulkan performance prediction.

### Spatial Engine working sets

| Set | Policy |
| --- | --- |
| Authoritative world | Persistent identities, material, edits and physical information, regardless of viewer. |
| Physical working set | Required collision, interactions and environmental advancement. Determined by physical need and error, not by camera. |
| Prepared presentation cache | CPU-side surface/volume descriptions, asset data and prefetch fringe. May extend beyond desired display. |
| Desired GPU residency | Selected representations and pages within a budget. May include off-screen shadow/light contributors. |
| Realized GPU residency | Uploaded compatible revisions; includes in-flight and retired-but-still-referenced pages. |
| Submitted / visible work | Frustum, occlusion, LOD and provider decisions for the current frame. |

These sets are not necessarily concentric or nested. A moving ship, a cave, a distant mountain or a bright off-screen emitter may require different coverage. Keep each requested representation linked to its world identity and generation, not its reusable private slot.

### Candidate world hierarchy

Use existing spatial addresses, domains, RegionIndex and condensed information where suitable. Try region scales such as 256 m, 64 m, 16 m and smaller local blocks, with detailed 16³-cell asset chunks at 7.8125 mm pitch (12.5 cm per edge) where appropriate. These are example render/storage group sizes, not one compulsory subdivision scheme. Do not force the thermal, moisture, light, collision or material channels into render chunks. Large objects spanning boundaries have one authoritative owner, with conservative bounds/references as required.

## 6. Streaming, geometry and editable assets

### True source and property streaming

Separate reusable immutable asset descriptions, instance placement, private edits and derived surface caches. Give the renderer a way to request just the required representation, without loading all internal material. The Field Lab wall provides a useful control: 3,623,059 occupied sites in 1,256 asset chunks; 231,532 shell sites (about 6.39% of occupied), 3,391,527 interior. The layered source is larger on disk than MVX1 in that fixture; the benefit to test is deferred access, not automatic compression.

| Streamable description | Example use |
| --- | --- |
| Visible faces / coarse surface | Initial and distant rendering. |
| Shell / boundary geometry | Fine silhouette, exact contact or shadow when required. |
| Interior / material inventory | Cutting, drilling, fracture and material accounting. |
| Collision / query acceleration | Required physical evidence, separate from display. |
| Thermal, damage and other properties | Independent refinement, ownership and persistence. |
| Derived LOD / mesh / light cache | Rebuildable presentation artifacts, versioned by dependencies. |

A traditional 3D instance may only need the surface for display; a cut must resolve the authoritative interior before committing. A missing page may show a coarse proxy but cannot imply absent material. Compact object data remains usable independently of optional nested authoring blueprints; preserve that distinction if the asset format evolves.

### Local edit path

Track dirty spatial support, channels and dependency generations. Test one cell edit, cuts across chunk seams, repeated partial cuts, full separation and restoration. For a simple opaque cube, changed face masks depend on the cell and its six face neighbours; merged rectangles, partial surfaces, smoothing, shadows and topology may have wider dependencies. Publish the smallest valid affected ranges, not necessarily the smallest theoretical byte count. Keep unchanged instances and their pages shared. Save private edits, evict and reload, and verify exact effective geometry and material accounting after restart. No visual-only removal may masquerade as physical destruction.

### Representation selection and geometry experiments

Retain native traversal as a control; compare empty-block skipping, uniform-region skipping, compressed bounds, exposed surfaces, greedy surfaces, indexed/clustered meshes and hybrids using equal images and physical queries. Do not mandate greedy meshing for every object: close trim, sparse fields, dense volumes and frequent edits can favor different paths. Choose using measured cost, projected detail and edit frequency with hysteresis; never change physical fidelity to satisfy display budget.

Use binary-coordinate packing and common strides only when lossless for the selected local geometry. Existing packed 8/16-bit bound experiment reduced publication bytes but increased CPU packing work in the varied-column case; fixed allocation savings were not realized. Compare a direct packed builder, decode overhead, actual reserved/live bytes and precision at far positions.

## 7. Visibility, LOD and Vulkan resource management

### Combined hierarchy and visibility

Build a pipeline that can reject whole regions, choose appropriate descriptions, descend into visible groups and finally submit individual clusters or instances. Test incremental refit/insert/remove against full rebuild, including cross-region moving bodies and edits. Keep CPU hierarchy and GPU frustum paths as independent controls. Evaluate a combined GPU traversal or CPU coarse selection + GPU fine selection; choose based on total cost, not ideology.

- Frustum culling: use conservative transformed bounds for shaped voxels, meshes, animated vegetation and moving domains.
- Occlusion: compare hierarchical depth (HiZ) or other conservative methods. Cover disocclusion, camera jumps, rapid motion, thin geometry, shadow-only contributors and transparent/smoky regions. Avoid false rejection.
- Cluster rendering: compare meshoptimizer-style spatial clusters/meshlets, normal cones where appropriate, indexed indirect and optional mesh shaders. Keep fallback for unsupported devices, two-sided surfaces and partial shapes.
- LOD: compare multilevel sliding windows and clipmap-style terrain rings with adaptive region selection; use screen-space error and distance as candidates; stabilize transitions with hysteresis, fades or compatible seams where appropriate. Test nearby 7.8125 mm and 3.90625 mm authored assets, distant terrain, foliage and edited geometry. Preserve intentional pixelation and silhouettes.

Visibility must not drive existence. A region skipped by the renderer may still be illuminated, simulate heat and smoke, collide with matter or have its resources changed. Off-screen sources and occluders remain eligible for relevant queries.

### Allocation and synchronization

Move from bounded special-purpose pools toward reusable Vulkan pages and explicit lifetime ownership. Evaluate VMA or locally maintained allocation strategies; compare on the same workload. Measure live, reserved, retired, staging and actual heap usage separately. Avoid one allocation per object. Test fragmentation after repeated cut/restore and travel; count peak memory during compaction as well as steady usage.

Use generation-aware page handles, a dirty-range publication queue, staging and dependency-aware barriers. Retain old resources until all consuming GPU submissions complete. Explore asynchronous preparation and transfer, multiple frames in flight, timeline/fence-based retirement and nonblocking presentation. Never overwrite in-use buffers or publish a new page table with missing required pages. Keep the direct presentation path free of routine readback; screenshot and diagnostic readbacks remain opt-in.

Budget by time, bytes and memory, not just number of chunks. Count admission/retirement debt and oldest request age. Prioritize visible holes, imminent traversal and required edits with starvation protection; allow conservative fallback under pressure. Test rapid motion, diagonal movement, reversal, teleportation, dense unique assets and low-memory conditions.

## 8. Lighting, vegetation and atmospheric presentation

### Lighting is its own spatial channel

R6 established direct source discovery and off-camera contributions. Extend it without tying illumination to camera visibility or confusing visual representation with energy/temperature. A million emitter records is not a million simultaneous visible lights. Keep source identity separate from shared torch geometry and fuel/heat/smoke ownership. Evaluate local projected light lists, hierarchical aggregation of weak distant contributions and bounded approximation error. Stress dense overlap; a region index cannot eliminate genuinely relevant sources.

Compare current direct lighting with queued, spatially cached lighting pages inspired by Lithium. Invalidate only affected support when an emitter moves, flickers, extinguishes or an occluder changes. Measure cache age, stale shadows, rebuild debt and error. Add partial shadow coverage, transmission through apertures, atmospheric attenuation and stable LOD agreement. Then investigate indirect illumination and color bleeding (e.g. coarse irradiance fields, probes or another measured technique). Do not count height/contact shading as actual reflected light. Keep radiative thermal transfer and visual lighting physically distinguishable; avoid double accounting or deriving heat from display color.

### Retaining sky exposure across terrain edits

WQ4 [packs](../../game/terrain/terrain_corners.cpp) a threshold for vertical visibility in the unused upper byte of the first corner word for each metre column. Read the highest occupied sample before extending the relief mask. Zero means no occluder in the window. A top beyond the window yields 255 and withholds daylight. Page changes publish masks and thresholds together. The western relief shader blends four nearby tests for a diffuse skylight contribution within 47 m. Direct sunlight continues to trace a separate path. [Oracle](../../tests/terrain_corners.cpp) · [Cave timing and image controls](../../benchmarks/results/World.md)

The read-only SpatialLab light field proposal suggests examining retained directional visibility and local invalidation. This experiment covers one vertical direction, with no stored light intensities or added page bytes. Compare changing shafts, grazing angles and moving frame tails before extending the approach.

GR-13 measured two reported underground sites with the original WQ1 and WQ2 shaders. [Paired views and control shaders](../../benchmarks/results/Caves.md) show that even returning distance at the hit cost over 75 ms on the +X probes. WQ3 retains occupancy corners and skips directional probes once the existing horizon already gives zero light. The eight matched images were unchanged. Follow the remaining long frames with per-frame timestamps during motion, edits and seam crossings. Keep GR-12 open for changing apertures and moving emitters.

GR-12 is a deferred comparison from the owner's WQ2 notes on PlanetSmith lighting. The notes suggest separating sunlight, sky exposure and locally emitted light. They also suggest uniform regions, four-bit intensities, local propagation and independent moving-light pages. Treat these as hypotheses. The existing [PlanetSmith lead](../research/GPU_Rendering.md) supplied no implementation for this work.

1. Use the [terrain shader](../../client/renderer/shaders/terrain.comp) and [terrain controls](../../benchmarks/results/Terrain_Light.md) as the repeated-probe baseline. Compare vertical exposure and retained sky samples against direct sun and directional sky probes on the downs, in a sealed cave and through a wedge as it opens, grows and closes. Include a fine slit and an obstructed turn. [SpaceGraph](../../engine/geometry/space_graph.cpp) can identify likely affected openings. A line to the light still requires an optical test through the actual solids.
2. Compare the Lithium-inspired retained pages with constant regions, four-bit samples and a higher-precision control. Keep source reach and attenuation in metres across sample pitches. Bound the error at fine openings without allocating one light sample per microvoxel. Preserve the [indexed additive RGB control](../../tests/lighting.cpp) and [torch workload](../../benchmarks/torches.cpp). Try maximum propagation separately and report the loss of brightness and colour at overlapping sources.
3. Move a lantern across a page boundary, remove and replace many lights and grade a large area. Track geometry and source revisions, cross-region changes, queue depth, interrupted updates, stale duration and publication cost. Compare incremental removal with a rebuild. Budget preparation and publish complete revisions separately for static and moving sources. Retire and regenerate cold pages without changing material, thermal or save state.
4. Record retained and peak bytes, CPU and GPU times, exposure error, distant leaks and time to settle after bulk edits. Vary cloud-density shadow sampling separately from solid obstruction. Compare the same observer path at several frame rates before choosing a lighting representation.

### Million-torch field acceptance

Build a walkable/flyable scene with 0, 1, 5, 50, 500, 5,000, 50,000, 100,000 and eventually 1,000,000 independently addressable emitters if resources permit. Vary total population, local overlap, spatial density, source activity, visibility and geometry detail independently. Compare sparse spread and clustered cases, direct reference and approximate methods, static and moving/flickering lights. Pick up or extinguish a torch, remove a group, place a barrier, and test cross-region spill, smoke attenuation and off-camera influence. Record headless, resident, rendered and fully simulated limits separately. Report sustained frame tails, RAM/VRAM, update cost, visual error and memory budgets.

### Vegetation and repeated visual information

UltraSim F1.11 used one grass batch per chunk, deterministic patches rooted on actual terrain, eight blades/patch and 96 source vertices per patch. Its shader generated blade shape and time-driven wind without a CPU transform loop per blade. The tested radius-3 scene had 49 batches, 50,175 patches and 401,400 logical blades (4,816,800 nominal source vertices). Collapsed blades still submitted vertices. This was an opt-in presentation prototype, not authoritative vegetation. Its wider 10,000-object / 256-actor workload and radius sweeps are useful benchmark designs, not transferable Vulkan timings. Its actor policy also demonstrated detailed and cheap representations with promotion/demotion hysteresis (20 m / 28 m), a soft detailed budget of 64 and mandatory detailed cases; test analogous policies by measured error and workload, without importing these thresholds.

Adapt grouping, shared geometry, deterministic scatter, conservative deformed bounds and GPU-side presentation to vegetation, snow, leaves and smoke where appropriate. Compare analytical motion and GPU expansion against explicit meshes/particles. Actual harvesting, deposition, burning, water exchange and physical impacts require authoritative state and conservation. GPU visual particles must observe, not secretly advance, the world. Use R8's atmospheric information as the source for smoke and heat visualization; weather and full hydrology remain separate future work.

## 9. Proposed implementation sequence

These phases are candidates. Reassess the spatial and environmental interfaces actually in use. Split or reorder phases when measurements justify it.

| Phase | Work package and exit evidence |
| --- | --- |
| A — Baseline and coordinates | Reproduce current renderer controls; define stable world/view transforms; generalize plot-local rebase to moving domains, exact relative arithmetic and camera-relative shaders. Extreme-coordinate image/picking tests; no geometry rebuild on movement. |
| B — Sliding presentation | Desired/realized window, stable slots, prepared fringe, bounded admission/retirement and safe reversal/jump. Traverse many regions with fixed budget. Retained page identity and bytes unchanged on ordinary crossing; missing detail explicit. |
| C — Source paging and local updates | File-backed independent surface/interior/property access, shared assets and private damage; incremental region refit. Cut, leave, reload and restart; measure first display vs first correct edit. |
| D — GPU visibility and LOD | Combine region selection, GPU frustum and indirect paths; compare HiZ, clusters, cone tests and optional mesh shaders. Stable LOD transitions and no lost geometry/incorrect physical queries. |
| E — Resource pipeline hardening | General reusable allocations, time/byte budgets, async preparation/upload and safe multiple frames in flight. Stress fragmentation, memory pressure and in-flight edits. Early minimum safety/lifetime support belongs in B/C. |
| F — Lighting extension | Dynamic selective updates, cached direct lighting and transmission; compare indirect methods, then scale torch workloads. Preserve cross-boundary and off-camera effects. |
| G — Integrated large-world stress | Mixed terrain, vegetation, buildings, unique/cut assets, moving domains and atmospheric effects. Long traversal, cold/warm loading, sparse/dense scenes and sustained tests in both games. |

**First useful renderer milestone when selected:** generalized camera-relative coordinates and sliding presentation windows (A/B), using UltraSim's lifecycle tests as a reference and the current village/yard as regression controls. The [I1 terrain](../../benchmarks/results/Geology.md) now supplies a deterministic fixture with local edits. Compare the display cache against the provider at page crossings and after a reload. Minimum safe page allocation and synchronization are prerequisites, even though broad resource optimization is a later package.

### Relationship to other development

Reuse shared placement, cross-region queries, physical geometry ownership and independent information channels. The [physics integration review](../Physics_and_Spatial_Services.md) identifies the services used for mechanical discovery. Prioritize visible bottlenecks and measure correctness, memory and work scaling.

## 10. Experiment matrix and acceptance gates

Keep baseline scenes, assets, camera paths and save states under versioned fixtures. Record exact commit, build, device/driver, CPU/GPU clocks where available, resolution, settings, warmup, sample duration and run count. Compare same image or explicit error bound and physical state before interpreting speed. Use actual playable scenes as well as isolated/headless tests.

| ID / workload | Required evidence |
| --- | --- |
| REN-01 Origin and precision | Origin vs very distant equivalent scenes; positive/negative boundaries, vertical travel, nested rotation and fast motion; continuous position, stable image, correct picking, unchanged physical history. |
| REN-02 Window transitions | Cardinal/diagonal crossing, local movement, rotation, reversal, pending work and teleport; retained resources unchanged, spare/zero-spare convergence, no stale binding. |
| REN-03 Long traversal | Walk/fly kilometres, return to prior edits; vary total world extent at fixed window, then vary window. Peak and sustained memory/work, debt, frame tails and upload traffic. |
| REN-04 Streaming and damage | Cold/warm display, exact first cut, unavailable interior, seam edit, reload and restart. Vary repeated vs unique assets and sparse vs dense edits. |
| REN-05 Visibility and LOD | All vs flat CPU vs regional CPU vs GPU vs combined. Compare HiZ and meshlets against no-occlusion control; fast disocclusion, thin geometry, distant silhouettes and shadow correctness. |
| REN-06 Memory and failure | Repeated page reuse, low budget, fragmentation, allocator failure, delayed/out-of-order upload, stale generations and in-flight edits. Preserve compatible revisions and bound retired pages. |
| REN-07 Geometry/provider | Castle wall, stove, courtyard, modular village; native/skip/tree/mesh/greedy/cluster/hybrid paths; varying pitch, camera angle, damage and source population. |
| REN-08 Light field | Million-torch progression, cross-boundary light, overlap density, moving occluder, extinction, atmosphere and cached/indirect error against small reference. |
| REN-09 Vegetation and particles | Same geometry population vs growing radius; windy grass, smoke, snowfall, edits/deposition where physical; GPU work, conservative bounds and unchanged authoritative state. |
| REN-10 Integrated regression | Both games, village and R7b/R8 controls; observation order, resolution and renderer changes; identical or tolerance-bounded authoritative histories and correct save/restore. |

### Measurements and success criteria

Track logical sites, represented regions, source/instance counts, CPU/GPU resident pages, submitted/visible geometry, vertices/triangles, ray steps, candidate/rejected groups, light visits, shadow rays and contributions. Time CPU preparation, generation, decompression, allocation, uploads, GPU passes, synchronization, acquire/present and full frames separately; record median, p95, p99, max, sustained throughput and spikes. Track actual RAM/VRAM, live/reserved/retired/staging bytes, bytes per edit and per boundary, cache hits/misses, fragmentation and debt.

For fixed local complexity, test whether increasing world extent leaves resident resources and per-frame work bounded. Growing local density or genuinely relevant overlaps may increase work. Do not promise constant-time rendering at arbitrary density. Set quantitative error and budget thresholds before each experiment; do not invent universal FPS, memory or hardware targets here. Test representative lower-capacity hardware when available. Retain regressions even when a candidate optimization loses.

## 11. Source map and handoff

REN identifiers label proposed renderer experiments. Link selected work to the existing [acceptance register](../Implementation_Status.md) and retain the historical controls.

### Spatial Engine pinned baseline

- [Spatial Engine at 550e248](https://github.com/DeityZeke/Spatial_Engine/tree/550e2482fdbd16ea16d2f0f287cfd8848b45f294) — audited R7b snapshot.
- [GPU rendering research](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/docs/research/GPU_Rendering.md) — pinned external code references, R1–R7 evidence links, exact bound packing and outstanding comparisons.
- [Voxel assets and damage](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/docs/research/Voxel_Assets_and_Damage.md), [Lithium review](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/docs/research/Lithium.md), [research index](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/docs/research/README.md) — asset layers, research experiments and future million-torch field.
- [Village rebasing](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/game/gameplay/village.cpp), [village page publication](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/client/presentation/village_view.hpp), [yard residency](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/client/presentation/yard_view.inl), [regional visibility](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/client/renderer/vulkan/visibility.inl) — current partial foundations.
- [Tests and verification](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/tests/README.md), [benchmark index](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/benchmarks/results/README.md), [project memory](https://github.com/DeityZeke/Spatial_Engine/blob/550e2482fdbd16ea16d2f0f287cfd8848b45f294/PROJECT_MEMORY/README.md) — evidence and implementation limits.

### UltraSim pinned reference

- [UltraSim at 1ec876c](https://github.com/DeityZeke/UltraSim/tree/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3) — reviewed owner reference, not a dependency.
- [WorldPosition](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Game/World/WorldPosition.cs), [ClientPresentationWindow](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Core/ClientPresentationWindow.cs), [ClientStructuralResidency](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Core/ClientStructuralResidency.cs) — coordinates, membership, prefetch and semantic lifetime.
- [GodotSlidingRenderWindow](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Godot/Adapter/GodotSlidingRenderWindow.cs), [GodotWorldRenderer](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Godot/Adapter/GodotWorldRenderer.cs), [GodotWorldInstanceGroup](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Godot/Adapter/GodotWorldInstanceGroup.cs) — backend admission, roots, slot ownership, budgeting and batching.
- [T0.8 original hardening](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/_Benchmarks/Baselines/terrain-t0.8-sliding-render-window-hardening-2026-08-21.json), [T0.8 final hardening](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/_Benchmarks/Baselines/terrain-t0.8-sliding-render-window-final-hardening-2026-08-21.json), [F1.11 vegetation/stress](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/_Benchmarks/Baselines/client-f1.11-renderer-stress-vegetation-2026-09-25.md) — historical results and limitations.

### External comparison leads

[Vercidium write-up](https://vercidium.com/blog/voxel-world-optimisations/) · [binary greedy meshing](https://github.com/cgerikj/binary-greedy-meshing) · [PlanetSmith devlog](https://www.planetsmith.world/devlog) · [PlanetSmith video](https://www.youtube.com/watch?v=LzivS_KzffY) · [Vercidium video](https://www.youtube.com/watch?v=40JzyaOYJeY) · [voxel-engine demonstration](https://www.youtube.com/watch?v=UZ0Gs95shx0) · [Finding Fortune OpenGL fork](https://github.com/Finding-Fortune/Minecraft-OpenGL-Open-Fork) · [binary cellular automata](https://github.com/Finding-Fortune/Binary-Cellular-Automata) · [Lithium](https://github.com/BerkZerker/Lithium-Voxel-Engine) · [meshoptimizer](https://github.com/zeux/meshoptimizer) · [Niagara](https://github.com/zeux/niagara) · [Vulkan indirect sample](https://docs.vulkan.org/samples/latest/samples/performance/multi_draw_indirect/README.html) · [mesh shader sample](https://docs.vulkan.org/samples/latest/samples/extensions/mesh_shader_culling/README.html) · [VMA](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator). Use the exact reviewed revisions and provenance in GPU_Rendering.md when revisiting these leads.

**Handoff note:** This brief consolidates prior source audits and conversation results. It does not re-run benchmarks, verify newer commits, reproduce upstream performance, inspect expired uploads, authorize code reuse or change either repository. Source/video leads not independently established remain leads. Refresh the baseline and confirm phase priorities before implementation.
