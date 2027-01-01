# GEO2f · Intersecting slopes in the Geography lab

29 December 2026 · [Benchmark](../joint.cpp) · [Transects](joint/tracks.csv) · [Costs and bed inventories](joint/cpu.csv) · [Earlier numerical control](Mesa.md)

The playable [split mesa](../../examples/formation.hpp) reproduces the earlier separate-slope control on both faces of the foreground tower. Keeping the intersection cuts the largest vertical error on the west foot from **41.5 to 4.2 cm** at the same pitch. The largest horizontal shift of the first rock contact falls from **19.5 to 1.1 cm**. Direct CPU rays cost more, particularly at the fold.

## First contact

The table gives the maximum absolute vertical error in metres at the authored contour. The last two columns measure the maximum absolute Z shift of a ray travelling towards the rock along that contour's probe plane.

| Contour | Coarse Y | Refined Y | Compound Y | Refined Z | Compound Z |
| --- | ---: | ---: | ---: | ---: | ---: |
| West foot | 1.171 | 0.415 | 0.042 | 0.195 | 0.011 |
| East foot | 1.018 | 0.319 | 0.024 | 0.123 | 0.005 |
| West limestone | 1.078 | 0.327 | 0.033 | 0.149 | 0.008 |
| East limestone | 0.764 | 0.108 | 0.019 | 0.027 | 0.004 |
| West wall | 0.581 | 0.029 | 0.029 | 0.007 | 0.007 |
| Broad mesa foot | 0.058 | 0.025 | 0.025 | 0.024 | 0.024 |
| Second tower foot | 1.068 | 0.424 | 0.109 | 0.192 | 0.117 |

On the west foot the signed height error spans 0.397 m on the refined chart and 0.041 m on the compound chart. The sum of absolute successive changes falls from 2.746 to 0.289 m. The second tower still misses its contour by over 10 cm. Preserving the wall and skirt intersection leaves other bends within each component sampled at the existing spacing.

**Method.** Seed 0, tilt 1, two owners spanning 48 × 48 m together. The coarse control uses a 1 m pitch. The refined and compound charts both use ⅓ m with heights rounded to 1/1024 m. Evaluate the continuous authoring function at 257 evenly spaced X positions per line. Bracket a single resolved rising crossing in 1/64 m Z steps and bisect 48 times. Cast down at that crossing and along the probe plane from the start of the bracket search. Cross-check both hits with column heights to 10⁻⁹ m. On the limestone probe also check the material directly below the surface and the geological layer immediately above.

- The nine [original transects](../mesa.cpp) on the negative-Z owner run from Z −13 to −6 m. The west, east and broad mesa X spans are [4, 5.75], [6.75, 8.5] and [−5, −2] m. Each uses Y = 2.25, 4 and 2.45 + 0.125X + 0.0625Z m.
- On the positive-Z owner, approach the second tower from Z 11 to 4 m across X [−14.75, −13] m at Y 1.85 m. All ten lines together give 5,140 measured first contacts per recipe. These sampled errors describe reconstruction against the author, with no physical ground truth implied.

## Edits and inventories

The [lab](../../game/terrain/geography.cpp) stages a copy of each affected tile. Each trial lowers the picked station by 0.625 m. The west and second tower edits use vertical rays at (5, −9.340059) and (−13.5, 7.195559) m in XZ. The third trial cuts the common row at the origin. The coarse cut affects nine times the projected area of the refined cut. At equal pitch the displacement affects the same projected area in both recipes. The inclined layers exposed along that displacement can differ.

| West cut | Refined | Compound |
| --- | ---: | ---: |
| Initial volume across both tiles, m³ | 22,576.787652 | 22,575.051060 |
| Retained volume, m³ | 22,576.718207 | 22,574.981616 |
| Sandstone removed from bed at 1.08 m, litres | 44.203 | 46.222 |
| Limestone removed from bed at 2.45 m, litres | 16.404 | 14.467 |
| Sandstone removed from bed at 3.10 m, litres | 8.838 | 8.755 |
| Total removed, litres | 69.444 | 69.444 |
| Mass removed, kg | 165.704 | 165.162 |

The compound chart starts with 1.737 m³ less material because the old interpolation bridged the slope changes. Each recipe keeps its own initial stock and history. The compound second-tower cut weighs 176.702 kg. The seam operation removes 121.528 kg of clay across the two owners. Save size is 117 bytes for one owner and 133 bytes for the pair. Reload must reproduce the checkpoint and the entire packed view byte for byte. Each undo must recover the original packed view.

**Independent integration.** For each emitted floor triangle, clip its projection to positive height above each inclined interface, triangulate the clipped polygon and integrate its linear thickness. Subtract the corresponding volume under the tile bottom. Differences between successive totals give the volumes of all 15 beds, including separate occurrences of the same rock. The first bed extends to the fixed base at −8 m. Check positive winding, 1,152 m² total projected area per owner, retained inventory by rock per tile and the stock change by rock. This independently checks the [provider's integration](../../game/terrain/strata.cpp) on its emitted geometry. The authoring comparison above checks the geometry itself.

Across both orders and all nine cases, absolute discrepancies stayed below 9 × 10⁻¹⁰ m³ per retained rock and 10⁻¹² m³ per stock change against a 10⁻⁷ m³ threshold. The [CSV](joint/cpu.csv) labels each initial bed by rock and intercept and follows it with the volume removed from that bed. Per-bed differences below 10⁻¹⁰ m³ print as zero after checking the raw residuals.

## Storage and CPU cost

Windows x86-64 Release, LLVM MinGW Clang 23.1.8, Ryzen 7 7800X3D. CPU only. The two orders run in separate processes with the coarse case first and the finer cases exchanged. No cache flush or allocator control. The final run includes separate shading normals for the two slopes. Both orders reproduced all non-timing fields of the initial run.

| West case | Coarse | Refined | Compound |
| --- | ---: | ---: | ---: |
| Emitted floor triangles | 4,608 | 41,472 | 42,008 |
| Both providers, bytes | 100,992 | 852,096 | 858,240 |
| Packed projection, bytes | 86,628 | 757,092 | 757,092 |
| Edited lab with a previous reader, tracked bytes | 238,413 | 2,035,533 | 2,043,917 |
| Downward ray, µs | 0.162 | 0.144 | 0.356 |
| Ray along foot plane, µs | 0.841 | 2.067 | 3.114 |
| Build, ms | 0.76 | 6.06–6.13 | 5.83–5.97 |
| Full CPU pack, ms | 0.56–0.59 | 4.61–4.85 | 4.93–4.94 |
| Patch pack, µs | 4.2–4.3 | 2.3–3.9 | 4.3–6.5 |
| Load, ms | 0.77 | 5.85–6.14 | 5.61–5.91 |

Ray times divide the median of seven 257-ray batches by 257, using [Strata](../../game/terrain/strata.hpp) directly on one tile. Build, full pack and load use seven trials each. Build includes generation, validation and the initial ledgers. Load starts with an existing default lab, restores the selected recipe and excludes subsequent publication. Tracked bytes count the providers, packed view and edit order capacities. The old-reader case adds each displaced tile once. Capacity can shrink when a copied tile has less spare space. Process memory, scratch peaks, allocator overhead and driver resources are outside this count.

**Execution order matters.** The table below gives median cut and undo times in µs over 31 cycles. Pick runs first against a fresh revision. Cut reuses its cached aim. Pack and undo are timed separately. Each single edit writes 324 bytes, including the two-owner seam. No transfer to a device occurs here.

| Order after coarse | Refined west cut / undo | Compound west cut / undo | Refined seam cut / undo | Compound seam cut / undo |
| --- | ---: | ---: | ---: | ---: |
| Refined then compound | 111.9 / 114.3 | 14.0 / 13.9 | 232.6 / 231.8 | 24.8 / 25.3 |
| Compound then refined | 11.7 / 11.7 | 113.5 / 114.7 | 23.9 / 24.0 | 228.3 / 234.4 |

The second fine-grid candidate appeared much faster in **both** orders. This rules out attributing the apparent speedup to the new geometry. The cause remains unisolated. Retain the compound option for sharp intersections, keep the simpler chart as a control and remeasure staging and allocation in a mixed editing workload before drawing performance conclusions.

## Reproduce

From a configured Release build with the clearing enabled, run each command from the repository root.

```powershell
cmake --build build --target joint_bench
.\build\joint_bench.exe --tracks | Set-Content -Encoding ascii build/tracks.csv
.\build\joint_bench.exe | Set-Content -Encoding ascii build/cpu.csv
.\build\joint_bench.exe --reverse | Select-Object -Skip 1 | Add-Content -Encoding ascii build/cpu.csv
```
