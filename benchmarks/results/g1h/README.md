# G1h · Natural objects and geological forms

2 January 2027 · Spatial Engine **0.1.13:0** · Local implementation `801c637` from `dba1722`. [Controls](../../../docs/Asset_Library.md#stone-studio) · [Maker](../../../docs/Make_Voxel_Object.md#make-a-stone) · [Replay](../../../tests/README.md#g1h-stones)

Open **Studio.cmd → Page Down → V → F5** for the library. Press **Tab** to frame each piece, **U** to isolate it and **Space** for free flight. Press **F5** again to return. The owner has put tree work aside. The G1g experiment remains available under S then G.

![Twelve native pieces on the Riverlands pad with Stone Studio controls](panel.png)

## What to review

| Granite fracture | Basalt column | Limestone with moss |
| --- | --- | --- |
| ![Speckled crag with split top](crag.png) | ![Dark fluted column](basalt.png) | ![Uneven moss patches](mossrock.png) |
| Sandstone and sand | Slate plate | Obsidian |
| ![Exposed beds](redbed.png) | ![Slate](flagstone.png) | ![Dark obsidian](obsidian.png) |
| Weathered marble | Quartz pebble | Shale and clay |
| ![Vein accents](marble.png) | ![Pale pebble](quartz.png) | ![Clay seam](mudrock.png) |
| Iron ore | Hooped pail | Pickaxe |
| ![Ore](ironore.png) | ![Hollow pail with bail](pail.png) | ![Curved pick and wooden shaft](pickaxe.png) |

The first granite and ore had similar pointed crowns. Reducing both shoulder cuts, changing the ore perimeter and deepening the fractures helped separate their silhouettes. The layered forms still have fairly regular terraces. The column repeats visibly in large groups. Quartz has visible steps at extreme close range. Review the relation between clipped cells and softened walls before refining those brushes.

[Granite preview](crag-cut.png) · [Ore from above](ironore-high.png) · [Moss coverage](mossrock-high.png) · [Reopened quartz](quartz-reopened.png) · [Reopened pail](pail-reopened.png) · [Pickaxe from above](pickaxe-high.png)

## Scale and composition

The six forms share a seeded plane and surface sampler. Fractures, changes of slope, bedding, geometry and painted mineral accents are built at authoring time. Larger studies use different source models and secondary placements. The 6 m column and the 1 mm fragment both retain the finite cell counts of their sources. The world-space detail field keeps a physical repeat interval.

**2** uses a bounded random scatter with spacing checks. **3** groups worn neighbours around a fractured boulder. The first scatter looked like a grid. The second uses varying radii, materials and turns. Added cast shadows help locate the small pieces against the pad.

![Gravel](gravel.png)
![Boulders](boulders.png)

**4** builds a stepped outcrop from one column definition and smaller pieces. **5** places stones along a curve in the meadow. The first bank sample disappeared in the flowers. The revised sample moves the row and raises the view. These are placement studies. There is no river flow, erosion, geology generation, contact solving or terrain conformity here. Pieces can overlap or penetrate the ground.

![Basalt outcrop](outcrop.png)
![Bank arrangement](bank.png)

**6** steps through [1 mm](sizes.png), [10 mm](mm-10.png), [35 mm](mm-35.png), [120 mm](mm-120.png), [400 mm](mm-400.png), [1.3 m](mm-1300.png), [3 m](mm-3000.png) and [6 m](mm-6000.png). Each longest dimension is framed independently. Compare the HUD measurements, since the camera distance varies.

[Changed seed](varied.png) · [Free flight](fly.png) · [Return to room](room.png) · [Unlabelled library](library.png)

## Checks and bounds

- **F-20, GEO-06–08 and GEO-11**. The first run found disconnected slivers on several stones. Corrected the mapping to native 2:2:1 planes and grew from the deepest cell using 4 × 4 shared-face masks. Conservative masks can discard a valid narrow tip. A separate [connectivity check](../../../tests/voxel_profiles.inl) probes both sides of neighbouring faces. All twelve [saved pieces](stats.txt) have one connected group. The [test](../../../tests/stones.inl) also compares hull volume and occupied volume, verifies native round trips, seed repeatability and variation, tests extreme parameters and rejects bad sizes, overlap and invalid settings. Sanding leaves the occupied words unchanged. One Release granite construction took 15.78 ms here. That single observation excludes interface and save time.
- **B-TOOLS-01**. [Maker input](../../../tests/StoneMaker.ps1) used the desktop tools to create, inspect, save and reopen the actual files. The pail combines a hollow turned body, painted staves, hoops, pivots, bail and grip. The pickaxe combines a turned handle, collars, a curved iron head and trimmed ends. Both are static props. The old seeded cutter, previously registered ceramic comparison rocks and garden remain controls.
- **B-MAT-01 and S-24**. The [five native pieces](../../../game/content/objects/quarry.plan) were admitted to the physical workshop. [Headless checks](material.txt) exercised reach, cuts, remaining quantity by material, carry, delivery and reconstruction. [History](history.txt) includes a real 51-definition G1g MAT1 record and the earlier C3i edited pair. MAT2 includes mineral receipts. [Private catalogue](private.txt) accepted a 64th file then rejected its missing paint binding. The active 63 definitions leave one free slot. [Rules and assumed game densities](../../../game/gameplay/Authored_scene.md#geological-materials).
- **Display only**. [Studio replay](../../../tests/StoneStudio.ps1) changed the seed, round-tripped STONES1, rejected four malformed layouts without replacing the valid draft and checked flight and return. Recipes depend on installed models. They carry no new world stock. [Play checks](play.txt) include the original workshop objects under embedded, listen and dedicated hosting, mill and workshop controls, G1f recall, G1g camera and entry study. These runs do not establish multiplayer support for scaled previews.

## Frame measurements

One orbit per view at 1920 × 1080, [RTX 4070 Ti SUPER](upload.txt), FIFO, cap 60. [Summary](summary.csv) gives nearest-rank statistics for changed frames with a positive GPU timestamp. The size run stays on the first fragment. The GPU time covers the whole scene. These are different camera views and workloads. The simulation stayed paused throughout.

| View and raw frames | Changed / recorded | GPU median / p95 ms | Median interval ms |
| --- | ---: | ---: | ---: |
| [Library](frames/library.csv) | 163 / 165 | 6.11 / 17.15 | 17.08 |
| [Gravel](frames/gravel.csv) | 169 / 170 | 5.27 / 5.97 | 16.98 |
| [Boulders](frames/boulders.csv) | 167 / 169 | 9.70 / 14.59 | 16.97 |
| [Outcrop](frames/outcrop.csv) | 169 / 170 | 11.22 / 12.37 | 16.94 |
| [Bank](frames/bank.csv) | 169 / 170 | 8.04 / 8.94 | 16.92 |
| [Sizes](frames/sizes.csv) | 168 / 170 | 7.41 / 8.22 | 16.93 |

The first library pass exceeded a 16.67 ms GPU budget at p95. Process working set peaked at 654.6 MB there and about 343.7 MB on subsequent views. The cause of the first-pass difference has not been isolated. Reported Vulkan allocation was 166,554,560 bytes across the six views. This counter cannot establish resident VRAM. The runs provide no live CPU tick comparison or production density budget.

[Release 260/260](release.txt) · [Focused Debug 22/22](debug.txt) · [Headless 119/119](headless.txt) · [Package verification](package.txt) · [Full snapshot verification](snap13.txt). A run during asset retuning caught the previous granite file beside the revised recipe. The final run used the regenerated model and passed. Campaign 01 remains open for owner review. No C3 qualification change.
