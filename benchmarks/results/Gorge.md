# Stone gates and the cave walk

29 December 2026 · GEO2 after `a8ca5d6` · [Play](../../games/clearing/README.md#terrain) · [Geometry and CPU results](Strata_Queries.md) · [Inventory](../../docs/Capability_Inventory.md#terrain-and-geology)

![Looking down the dry channel toward two stone gates](strata/doorway.jpg)

## The original cave

**2 L L G**, then hold **W** for about eight seconds and **S** to return. The original follower picked the highest solid in each column. As the mouth passed overhead that put its destination up the mountain. [The old walk](strata/beforewalk.jpg) had already climbed to about 78 m near Z 6. A separate fixed-step reproduction climbed to 96.1 m and stalled. The new walk reaches the chamber at **45.4 m**.

| Microvoxel | Traditional 3D | Outside again |
|---|---|---|
| ![GEO1 chamber walk](strata/walkdeep.jpg) | ![Second client at the chamber](strata/meshwalk.jpg) | ![Cave mouth on return](strata/emerge.jpg) |

The [metre follower](../../game/gameplay/ground_follow.hpp) finds the free vertical interval around the eye. Adjacent floors must be reachable through a common open interval, including both side columns of a diagonal crossing. It eases down for low headroom, limits rises to three cells and smooths over reachable neighbours. The high lamp now throws farther into the passage. Ground following models a survey point. It cannot certify capsule clearance or climb arbitrary cliffs.

[Regression](../../tests/terrain_view.cpp) walks 460 ordinary forward ticks to Z 33.5 m, settles, and retreats. Eye displacement stays within 0.095 m vertically per tick on this path. The test checks intermediate samples, accelerated movement, a new low passage closed again by replacing stone, and the earlier waterfall steps. GEO2 checks both directions over 43.5 m under the gates, plus ground following on top of the first roof.

## Geometry in the survey

**9 G** starts on a dry lake bed. Walk forward through two different passages. In flight, press **9** then **Period** to advance through the tour or **Comma** to go back. **Shift+9** retains the original lake viewpoint. The following 1920 × 1080 captures were reduced to 960 × 540 for the gallery.

| View | GEO1 control | GEO2 |
|---|---|---|
| Entrance | ![Unmodified lake](strata/oldbed.jpg) | ![Sandstone arch](strata/doorway.jpg) |
| Elevated | ![Earlier bed from the ridge](strata/oldridge.jpg) | ![Vault, ridge and columns](strata/overpass.jpg) |
| Approach from about 74 m | ![Empty approach](strata/oldrange.jpg) | ![Approach from the reverse side](strata/viewslope.jpg) |
| About 210 m | ![Lake from a distance](strata/oldfar.jpg) | ![Distant rock](strata/viewfar.jpg) |

| Jointed granite | Limestone passage | Skylight |
|---|---|---|
| ![Fractured columns](strata/joints.jpg) | ![Vault beyond the first gate](strata/archlight.jpg) | ![Opening in roof](strata/skylit.jpg) |

The [recipe](../../examples/strata_site.hpp) combines an inclined fault, shaped stone and talus, a chamfered pillar field, a sandstone bridge, a second vault and a roof opening. It samples extra stations near changes in slope. The [provider](../../game/terrain/strata.hpp) owns the rock and the open intervals. Its 104 × 103 shared vertices use the same triangle diagonals for queries, solid integration, cuts and display. The optional upper layer tapers to zero across open edges. Wall and floor materials can differ from overburden. The original metre generator remains underneath Y −12 and beyond X [−128, −64), Z [544, 608). The survey routes queries by ownership before deciding whether the point is empty.

The closed accounting surface and independent layer sums give **24,006.94434 m³** of solid. Available space includes **880.00 m³** beneath cover. A dense 0.25 m control uses 5,767,168 bytes and still misses some thin roofs. See the [255 solid/air disagreements in 65,536 probes](Strata_Queries.md#sampling-cost-and-lost-detail). Use the compact chart at this bounded site. Dense sampling wins repeated random reads, and the existing indexed triangles win long ray batches. Neither of those timings establishes a general terrain storage policy.

## Edits and recovery

Press **9**, **Period** twice, then **X**. The pick selects the vertex with the largest barycentric weight on the first intersected triangle within 14 m. A cut moves that vertex vertically by 0.625 m and credits the displaced wedge of each incident material by projected area times depth divided by three. Floor and crest move down, soffit moves up. The initial sand cut transfers **0.15625 m³** or about **257.8 kg**. The reticle shows the hit material and range. The stock panel reports aggregate local volume and mass.

| Original | After X | After F5, R, F9 in the other client |
|---|---|---|
| ![Dry sand](strata/sandfloor.jpg) | ![Local cut](strata/samplepit.jpg) | ![Restored cut](strata/meshcut.jpg) |

Both clients ran the sequence in isolated save slots. In each, **R** reproduced the entire pre-cut unlabelled PPM byte for byte and **F9** reproduced the cut frame. The paired captures also matched across clients. The tests separately compare authoritative records, protected returns around a lamp, underpass and roof picks, nearby GEO1 stock, corrupt records and a restart with water active elsewhere.

**R** uses the aimed provider, falling back to the eye location if there is no hit. Each stock is last-in first-out. A return that would cover the eye or light fails. The perimeter, base and final thickness of a roof are protected. Up to 2,048 shaped cuts can be outstanding. Returns restore the original materials at their original locations. The stock is a per-material ledger at the same initial temperature as GEO1. Movable construction pieces, tunnel boring and structural detachment remain open.

SRV4 nests a GEO2 recipe signature, revision and ordered edits with the earlier survey record. Incompatible recipes, overlapping legacy edits, invalid positions and bad checksums fail before the active survey changes. Loading an SRV1–3 record preserves that world's original GEO1 layout. The recipe relies on floating-point generation and a matching signature. Cross-toolchain regeneration remains unverified.

## Surface, light and cost

| Flat facets (M) | Unlit | Interpolated normals | Section (C) |
|---|---|---|---|
| ![Flat faces](strata/rawgate.jpg) | ![Unlit pigment](strata/gateunlit.jpg) | ![Normals](strata/gatenormals.jpg) | ![Section through overhang](strata/gatecross.jpg) |

The [shader](../../client/renderer/shaders/strata_view.glsl) traverses nonuniform horizontal intervals and solves the three height planes directly. A primary hit determines depth independently of shading. Normals are area weighted with authored smoothing groups, material checks and a crease cutoff. The sun, three sky samples and placed light test the same local facets. The first approach exposed a square colour boundary. Continuing dry deposits over the rim reduced that seam while retaining the physical hit. The adjoining smoothed GEO1 surface can still deviate from the physical metre steps. Shadowing between the two providers is incomplete. Binary triangle edges, some coarse material boundaries and angular roof openings remain visible.

| Resource | Measured or counted cost |
|---|---:|
| Chart before edits, tracked CPU | 431,024 B |
| Full exposed face vector capacity, transient | 3,085,056 B |
| Normal sums during full packing | 771,264 B |
| Retained CPU display copy and initial upload, each | 385,632 B |
| Fixed extra device reservation, both command lines | 432,000 B |
| Single edit or undo upload | 324 B |
| Separate GEO2 record empty / three cuts | 28 / 76 B |

A single accepted change touches a shared vertex and its incident triangles. [Display preparation](../../game/presentation/strata_view.hpp) scans up to 4 × 4 surrounding cells and sends three rows of three records. A test compares that result byte for byte with full regeneration. Multiple changes before a draw and restarts repack the whole chart. Return validation currently copies the bounded owner. The renderer retains this one chart at all distances. No automatic eviction, multichart LOD, global scaling claim or GPU timing for individual edits. The CPU [width comparison](Strata_Queries.md#cpu-results) keeps the active site fixed.

### Matched camera measurements

Windows x64, Ryzen 7 7800X3D and RTX 4070 Ti SUPER. Run each Release client with `SPATIAL_FPS=0`, `SPATIAL_PRESENT=immediate`, first `--strata-control`, then `--strata-study`. For an interactive baseline use `--terrain-geo1`. Both comparison paths use the same executable, shader and buffer reservation. The control renders the old bare lake at the same poses. This measures the cost of adding visible terrain and occlusion. It cannot isolate the efficiency of two algorithms rendering identical rock.

The [driver](../../client/diagnostics/pacing_study.inl) warms each view and runs two 75-tick passes with labels hidden. GPU columns are mean pipeline milliseconds over the two pass means, FPS is mean GEO2 loop throughput, and p95 is the larger GEO2 pass p95 interval in ms. Immediate mode was available. All runs reported 35,873,200 B of renderer allocations. Reported values exclude untracked driver allocations.

| Pose | Grid GEO1 | Grid GEO2 | FPS | p95 | Mesh GEO1 | Mesh GEO2 | FPS | p95 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| gates | 2.14 | 2.81 | 240 | 4.79 | 2.14 | 2.80 | 241 | 4.82 |
| facets | 2.14 | 2.79 | 242 | 4.78 | 2.14 | 2.81 | 240 | 4.84 |
| ridge | 1.97 | 3.75 | 195 | 5.87 | 1.98 | 3.74 | 196 | 5.86 |
| skylight | 0.58 | 2.39 | 269 | 4.40 | 0.58 | 2.39 | 269 | 4.41 |
| approach | 1.65 | 2.57 | 257 | 4.59 | 1.66 | 2.59 | 255 | 4.62 |
| far | 1.42 | 1.52 | 352 | 3.43 | 1.41 | 1.54 | 348 | 3.39 |
| legacy mouth | 7.62 | 7.72 | 109 | 10.31 | 7.60 | 7.64 | 110 | 10.18 |

Raw files for [grid control](strata/geo1-grid.csv), [grid shaped](strata/strata-grid.csv), [mesh control](strata/geo1-mesh.csv) and [mesh shaped](strata/strata-mesh.csv). The original cave mouth remains more expensive than any new pose. The most expensive new view is the elevated ridge. Switching to flat shading barely changes the entrance cost. These are static local results with no active environmental solver.

## Readiness and next experiment

- **Water** · The independent depression test recovers 0.0625 m³ at half depth and 0.5 m³ at the rim. Connecting changing shaped storage and actual spill paths to live water remains open. The three existing water sites retain GEO1.
- **Air** · The fracture check distinguishes closed and open ends and measures the changing throat area. The live gully still uses its original dry metre field. No pressure or transport claim for this vault.
- **Light and queries** · Visible roof openings, repeated upward crossings and a thin-lid sight test exercise real negative space. The public provider exposes local faces. Its artificial closing walls serve volume accounting only. The survey protects the perimeter. No general cross-provider watertightness or pixel-perfect CPU/GPU equivalence claim.
- **Next** · Join two independently edited regions across a dry sloping passage. Check blocked and open paths across reload and residency changes. Include geometry needing more than one upper interval before extending the approach to wet or moving air sites.

The [companion index](../../docs/research/SpatialLab.md) informed the separation of world state and disposable display work. No external code or dependency was added. The [status register](../../docs/Implementation_Status.md) retains the existing acceptance IDs.
