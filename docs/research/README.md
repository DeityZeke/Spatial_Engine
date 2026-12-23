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

The [SpatialLab research index](#spatiallab-companion) connects the read-only companion's publication experiments to the current measurements and a proposed construction milestone.

[GPU rendering and grid encoding](GPU_Rendering.md) collects PlanetSmith, Vercidium, Vulkan, meshlet and allocation references, the local packed-bound experiment and follow-up workloads.

[Lithium Voxel Engine](Lithium.md) is an optional source and mathematics reference. The review maps a pinned revision to candidate tests for storage, simulation, rendering and persistence. Follow the [reuse guidance](../../AGENTS.md#external-implementation-reuse) for any adaptation.

The project brief cites a [voxel-engine demonstration](https://www.youtube.com/watch?v=UZ0Gs95shx0) as inspiration for skipping empty bricks, bounding vegetation by height, separating airborne matter from terrain, planning landings, presenting motion on the GPU, retaining deposits and stressing mass destruction. The questions above generalize those ideas to other providers and services. Watching the video is optional. Its architecture, development claims and reported frame rates have no standing as project evidence.

## SpatialLab companion

The optional [Spatial-Engine reference at 781dfc08](https://github.com/DeityZeke/Spatial-Engine/tree/781dfc08c578c3c2ff0fc5ab9178723bd967d332) matches the owner's read-only local checkout. Paths below are relative to that revision. The C# figures are historical results from its reports. We read selected reports and implementations locally. We did not rerun their benchmarks, import code or introduce a runtime, asset or build dependency. The [C++ measurements](../../tests/README.md#immutable-publication) cover separate implementations and workloads. Follow the [reuse rules](../../AGENTS.md#external-implementation-reuse) if later adapting source. For retired work start with `archive/README.md` and the Environmental, Environmental.3A and Foundation catalogues. Check the archive's own source revision before attributing a result.

### Publication and observation

| Companion reports and sources | Evidence to carry forward |
|---|---|
| `docs/Architecture-Review.1D.3B.4A.md`, `scripts/Architecture1D3B4A/Layouts.cs` | Holding 32 older views of one repeatedly replaced root added 434,688 B in Next and 57,088 B in S64 in the reported array ledger. S64 also made the live sheet larger. Measure both the live and retained sets. |
| `docs/Architecture-Review.1D.3B.4B.md`, `scripts/Architecture1D3B4B/Maintenance.cs` | Six support counts worked well for interior edits. Losing the last extreme forced costly scans. Exercise edge removal and recovery. The C++ directory recomputes each changed ancestor from its children. |
| `docs/Architecture-Review.1D.3B.4C.md`, `scripts/Architecture1D3B4C/Pages.cs` and `Update.cs` | Membership can stay valid when exact content changes. One mask lookup was slower than the dictionary and several timing comparisons drifted. Check full queries after publication, including negative results. |
| `docs/Architecture-Review.1C.md`, `docs/Consolidation.1G-Decision.md`, `docs/Consolidation.2D-Decision.md` | A smoke fixture revisited 68 positions across 46,950 calls. One unrelated colliding root hurt misses. Preparing a neighbourhood incurs invalidation costs. Test unrelated rays after adding fine detail and invalidate acquired data when any dependency changes. |

### Proposed next playable slice

Use Windward's `docs/PW.0B.md`, `docs/PW.0B.1.md` and `games/Spatial.PlayableWorld/{Kit,Joinery,Building,Edits,Settlement}.cs` as interaction references. Its starting recipe uses ordinary editable parts. Nearby owners provide snap sites even for rays through an opening.

In **both woodland games**, start with a small editable bay by the hearth. Let the player take down a panel, preview and rotate it, place it at a compatible snap site and restore it. Aim through empty openings and reject placement through the player. Compare a manually built frame with a preassembled section and try an offset free placement. Show the changed airflow after opening and sealing the bay. Start the scene through the same placement operations. Carry the same material identity, inventory and thermal state through removal, relocation and restart. A cancelled preview or failed commit must leave the old scene intact. Keep artwork, input and kit choices in the games. Avoid a second authoritative inventory. These are candidates for playtesting.

### Later experiments

| Reference | Proposed test and limitation |
|---|---|
| `docs/Sandbox.5C-L.md`, `src/Spatial.Thermal/RoomLocal.cs`, `docs/Consolidation.2E-HeatRoom.md` | Build a hearth from movable stones. Break a planar contact, move a hot metal object and account for heat retained in the surfaces. Compare full contact discovery. Reported L1 replay saved 11.2–11.6% but raised retained thermal memory from 1.73 to 3.81 MB and failed the elapsed locality check. |
| `docs/Consolidation.2D-Connectivity.md`, `src/Spatial.Smoke/Connectivity.cs`, `docs/EF.3A.md` through `EF.3C.md` | Open and reseal a room. Compare local connection repair with full discovery. Test arriving smoke after retirement, sustained transport across groups and stale movement-field reuse. |
| `experiments/Environmental.Dynamics/Inventory.cs`, `docs/ED.1B.3C.1.md` and `ED.1B.3C.2.md` | Finite fuel, receivers and loss. Separate requested and accepted quantities. Check near-depletion rounding, interval endpoints and identical physical continuations with different observation histories. Charge dense advancement and restoration. |
| `docs/EF.2G.md`, `docs/EF.2H.md` | Preserve ordered pipe contents and material in transit across restart. Check local endpoints as well as total mass. |
| `docs/R2.4.md`, AHFF, Environmental Island and Transport experiments | Compare shelter before and after removing a tree. Test sparse wind sampling near boundaries, moisture transport and accumulated conservation error. |
