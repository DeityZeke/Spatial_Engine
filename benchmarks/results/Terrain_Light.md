# Terrain light, cave edges and mountain coverage

28 December 2026 · REN following `c6d7bd6` · [Shader](../../client/renderer/shaders/terrain.comp) · [1,552 v1 and v2 draws](2026-12-28-terrain-light.csv) · [Final entrance and 776 draws](#final-cave-entrance-correction) · [Camera route](../../client/diagnostics/terrain_study.inl) · [Prior study](Terrain_Refinement.md)

**Keep this visual pass in both survey clients.** Distant entrances now share the air in front of the cliff. A lamp makes a larger difference underground, nearby mineral seams retain their identity and mountain edges receive selective subpixel sampling. The cost rose on most views. This is a bounded display experiment under [master §4.5](../../docs/Spatial_Engine_Design_v0.3.md#45-observation-independence) and [§18.1](../../docs/Spatial_Engine_Design_v0.3.md#181-light-as-simulation-data). Physical exposure, light propagation and S-20 remain open.

## Matched views

Use [Terrain in either game](../../games/clearing/README.md#terrain). Inspect the ridge with **1**, approach the entrance with **2**, visit the chamber with **3** and inspect ore with **4**. **L** switches the survey lamp, **M** reveals occupied cells, **B** cycles the existing diagnostic views. Both surveys use seed 3701 and the same 1920 × 1080 lens. The gallery uses smaller JPEG exports of the Microvoxel captures. Select an image for a larger view.

| Earlier shader · v1 | Interim light and coverage · v2 |
|---|---|
| ![Ridge before](terrain-light/old-ridge.jpg) | ![Ridge after](terrain-light/light-ridge.jpg) |
| ![High before](terrain-light/old-high.jpg) | ![High after](terrain-light/light-high.jpg) |
| ![Grass before](terrain-light/old-grass.jpg) | ![Grass after](terrain-light/light-grass.jpg) |
| ![Approach before](terrain-light/old-approach.jpg) | ![Approach after](terrain-light/light-approach.jpg) |
| ![Entrance before](terrain-light/old-mouth.jpg) | ![Entrance after](terrain-light/light-mouth.jpg) |
| ![Entrance without lamp before](terrain-light/dark-mouth.jpg) | ![Entrance without lamp after](terrain-light/unlit-mouth.jpg) |
| ![Chamber before](terrain-light/old-cave.jpg) | ![Chamber after](terrain-light/light-cave.jpg) |
| ![Chamber without lamp before](terrain-light/dark-cave.jpg) | ![Chamber without lamp after](terrain-light/unlit-cave.jpg) |
| ![Ore before](terrain-light/old-ore.jpg) | ![Ore after](terrain-light/light-ore.jpg) |

## Which holes were real?

| Exact entrance | Exact chamber | Chamber with coal highlighted |
|---|---|---|
| ![Entrance cells](terrain-light/cells-mouth.jpg) | ![Chamber cells](terrain-light/cells-cave.jpg) | ![Coal in pink](terrain-light/coal-cave.jpg) |

The dark wedges along the chamber floor are a thin band of **coal**. This band survives exact-cell traversal. In a material probe the shader coloured hits on material 9 pink. The same line appears along the floor. Smoothing the pigment at interpolated wall hits makes the seam less abrupt. Exact mode and the geological material diagnostic keep discrete identity. Coal still looks dark and exposes part of the underlying cell pattern.

The old distant shader blended interval centres and radii before testing a height. Two separated intervals can then produce an opening in between. Each atlas corner now tests that height against its own interval, saturating the signed margin at ±3 m before interpolation. Disjoint intervals above and below the queried height cannot produce a positive interpolated margin. The original atlas still carries **one upper gap per 4 m sample**. It can miss an entrance or join neighbouring openings. Fine edits still depend on the local terrain pages. Ray steps are smaller at distance and bounded to 410 iterations. Thin features, grazing rays, deeper passages, the transition to far heights and temporal stability still need examination.

The other issue came from the haze calculation. A sufficiently long ray ending deep below the surface used to become one dark colour regardless of its outdoor approach. The new estimate tracks the last point above the relief and uses that clear distance in the atmospheric calculation. The old RGB triplet (26, 33, 44) occupied 75,141 pixels at the mouth and 12,715 on approach. The new counts were zero and one. This identifies the old flat colour. It cannot prove a geometric repair.

## Exposure

Four inclined directions and one vertical direction probe nearby density. Slopes along four distant bearings estimate exposed sky. A separate sun path checks local occupancy and terrain along the sun direction out to roughly half a kilometre. The camera lamp gives warm falloff in sheltered regions. A soft highlight shoulder above 0.73 per channel preserves visible variation before 8-bit packing. This is display-space compression. The pipeline retains the existing palette, output format and material grain. The sibling [SpatialLab review](../../docs/research/SpatialLab.md) led to a read-only check of its proposed light field, which distinguishes scene illumination from viewpoint effects. No external code or field data enters the shader.

| Full-frame measure | Earlier | New |
|---|---:|---:|
| Chamber mean luma, lamp off | 27.44 | 6.45 |
| Chamber mean luma, lamp on | 78.51 | 45.07 |
| Mouth mean luma, lamp off | 53.32 | 32.33 |
| Mouth mean luma, lamp on | 63.83 | 58.08 |
| Grass mean luma | 148.39 | 147.93 |
| Grass pixels with any channel at 255 | 6,437 | 0 |
| Ore pixels with any channel at 255 | 221,611 | 0 |

Luma uses 0.2126 R + 0.7152 G + 0.0722 B on the 0–255 PPM values. The samples measure appearance. Sparse rays can miss thin blockers or overlook small openings. Local occlusion remains approximate, and this pass supplies neither radiometry nor global illumination. The water draws still use their existing glints and independent compositing.

## Skyline sampling

Each 8 × 8 group shares its centre colour and depth. A pixel bordering sky and terrain more than 64 m away checks four quarter-pixel offsets against the distant relief. It reuses a neighbouring ground colour when the centre sees sky. The test treats height coverage separately from the colour of subpixel features. It has no history buffer. It can miss boundaries lying exactly between groups, foreground edges and isolated subpixel peaks.

| View | Centre-only error in pixels | Selective error in pixels | Reduction |
|---|---:|---:|---:|
| Ridge | 1,179.98 | 428.62 | 63.7% |
| High | 1,565.50 | 511.36 | 67.3% |

For this control use the first 504 rows of each 1920-wide view. In a diagnostic copy, emit the centre hit flag, the selective coverage and a dense 4 × 4 reference in R, G and B. Initialise coverage from the primary hit and replace it at selected pixels with the shader's four-sample fraction. For the reference evaluate `mountain` at all pairs of x and y offsets from {−0.375, −0.125, 0.125, 0.375}. Count all absolute R–B and G–B differences separately, dividing by 255 after packing. Both columns use the revised ray steps. This isolates coverage on the same coarse surface. It cannot bound disagreement with GEO1 or the true location of a mountain peak.

## Performance and reproduction

Windows x64 Release, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, Vulkan FIFO. Copy the two baseline clients to isolated folders with `terrain.spv` compiled using `glslang -V client/renderer/shaders/terrain.comp -o terrain.spv` from each revision. Run each client with `--terrain-study`. The CSV identifies the original shader as v1 and the candidate as v2. Each trial records seven draws for each of 21 poses and 241 draws in flight. PPM capture runs separately. To reproduce the lamp-off controls use a test shader with the lamp multiplier set to zero. For the cells control force `useGrid` on the earlier shader. For the coal control return RGB (1, 0, 0.5) for material 9 and the geological pigment otherwise. All 27 grid captures for each version agreed byte for byte on a repeated run. Both variants uploaded 23,838,976 B over each route. The renderer reported 35,396,160 B allocated. The shader adds 1,024 B workgroup storage. No atlas, geological ownership or save format changes enter this comparison.

| Median GPU ms | Grid v1 | Grid v2 | Mesh v1 | Mesh v2 |
|---|---:|---:|---:|---:|
| Ridge | 0.99 | 1.51 | 0.99 | 1.52 |
| High | 0.89 | 1.25 | 0.89 | 1.25 |
| Grass | 2.17 | 3.02 | 2.19 | 3.03 |
| Approach | 1.74 | 1.91 | 1.51 | 1.92 |
| Mouth | 3.23 | 4.71 | 3.10 | 4.46 |
| Chamber | 10.15 | 9.39 | 6.54 | 15.96 |
| Flight | 1.50 | 1.89 | 1.72 | 1.91 |
| Flight p95 | 1.63 | 5.62 | 2.68 | 2.22 |

The machine was shared with other work. In particular the two chamber runs and tail latencies varied substantially. Budget for a slower cave. An exploratory full four-colour supersampling loop in mixed sky groups had a chamber median above 18 ms in one trial. Retain the smaller coverage-only test and remeasure under controlled load before committing to any performance target. Submission through retirement includes presentation waits. The raw records retain this time separately. Both clients also ran the existing I2a `--terrain-water-study` route and their fills, drops, resumed releases and landings were inspected.

## Final cave entrance correction

The left rock lip near **2** still showed several horizontal spikes in v2. A single ray step could enter the continuous hillside and exit through the cave wall before the next density sample. Both ends then looked empty. This problem is separate from the chamber's coal seam.

| Interim v2 · missed lip | Final · additional crossing test |
|---|---|
| ![Spikes on left side of opening](terrain-light/light-mouth.jpg) | ![Rock lip with continuous edge](terrain-light/roof-mouth.jpg) |

The final shader retains the previous signed height above the relief. Within 24 m, if an empty sample lies more than 4 mm below the relief and the previous sample was above it, the tracer retries once at the interpolated crossing plus 4 mm of vertical penetration. Clearing the previous height prevents another retry on that same crossing. This removes the visible spikes at this camera without imposing smaller steps throughout the tunnel. A grazing ray, nonlinear height within one step or an even thinner lip may still escape detection.

Exploratory manual trials with 0.025 m near-surface steps still left a few spikes and cost about 8.58 ms at the mouth. Seven extra crossing bisections cost about 12.79 ms at the mouth and 30.99 ms in the chamber. These observations motivated the targeted retry and are separate from the recorded tours.

[Final route · 776 draws](2026-12-28-terrain-roof.csv) uses the current shader with the same `--terrain-study` camera sequence. For the interim v2 control, remove `,lastHeight=0.` from the declaration in `trace` and omit the added crossing retry block through `lastHeight=h;`, keeping the original `prev=t;`. The light, colour and skyline measurements above compare v1 and v2. The following values cover the final shader. Each client again uploaded 23,838,976 B and reported 35,396,160 B allocated.

| Pose | Grid GPU median ms | Mesh GPU median ms |
|---|---:|---:|
| ridge | 1.35 | 1.60 |
| grass | 2.35 | 2.36 |
| bed | 2.06 | 2.07 |
| fault | 6.07 | 6.02 |
| rock | 1.63 | 1.63 |
| high | 1.49 | 1.30 |
| mouth | 5.42 | 5.45 |
| approach | 1.72 | 1.73 |
| cave | 8.59 | 13.74 |
| ore | 3.56 | 5.89 |
| cut | 3.61 | 6.16 |
| cells | 1.32 | 2.47 |
| section | 0.04 | 0.08 |
| slope1000 | 1.97 | 3.34 |
| slope500 | 2.15 | 3.94 |
| slope250 | 2.05 | 3.37 |
| slope100 | 2.00 | 4.05 |
| slope50 | 3.04 | 6.11 |
| slope20 | 4.56 | 8.57 |
| slope5 | 4.81 | 7.73 |
| slope1 | 5.71 | 7.01 |
| flight | 1.96 | 1.94 |

The flight p95 was 4.68 ms for Grid and 5.92 ms for Mesh. Static medians use seven frames per pose and flight medians use 241. Differences from the interim runs include changes in machine load. The tables cannot isolate the cost of the extra crossing test.
