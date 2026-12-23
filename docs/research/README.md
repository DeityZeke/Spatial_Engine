# Research questions

These are unverified hypotheses. The [principles](../Foundational_Principles.md) and linked contracts define what must survive an optimization. The [workload plan](../Verification_and_Benchmarking.md#supplemental-workloads) defines comparisons. Keep measurements with [run artifacts](../../benchmarks/results/README.md) and record selections in [Architecture Decisions](../Architecture_Decisions.md). Individual measurements are scoped to their fixtures. Research candidates remain optional.

## What would justify each technique?

[Voxel assets, surfaces and local damage](Voxel_Assets_and_Damage.md) explores visible voxel styling, slanted faces, sharp creases, adaptive pitch, surface exports, shell and interior storage, deferred detail and tree chopping.

| Question | Candidate and scope | What could rule it out? |
|---|---|---|
| How far can compact solids scale under real edits? | [Local exceptions](../Spatial_Information_and_Representation.md#4-composable-descriptions-and-overlaps) on a uniform or procedural base, switching to bounded dense storage in fragmented regions | Scattered edits make lookup or recovery expensive, or compaction loses edit identity. Compare clustered cuts and independent damage at fixed occupied volume. |
| Which regions can a query safely skip? | [Conservative summaries](../Spatial_Addressing_and_Query_Contracts.md#conservative-summaries) shared by consumers with compatible predicates. Empty brick skipping is specific to brick storage. Terrain and vegetation height bounds exploit a preferred vertical direction. | Caves, thin branches, moving objects or missing coverage defeat a height-only shortcut. Test whether changing one leaf without changing regional presence can reuse a published mask while exact readers still see the edit. |
| When does provider specialization pay? | Direct triangle tests or a native mesh index, analytic intersections and voxel traversal behind one evidence contract. Prepare batches by provider and merge in world distance. | Preparation dominates short batches, ties change with dispatch order or a coarse proxy misses a narrow opening. Compare the [shared fixture](../Verification_and_Benchmarking.md#shared-opening-fixture) across all three paths. |
| How much state must travel with detached matter? | [Moving shapes or parcels](../Environmental_and_Resource_Systems.md#detached-material-and-particle-parcels) until material settles, accumulates or enters inventory. Group only compatible matter. | A split stream reaches two receivers, gameplay needs an individual piece, or a distribution misses a persistent pile. Measure split and merge costs through collection. |
| When can scheduled events replace repeated steps? | [Conditional trajectories](../Interaction_and_Simulation_Contracts.md#conditional-analytical-advancement) with local invalidation for flight, deposition or transport | Frequent edits, turbulent forcing or contact chains can invalidate most plans. Sweep disruption frequency and include cancellation and recovery. |
| Which state should cross the publication boundary? | [Descriptions](../Interaction_and_Simulation_Contracts.md#publishing-descriptions), deltas or full updates. Test optional GPU reconstruction for presentation. | Many consumers repeat expensive work, miss a base revision or wait on synchronization. Include both producer and consumer costs and compare against direct publication. |

## External inspiration

[GPU rendering and grid encoding](GPU_Rendering.md) collects PlanetSmith, Vercidium, Vulkan, meshlet and allocation references, the local packed-bound experiment and follow-up workloads.

[Lithium Voxel Engine](Lithium.md) is an optional source and mathematics reference. The review maps a pinned revision to candidate tests for storage, simulation, rendering and persistence. Follow the [reuse guidance](../../AGENTS.md#external-implementation-reuse) for any adaptation.

The project brief cites a [voxel-engine demonstration](https://www.youtube.com/watch?v=UZ0Gs95shx0) as inspiration for skipping empty bricks, bounding vegetation by height, separating airborne matter from terrain, planning landings, presenting motion on the GPU, retaining deposits and stressing mass destruction. The questions above generalize those ideas to other providers and services. Watching the video is optional. Its architecture, development claims and reported frame rates have no standing as project evidence.
