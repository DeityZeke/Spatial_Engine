# WQ8 · Riverlands at walking height

Open **Terrain** in either game and press **Backtick**. These shortcuts start in flight just above the ground. Once there, **G** toggles following the ground, **WASD** moves and **H** hides the overlay. Press **M** for the underlying cell inspection. The map still offers **W** for the wide marsh view and **O** for the high forest view.

| Atlas key | Visit | What to look for |
|---|---|---|
| **G** | Southern prairie | Gold seed heads, shorter tufts, sparse flowering patches and long sightlines |
| **T** | Marsh bank | Brown-spiked cattails in shallow water, reeds, sedges, mud and floating lily pads |
| **F** | Old-growth forest floor | Ferns, clover, litter and fallen sticks beneath the carved trunks |
| **E** | Meadow | Stands of lupines and daisies among grasses |
| **S** | Dry steppe | Short clumps and scrub separated by exposed soil |

The stops use the original survey frame. The marsh camera follows the seeded pool edge. The other stops are fixed and local cover varies by seed. **Semicolon** visits the species tour. **Shift + semicolon** compares bark and foliage close up. Keep the [earlier tree gallery](Tree_Relief.md) as the art reference.

## Distribution across terrain providers

The [stand rules](../../game/vegetation/forest.cpp) apply one grove field to both the eastern station triangles and surrounding metre columns. Streams can still support galleries of trees. The wet woodland remains wooded while marsh trees stay off the immediate banks. The [independent census](../../tests/riverlands.cpp) estimates dry land area at 20 m intervals and classifies each stem at its own coordinates. Counts exclude sedge, heather and scree.

| Seed | Regional trees before → after | Prairie before → after | Marsh before → after |
|---:|---:|---:|---:|
| 3701 | 34,810 → 29,031 | 4,817 → 256 | 1,230 → 12 |
| 1 | 35,104 → 29,534 | 4,792 → 277 | 1,091 → 36 |
| 7793 | 34,207 → 27,552 | 5,477 → 244 | 1,465 → 43 |
| 9187 | 35,490 → 30,082 | 4,490 → 254 | 1,180 → 8 |

Splitting stems from candidate counts matters. At seed 3701 the old eastern placement accounted for 4,476 of the 4,817 prairie trees. Across the four seeds, prairie away from banks now has fewer than two stems per hectare on each provider. The independent checks also require at least twice the density along the banks, at least one isolated tree and at least one grove of four in 50 m squares.

## Branch structure and coverage

The [tree authoring pass](../../game/vegetation/forest.cpp) adds tapering secondary forks, attaches separate sprays to their endpoints and hangs willow trails from actual limbs. The same random sequence drives the main boughs in each comparison. Oak, willow, pine, birch and fir retain two quarters of terminal groups. Ash, redwood and acacia retain three. The chosen ash keeps the upper crown fuller. The half-density acacia fell below the source overlap target from above. These are proportions of **groups**. Each group can have a different number, size and overlap of individual sprays.

The [density study](habitats/density.csv) uses three fixed orthographic views per species and holds the original 3,005,451 leaf-facing rays fixed. A ray that now hits wood is separate from one that goes clear through. Counts describe parent geometry before the final fine leaf perforations. Timings include building the full packed library once per candidate in one run. They are sensitive to machine load.

| Crown | Parent leaf cells | Newly clear rays | Newly visible wood rays | Library bytes | Build ms |
|---|---:|---:|---:|---:|---:|
| Prior envelopes | 1,875,023 | 0 | 0 | 41,230,484 | 2,573 |
| One quarter | 598,542 | 899,847 | 319,946 | 35,195,344 | 2,510 |
| Half | 999,891 | 447,253 | 175,887 | 38,190,548 | 2,610 |
| Three quarters | 1,296,757 | 228,080 | 98,141 | 39,887,104 | 2,686 |
| All new forks | 1,485,378 | 107,853 | 57,981 | 40,779,208 | 2,764 |
| Selected mix | 1,066,781 | 374,408 | 149,829 | 38,603,400 | 2,613 |

The selected mix opens 12.46% of the old leaf hits and exposes wood on 4.99%. The [24 projected comparisons](habitats/envelopes.csv) have at least 99.13% intersection over union between **each new authored envelope and its own voxelization**. This metric says nothing about matching an old silhouette or tracing every clipped leaf. The [branch test](../../benchmarks/forest_compare.cpp) follows the authored centre lines back to the trunk and checks that each spray has an endpoint. Repeated microcell stamps can still leave detached leaf fragments. The carved bark and detailed blade pitches remain unchanged. Lighting now uses a softer response on both sides of thin foliage.

## What owns a plant

The two clients share [13 authored forms](../../game/vegetation/flora.cpp), each with two variants. Stems and blades use the same clipped 16-bit cells as tree detail. The model pitch is 1/64 m before placement scaling. [Packing](../../game/vegetation/ground_cover.cpp) omits vacant 4³ blocks. The complete bank takes 709,120 bytes for 82,343 occupied cells, including 82,167 clipped cells. It fits between the placement list and Crown water in the existing device allocation.

The cache holds 64 eight-metre pages, 143,872 bytes. Each two-metre patch owns 16 irregular supports. Ground height, slope, seed, regional intent and proximity to the reference stage select cover. Variation in the strip and clump boundaries reduces visible rows. Position within a page is implicit. The packet carries root elevation, appearance, orientation and scale. The [shader](../../client/renderer/shaders/ground_cover.glsl) skips pages, patches and model blocks using their bounds. Detailed cover fades between 12 and 22 m into a coarser surface pigment. Contact shading at plant roots is an approximation. The blades receive terrain and tree shadows.

Moving eight metres along one axis republishes eight pages, 17,984 bytes. A return to the same point regenerates the same records. A changed geological revision or eastern station publication invalidates the full local cover cache. A removal near the surface suppresses that column's tufts. Replacing the soil restores them immediately. This is a visual response to existing terrain edits. The save still owns the terrain, seed and edits. Plant instances have no independent saved inventory, harvest, growth, collision or shelter. The [regional stage](Riverlands.md) remains a reference water surface. Planting does not consume liquid or follow every live hydraulic site.

The [site and decode test](../../tests/ground_cover.cpp) compares every packed cell to its authoring source, re-evaluates root heights, checks conservative vertical bounds, compares rolling admission with a fresh cache, checks excavation across a save and exercises undo. The marsh check scales with available shoreline because deep pools can occupy very different fractions of a 64 m patch.

## Review at 1920 × 1080

These are reduced captures from the two clients. The first three pairs hold the site fixed across the distribution change. For the trees, the left view already has the new distribution so we can inspect the same individual before and after the branch change.

| Site | Earlier | Current |
|---|---|---|
| Eastern grassland | ![Trees on eastern prairie](habitats/habpreeast-grass.jpg) | ![Grass across the rolling ground](habitats/east-grass.jpg) |
| Marsh | ![Wooded bank](habitats/habpremarsh.jpg) | ![Cattails and reeds along the bank](habitats/marsh.jpg) |
| Forest floor | ![Earlier forest ground](habitats/habpreunderstory.jpg) | ![Ferns and litter under redwoods](habitats/understory.jpg) |
| Oak | ![Earlier oak](habitats/old-oak.jpg) | ![Forks in oak crown](habitats/oak.jpg) |
| Birch | ![Earlier birch](habitats/old-birch.jpg) | ![Gaps in birch canopy](habitats/birch.jpg) |
| Willow | ![Earlier willow](habitats/old-willow.jpg) | ![Separated descending sprays](habitats/willow.jpg) |

| [Field atlas](habitats/atlas.jpg) | [Walking the prairie](habitats/walk.jpg) |
|---|---|
| ![Southern grassland](habitats/prairie.jpg) | ![Wildflowers and meadow trees](habitats/flowers.jpg) |
| ![Dry steppe](habitats/steppe.jpg) | ![Ash leaves](habitats/ash.jpg) |

Look at the [willow from inside the canopy](habitats/spray.jpg) for the remaining dense areas. Each tree species still shares one model with scale, rotation and tint changes. Similar trees repeat. Blades can sparkle in motion, dry clumps repeat and the change from grass to surface colour is visible on open slopes.

## Cost of the whole view

Windows Release, RTX 4070 Ti SUPER, seed 3701, 1920 × 1080. Each row is a single tour. The first row includes the new observation stops on the prior landscape. Values are nearest-rank GPU milliseconds. Flight includes all 241 moving frames, and stops use passes 1–6 after arrival. The eight species stops and eight foliage close-ups each contribute 48 samples per tour. Tree locations change with distribution and the close camera follows the selected spray. Read those as workload comparisons. The meadow, forest floor, steppe, eastern grassland and marsh stops keep the same coordinates.

| Tour | Flight median / p95 | Forest floor median | Meadow median | Spray median / p95 |
|---|---:|---:|---:|---:|
| [Prior scene](habitats/habpre-grid.csv) | 20.21 / 26.25 | 12.28 | 12.95 | 19.60 / 23.67 |
| [Placement alone](habitats/habtrees-grid.csv) | 19.95 / 25.94 | 12.48 | 12.97 | 14.60 / 22.44 |
| [Forks and cover](habitats/habthree-grid.csv) | 21.99 / 27.15 | 17.69 | 19.49 | 17.34 / 24.26 |
| [Early cover shading](habitats/habfour-grid.csv) | 24.08 / 34.15 | 20.31 | 21.98 | 21.69 / 31.88 |
| [Ground first, longer horizon](habitats/habfive-grid.csv) | 22.82 / 28.54 | 18.31 | 20.48 | 17.52 / 28.22 |
| [Final Microvoxel](habitats/habsix-grid.csv) | 21.41 / 26.78 | 17.93 | 19.94 | 16.59 / 22.72 |
| [Final Traditional 3D](habitats/habsix-mesh.csv) | 21.45 / 26.73 | 16.82 | 19.71 | 16.24 / 22.88 |

Changes between tours include visual corrections. The first two prairie stops actually landed in steppe. The later tours use the southern prairie. We broke up [regular spacing](habitats/habthreeprairie.jpg) with uneven supports and reduced [bright litter](habitats/habfourunderstory.jpg). Shading cover before ground was slower in the forest and we reverted it. Grazing terrain rays now continue past the old step limit to close sky gaps on the eastern hillside. The final pass restricts repeated tree intersections to the part of each ray inside a directory tile, with a small overlap, and softens distant ground flecks.

The additional detail costs 1.20 ms on the median Microvoxel flight frame relative to the prior scene. The 16.67 ms target remains out of reach in many views. In particular, p95 across whole-tree stops reaches 40.22 ms on Microvoxel and 55.46 ms on Traditional 3D. The survey still reserves 91,106,032 device bytes. The first Microvoxel publication fell from 51,509,864 to 49,331,052 bytes. The first submit through retirement took 3.35 s before and 3.26 s after. Cold pipeline costs and host load can dominate this single sample.

### Where the time goes

The [study](../../client/diagnostics/terrain_study.inl) switches tracing paths off one at a time, then reverses the order. Each cell is the median of ten GPU samples, excluding passes 0 and 6, shown as **Microvoxel / Traditional 3D** in ms. The four controls share the same underlying world.

| View | Full | Skip ground plants | Skip tree shadows | Skip visible trees |
|---|---:|---:|---:|---:|
| Prairie | 17.32 / 17.31 | 11.15 / 11.21 | 16.42 / 16.36 | 16.14 / 16.15 |
| Forest floor | 16.94 / 16.78 | 11.28 / 11.24 | 12.66 / 12.54 | 13.75 / 13.68 |
| Above forest | 23.89 / 23.80 | 24.03 / 23.76 | 15.63 / 15.57 | 13.17 / 13.12 |
| Oak fork | 16.28 / 16.32 | 12.77 / 12.79 | 11.70 / 11.77 | 10.66 / 10.73 |

Skipping ground plants retains the coarse surface colour. Skipping visible trees keeps their shadows on other surfaces. Any change in occlusion can expose a different surface and change shading work. These whole-view changes overlap and cannot be added as ray timings. The density sweep measures CPU construction and projected coverage. Only the selected mix went through the complete new GPU tour. Open ground would benefit most from cheaper near-plant tracing. Over the forest the shadow and tree paths warrant separate work.

## Reproduction and replay

From a Windows Release build with the playable targets enabled, run these from the repository root. The terrain study writes into the two survey folders under the build directory. Copy a run before trying a different build.

```powershell
ctest --test-dir build -R "ground_cover|forest|riverlands|stand_replay" --output-on-failure
.\build\forest_compare.exe --density
.\build\forest_compare.exe --check
.\build\microvoxel.exe --terrain-study
.\build\traditional_3d.exe --terrain-study
```

All 216 CTest cases passed. The [regional census](habitats/rivers.txt) includes an extra run of `riverlands_tests` with both archived WQ7 save paths as arguments. Both files survived the round trip unchanged. Seed 3701 now publishes 3,004,860 bytes of stand data. Old Riverlands saves keep terrain and edits, but regenerate scenery with the new recipes. Earlier layouts still use the revised tree models.

The [cover census](habitats/cover.txt) reports seed, centre X and Z, elapsed milliseconds for rebuilding the 64 pages after terrain preparation and counts in [plant order](../../game/vegetation/flora.hpp). The bank took 37.30 ms to build in that run. Seed 3701 took 1.47–2.10 ms per site for a full neighbourhood. These CPU times exclude device publication and rendering.

In both games, we opened the map, walked the prairie, strafed, saved at the marsh, visited the forest and reloaded the same marsh pixels. We also visited the meadow, steppe, old growth, alpine overlook, oak, bark and spray. At the meadow, pause with **P**, hide the overlay with **H** and hold **Down** to look at the soil within digging reach. Use **X**, **F5**, **R**, then **F9**. Within each client the original and replaced frames matched byte for byte, as did the excavated and reloaded frames. The thumbnails show Microvoxel.

| Before digging | Saved cut |
|---|---|
| ![Meadow from above](habitats/meadow-full.jpg) | ![Cut under the plants](habitats/meadow-cut.jpg) |

This qualifies local display and edit replay. Independent blade-ray comparisons, persistent plant identity, shelter, harvesting, growth and water exchange remain open.
