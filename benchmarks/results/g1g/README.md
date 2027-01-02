# G1g · Crown controls and prepared shoots

1 January 2027 · Spatial Engine **0.1.12:0** · [Studio guide](../../../docs/Asset_Library.md#crown-controls) · [Replay](../../../tests/README.md#g1g-replay) · [G1f baseline](../g1f/README.md)

**Keep regional trees in production.** The prepared stand takes about 30% less GPU compute time than the same arrangement drawn directly. Both remain slower than the regional treatment. The prepared silhouette is closer to the mature forest from across the yard. At arm's length, switch to direct for needles, leaf notches and fine paint.

![Prepared stand on the Riverlands workshop pad](world/stand.png)

[Production](world/stand-production.png) · [Sculpted G1e](world/stand-sculpted.png) · [G1f](world/stand-reference.png) · [Direct G1g](world/stand-direct.png) · [Cleared](world/stand-cleared.png)

## Inspect the branch

**Studio.cmd → Page Down → V → S → G**. Save your existing drafts before opening the sample. **L** frames a branch, **J** exposes the wood and **Q** hides the lateral fork. **W** swaps the query for the same arrangement. **Y** opens the original Maker geometry. **F** returns to trees.

| Bare branch | Fork suppressed |
| --- | --- |
| ![Bare branch](world/bare.png) | ![Fork removed](world/hidden.png) |
| Prepared | Direct |
| ![Prepared branch](world/branch.png) | ![Direct branch](world/native.png) |

[The generator](../../../game/content/branch.cpp) bends secondary lengths, preserves their endpoints, remaps child sockets and varies taper. The carved trunk remains intact. Longitudinal grooves on the smaller wood fade toward the twigs. They affect colour and shading. The reference branch retains an angular section and visible shoulders around some joints. A continuous bark mesh and physically joined solids remain outside this preview.

[Control panel](world/panel.png) · [50% density at 60°](world/thin.png) · [Saved settings](header.txt). **E** cycles density, side shoots, spread, leaf size, inclination, bud gaps and bend. **[ ]** adjust the current setting. The defaults keep two lateral twigs on each shoot and leave about 5% of bud groups open. The reference branch keeps all nine positions. The tree uses two shoots per retained broadleaf bud and three on pine. Each species shares three variants. The default variants carry 47–49 oak leaves, 45–47 birch leaves or 136–139 pine needles. Thinning retains the scaffold.

## Fullness

| Species | Production | G1f | Direct G1g | Prepared G1g |
| --- | --- | --- | --- | --- |
| Oak | ![Production oak](world/oak-0-production.png) | ![Previous oak](world/oak-0-reference.png) | ![Direct oak](world/oak-0-direct.png) | ![Prepared oak](world/oak-0-prepared.png) |
| Pine | ![Production pine](world/pine-0-production.png) | ![Previous pine](world/pine-0-reference.png) | ![Direct pine](world/pine-0-direct.png) | ![Prepared pine](world/pine-0-prepared.png) |
| Birch | ![Production birch](world/birch-0-production.png) | ![Previous birch](world/birch-0-reference.png) | ![Direct birch](world/birch-0-direct.png) | ![Prepared birch](world/birch-0-prepared.png) |

[Measured pixels](coverage.csv) · [Counter](../../../tests/CrownCoverage.ps1). Isolate the tree at its sample seed and scale. Rotate it 0°, 30° and 60° about the root with the selected camera fixed. In each 1920 × 1080 image count pixels within x = 480–1439 and y = 0–799 whose sum of absolute RGB differences against the bare view reaches 40. Compare production against bare G1e at the reference seeds, G1f against its own wood, and both G1g modes against their shared bare scaffold. The initial test switched to G1e without restoring bare mode. The corrected replay explicitly removes leaves before the production comparison.

| Mean changed pixels | Production | G1f | Direct | Prepared | Prepared / production |
| --- | ---: | ---: | ---: | ---: | ---: |
| Oak | 133,231 | 103,350 | 117,610 | 131,496 | 98.7% |
| Pine | 86,117 | 47,964 | 63,496 | 77,526 | 90.0% |
| Birch | 60,409 | 46,667 | 57,799 | 64,424 | 106.6% |

The direct view gains coverage on all three species. Part of the extra fullness in the prepared view comes from merging or widening small features. Background contrast, shadows and overlapping wood influence this screen-space proxy. A match in pixel count alone cannot establish matching form, physical area or biological density. Pine retains more open lower tiers. Birch slightly exceeds the target.

| At the outer bud | Prepared | Native |
| --- | --- | --- |
| Oak | ![Prepared oak](world/oak-tip.png) | ![Native oak](world/oak-close.png) |
| Pine | ![Prepared pine](world/pine-tip.png) | ![Native pine](world/pine-close.png) |
| Birch | ![Prepared birch](world/birch-tip.png) | ![Native birch](world/birch-close.png) |

## Preparation and costs

The [packet contract](../../../docs/Modular_Shared_Botanical_Geometry.md#g1g-prepared-shoots) uses each Maker file and stalk transform. The first 32³ trial visibly broadened the needles. The revised packet adds a sampled octant mask, dials back shoot counts and keeps more gaps. One cell can store one plane. The [shader](../../../client/renderer/shaders/flora.glsl) therefore still merges crossings and approximates colour and thickness. Keep W and Y available. No independent repeating foliage field was added.

[Release preparation](branch-final.txt) for the ten-plant workshop uses 4,809,592 bytes of shared woody data in all attached cases. G1f totals 6,654,804 bytes, G1g direct 6,226,132 and G1g prepared 7,001,012. G1e uploads 11,683,900. The prepared form costs 774,880 bytes more than direct and 5.2% more than G1f. The nine paired shoot definitions occupy 995,888 bytes for their two packed forms before source, container or upload copies. Both queries share the 312,208 native bytes. A single cold G1g build measured 298.66 ms for wood and 25.43 ms for the fine packet including both forms, versus 299.88 and 9.32 ms in G1f. Repacking from prepared to direct took 0.69 ms before upload. These samples exclude disk, renderer setup and presentation.

[GPU and uploads](upload.txt) · [Nearest-rank results](summary.csv) · [First prepared orbit](frames/prepared.csv) · [First direct orbit](frames/direct.csv). RTX 4070 Ti SUPER, FIFO, 60 cap, 1080p. The [desktop script](../../../tests/CrownStudio.ps1) uses the same initial camera, furniture and timed A/D motion. A slower frame rate can change the sampled orbit. The first run kept 2,096 of 2,117 frames with positive GPU compute timestamps and scene_reused zero. Studio advances were zero. These are whole-view compute times. The close workload is a single oak at its outer bud.

| GPU compute in ms | Median 1 / 2 | P95 1 / 2 |
| --- | ---: | ---: |
| Cleared | 7.11 / 7.15 | 18.88 / 15.23 |
| Production | 9.41 / 9.62 | 11.61 / 16.85 |
| Sculpted G1e | 9.42 / 9.25 | 17.75 / 11.24 |
| Attached G1f | 19.20 / 19.37 | 26.80 / 22.64 |
| G1g direct | 22.28 / 23.03 | 26.08 / 27.83 |
| G1g prepared | 15.53 / 16.31 | 25.32 / 18.81 |

The prepared stand saves about 6.7 ms against direct, and 3.1–3.7 ms against G1f. Its median presentation interval still runs 17.39–18.46 ms. The 5–8 ms goal remains open. The first close orbit measured 18.01 ms prepared, 41.30 ms direct and 32.87 ms G1f, with P95 of 21.61, 52.69 and 61.29 ms respectively.

A [second process](repeat/summary.csv) repeated the stand and ran the close views both forward and backward. Stand medians were 15.00–15.64 ms prepared, 20.66–21.12 direct, 17.84–19.03 G1f and 9.03–9.73 production. Close medians were 18.11–18.15 prepared, 41.40–44.90 direct and 34.98–38.13 G1f. The ordering survived the reversal.

Reported Vulkan allocation stayed at 162,173,696 bytes throughout both runs. This counter does not measure resident VRAM. Process working set reached 641 MB late in the first close sequence. In the repeat it peaked earlier at 667 MB during the first prepared stand and stayed near 344–345 MB through all six close orbits. The transient remains unattributed. The captures do not support a stable RAM saving or isolate a leak. CPU simulation cost cannot be inferred from a paused editor.

## Ordinary asset and verification

| Maker after reopen | Placed on the trestle |
| --- | --- |
| ![Reopened serving dish](world/maker.png) | ![Serving dish on wood](world/dish.png) |

[Serving dish](../../../game/content/objects/dish.mvx) · [Saved tabletop](dish.room). A turned hollow ceramic vessel uses 3,824 occupied cells in 12 chunks at 128 cells/m. Four blue courses separate the foot and rim. In furniture mode press **/** to place it. The crowded original pottery position did not accept the replacement in the first replay. The passing test places it at the centre of a clear tabletop and verifies the saved definition. The 16-piece sample and installed live stock stay unchanged.

- [Release](release.txt) 259/259, [engine-only](headless.txt) 119/119 and [focused Debug](debug.txt) 21/21. The expanded [branch checks](branch-final.txt) and [Debug rerun](debug-branch.txt) include the octant masks and a changed native paint slot. [Catalogue admission](lib.txt) accepts a 52nd private entry and rejects an unbound slot.
- [Studio](review2.txt) exercised all seven controls and compared revision 2 bytes across save, clear, reload and resave. [G1f recall](recall.txt) retained both original layouts. [Profile replay](profile.txt) uses the original sample as its starting point.
- [Embedded](Embedded.txt), [listen](Listen.txt), [dedicated](Dedicated.txt), [workshop](workshop.txt) and [watermill](watermill.txt) passed. The production forest file matched the prior package. [Full preservation check](snapshot.txt) includes the supplement.

**Maturity.** Studio authoring and grouped foliage are demonstrated. Tests cover the bounded source, packet and recall contracts. The approximation has no new regional, shadow, growth, wind, harvesting, collision or material authority. Campaign 01 remains open for owner review. No C3 promotions.
