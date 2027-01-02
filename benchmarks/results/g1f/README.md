# G1f · Continuous branches and shared native foliage

1 January 2027 · A Simple Little World · **0.1.11:0** · [Open the sample](../../../docs/Asset_Library.md#attached-grove) · [Desktop replay](../../../tests/README.md#g1f-replay) · [Packet and save contract](../../../docs/Modular_Shared_Botanical_Geometry.md#g1f-continuous-preview)

**Decision for review.** Use attached components for Studio inspection. Keep the regional forest. The revised packet is 43% smaller than G1e for this planting. Drawing the attached stand takes about 7 ms more GPU time. The matched bare views below show the reason to keep the experimental representation.

## A. Fine-branch diagnosis

| G1e field | G1f continuous wood |
| --- | --- |
| ![Old outer fork](world/sampled-tip-bare.png) | ![Revised outer fork](world/fine-tip-bare.png) |
| ![Old upper oak](world/sampled-upper.png) | ![Revised upper oak](world/fine-upper.png) |

The [probe](../../../tests/limb_sections.cpp) packs real tapered limb distances through the production field's gradient, curvature adjustment and quantized cut before carving or rendering. Four directions (horizontal, vertical, diagonal and inclined), four subcell offsets and six diameters give 96 sections. Each is nine cells long and ends at 58% of its initial diameter. An independent disk test samples 81 interior planes per section. The square window extends to ±2.67 local radii, so excess outside it is unmeasured. Percentages are means over 16 trials relative to sampled disk area. [All sections](limb_sections.txt)

| Base diameter / pitch | Disk missed | Excess | Missing axis samples / 81 |
| ---: | ---: | ---: | ---: |
| 4 | 0.74% | 2.58% | 0 |
| 2 | 3.49% | 9.62% | 0 |
| 1 | 10.22% | 49.19% | 0 |
| 0.5 | 22.41% | 225.47% | 0 |
| 0.25 | 45.90% | 373.68% | 33.81 |
| 0.125 | 62.39% | 359.44% | 50.13 |

A single plane cannot keep both sides of a thin cross-section. At half pitch much of the error is excess silhouette even when the axis survives. The real 35 mm tips start near that range at 62.5 mm pitch. The gaps at smaller ratios establish a further failure mode. These are controlled isolated sections, not a count of detached fragments on the oak. The same physical diameter at fourfold local resolution moves from the 0.5 to the 2 row. No global subdivision was needed.

The other defect came from source proportions. The upper oak started an arm at radius 4.56 on a leader ending at 1.04. G1f keeps the end points, limits a lateral start to 88% of leader width or the width at a parent branch socket, and narrows the tips. The exposed upper crown now tapers. Thin features still alias under single-ray sampling. Fragmentation already appears in CPU occupancy, so changing shading alone cannot solve it.

## B. Reference branch

| Bare | Attached | Secondary fork hidden |
| --- | --- | --- |
| ![Bare reference](world/bare.png) | ![Attached](world/branch.png) | ![Subtree removed](world/hidden.png) |
| ![From above](world/above.png) | ![From below](world/below.png) | ![Ordinary distance](world/distance.png) |

The [reference recipe](../../../game/content/branch.cpp) uses five main sections, nine lateral axes and nine tilted occurrences of three shared arrangements. An oak shoot has two tapered lengths, 15 stalks and 15 blade occurrences. Each leaf begins at a real stalk tip. Q excludes axis 4 and all descendants from the prepared index. J removes blades while retaining the fine structure. Neither edits the source.

G1d's eight supporting planes give one continuous convex taper in its component frame. The inscribed circle remains covered. The theoretical maximum radial excess is 8.24% and area excess 5.48% for a regular circumscribed octagon. The coarse lattice disk probe estimates 9.07% extra samples. Inclined junctions use a short extension limited by radius and length. This adjusts taper slightly near a socket. [Packed checks](../../../tests/branch.cpp) inspect axis alignment, parent order, frame orientation and support bounds at nine positions and sixteen directions. These checks do not certify watertight unions.

## C. Direct component reuse

| Maker source | Folded section control | Native occurrence |
| --- | --- | --- |
| ![Maker](maker/lobed-high.png) | ![Sampled blade](world/sampled.png) | ![Lobed](world/lobed.png) |
| ![Uniform colour](world/uniform.png) | ![Serrate](world/serrate.png) | ![Quill](world/quill.png) |
| ![Initial brush](maker/lobed-outline.png) | ![Petal](world/cupped.png) | ![Rush](world/rush.png) |

The five [MVX sources](../../../docs/Asset_Library.md#botanical-shelf) occupy 9,020 bytes in total. The lobed asset has 356 occupied cells including **58 above the base layer**. E demonstrates the loss of the raised centre in a 33-station width reconstruction. This is the small-plant sheet algorithm applied at matching scale. Compare the [actual earlier fitted oak spray](../g1e/world/oak-spray.png) against the [attached version](world/oak-spray.png).

[Native tests](branch_tests.txt) compare every display word, cell, palette entry used by a cell, paint field and raised count with the decoded sources. The ordinary volume shader clips oriented cells. X becomes length, Z spans the blade, Y sets thickness. The base attachment is halfway up the first layer on its centreline. The isolated part is 128 mm long before specimen scale. The lobed display uses 2.4 mm layers and the quill 0.85 mm layers before shoot and placement scaling. The five shapes preserve native relief under these anisotropic transforms. Occurrence tint and local orientation vary. Component mode shows the palette without a species tint.

Flat facets remain the default. Uniform and patterned views use the same cells. Native finish metadata follows the existing renderer. The supplied leaves are flat-finished, so a botanical sanding comparison remains unmeasured. The shelf still requires a centred contiguous base section and two layers at most. The current five definitions fit. Arbitrary split blades need a separate admission policy.

## D. Procedural trees

| Species | Regional definition | G1d | G1e | G1f |
| --- | --- | --- | --- | --- |
| oak | ![Production](world/oak-production.png) | ![Analytical](world/oak-d.png) | ![Field](world/oak-e.png) | ![Attached](world/oak-f.png) |
| pine | ![Production](world/pine-production.png) | ![Analytical](world/pine-d.png) | ![Field](world/pine-e.png) | ![Attached](world/pine-f.png) |
| birch | ![Production](world/birch-production.png) | ![Analytical](world/birch-d.png) | ![Field](world/birch-e.png) | ![Attached](world/birch-f.png) |

| Species | Bare field | Bare hybrid | Original carved bark in G1e | G1f bark | Attached crown |
| --- | --- | --- | --- | --- | --- |
| oak | ![Earlier](world/oak-e-bare.png) | ![Now](world/oak-bare.png) | ![Earlier bark](../g1e/world/oak-bark.png) | ![Bark](world/oak-trunk.png) | ![Crown](world/oak-spray.png) |
| pine | ![Earlier](world/pine-e-bare.png) | ![Now](world/pine-bare.png) | ![Earlier bark](../g1e/world/pine-bark.png) | ![Bark](world/pine-trunk.png) | ![Crown](world/pine-spray.png) |
| birch | ![Earlier](world/birch-e-bare.png) | ![Now](world/birch-bare.png) | ![Earlier bark](../g1e/world/birch-bark.png) | ![Bark](world/birch-trunk.png) | ![Crown](world/birch-spray.png) |

The original generator supplies paths, parent choices, bud positions and guidance ellipsoids. Root collars retain the previous height-based assignment. The carved field contains roots, leaders and substantial forks. Remaining axes are excluded before carving. The [earlier equivalence checks](orchard_tests.txt) compare default G1e bark against production. G1f deliberately changes some upper geometry. Its trunk treatment uses the same incision and lighting path. The coarse field casts shadows. Fine components receive related ambient, sun and transmission terms and depth testing, without their own forest shadow pass.

Oak retains broad spreading lobes, birch a pale trunk and orange ascending groups, pine a central leader and tiered quills. First inspection showed sparse pine and birch crowns. Increasing spread and adjusting shoot populations and tints improved coverage. Pine still exposes more inner wood than production. The oak's fine structure reads clearly without foliage, though the repeated straight stalks and angular changes at joints remain noticeable.

## E. Preparation and sharing

[Per-stage measurements](branch_tests.txt) · [G1e control](orchard_tests.txt) · [Mapped uploads](upload.txt). Times are individual Release observations in ms. The headless branch rows count the component packet. Studio also sends a 664-byte empty field header and outline table.

| Case | Packed bytes | Source part bytes | Cold wood + fine ms | Warm copy and compose ms |
| --- | ---: | ---: | ---: | ---: |
| Branch | 321,612 | 11,424 | 0.38 | 0.18 |
| Ten copies | 321,900 | 11,424 | 0.26 | 0.27 |
| Two branch seeds | 323,348 | 13,632 | 0.24 | 0.13 |
| Oak | 3,453,984 | 501,408 | 128.99 | 1.05 |
| Ten oaks, same seed | 3,454,632 | 501,408 | 131.34 | 1.17 |
| Two oak seeds | 6,688,832 | 993,600 | 264.97 | 2.19 |
| Workshop | 6,654,804 | 1,905,024 | 309.07 | 3.17 |

- A branch copy adds 32 bytes. A repeated oak adds 72 including its field placement. Two oak seeds share the five native images (312,208 bytes including descriptors) and three prepared shoots (7,608 bytes). Unique oak fields still cost 2,742,804 and 2,844,208 bytes. Different seeds retain their own branch and occurrence bounds.
- The sample has 624 placement bytes, 36,648 bytes across nine shoot definitions, 4,809,592 bytes in the field stream and 1,845,212 bytes in the fine stream. Source parts above include hidden parent axes. The three woody socket ledgers add 386,936 bytes. Vector spare capacity, cached originals, packet copies, maps and allocator overhead are extra. These sizes are payload counts.
- Loading the five parts took 2.03 ms. Field scratch remains 51,609,600 bytes per sequential field plus temporary indexing and carving storage. Oak carving alone took 110.75 ms. A new seed can still pause editing. The old orchard took 512.30 ms in this run before the small plant stream. G1f uses less field geometry, with a different amount of visible foliage. A material override needs no new geometry. Placement reuses blocks but still copies and uploads the streams.
- G1e uploaded 11,683,900 bytes in 1.04 ms, G1d 1,839,788 in 0.17 ms and G1f 6,654,804 in 0.60 ms. These are mapped writes, excluding device completion.

## F. Rendering cost

| [Clear](world/cleared.png) | [Production](world/production.png) | [G1d](world/analytic.png) | [G1e](world/sculpted.png) | [G1f](world/hybrid.png) |
| --- | --- | --- | --- | --- |
| ![Clear](world/cleared.png) | ![Production](world/production.png) | ![G1d](world/analytic.png) | ![G1e](world/sculpted.png) | ![G1f](world/hybrid.png) |

[1080p RTX 4070 Ti SUPER](upload.txt), FIFO, timed A/D orbit, same initial stand camera and furniture, starting from P. [Raw frames for the first hybrid orbit](frames/hybrid.csv) and [nearest-rank summary](summary.csv) cover 3,015 changed frames out of 3,039, positive compute time and scene_reused zero. There were zero simulation advances. Runs use equal-duration inputs. Frame counts, exact poses, lighting, small plants and foliage coverage differ. Clearing resets the camera, so the final replay explicitly returns to the stand.

| Treatment | Median compute ms, two runs | p95 ms | Median interval ms |
| --- | ---: | ---: | ---: |
| Clear | 6.48 / 6.45 | 9.94 / 6.65 | 17.01 / 17.04 |
| Production | 10.38 / 10.40 | 11.40 / 11.38 | 16.93 / 16.91 |
| G1d | 10.81 / 10.77 | 11.69 / 11.46 | 16.98 / 17.02 |
| G1e | 10.50 / 10.35 | 19.66 / 11.40 | 16.99 / 17.00 |
| G1f | 17.47 / 17.38 | 19.20 / 18.84 | 19.18 / 19.19 |

Additional median compute times were 11.18 ms bare, 11.77 ms foliated, 5.14 ms isolated leaf, 13.53 ms for [ten copies](world/ten.png) and 13.52 ms after changing one seed. The [outer oak close-up](world/oak-spray.png) cost **34.52 ms** with a 56.41 ms p95. The [single oak](world/oneOak.png) cost 10.78 ms, [two copies](world/twoOaks.png) 11.67 ms, [two seeds](world/twoSeeds.png) 11.79 ms. Close placements overlap heavily. These camera-dependent controls cannot predict forest scaling.

Tracked Vulkan allocation stayed at 161,950,656 bytes, including fixed Studio reservations. Driver residency was not measured. Median working set changed from 278.5 to 565.8 MB between hybrid runs, then 340.8 MB cleared. The large transient persisted beyond the scene change. Process memory cannot be attributed to individual components from this run. The 5–8 ms target is missed in every planted stand mode. Sharing cuts preparation and retained payload but detailed traversal remains costly.

## G. Plants and workshop objects

| Earlier daisy and natural bed | Native petals | Poppy | Weed |
| --- | --- | --- | --- |
| ![Earlier](world/daisy-old.png) | ![Daisy](world/daisy.png) | ![Poppy](world/poppy.png) | ![Weed](world/weed.png) |
| ![Grass](world/grass.png) | ![Reed](world/reed.png) | ![Hazel](world/hazel.png) | [Original bed](../g1e/world/flowers.png) |

The small plants reuse G1e stems, inclined heads and raised centres. Petals, rush blades and serrated leaves now use native solids. Hazel uses three scaled leaders. The original wild ground vegetation remains visible. These are preview placements with fixed offsets. Ground fitting and flexibility remain limited.

| Maker | Reopened | In the workshop |
| --- | --- | --- |
| ![Shelf](maker/shelf-final.png) | ![Shelf](maker/shelf-reopened.png) | ![Shelf](world/shelf-front.png) |
| ![Bottle](maker/bottle-profile.png) | ![Bottle](maker/bottle-high.png) | ![Bottle](world/bottle.png) |
| ![Hammer](maker/tack-final.png) | ![Hammer](maker/tack-reopened.png) | ![Hammer](world/tack.png) |

All three objects use existing brushes, materials, turning and shaping. They required asset definitions and bindings. Catalogue admission rose from 48 to 64 within the existing manifest and chunk limits. There are now 50 definitions. No new engine shape, candle behaviour, tool action or stock. The optional rendering and socket work lives with game content and Studio.

## H. Tools

![Attachment inspector](world/panel.png)

[Controls](../../../docs/Asset_Library.md#attached-grove) · [Maker actions](../../../tests/OrchardMaker.ps1) · [Studio actions](../../../tests/BranchStudio.ps1). Open S, use Y and P to inspect the complete parts, E for a sampled sheet and L to generate a branch. I shows a stalk socket, Q hides a fork and J toggles foliage. Change seed with + or − and size with Z or X. [Alternate seed and serrated blade](world/alternate.png). F returns to attached trees. M enters the old comparisons. F7 and F8 save and reopen the active draft. K reloads all shelf sources. A component picker for arbitrary files, socket dragging, per-branch overrides and asynchronous cold preparation remain missing.

## I. Riverlands sample

![Existing workshop](world/workshop.png)

Studio.cmd → Page Down → V → S. This replaces unsaved drafts. [Panel](world/tools.png) · [Plantings](../../../game/content/objects/attached.plan) · [Furniture](../../../game/content/objects/canopy.plan). The same pad holds 16 props and ten plantings. The shelf, bottle and hammer replace a bench and two stones in this variant. P restores the prior sample in furniture mode. No new environment.

## J. Verification

- [259/259 Release](release.txt), [119/119 engine-only](engine.txt), [21/21 focused Debug](debug.txt). Suites overlap. These include historical saves, harvesting, native geometry, selective finish, material transfers, workshop, hydraulics and both geometry paths.
- [Maker save, reopen and byte comparison](maker.txt), [Studio creation](desktop.txt), [packaged recall](recall.txt), [profile replay](final-profile.txt), [G1d](botanical_tests.txt), [G1e](orchard_tests.txt), [G1f](branch_tests.txt). The initial 16-sided bottle rejected a bore below the profile minimum. The accepted eight-sided form keeps its open neck.
- [Seven imports](formats.txt) each yielded 38,444 occupied cells with equal occupancy hashes. [Private definition 51](library.txt) required explicit binding. [Embedded](Embedded.txt), [listen](Listen.txt), [dedicated](Dedicated.txt), [workshop restart](workshop.txt), [watermill](watermill.txt) passed.

## K. Assessment

Ready for Campaign 01 owner review. Continuous sections address the visible coarse fragmentation. The raised native blade and subtree inspection demonstrate structural reuse. Pine density, angular junctions, subpixel flicker, missing fine shadows and synchronous editing remain limits. Keep this as a close inspection path. Defer regional caching, distance treatment and physical simulation. C3 remains at 44/232 bounded ordinary routes and zero full qualifications. Owner approval is required before Campaign 02, Player, Camera and Traversal.

## L. Repository and preservation

Local branch `c3/consolidation` began clean at `c73de8b`. Implementation `9651385`, followed by the documentation and evidence checkpoint containing this report. [Project memory](../../../PROJECT_MEMORY/README.md) records the handoff. No push, merge or promotion. [Snapshot and supplement](snapshot.txt) verified. [Regional pack](forest.txt) byte-identical. Active build-unified contains 122 hash-verified files. The D drive Recycle Bin contained 52,086,342,997 bytes against a 49,740 MiB setting. No entries were recycled. Ninja cleaned the Release, Debug and engine targets. Automatic approval review blocked recursive removal of build-f by policy. The inactive ignored directory retains 1,235,561,537 bytes of generated captures, copied fixtures, logs and build metadata. The documentation checks covered 304 Markdown files and 17,707 local links.
