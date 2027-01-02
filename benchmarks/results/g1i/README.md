# G1i · Household objects, static textiles and catalogue scaling

2 January 2027 · Spatial Engine **0.1.14:0** · Local implementation `437d228` from `62e4059`. [Studio guide](../../../docs/Asset_Library.md#household-studio) · [Maker](../../../docs/Make_Voxel_Object.md#fabric-and-wicker) · [Reproduction](../../../tests/README.md#g1i-household)

Open **Studio.cmd → Page Down → V → F6**. **U** isolates, **Tab** advances, **Space** flies and **F6** returns. Save existing room work before pressing **Enter**, which replaces the draft with this editable layout.

![The eight household pieces on the Riverlands workshop pad](panel.png)

## Review the pieces

| Bed and folded bedding | Hutch with stacked linens |
| --- | --- |
| ![Bed](cot.png) | ![Hutch](hutch.png) |
| Open storage chest | Woven basket |
| ![Chest](chest.png) | ![Hamper](hamper.png) |
| Loose linen | Tufted cushion |
| ![Linen](linen.png) | ![Cushion](cushion.png) |
| Tied sack | Bevelled chisel |
| ![Sack](sack.png) | ![Chisel](chisel.png) |

- **Furniture**. The bed combines rails, end slats, capped posts, mattress, pillow and blue cover. The chest has an actual cavity, raised lid, dark straps and brass fittings. The hutch has open shelving and inset door panels. Each is one editable native model. Parts within a model are fixed.
- **Textiles and woven parts**. Spacing and trim are exposed in the editor. The first [linen](initial-linen-final.png) and [bed](initial-cot-final.png) looked heavily pleated. The revised brush pairs 1:2 native inclines, varies crest height and leaves flat edges for the drops. A disconnected hem and two unsupported sheets in the hutch failed the first connectivity test. The revised folds join both hems, and the hutch sheets sit on continuous layers. Review the regular folds, stepped cushion edges and gathered sack neck. The basket alternates posts and bands with real openings. The strands are fused into one static object.
- **Tools**. The chisel combines a turned grip, ferrule, shank and one-sided edge. The earlier pail and pickaxe remain available under F5. No use, hinge, harvesting, carrying as equipment or cloth simulation is implemented.
- **Placement**. Initial poses put the chest and sack across porch posts. The revised [layout](../../../game/content/objects/home.plan) passes bounds checks against the static structure. Isolation recentres each piece on an unobstructed section of the pad. The normal room editor can still look through a post from some angles. [Whole group](home.png) · [Free flight](near.png) · [Previous draft](previous.png) · [Reopened room](reopened.png)

[Fold preview](maker-linen-36.png) · [Bed detail](maker-cot-high.png) · [Woven opening](maker-hamper-high.png) · [Chest](maker-chest-final.png) · [Hutch](maker-hutch-final.png) · [Chisel cut](maker-chisel-edge.png)

## What scales with the catalogue

[Catalogue contract](../../../game/gameplay/Authored_scene.md#catalogue-and-working-geometry) · [10,000-entry trial](extended-final.txt) · [Client counts](upload.txt)

Registration streams through every source, computes the established ordered pins, validates paint bindings and measures each solid. Only index data, recipes and measurements persist after registration. Consumers acquire the immutable source by index, rechecking the bytes against admission. A weak cache shares the geometry while owners or display preparation retain it. A change in the visible set can repack the working part of the buffer. Camera movement alone preserves the prepared set.

The [private test](../../../tests/WorkshopLibrary.ps1) appended distinct names for copies of the same small handle to the 71 installed definitions. The 10,000 registered entries represented 42,621 source chunks. Registration took 7.93 s during concurrent checks and left zero resident models. The final index 9,999 round-tripped through a named plan, view and checkpoint. Two placements held one model. A second definition raised residency to two. Releasing the consumers restored zero. Removing the binding for the final file failed admission. This is a scale check on registration and reuse. It does not measure 10,000 different complex models. The 65,535-row and 4 MiB limits are safety bounds. Initial validation remains proportional to the installed sources, and reacquisition can block on file access.

| Display | Registered | Resident workshop models | Prepared models | Poses | Prepared bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ordinary workshop | 71 | 3 | 3 | 4 | 1,554,044 |
| Existing porch | 71 | 12 | 10 | 11 | 5,803,704 |
| Household | 71 | 11 | 8 | 8 | 13,717,184 |
| Isolated bed | 71 | 4 | 1 | 1 | 5,796,612 |
| Isolated linen | 71 | 4 | 1 | 1 | 812,996 |
| Empty room draft | 71 | 3 | 0 | 0 | 0 |

Resident counts include the live workshop. Physical capacity is still six, room capacity sixteen and the distinct working geometry budget 4,096 chunks. The renderer submits the current poses to ray tests. Prepared counts describe the submitted set, with no measurement of which pieces contributed pixels.

The authored scene reserved 70,145,880 GPU bytes including the static comparison, Studio reserves, appearance bank and working space. [G1h](../g1h/upload.txt) reserved 66,662,052. Demand preparation reduced the number of models prepared together while the fixed reservation grew. No reduction in resident VRAM has been established.

## Appearance and timing

| Fabric | Uniform | Original cell variation |
| --- | --- | --- |
| ![Woven field](linen.png) | ![Uniform](linen-uniform.png) | ![Previous detail](linen-legacy.png) |

The shared appearance bank appends a sixth family. F2 preserves occupied geometry and trim. Each comparison started from the same framed pose. One orbit per condition at 1920 × 1080, RTX 4070 Ti SUPER, FIFO with a 60 fps cap. [Nearest-rank summary](summary.csv) includes positive GPU times on changed frames. Profiling preceded the final filename and weak-cache lookup changes. Fourteen fixed-pose captures were byte-identical on the final replay. Flight duration can vary.

| Condition and data | Changed / total | GPU median / p95 ms | Frame interval median ms |
| --- | ---: | ---: | ---: |
| [Household](frames/home.csv) | 163 / 165 | 5.74 / 17.52 | 16.96 |
| [Bed](frames/cot.csv) | 166 / 169 | 6.16 / 10.47 | 16.94 |
| [Linen](frames/linen.csv) | 165 / 168 | 5.42 / 5.90 | 16.88 |
| [Uniform](frames/linen-uniform.csv) | 169 / 170 | 5.89 / 10.80 | 16.98 |
| [Original](frames/linen-legacy.csv) | 168 / 170 | 5.48 / 12.70 | 16.99 |

The group exceeded 16.67 ms at p95. Fabric and original medians were close. A single pass cannot establish a speedup. Working set peaked at 331.2 MB for the group and 304.5 MB for the three linen views. Reported Vulkan allocation stayed at 170,038,384 bytes. Studio recorded zero simulation advances, so this comparison says nothing about active CPU tick cost.

## Checks and scope

- **F-20, GEO-06–08 and GEO-11**. [Native checks](house.txt) cover one connected component per saved object, MVX round trips, open basket and chest, 16 sheet profiles, two draped edges, unchanged cells after smoothing and four rejected edits. The linen has 10,080 occupied cell volumes, matching 90 × 112 cells one layer deep. One vertical layer is 3.90625 mm. Normal thickness varies with slope.
- **B-MAT-01 and S-24**. [Physical checks](mat3.txt) cover the linen plan at native size, reach, removal, cloth stock, delivery, MAT3 and earlier receipts. The linen starts at 0.15621 kg using the authored cloth density. Existing historical saves were included in [Release](irelease.txt). Only a fresh physical plan grants stock.
- **B-TOOLS-01**. The [desktop sequence](../../../tests/HouseMaker.ps1) creates the pieces with visible brushes, saves, checks and reopens them. All eight [replayed files](maker.txt) matched the packaged assets byte for byte. [Graphical regressions](play.txt) cover room editing, previous stones, botanical controls, entry, workshop, mill and the ordinary object scenes under embedded, listen and dedicated hosting.
- [261 Release](irelease.txt) · [23 focused Debug](idebug.txt) · [119 headless](iheadless.txt) · [146 packaged files](package.txt) · [Full snapshot verification](snap14.txt). Campaign 01 remains open. The regional forest and geology are unchanged. G1j construction components and library organization are proposed next.
