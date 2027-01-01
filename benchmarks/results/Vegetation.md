# WQ9 · From a grass blade to a hillside

31 December 2026 · Riverlands in **Microvoxel** and **Traditional 3D**. In Terrain, **Backtick** opens the regional map. **G** visits the prairie, **E** the meadow, **T** the marsh and **F** the forest floor. **Semicolon** tours the tree species. **Shift + semicolon** alternates bark and crown views.

| Close plants only | Extended cover |
| --- | --- |
| ![Prairie control](vegetation/prairie-near.jpg) | ![Prairie with distant grasses](vegetation/prairie.jpg) |
| ![Flower meadow control](vegetation/flowers-near.jpg) | ![Flowering meadow with cover beyond the tree](vegetation/flowers.jpg) |
| ![Eastern grassland control at 80 m](vegetation/grassland80-near.jpg) | ![Eastern grassland from 80 m](vegetation/grassland80.jpg) |

## Plant cover

The [near pass](../../client/renderer/shaders/ground_cover.glsl) keeps all 26 shaped sculpts. A seed and stretch per plant stagger the handoff near 11–23 m. Clumps then use two upright projections and a low horizontal slice. These keep each root, scale, orientation and gaps in the sculpt. They write visibility depth. They fade from 18 m to 47 m, sooner in steep downward views. There can still be a change in silhouette or brightness during the handoff.

[Hillside colour](../../client/renderer/shaders/terrain.comp) starts under the visible clumps, mixing in over 9–32 m. Three sampled heights above the terrain tangent plane give an impression of stems and seed heads. Biome, slope, waterline and the same seeded 7 m and 23 m fields that inform placement vary the coverage. Fine detail fades first as the footprint grows. The aggregate softens between 470 and 980 m. It carries no individual plants, shadows, depth, harvest or physical occupancy. See the [marsh](vegetation/marsh.jpg), [meadow at 160 m](vegetation/meadow160.jpg) and [grassland at 320 m](vegetation/grassland320.jpg). Those last two distances describe the aim point. Actual samples cover several ranges.

The [rolling cache](../../game/vegetation/ground_cover.hpp) went from 8 × 8 to 14 × 14 eight-metre pages. It uses 440,608 bytes for placements, four bytes for the seed and 775,680 bytes for shared sculpts and projections. The 66,560 extra model bytes hold four-bit pigment indices with zero for empty. Crossing one page along one axis replaces 14 pages or 31,472 bytes before other uploads. The terrain survey allocation remains 91,106,032 bytes. [Independent rays](../../tests/ground_cover.cpp) walk all 133,120 projection texels and check the page bounds, edits and regeneration on four seeds. [Results](vegetation/ground_cover.txt).

## Leaf spacing

The [authoring pass](../../game/vegetation/forest_detail.inl) fits folded blades within each of 64 periodic patches, eight per species. It runs when preparing the library. Each twig keeps its seed sequence even when a leaf moves. Pine has longer, radial needles, redwood uses flattened combs, fir has two staggered ranks and willow keeps its hanging axis. The arrangement of primary branches, parent canopy envelopes, tree placement and wood yield stay unchanged.

A temporary 32³ array per patch accumulates 64-bit masks. Each bit samples one of 4³ positions inside the actual clipped fine cell, using the same encoded plane as the shader. Bitwise intersection compares the next candidate with the union of earlier blades. The ratio below divides reused sample hits by all blade samples before the final facet union. It estimates **physical overlap within a patch**. It cannot certify non-intersection between samples, with stems, across different patches or in a moving tree.

A candidate with over 32 shared samples and more than 5% of its samples in prior blades counts as a substantial crossing. The selected pass also retries if over a quarter of its samples fall in occupied cells. Two alternative rotations and short shifts along the twig compete on shared samples plus a smaller penalty for crowding. Only a remaining substantial crossing causes removal. The shade trial also checks upward in the local patch through earlier blades. It is order dependent and omits wider crown exposure.

| [Treatment](vegetation/sprays.csv) | Kept of 5,312 | Substantial crossings kept | Sample overlap | Leaf cells | Clear columns | Layered columns | Bank ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Original blade recipe | 5,312 | 909 | 2.29% | 356,400 | 6,005 | 45,455 | 148.6 |
| Species spacing alone | 5,312 | 475 | 1.59% | 284,315 | 7,625 | 41,194 | 120.4 |
| Remove crossings | 4,864 | 0 | 0.59% | 268,491 | 8,032 | 40,108 | 121.8 |
| Try alternate poses first | 5,225 | 0 | 0.66% | 287,089 | 7,610 | 41,506 | 140.2 |
| **Also limit crowding** | **5,221** | **0** | **0.61%** | **288,303** | **7,597** | **41,539** | **145.6** |
| Also prune for local shade | 4,852 | 0 | 0.56% | 272,333 | 7,673 | 40,664 | 143.4 |

All cases use the same measuring harness. Bank time is a single CPU observation for the full set of stamps including sampling, repeated on each species row in the CSV. It excludes tree construction and GPU submission. The masks use 256 KiB of temporary space per active patch plus a shared 64 KiB lookup table. Fewer occupied cells save no bytes in the fixed-size GPU templates. Columns measure vertical runs of occupied cells including stems after union. A gap between two runs counts as visual layering. The selected case preserved 91.4% of that count and kept 357 more blades than removal alone. Local shade cut 376 candidates for a small further reduction in overlap, so it remains experimental.

The [test](../../benchmarks/forest_compare.cpp) checks every nonempty plane code against an independent integer decode and compares two bakes. Each species has to retain at least 90% of candidates and 75% of its original layered columns and reduce estimated overlap. The [first acacia trial](vegetation/Acacia-thin.jpg) retained only 3,684 of 5,891 layered columns. [Wider and longer leaflets](vegetation/Acacia-after.jpg) restored 5,101. The [forest check](vegetation/forest.txt) covers the parent silhouette separately. Leaf identities are temporary. Detachable leaves and connected twigs across stamp boundaries are open work.

I also flew toward the individual branches in both clients. In the [oak](vegetation/oak-close.jpg) and [pine](vegetation/pine-close.jpg) close-ups the fine cells and clipped edges are visible. Pine and fir still read as dark clumps at some angles in shade. A finer needle representation and twig continuity across patches need separate evidence before treating these as individually supported leaves.

| Before fitting | Current |
| --- | --- |
| [Pine](vegetation/Pine-before.jpg) · [Fir](vegetation/Fir-before.jpg) · [Oak](vegetation/Oak-before.jpg) | [Pine](vegetation/Pine-after.jpg) · [Fir](vegetation/Fir-after.jpg) · [Oak](vegetation/Oak-after.jpg) |
| ![Redwood before](vegetation/Redwood-before.jpg) | ![Redwood with fitted sprays](vegetation/Redwood-after.jpg) |

## Harvest and shelter

**Ctrl + semicolon** approaches the selected specimen, initially oak. Aim near the foot within four metres and tap **Ctrl + X**. The first hit sets one of four sides in the tree frame. Three more strokes finish the cut. In both games I saved after two hits with **F5**, completed the cut, tried a fifth hit, travelled, restored with **F9**, completed the cut again and approached a second species.

| Start | Two strokes | Four strokes | Reload |
| --- | --- | --- | --- |
| ![Oak bark](vegetation/oak-tree.jpg) | ![Notch](vegetation/oak-two.jpg) | ![Stump](vegetation/oak-four.jpg) | ![Partial notch restored](vegetation/oak-reload.jpg) |

[Traditional 3D reload](vegetation/mesh-reload.jpg) also restored the notch and balance. The [tool](../../game/gameplay/harvest_view.hpp) scans the stand on a strike, uses a forgiving lower-stem box and checks closer ground. A single 32-bit instance update controls camera and shadow intersections. Loading republishes the grove. The crosswind reading is a controlled probe of one remaining cut-band box, 1.5 m downstream in a 4 m/s local wind. It uses the existing obstacle query. It excludes neighbours and does not change the regional wind or the listener.

[Terrain owns the edits](../../game/vegetation/harvest.cpp). The original stem is keyed by world seed, species and floored original X/Z. Its positions in the instance list and current ground height are incidental. The cut band spans local parent rows [22, 26). Count removed woody parent cells times placement scale cubed. Leaves, fine bark hollows and partially clipped volumes do not change this coarse m³ estimate. The fourth hit credits the rest above the stump once, directly into the balance. There is no falling body, movable log, crafting transfer or regrowth yet.

Unedited worlds omit the optional record. SRVB flag bit 12 adds eight bytes for size and seed, then 12 per affected stem for the packed key, side, stage and a double volume cross-check. The reader resolves roots against the regenerated stand, checks ordering, identity, stage and volume and recomputes the tally in key order. A recipe change affecting identity or volume needs explicit migration. [Earlier saves](vegetation/riverlands.txt) still restore byte for byte.

[Independent enumeration](../../tests/harvest.cpp) found 29,031 distinct woody identities on seed 3701. Four sides × eight species × four strokes recovered 601.772 m³ across 32 trees. The checkpoint with one more partial stem grew from 2,060 to 2,464 bytes. The test also changes grade, retires the region, resumes editing and rejects resealed corrupt records. Measured [stand admission and ledger](vegetation/harvest.txt) took 381 ms and 0.126 µs per stroke respectively on this run. The [32 aimed strikes](vegetation/harvest_view.txt) averaged 40.1 µs including targeting and probe after preparation. No per-frame aim scan. No baseline logging action existed in WQ8.

## Rendering measurements

Windows, Release, Vulkan, RTX 4070 Ti SUPER, FIFO, 1920 × 1080. One serial tour per listed build and client on this adapter. Values below are whole-dispatch GPU milliseconds from timestamps. The CSV also records uploaded bytes and submission through retirement. This is a workload comparison. It omits input latency and cannot predict performance on other adapters.

| View | [WQ8 grid](vegetation/w9pre-grid.csv) | [Extended cover, old leaves](vegetation/w9baseleaf-grid.csv) | [WQ9 grid](vegetation/w9canopy-grid.csv) | [WQ9 mesh](vegetation/w9canopy-mesh.csv) |
| --- | ---: | ---: | ---: | ---: |
| 241 flight frames, median / p95 | 21.90 / 27.00 | 23.05 / 26.21 | 22.86 / 26.01 | 22.69 / 25.74 |
| Eight crown stops, pooled median | 17.38 | 17.88 | 19.58 | 17.68 |
| Eight tree stops, pooled median / p95 | 15.88 / 22.28 | 18.78 / 33.89 | 19.62 / 42.68 | 19.32 / 45.02 |
| Plain, full | 16.95 | 21.75 | 18.84 | 18.44 |
| Roots, full | 17.08 | 18.90 | 17.36 | 17.20 |
| Forest overhead, full | 24.04 | 24.25 | 21.27 | 21.59 |
| Fork, full | 16.33 | 18.74 | 17.50 | 17.54 |

The first oak stop follows the map tour. Several passes there exceeded 40 ms, including in the extended build before fitting leaves. This warrants a longer repeat after atlas use. No general speedup or 16.67 ms budget claim. Across the four diagnostic sites the trial skips terrain lighting behind opaque tree hits. Shaded ground and foliage compete for work, so effects of suppressing a pass overlap.

| Final Microvoxel | Full | Suppress ground plants | Suppress tree shadows | Suppress primary tree hits |
| --- | ---: | ---: | ---: | ---: |
| Plain | 18.84 | 13.36 | 17.55 | 17.51 |
| Roots | 17.36 | 10.81 | 12.54 | 15.41 |
| Overhead | 21.27 | 19.88 | 14.92 | 15.80 |
| Fork | 17.50 | 12.35 | 12.05 | 14.28 |

Medians use nearest rank. Each static view uses passes 1–6, with pass 0 for setup. The separate photo pass is omitted. Each suppression case uses 10 passes over forward and reverse order, omitting 0 and 6. Flight includes every frame. The [harness](../../client/diagnostics/terrain_study.inl) logs a new tour for each run, so archive before switching modes.

### Cost of showing the hills

The paired range run compares the same camera and seed, first with the new cover and then with the close-only fade at 12–22 m. The control uses the current executable with intermediate and aggregate cover disabled, retaining all other changes. Numbers are GPU medians in ms.

| Site or distance to aim | [Grid](vegetation/w9distance-grid.csv) close / extended | [Mesh](vegetation/w9distance-mesh.csv) close / extended |
| --- | ---: | ---: |
| Prairie | 21.72 / 23.77 | 21.71 / 27.50 |
| Flowers | 22.51 / 23.98 | 22.24 / 22.79 |
| Marsh | 14.82 / 15.08 | 17.63 / 18.20 |
| Understory | 16.56 / 18.13 | 16.46 / 18.40 |
| Steppe | 16.28 / 13.94 | 16.33 / 16.80 |
| Overhead | 22.86 / 24.18 | 22.91 / 24.58 |
| Meadow 10 m | 18.26 / 19.61 | 18.38 / 20.37 |
| Meadow 18 m | 19.48 / 23.47 | 19.18 / 23.33 |
| Meadow 24 m | 19.24 / 22.99 | 19.05 / 23.11 |
| Meadow 36 m | 16.41 / 20.69 | 16.66 / 21.01 |
| Meadow 48 m | 13.96 / 18.55 | 14.58 / 18.68 |
| Meadow 80 m | 16.10 / 18.84 | 16.12 / 18.89 |
| Meadow 160 m | 16.98 / 17.05 | 16.66 / 18.15 |
| Meadow 320 m | 16.94 / 18.02 | 16.90 / 17.89 |
| Grassland 10 m | 15.82 / 18.36 | 16.53 / 18.43 |
| Grassland 18 m | 14.43 / 16.95 | 13.88 / 17.89 |
| Grassland 24 m | 13.23 / 16.09 | 13.38 / 16.44 |
| Grassland 36 m | 10.67 / 13.02 | 10.93 / 13.83 |
| Grassland 48 m | 10.41 / 13.10 | 10.68 / 13.09 |
| Grassland 80 m | 10.35 / 11.31 | 10.64 / 11.05 |
| Grassland 160 m | 11.25 / 10.97 | 11.35 / 11.35 |
| Grassland 320 m | 11.76 / 12.85 | 11.60 / 12.51 |

## Reproduction and intermediate controls

Run `ctest --test-dir build --output-on-failure` after the normal build. All 219 tests passed. Run `build\forest_compare.exe --sprays` to emit the leaf CSV. Use `build\microvoxel.exe --terrain-study` and `build\traditional_3d.exe --terrain-study` for the full tours. In PowerShell set `$env:SPATIAL_FIELD_STUDY="1"` for the range tour and remove the variable to return to full tours. Each client writes `tour.csv` and PPM captures to its survey folder under build. The linked JPGs are resized captures.

- [Tighter CPU patch heights](vegetation/w9bounds-mesh.csv) kept the original six habitat images. A [packed GPU bounds trial](vegetation/w9fit-grid.csv) changed pixels and had mixed timings. Kept the simpler CPU bounds.
- [Projected clumps alone](vegetation/w9mid-grid.csv) left bare hills. The [initial aggregate](vegetation/w9far-grid.csv) looked grainy. [Filtering and early tree hits](vegetation/w9early-grid.csv) helped overhead. An [extra vertical page skip](vegetation/w9skip-grid.csv) did not pay consistently. The [pre-fit range run](vegetation/w9range-grid.csv) uses the revised shader.
- [Grid](vegetation/w9final-grid.csv), [mesh](vegetation/w9final-mesh.csv) and [mesh range](vegetation/w9range-mesh.csv) are the earlier narrow acacia trial, superseded by the canopy and distance runs above. Interactive harvest images also come from that trial. The subsequent change affected acacia leaf width and length only.
