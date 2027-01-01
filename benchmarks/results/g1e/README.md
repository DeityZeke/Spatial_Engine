# G1e · Sculpted planting and workshop library

1 January 2027 · A Simple Little World · **0.1.10:0** · [Library](../../../docs/Asset_Library.md) · [Replay](../../../tests/README.md#g1e-replay)

Open **Studio.cmd → Page Down → V → P**. Press **H** to hide labels, **C** for the stand, **M** to cycle the three tree treatments. Save existing private drafts before opening a sample. Images are actual Maker windows and Vulkan captures. The latter were reduced from 1920 × 1080 to 960 × 540.

![Sculpted stand by the workshop](world/sculpted.png)

## A. Botanical visual findings

The analytical oak spread a few forks over ten levels with large pointed leaves. Its thinner leader and spare crown suggested a younger tree. Regular octagons, visible insertions at forks, generic wood grain and simplified sunlight compounded the difference. Scaling those blades could not reproduce the old bark, trunk silhouette or fine gaps.

The [production author](../../../game/vegetation/forest.cpp) already provided most of the missing form. It bends the leader, flares eleven two-piece roots into the lower stem, tapers overlapping limbs through intermediate elbows and thins complete terminal groups. Oak spreads three forks per main bough. Birch lifts narrower sprays above a pale leader. Pine varies the length and spacing of inclined tiers. A sampled union blends the intersections before cell clipping. [Carving](../../../game/vegetation/forest_detail.inl) adds broken longitudinal furrows or transverse birch fissures at four subdivisions per cell. Secondary sprays supply the finer holes inside the crown.

G1e calls that same code for the three revised woody definitions. At the three reference seeds, independent comparison of all occupied bricks, translated bark indices and incision words matched the production pack. The new input is a set of **Maker blade sections** inside the shared twig fitter. Both woody treatments run through [forest visibility, shadow and lighting](../../../client/renderer/shaders/forest.glsl). The analytical control retains its simpler light. M compares the treatments at the workshop itself.

| Carved oak with variation | F2 Uniform, same relief and illumination |
| --- | --- |
| ![Oak relief](world/oak-bark.png) | ![Uniform bark](world/uniform.png) |

## B. Sculpted component library

| Actual source | Prepared result |
| --- | --- |
| [Lobed oak, reopened](maker/lobed-reopened.png) ![Notched midrib](maker/lobed-high.png) | ![Oak twig detail](world/oak-spray.png) |
| [Fine pine quill](maker/quill-high.png) ![Needle](maker/quill-reopened.png) | ![Pine sprays](world/pine-spray.png) |
| [Serrated leaf](maker/serrate-high.png) ![Birch leaf](maker/serrate-reopened.png) | ![Birch sprays](world/birch-spray.png) |

The [five native parts](../../../docs/Asset_Library.md#botanical-shelf) use existing Leaf ridge and Petal cup brushes, mirrored notch placement by paired erases, tapered sides and separate vein paint. [Cupped petal](maker/cupped-high.png) · [Rush blade](maker/rush-high.png). No new engine shape. The [section reader](../../../game/content/sculpted.cpp) intersects native oriented clipping planes at 33 axial stations through the base layer. The sampled span determines the transformed silhouette. The original finish, paint, ridge height and full cell volume are retained in the file. The runtime generates its own veins, bow and folds for the periodic spray, and a two-sided fold for small plants. This is a derived approximation. It cannot reproduce separate holes, asymmetric lobes or exact scaled mass.

| Bare forks and twig attachments | Alternative serrated profile on the same oak |
| --- | --- |
| ![Bare branching](world/framework.png) | ![Alternative leaf selection](world/alternative.png) |

## C. Matched specimens

| Production at the workshop | G1d analytical | G1e sculpted |
| --- | --- | --- |
| ![Production oak](world/oak-old.png) | ![Analytical oak](world/oak-g1d.png) | ![Sculpted oak](world/oak-new.png) |
| ![Production pine](world/pine-old.png) | ![Analytical pine](world/pine-g1d.png) | ![Sculpted pine](world/pine-new.png) |
| ![Production birch](world/birch-old.png) | ![Analytical birch](world/birch-g1d.png) | ![Sculpted birch](world/birch-new.png) |

U isolates the selected planting. The comparisons share the root, yaw, placement scale, camera and environment. The production and sculpted pair have the same mature geometry before secondary spray fitting. G1d's intrinsic height, crown rules, surface and lighting differ. Its bounded heights here were 7.49, 9.91 and 8.47 m. The production library remains deployed across Riverlands. [Pine bark](world/pine-bark.png) · [Birch markings](world/birch-bark.png) · [Oak seed 134](world/reseed.png) beside the default seed 133 above.

| Reference seed | Nominal height / crown X × Y, m | Sample height, m | Base diameter, m | Leader / roots / branches / twigs | Buds | Wood / crown cells |
| --- | --- | ---: | ---: | --- | ---: | ---: |
| Oak 133 | 10.06 / 8.13 × 6.50 | 8.86 | 1.65 | 13 / 22 / 50 / 720 | 720 | 56,834 / 133,035 |
| Pine 169 | 12.44 / 6.63 × 10.31 | 11.69 | 1.24 | 29 / 22 / 144 / 576 | 576 | 31,108 / 139,825 |
| Birch 206 | 12.81 / 5.50 × 8.94 | 12.81 | 0.76 | 13 / 22 / 50 / 720 | 720 | 20,649 / 82,375 |

[Measurement code](../../../tests/orchard.cpp) uses 1/16 m cells, top above the root plane and the foliage envelope before fine clipping. Diameter is the nominal flared leader start below grade. Crown cells measure support for sprays. They overstate solid leaf volume. The oak retains large sky gaps between boughs, the pine a continuous taper and the birch smaller separated tufts. The stand view partially hides the birch behind the oak. Use the individual views for silhouette review.

| Earlier potted daisy | G1d daisy | Revised daisy next to native wildflowers |
| --- | --- | --- |
| ![Potted](world/potted.png) | ![First daisy](world/daisyG1d.png) | ![Revised daisy](world/daisy.png) |

The revised daisy has 17 inclined petals and a raised central group. The [poppy](world/poppy.png) and [flowering weed](world/weed.png) reuse the petal at seven and five per head. [Grass](world/grass.png), [turned copy](world/copy.png) and [reeds](world/reed.png) share a thinner folded blade. [Hazel](world/hazel.png) reuses the oak block as three scaled, offset leaders under one root ID. It is a shrub study. Its small stems still resemble miniature oaks. Existing wildflowers remain more legible than some thin sheets seen edge-on.

## D. Geometry and preparation

[Measurements](orchard.txt) · [Analytical control](botany.txt) · [Structural ledger](../../../game/vegetation/orchard.inl). Single Release timings in milliseconds. The field and pack phases cover sampling and sparse block preparation. Relief includes disposal of the dense field, incision preparation and publication. There is no separate per-tree bounds hierarchy build in this path.

| Tree | Hierarchy B | Sparse and carved B | Of which relief B | Source ms | Field ms | Pack ms | Relief ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Oak | 122,000 | 5,177,680 | 2,457,840 | 2.94 | 39.95 | 6.22 | 128.87 |
| Pine | 107,760 | 2,971,964 | 991,452 | 2.44 | 37.50 | 5.94 | 87.18 |
| Birch | 122,000 | 1,917,244 | 383,196 | 2.78 | 27.55 | 6.01 | 44.74 |

Each bank prepares eight periodic 32³ variants with a reduced mask and 64 twig frames in total. Different seeds reuse the same bank. These are fitted, repeated patches clipped by the crown. Their microscopic twigs do not have unique physical parents on the major branches. The [source hierarchy](../../../docs/Modular_Shared_Botanical_Geometry.md#g1e-sculpted-preview) separately records the attachment for each terminal envelope.

| Bank | Fitted blades / pruned | Mean nominal length × width mm | Source records B | Prepared B | Fit ms |
| --- | ---: | --- | ---: | ---: | ---: |
| Oak | 375 / 9 | 85.1 × 51.4 | 45,656 | 526,336 | 29.14 |
| Pine | 1,037 / 51 | 96.4 × 8.4 | 114,504 | 526,336 | 40.46 |
| Birch | 370 / 14 | 68.2 × 42.0 | 45,136 | 526,336 | 22.14 |

- The five native files total 9,020 B. Reading and slicing took 1.28 ms. The self-contained GARDEN2 file is 18,336 B. Reopening regenerates geometry, including structural IDs scoped to that recipe and seed.
- Three tree blocks use 10,066,888 B plus 1,579,008 B across three shared banks. A count, five sampled profiles and six 40-byte woody records bring the packet to 11,646,800 B. The 481 small sections and 185 bounds nodes use another 37,100 B including the placement directory. G1d used 1,839,788 B for visibly simpler geometry.
- The initial draft took 489 ms. One, ten and twenty identical oaks used 5,704,720 / 5,705,080 / 5,705,480 B and took 1.41 / 1.24 / 1.17 ms to assemble from cache. Two different oaks needed 11,004,580 B and 187 ms with one new seed. Only the spray bank was shared. These are CPU composition measurements. The synchronous cold rebuild is noticeable. Input-to-display latency was not independently measured.
- The CPU keeps the current source records, prepared blocks and an upload vector with 20,714,336 B observed capacity. Each sequential dense field used 51,609,600 B scratch for cuts, distances and colours. This excludes worker temporaries and allocator overhead. The original shared library is 38,603,400 B and remains resident. [Upload log](recall-upload.txt) shows 11,683,900 B written in 1.05 ms on open and 4.05 ms on reload. Ordinary orbit reuses those words.

## E. Performance

Windows Release, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, Vulkan 1920 × 1080, 60 Hz application target. Each [orbit](../../../tests/ObjectFrames.ps1) uses eight 350 ms alternating A/D holds. Camera presets recenter between conditions. Input duration is matched, exact frame paths can vary. Timings are whole-pass GPU compute on changed frames with nearest-rank percentiles. **The packaged recall run** followed suite completion and is the primary stand comparison. [Full results](recall.csv) · [Studio actions](../../../tests/OrchardStudio.ps1)

| Treatment | Stand changed / all | Median GPU ms | p95 GPU ms | Porch median / p95 GPU ms |
| --- | --- | --- | --- | --- |
| Cleared | 167/168, 166/168 | [6.32](recall-frames/cleared.csv), [6.32](recall-frames/cleared2.csv) | 7.50, 6.52 | [10.52 / 17.33](recall-frames/cleared-porch.csv) |
| G1d | 168/169, 168/169 | [10.06](recall-frames/analytic.csv), [10.08](recall-frames/analytic2.csv) | 11.13, 11.04 | [14.75 / 16.06](recall-frames/analytic-porch.csv) |
| Production trees | 166/168, 168/170 | [9.06](recall-frames/production.csv), [9.83](recall-frames/production2.csv) | 10.86, 10.91 | [13.31 / 14.06](recall-frames/production-porch.csv) |
| G1e | 168/169, 168/169 | [9.86](recall-frames/sculpted.csv), [9.42](recall-frames/sculpted2.csv) | 10.87, 10.86 | [13.23 / 14.21](recall-frames/sculpted-porch.csv) |

The sculpted stand added **3.11–3.54 ms** over cleared. Its range overlapped the production control. All three planted modes exceeded the typical 5–8 ms target. Median stand frame intervals stayed around 17 ms. Long intervals occurred, including 66.17 ms on the production porch. The production control keeps the same small plants as G1e. G1d uses its own small plants and lighting. Neither timing difference isolates the leaf sampler alone.

Peak stand working set was 263.1 MB cleared, 265.0 MB analytical, 262.4 MB production and 284.2 MB sculpted. Private commit was 459.0, 460.8, 458.2 and 493.3 MB respectively. Vulkan tracked 160,494,912 B in each run. Studio reserves 18,000,000 B of additional crown space even when clear. This is allocation, with no driver residency measurement. Both sessions recorded zero simulation advances in 5,237 changed frames. Gameplay tick cost remains unmeasured.

The [earlier authoring run](summary.csv) included some concurrent verification work and showed a materially different timing distribution. Median stand GPU was 6.28–6.29 ms cleared, 7.95–7.96 ms analytical, 8.00–8.02 ms production and 8.01–8.25 ms sculpted. Individual views below isolate one planting in this session. High tails and differing run conditions preclude a general speedup claim.

| Solo view | Production median / p95 ms | G1d median / p95 ms | G1e median / p95 ms |
| --- | --- | --- | --- |
| Oak | [8.15 / 23.09](frames/oak-old.csv) | [7.56 / 10.34](frames/oak-g1d.csv) | [8.25 / 9.99](frames/oak-new.csv) |
| Pine | [7.72 / 9.49](frames/pine-old.csv) | [8.12 / 19.34](frames/pine-g1d.csv) | [7.76 / 9.72](frames/pine-new.csv) |
| Birch | [7.92 / 9.17](frames/birch-old.csv) | [7.87 / 14.38](frames/birch-g1d.csv) | [7.95 / 24.60](frames/birch-new.csv) |

[Oak spray](frames/spray.csv) measured 7.03 / 13.70 ms and [flower bed](frames/flowers.csv) 6.75 / 10.06 ms. The [original G1d results](../g1d/README.md) remain historical controls. The revised stand camera gives the pine more headroom and the layout now includes three extra objects.

## F. Pottery and ordinary objects

| Original blue urn | Precise jar | Hand-shaped jar |
| --- | --- | --- |
| ![Blue urn](world/urn.png) | ![Turned jar](world/porcelain.png) | ![Lowered rim and raised slip](world/pinched.png) |

The old urn was authored symmetrically. [Native probes](vessels.txt) found quarter-turn error below 0.001 cells but belly radii of 12.73–15.11 cells. Facets change prominence with radius. The new pair uses the same sixteen-sided turn with a longer flat run, a two-cell closed floor and matched bore stations. The precise jar's belly spans 15.56–16.76 cells. Selective finishing changes 616 surface cells. Its 5,888 rays matched at quarter turns to numerical precision. It is a symmetric faceted jar, with measurable departures from a circle.

The [first hand cut](maker/first-pinched-high.png) left a 0.074-cell partial wall at the termination. Lowering one quadrant of the upper course and placing a separate raised blue pattern on one shoulder gave deliberate asymmetry of 1.68 cells. Both final vessels retained at least 2.12 cells of wall on sampled rays through occupied sectors. Native occupied volumes are 2,880.4 and 2,866.8 mL of solid, excluding the cavity. [Precise reopen](maker/porcelain-reopened.png) · [Hand-shaped reopen](maker/pinched-reopened.png)

| Joined bench | Hand cultivator |
| --- | --- |
| ![Bench beside the existing table](world/bench.png) | ![Cultivator](world/cultivator.png) |

The [first bench](maker/first-bench-reopened.png) lost boards when the cut tool remained selected. Returning to brush mode before each course restored all three boards. [Final bench](maker/bench-high.png) · [Cultivator grip and iron tines](maker/cultivator-high.png). Both reuse the existing shaping and paint operations. The [register](../../../docs/Asset_Library.md#orchard-additions) gives dimensions and bindings. All nine new Maker files required only new strokes and appearance choices. The bounded component reader, forest preparation, comparison and packaging are game and Studio additions.

## G. Authoring tools

![Studio controls after opening the package](world/opened.png)

1. Open the [Maker shelf](../../../docs/Make_Voxel_Object.md) and inspect a saved part. The [desktop driver](../../../tests/OrchardMaker.ps1) uses standard window input for the brush, notches, shaping, paint, finish and save dialogs. To apply revised shelf copies use **K** in plants. **P** in plants cycles the shared woody profile through automatic, lobed, serrate and quill.
2. In the room, **P** loads this package and **G** loads G1d. **B** switches modes. In plants, **1–9** add the existing recipes. **Tab** selects. **+/−** reseeds, **R** turns and **Z/X** resize. **C** changes view, **U** isolates, **T** visits bark and a crown tip, **I** inspects a role and **J** removes foliage for inspection.
3. **F7/F8** save and reopen the current mode. The furniture file is Studio/porch.room. The plant file is Studio/garden.flora. Production comparison saves the sculpted recipe. Analytical mode saves GARDEN1. The [self-contained GARDEN2 recipe](../../../game/content/objects/orchard.plan) prevents later shelf edits from changing a saved planting. Saving does not change world inventory.
4. A per-garden tree outline choice keeps the comparison simple. There is no per-branch editor. Bare and isolated views are temporary. Selection IDs are local to a recipe version and seed. The CPU regenerates tree structure on a cold change. Large drafts can hit the byte limit before the placement limit.

## H. Existing sample

![Workshop seen from the existing pad](world/sample.png)

[Sixteen independent props](../../../game/content/objects/pottery.plan) occupy the same protected pad. The updated layout replaces a stool, retains the ladder chair and places the two jars and cultivator near the older urn. Ten plants are local previews. [Cleared](world/cleared-porch.png) · [G1d](world/analytic-porch.png) · [Production reference](world/production-porch.png) · [Sculpted](world/sculpted-porch.png) · [Reloaded](world/recalled.png)

![Daisy and poppy mixed with existing ground cover](world/flowers.png)

## I. Verification

- [Release 257/257](final-tests.txt), [engine-only 119/119](engine-tests.txt) and [focused Debug 19/19](debug-tests.txt) passed. The suites overlap. The bench revealed invalid positions at the outer edges of a fixed placement sweep. The [test](../../../tests/material_scene.cpp) now derives allowed span from oriented dimensions and requires rejection outside the pad. The game bounds were preserved.
- [Maker replay](proof.txt) and [revised pottery replay](potscheck.txt) reproduced all final saves. [Checksums](reproduction.txt) matched desktop outputs, sources and installed assets, including both Studio drafts. [Authoring](compare.txt) exercised selection, alternatives, seed changes, bare branches, save and reopen. [Recall](recall.txt) verified both installed layouts and repeat saves.
- [Orchard controls](orchard.txt) check parent order and alignment, transforms, all default bark tiles, occurrence offsets, bank sharing and deterministic regeneration. [Vessels and connectivity](vessels.txt), [joinery](joinery.txt), [selective finishing](shaping.txt), [organic forms](organic.txt) and [seven imports](formats.txt) passed. OBJ, FBX, BLEND, GLB, glTF, PLY and STL each returned 38,444 occupied cells with matching occupancy hashes.
- [Private definition 48](library.txt) required explicit binding. [Material transfers](material.txt), [historical saves](history.txt), [embedded](embedded.txt), [listen](listen.txt), [dedicated](dedicated.txt), [workshop restart](Workshop-gui.txt) and [watermill](RiverMills-gui.txt) passed. The new plants have no authoritative contact, wind, cutting, harvesting or growth. The new furniture and tool definitions do not add live stock or mechanics.

## J. Campaign assessment

The main regression is corrected in the matched mature crowns, root transitions, bark relief, foliage scale and light. Existing production and revised specimens now look close at ordinary distance. Fine twig repetition, angular silhouettes in close views, simple small-plant lighting, cold preparation time and extra memory are visible limits. The strongest result is reusing the original woody preparation while retaining procedural structure and substituting actual authored sections.

The collection is representative enough for **owner review**. Inspect the default and alternate oak sprays, thin grass against the ground and the two pot rims. Keep regional vegetation unchanged. Defer large-population caching and renderer selection until a campaign needs them. Revisit an art issue here if the owner identifies one. Campaign 01 remains open. The C3 inventory stays at 44 of 232 bounded ordinary paths with no full historical qualification.

## K. Repository and recovery

Local branch `c3/consolidation`, clean start at `7bea449`, implementation `bff51e6`, engine **0.1.10:0**. The accompanying documentation checkpoint records [project memory](../../../PROJECT_MEMORY/README.md), the register, authoring and geometry contracts, progress, roadmap and these results. No push, merge or promotion. [Frozen snapshot and supplement](snapshot.txt) verified. The [production pack hash](forest.txt) matched G1d.

Only the ignored `build-unified` package remains active, 117 files. Copied outputs were hash checked. The original scene, stove, revised jar and packaged headers were checked after installation. CMake cleaned generated build outputs. The remaining 1,545,474,235 B of this run's temporary tree went to the Recycle Bin. All prior entries remained. The bin is near its limit. Check capacity before any further recycling. The handoff retains selected images, changed-frame data, logs and sources.
