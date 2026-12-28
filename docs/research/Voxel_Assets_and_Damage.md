# Voxel assets, surfaces and local damage

Research proposals for the [microvoxel game](../../games/microvoxel/README.md). The [stove yard](../../games/clearing/README.md#stove-yard) exercises a concrete asset and renderer. Follow the [art guide](../../examples/VOXEL_ART_DIRECTION.md) for current models. A production format, default pitch and smoothing rules remain open. Apply the existing [provider and preservation contracts](../Spatial_Information_and_Representation.md#5-preservation-contracts-and-transition-procedure) to each supported operation.

## Art direction and edge treatment

Use the [three-dimensional texture direction](../Reference_Game_Design.md#pixelated-detail-and-natural-silhouettes) to judge a house, rounded furnace and terrain slope in the same lighting. Check bevels, oriented partial faces, hard seams and selective normal smoothing at hand distance. Keep explicit cube treatments available for intentionally stepped objects.

Try independently streamable channels for the visible surface cache, shell, interior and physical properties. Measure time to first display and time to a correct first cut separately. Materialize interior detail on demand before an operation needs it. Until then, preserve the authoritative inventory and distinguish unavailable material from empty space. Repeat with shared instances and one damaged copy using the [Field Lab wall](README.md#microvoxel-field-lab-v013).

The supplied farm references show pronounced steps in nearby bark, flowers and crops, with clean roof planes and long silhouettes at a distance. The owner reports a 25 mm pitch. Use that as visual context only. Camera distance, contrast, lighting and feature thickness all affect how strongly the grid reads.

Start comparisons with **7.8125 mm** (nominal 8 mm) for visible voxel character and **3.90625 mm** (nominal 4 mm) for a finer finish. Hold pitch fixed while varying surface treatment, then hold treatment fixed while varying pitch.

| Treatment | Question for the bucket and roof |
|---|---|
| Exposed cube faces | Do the steps give the object its intended character at hand and walking distance? |
| Crease-aware shading | Can adjacent facets share normals across a curved strip while keeping the band's upper and lower lips, rivet seats and deliberate seams crisp? The stepped silhouette remains. |
| Slanted facets | Can local corner heights or fitted planes replace selected stair steps on a slope or curved band while preserving the rim, eaves and roof ridge? Check silhouettes and shadows. |
| Local refinement | Can a finer handle, loop or cut edge coexist with a coarser body without cracks, gaps or duplicate faces? |

Treat hard and smooth as **edge choices**. The working interpretation of “inside” is the joins along a continuous band. Leave its profile edges sharp. An authored crease, a material boundary and a freshly cut surface can have different rules. Material alone cannot distinguish a rolled metal curve from a folded lip. Test explicit tags alongside angle and neighbourhood heuristics.

Changing normals affects shading. Moving vertices changes the visible boundary. If a slanted surface must also guide collision, shelter or water retention, specify the physical boundary, agreement tolerance and owner separately. A visually closed seam cannot establish a seal. A missing wire cannot be recovered by interpolating normals.

## One source with several views

A voxel authoring workflow can produce a conventional surface asset, a destructible volume or both. Investigate storing each material or occupancy fact once in a canonical source, with optional indices and derived caches. Separate what ships on disk, what is resident, what can be edited and what is drawn.

| View | What it can supply | What it needs for a deeper cut |
|---|---|---|
| Faces only | Exposed faces, possibly merged into larger polygons, with materials and crease information | A separate volume source or declared reconstruction model |
| Shell | Boundary cells with references to their source data and exposed sides | Access to the next layer or a sufficient interior rule |
| Interior | Hidden material, potentially compact runs, uniform solids, authored layers or a versioned generator | The same coordinates, material definitions and edits as the shell |
| Full | Logical union of disjoint shell and interior at one revision | Only the affected neighbourhood needs to become explicit if local access suffices |

For a simple opaque grid, let a shell cell have at least one face-adjacent empty neighbour. Then **shell ∪ interior = occupied**, and their intersection is empty. Faces are derived from interfaces. Adding a face list to an inventory would count the same material again. A shell cell can expose multiple faces. Shell membership changes with cuts, so an original interior cell can become shell without copying its material.

This local definition includes walls of sealed cavities. A strict outside-only shell additionally requires connectivity to exterior space. A pinhole can expose an entire cavern under that definition. Keep exterior reachability, material interfaces, transparency and camera visibility separate. Missing neighbouring data cannot certify empty space.

### Export and loading options

- **Surface export** can bake a detailed conventional mesh for the [traditional game](../../games/traditional_3d/README.md). Preserve scale, materials, normals and intended seams. Check triangle count and silhouette error after merging or simplification. A surface alone cannot recover hidden knots, cavities or grain.
- **Editable export** could group source records into separately readable boundary and interior ranges with a shared palette, spatial index and optional baked faces referencing source IDs. Another candidate keeps spatial blocks intact and indexes shell membership. Baked vertices, indices and GPU copies still use space. Measure them separately from source duplication.
- **Deferred detail** could show a cheap surface while retaining an exact compact volume or a declared procedural interior plus persistent edits. On an axe hit, prepare only the intersection and required neighbours, validate the source revision and then commit the cut. If unavailable, defer the operation or retain the prior state. A passive camera zoom may prepare a view but cannot establish new material.

Compare uniform 8 mm, uniform 4 mm and 8 mm with selected 4 mm regions. Halving the pitch gives eight possible children per cubic cell. Refining a fraction `f` of a fixed population of coarse cells gives `1 + 7f` times as many leaf cells before metadata, where each refined parent is replaced by all eight children. This is a counting model only. Indexing, transitions, neighbour access and publication may dominate. Test authored fine regions before adding dynamic refinement and retirement.

## Chopping a tree

One candidate shares an immutable trunk across instances. Each tree owns sparse damage and removal records. Track partial damage separately from the occupancy change at failure. A cosmetic hide flag alone leaves a solid collision or an invisible structural connection.

1. Resolve the hit against the current effective material. On failure record removal for this instance. Account for any detached wood, chips or collected resource once.
2. A direct voxel traversal can skip removed cells and discover fresh wood. A face renderer needs newly exposed faces. Compare updating face masks, rebuilding local mesh patches and temporary direct traversal while a new mesh is prepared.
3. For simple opaque cells, one changed cell and its six face neighbours suffice to reconsider unit faces. Include adjacent blocks at seams. Merged polygons, smooth normals, shadows, collision and structural support can require wider changes. Publish compatible revisions under the [coordinated edit rules](../Interaction_and_Simulation_Contracts.md#5-coordinated-world-transaction).
4. Reassess attachment to the rooted trunk. A simple connectivity baseline can separate a fully severed crown. A richer strength model may fail earlier. Transfer the detached part into a moving representation, retain the stump and update canopy shelter where geometry changes. Reopening the save must preserve the cut.

The practical goal is to avoid rebuilding the entire tree for every strike. Compare the complete costs in the [proposed fixtures](../Verification_and_Benchmarking.md#voxel-asset-comparisons) before choosing a mechanism.
