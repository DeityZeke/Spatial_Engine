# Carving the oak at 7.8125 mm

This report preserves the initial measurements. See the follow-up [population test](Sculpt_Population.md), [on-demand device storage](Oak_Allocation.md) and [persistent stock](Oak_Stock.md) for the current Tree client.


28 December 2026 · after `1a1892f` · [Microvoxel](../../games/microvoxel/README.md) · [Traditional 3D](../../games/traditional_3d/README.md) · [Controls and saves](../../games/clearing/README.md#sculpted-objects) · [Original trunk](Sculpting_G2.md)

The easiest comparison is **4 X**. Both pictures use the same camera, pitch and brush radius. The original brush removed whole cells. The new one shapes the walls of the cut and exposes bands of heartwood.

| Original trunk | Oak |
|---|---|
| ![Steps along a cut in G2](sculpt-g3/cutOld.jpg) | ![Rounded scoop and growth rings](sculpt-g3/scoop.jpg) |

## Follow the shape

The [oak generator](../../examples/sculpt_oak.hpp) keeps the G2 limb layout and palette. Bark furrows turn around a raised lip. Branches meet the trunk with rounded shoulders. A bevel rolls over onto the sawn face. The wood grain follows the nearest limb through the interior, so a new cut reveals the same bands from another direction.

| Whole tree | Root collar |
|---|---|
| ![Forked oak with a deep knot](sculpt-g3/full.jpg) | ![Splayed roots](sculpt-g3/roots.jpg) |
| **4** Rolled lip around the hollow | **7** Bevel and growth bands |
| ![Knot](sculpt-g3/knot.jpg) | ![Top and branch cuts](sculpt-g3/crown.jpg) |
| **6** Bark and rounded branch | **C** twice shows the facet normals |
| ![Branch shoulder](sculpt-g3/bark.jpg) | ![Geometric normals](sculpt-g3/normal.jpg) |

**4 V** sweeps a rounded channel beneath the hollow. The two images below show the same cove with sunlight and with facet normals. **Z T V** restores the oak and repeats with a larger radius. **8** shows the grove. **9** selects its right-hand neighbour. **4** returns to the first tree.

| Default cove | Surface orientation |
|---|---|
| ![Vertical channel](sculpt-g3/cove.jpg) | ![Cove normals](sculpt-g3/trough.jpg) |
| ![Wide cut exposing the end of a channel](sculpt-g3/big.jpg) | ![Nine copies with one carved trunk](sculpt-g3/grove.jpg) |

## Geometry and edits

The authoring curves produce **1,319,218 occupied voxels**. Of the 153,256 [shaped cells](sculpt-g3/shape.jpg), 122,856 have a single slope and 30,400 use three intersecting planes. The generator estimates a slope from eight shared corners and uses the centre sample to detect convex shoulders. A hollow turns across neighbouring cells. Each individual retained piece remains convex. This is a faceted approximation. Neighbours can meet with small ledges and pigment bands still step at voxel boundaries.

[Carving](../../game/gameplay/yard.cpp) uses a sphere or a vertical capsule. It removes fully covered cells and clips edge cells with a supporting tangent. Existing facets and earlier cuts still constrain the wood. Each cell allows up to 12 extra planes. A rejected edit leaves the previous save and live pages intact. The HUD integrates removed cell fractions. The yard has no loose stock, mass transfer or survey collision changes.

The [picker](../../game/gameplay/yard.cpp), [direct ray traversal](../../client/renderer/shaders/inspection.comp) and [derived surface](../../game/presentation/meshing.cpp) consume the same planes. Only the placement owns the removal mask and extra planes. The mesh rebuilds changed blocks and affected neighbours. The direct path republishes that placement's full edit overlay. The HUD recomputes its cumulative volume. Both can grow with the number of edits. Each partially carved block uses a private 16³ word block plus its planes. The saved record keeps the masks and local plane recipes. Native MVX files and the G2 generator are unchanged.

## Checks

- [Headless tests](../../tests/sculpt_oak.cpp) decode every populated block of the stove, arch, G2 trunk and oak against the source. They compare every indexed position, normal and colour of the edited oak with a fresh extraction, exercise two placements and reject corrupt, truncated or misaddressed saves.
- A spherical cavity of radius five cells removed 529.165 cell volumes against 523.599 analytically, **1.06% over**. Tangents cut slightly beyond the sphere. Integrated removed volume and the change in oriented triangle volume agreed within 0.0000001 m³ for a scoop, an overlapping cove and restoration. These compare the two representations of the same approximation.
- Both Windows Vulkan clients ran at 1920 × 1080 on an RTX 4070 Ti SUPER. After carving the first tree, cutting another and returning, the first image matched exactly. Both cuts survived restart pixel for pixel in direct view. Restoring each placement reproduced the original view. At **4 X**, switching to the mesh changed 1,151 pixels out of 2,073,600, including 234 with any channel differing by more than 8 levels. The two paths have slightly different edge and shadow samples.
- The [G2 controls](Sculpting_G2.md) remain available via `--sculpt-tree-g2` and `--sculpt`. The cabin scenery uses separate models.

## Storage and cost

[Three runs per model](2026-12-28-sculpt-oak.csv) · [CPU driver](../sculpt_oak.cpp) · Windows Release. Build `sculpt_oak_bench`, run `build\sculpt_oak_bench.exe .` from the project root. Each pair encodes identical geometry. Values are payload bytes, including the relevant tables or indices. Timings below are medians. Fixed trial order, no GPU frame timing or peak process memory measurement.

| Asset | Direct baseline | Direct compact | Mesh baseline | Mesh compact |
|---|---:|---:|---:|---:|
| Stove | 4,094,360 | 1,467,396 | 2,693,504 | 2,118,960 |
| Arch | 7,824,048 | 2,706,416 | 8,079,792 | 5,459,088 |
| G2 trunk | 13,296,200 | 5,243,660 | 79,227,724 | 47,719,084 |
| Oak | 14,888,568 | 7,048,728 | 102,305,704 | 62,356,408 |

The oak uses the compact paths by default. Ordinary palette entries take four bits, uniform blocks can use a single directory entry and escape masks preserve the full exceptional words. A dense fallback bounds overhead. Mesh vertices keep their float positions where needed and can share normal and colour records. The other three assets remain controls. The oak's 14.89 MB CPU source and 96 MiB GPU yard reserve still exist. Smaller payloads alone do not release that reserve.

Generating the oak took **467 ms**. Compact direct packing took **7.36 ms** versus **5.85 ms** for plain packing. Extracting the 1,252,384 triangles took **945 ms** with another **103 ms** to write the compact stream. This explains the pause on switching paths. The original G2 extraction took 595 ms for 922,061 triangles.

| Fresh 12-cell brush at x = 0.005 m, y = 0.63 m from +Z | Brush alone | Edited blocks | Direct overlay | Save | Removed |
|---|---:|---:|---:|---:|---:|
| Scoop | 4.41 ms | 7 | 166,404 B | 33,480 B | 1,953 cm³ |
| Cove | 7.13 ms | 14 | 289,840 B | 60,600 B | 4,921 cm³ |

Brush timings exclude picking, cumulative integration, mesh patches, disk and publication. These measurements describe the isolated specimen. A persistent forest would also need measurements of residency, independent edit histories, allocation pressure and frame time.
