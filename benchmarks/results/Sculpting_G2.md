# G2 · Editable masonry and timber

28 December 2026 · [G1 controls](Sculpting.md) · [Arch](../../examples/sculpt_arch.hpp) · [Tree](../../examples/sculpt_tree.hpp) · [Tests](../../tests/sculpt_arch.cpp) · [CPU driver](../sculpt_arch.cpp) · [Current CSV](2026-12-28-sculpt-fit.csv) · [First comparison](2026-12-28-sculpt-arch.csv)

## From steps to sloping cells

The tree keeps its **7.8125 mm** pitch, palette and limb layout. The first version gave exposed corners a 45° wedge. In G2 the roots flare into the trunk, the branch shoulders roll into the bark and the rim of the knot curves into a hollow. The geometry carries these details in both direct traversal and the derived mesh.

| First pass | Fitted cells |
|---|---|
| ![Wedges beneath the knot](sculpt-g2/trunk-pier.jpg) | ![Curved knot rim and branch](sculpt-g2/tree-knot.jpg) |
| ![Stepped roots](sculpt-g2/trunk-key.jpg) | ![Root flares with curved transitions](sculpt-g2/tree-roots.jpg) |

| [Microvoxel arch](../../games/microvoxel/README.md) · [Traditional 3D arch](../../games/traditional_3d/README.md) | [Microvoxel tree](../../games/microvoxel/README.md) · [Traditional 3D tree](../../games/traditional_3d/README.md) |
|---|---|
| ![Stone arch at an angle](sculpt-g2/arch-full.jpg) | ![Tree at an angle](sculpt-g2/tree-full.jpg) |
| [Front](sculpt-g2/arch-front.jpg) · [Rear](sculpt-g2/arch-rear.jpg) | [Front](sculpt-g2/tree-front.jpg) · [Rear](sculpt-g2/tree-rear.jpg) |
| ![Recessed diamond and proud mouldings](sculpt-g2/arch-key.jpg) | ![Bark relief at the short branch](sculpt-g2/tree-bark.jpg) |
| [Uncut pier](sculpt-g2/arch-pier.jpg) · [Chunk and wedge overlay](sculpt-g2/arch-shapes.jpg) | [Crown](sculpt-g2/tree-crown.jpg) · [Shaped cells](sculpt-g2/tree-shapes.jpg) · [Geometric normals](sculpt-g2/tree-normals.jpg) |
| ![Gouge in the pier](sculpt-g2/arch-cut.jpg) | ![Cut below the knot, exposing pale wood](sculpt-g2/tree-cut.jpg) |

## Try it

Run **Sculpt.cmd** for the arch or use `Play.cmd microvoxel sculpt-tree-g2` or `Play.cmd traditional_3d sculpt-tree-g2` from the root for this trunk. **Tree.cmd** now opens the [new oak](Sculpting_G3.md). Use **1–5** for overview, front, keystone or roots, pier or knot, and rear. Tree adds **6** for the branch shoulder and **7** for the sawn crown. **4 X** cuts. Aim within 4 m. **T** cycles 12, 20 and 5 cells of brush radius. **B** switches between merged surfaces and direct traversal. **C** cycles diagnostics. Move with **WASD**, change height with **Q/E**, drag to look and use **J/K** to move the sun. **H** hides the HUD.

Exit and relaunch to inspect a saved cut. **Z** nearby restores the whole specimen. Each has its own saved mask under `%LOCALAPPDATA%\SpatialEngine\Saves` or the `SPATIAL_SAVE_DIR` override. Subdirectories are `Sculpt` or `SculptTree2`, then `GridYard` or `MeshYard`, then `4.yard`. Earlier tree masks refer to different cells. Leave the old `SculptTree` directory intact.

## What owns the shape

The [inspection builder](../../game/presentation/inspection.cpp) publishes 16³ cell blocks with palette indices and shape bounds. A cell and its optional removal bit define what can be picked, cut and displayed. The [yard](../../game/gameplay/yard.cpp) derives surfaces or traverses those cells directly. The generator inputs live in the examples. Only damage is saved, keyed to the source fingerprint.

* The arch starts with a temporary 272 × 294 elevation. Symmetric depth spans form five courses on each pier, chipped stone, eleven radial stones and raised trim. Exposed corners get oriented wedges. The underside and recesses are real boundaries.
* The tree shares [G1 limb controls](../../examples/sculpt.hpp). A block list bounds the candidate tapers, allowing for blending and bark relief. Blend the two nearest limbs, bevel sawn edges, round the junction of bark and cavity, then carve shallow twisting grooves. This temporary field is discarded after authoring.
* Fit a local clipping plane to eight lattice samples, using opposing face averages for slope and the cell mean for offset. Neighbours evaluate the same corner positions. Their independently fitted planes can leave tiny steps on a shared face. Clip against the adjacent solid to expose just the difference. Complement the fitted slopes with native five-plane rounded shoulders, oriented along the two main axes at selected ridges and lips. Most interior cells remain full.
* Fitted planes are an **in-memory inspection extension**. The high cell bit selects a local count-and-plane record, 19 bits select its index and 12 retain the material. One unused descriptor carries the table base and count in this single-asset image. [Direct rays](../../client/renderer/shaders/inspection.comp), CPU picking and [surface extraction](../../game/presentation/meshing.cpp) consume the same half spaces. No MVX file codes change. The yard keeps 32-bit cells for this image and still packs native assets to 16 bits.

| Solid | Cells | Shaped | Blocks | Volume m³ | Merged triangles |
|---|---:|---:|---:|---:|---:|
| Arch | 2,029,796 | 39,504 wedges | 952 | 0.958464 | 115,668 |
| Tree, first pass | 1,180,582 | 43,971 wedges | 582 | 0.552462 | 177,472 |
| Tree, current | 1,334,258 | 150,271 fitted + 114 rounded | 626 | 0.599912 | 922,061 |

[First tree](sculpt-g2/trunk-full.jpg) · [Front](sculpt-g2/trunk-front.jpg) · [Rear](sculpt-g2/trunk-rear.jpg) · [Wedges](sculpt-g2/trunk-shapes.jpg) · [Cut](sculpt-g2/trunk-cut.jpg). [G1](2026-12-28-sculpt.csv) reconstructed a separate continuous field by tetrahedra. The tree's solid volume changed with the blends, bark, bevels and filled fraction of boundary cells. Each timing below holds its own authored source fixed.

## Measured costs

Windows x64, Ryzen 7 7800X3D, Clang 23.1.8 Release. Seven passes alternate subject and comparison order. Each pass builds one pristine model per subject and repeats its build columns for three cut radii in rotating order. Values are medians.

| Solid | Author ms | Pack ms | Source B | Uploaded image B | Unmerged triangles / B / ms | Merged triangles / B / ms |
|---|---:|---:|---:|---:|---:|---:|
| Arch | 20.99 | 8.48 | 15,622,832 | 7,824,048 | 355,100 / 15,867,056 / 96.53 | 115,668 / 8,079,792 / 75.98 |
| Tree, first pass | 100.86 | 5.42 | 9,568,728 | 4,800,984 | 241,414 / 12,478,312 / 92.07 | 177,472 / 10,597,264 / 87.33 |
| Tree, current | 466.24 | 6.90 | 13,296,200 | 13,296,200 | 941,437 / 79,770,252 / 700.02 | 922,061 / 79,227,724 / 694.29 |

Merging matching coplanar full faces saves 67% of the arch triangles and only 2% on the new tree. Tree starts in direct traversal, which skips mesh construction. **B** builds the optional mesh and can briefly pause the viewer. The yard still reserves 96 MiB of buffer space for switching and edits on the fitted tree, 16 MiB on native assets. A compact representation for repeated instances needs separate measurement.

Each trial starts intact. A ray from (0.76, 0.63, 1) m for stone or (0.005, 0.63, 1) m for wood points along −Z. The spherical brush removes whole occupied cells by centre distance to the hit. These fixed benchmark rays differ from the oblique player presets.

| Solid | Radius cells | Removed cells | Mask blocks / replaced blocks | Saved B | Staged B | Pick + cut µs | Encode + decode µs | Local ms | Full ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Arch | 5 | 264 | 4 / 4 | 2,084 | 76,792 | 6.0 | 12.6 | 0.81 | 75.87 |
| Arch | 12 | 3,539 | 4 / 8 | 2,084 | 97,552 | 38.2 | 14.8 | 0.92 | 77.36 |
| Arch | 20 | 16,488 | 18 / 20 | 9,308 | 164,920 | 154.0 | 57.7 | 1.61 | 76.00 |
| Tree | 5 | 339 | 6 / 7 | 3,116 | 884,792 | 12.4 | 23.4 | 8.09 | 690.11 |
| Tree | 12 | 4,274 | 7 / 7 | 3,632 | 630,620 | 45.7 | 28.5 | 5.64 | 697.97 |
| Tree | 20 | 17,608 | 22 / 23 | 11,372 | 1,497,108 | 180.3 | 81.8 | 13.38 | 679.73 |

Local time covers page metadata, staging the overlay, replacing touched blocks and affected face neighbours and producing draw ranges. Full time expands masks and regenerates the entire merged surface. CSV `live_B` includes common mesh, patches and overlay. `fresh_mesh_B` counts only the rebuilt mesh. Payloads exclude allocator overhead and scratch. The CPU timings exclude file I/O, GPU transfer and frame time.

## Checks and limits

The test compares every referenced vertex word with a full rebuild before cuts, after two separated cuts and after restore. It checks prior patch locations, ray depths within a single tilted cell, clear spans, relief, damage round trips and corrupt mask rejection. Oriented triangle volume must match independently integrated cell volumes within 10⁻⁷ m³. For the current tree the largest observed difference was 1.56 × 10⁻⁸ m³. Candidate lists are checked against all limbs at 85,176 sampled centres, including palette and fitted planes.

Both clients ran both specimens on Vulkan at 1920 × 1080 with isolated saves. On the new tree, preset 4 produced identical direct-view images before and after restore, and after a cut and relaunch. Comparing that cut in the two modes exposed a directory address above 2²⁴ words that lost a bit in float conversion. The pose now transports raw address bits. After the fix, 243 of 2,073,600 pixels differed by more than eight levels on any RGB channel between the two modes in either client. Mean absolute difference was 0.00323 on a 0–255 channel scale.

```powershell
cmake --build build --config Release --target microvoxel traditional_3d sculpt_tests sculpt_arch_tests sculpt_arch_bench
ctest --test-dir build -C Release -R "^sculpt(_arch)?$" --output-on-failure
.\build\sculpt_arch_bench.exe | Set-Content -Encoding ascii build\g2-run.csv
```

The inspection yard demonstrates one solid at a time. These specimens have no terrain placement, fracture, inventory, thermal response or automatic support checks. Edits expose existing interior cells, with stepped fresh cuts and occasional small seams at grazing angles. Prior damage still costs mask expansion work. A trial with many instances and long edit histories should measure end-to-end GPU and host costs before using these meshes throughout a village.
