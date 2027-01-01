# Red Basin · shape the crossing

29 December 2026 · GEO2c after `d100611` · [Play](../../games/clearing/README.md#terrain) · [Fixed crossing](Red_Basin.md) · [Provider contract](../../docs/Spatial_Information_and_Representation.md#adjustable-excavation-and-dry-capacity) · [LAND-07](../../docs/Capability_Inventory.md#terrain-and-geology)

The pointed teeth in the lower wash came from the shape of the rock. Lighting exaggerated them. In the upper gallery you can now choose where the two regions meet inside a new opening, then walk through the cut.

| Lower wash in the original survey | Same camera with the new vault |
|---|---|
| ![Repeated teeth on the right bank](seam/crossingOrig.jpg) | ![Continuous wall and lower channel](seam/fastWash.jpg) |

## Try two cuts

Start a fresh **Terrain** survey in either game. **Enter Tab** faces the wall. Move the green outline with your aim or strafe along the wall. Press **[ [ − − T T T Y** to narrow and lower the opening, slope the sill and round the shoulders. **X** excavates. **I** shows the rock by material. Press **G** and hold **W** to cross. Press **R** from the far gallery to restore the wall. Try a wider opening or reverse the slope with **T**.

| Aim off centre | Inspect the stock |
|---|---|
| ![Sloped preview across the dark bed](seam/tipnew.jpg) | ![Shale, sandstone and limestone transferred](seam/newstock.jpg) |
| ![The default opening](seam/fastStandard.jpg) | ![Same station, smaller rounded opening with a sloped sill](seam/fastShape.jpg) |
| ![Widest setting](seam/maxplan.jpg) | ![Cut through a wider span](seam/widearch.jpg) |

The 2.50 × 3.50 m rounded example removed **16.66 m³** of rock weighing **39.76 t**. The exposed area is **8.332 m²**. The lower edge rises across the wall from 0.4375 to 1.0625 m. Changing the offset redistributes the charge between owners even when the total is unchanged.

In both Windows clients I aimed and cut, crossed the wall, tried to restore it around the eye, continued to the other side, returned the rock, saved and reloaded. I also walked beneath the crossing, checked a placed light, inspected the cut in section and returned from a distant viewpoint. The light and eye block a return inside the opening. The tests use points and a sampled walking path. A continuous swept character volume remains open.

### Dry hollow

**Enter** then **Comma** looks down at the hollow on the B side. **X** lowers the floor, **R** restores it. The display measures the connected depression around X −96, Z 709. A cut adds **0.3125 m³** of capacity, equal to the removed rock. The escape elevation stays at approximately Y −10.627 m. **F5/F9** and a trip away and back preserve the change.

| Before, 59.6322 m³ | After, 59.9447 m³ |
|---|---|
| ![Original granite bed](seam/pocketNew.jpg) | ![Lowered granite bed](seam/deepNew.jpg) |

[Strata](../../game/terrain/strata.cpp) finds the path whose highest knot is lowest on the way to the chart edge. A linear triangle connects its submerged vertices along its actual edges. Two of the six incident edges are diagonals. Integrate depth over the triangles belonging to the connected component strictly below the escape elevation. A basin touching only at the spill saddle contributes no volume. The client caches this measurement by chart revision. Independent controls use two isolated pyramids of capacity 2 and 3 m³, a diagonal outlet, a false diagonal and a roof. A missing seed, no storage or a roof over the component gives no reading. There is no water transfer, coupled atmosphere or multi-chart drainage here.

## Diagnose the pointed walls

With lighting removed the original bed still zigzagged, and the geometric normals showed alternating faces. The joint between the two regional owners had a separate shading problem. Matching heights on that row still left two incomplete sets of faces contributing to its normals.

| Diagnostic | Original | Revised |
|---|---|---|
| Unlit material | ![Original beds](seam/unlitOrig.jpg) | ![Revised beds](seam/unlitNew.jpg) |
| Geometric normals | ![Original face directions](seam/geomOrig.jpg) | ![Revised face directions](seam/geomNew.jpg) |
| Shading normals | ![Original shading](seam/shadeOrig.jpg) | ![Revised shading](seam/shadeNew.jpg) |
| Sky visibility | ![Original sky visibility](seam/shadowOrig.jpg) | ![Revised sky visibility](seam/shadowNew.jpg) |
| Skylight | ![Original lip](seam/skyOrig.jpg) | ![Revised lip](seam/skyNew.jpg) |

The [formation](../../examples/red_basin.hpp) now closes the vault on actual stations and respects the chart diagonal at the mouth and skylight. It leaves curvature and irregular banks between those constraints. The palette and pronounced beds remain useful diagnostics. Inclined beds, smoother distant transitions and the remaining facets around the skylight warrant separate comparisons.

| [Unedited recipe checks](../../tests/basin_quality.cpp), both charts | Original | Revised |
|---|---:|---:|
| Roof knots with positive gap and cap, gap under 0.25 m | 72 | 0 |
| Same population, cap under 0.25 m | 27 | 0 |
| Ceiling triangles without a single corner supporting both gap and cap | 43 | 0 |

The smallest active gap at these knots is now **1.212 m**, and the thinnest active cap is **0.375 m**. These are recipe checks. Both intervals still close continuously to zero at intentional edges. The provider has no global minimum thickness. The checks also close each chart separately for signed volume, require a single cyclic fan at each vertex, test 2,365 skylight probes, compare 447 positions along the shared boundary and send ten rays across it in both directions. [Packed rows](../../game/presentation/strata_view.hpp) accumulate incident faces from both charts in a consistent order. Both copies of the seam agree before and after neighbouring edits. A soft transition between geometric and interpolated normals reduces abrupt shading changes.

## Shape, ownership and recovery

The [tool](../../examples/basin_site.hpp) spans 1.5–4 m in width, 2–4 m in height and up to 1 m either side in offset. Offsets snap to 0.125 m. Limits keep the opening inside its host and crossing both owners. [Shared cell planes](../../engine/geometry/cell_shapes.hpp) define bevelled or five-plane shoulders. The [passage](../../game/terrain/rock_passage.cpp) translates and shears the section. The same parameters drive clipping, picking, traversal and the [Vulkan projection](../../client/renderer/shaders/strata_view.glsl). This is one protected 2 m thick web. The surrounding beds remain horizontal.

- [Opening checks](../../tests/opening.cpp) sweep **15,210** legal combinations. Area ranges from 2.4375 to 15.5819 m². Least clearance to the host roof is 0.752331 m. Maximum difference between the excavated total and twice the analytic section area is **3.91 × 10⁻¹⁴ m³**. The control relies on this web starting entirely solid.
- For a 3 × 4 m bevel with offset +0.5 m, centre sill 0.75 m and grade +25%, A supplies 7 m³ and B supplies 15 m³. The shared void grows by 22 m³. The lowest lip is 0.375 m above the gallery floor. Volume below 0.75 and 1.125 m is 0.5625 and 2.25 m³ respectively. Separate interval integration uses 32,768 samples per side to check bed splits and partial heights in 36 intact and partly hollow controls plus the tightest opening.
- A preview changes no checkpoint. A stale proposal fails before mutation. SRV5 stores district recipe 2 and a four-byte tool code when open. A captured recipe 1 district with two floor edits and the original breach round-trips byte for byte. Loading that survey retains the old relief and fixed cut. Use a fresh survey for the new vault.
- [Terrain](../../game/terrain/terrain.cpp) retires both decoded charts and the packing buffer after publication at a horizontal maximum-axis distance of 320 m. It retains a checked checkpoint and the last GPU projection. CPU reads inside retired support return unknown. Visits or approach within 220 m restore the charts synchronously. [Replay](../../tests/terrain_view.cpp) checks a reduction exceeding 2 MB in tracked storage, unchanged save bytes and identical packed geometry on return. The [read snapshot](../../tests/passage.cpp) still permits one-sided retirement. Independent asynchronous client streaming and GPU eviction remain open.
- A local knot updates 324 bytes including the adjacent seam row. A change to the section parameters uploads 128 bytes. Camera movement alone supplies the preview offset. A centred cut with the same profile can use the existing data. Multiple overlapping changes before a draw can force a full refresh.

## Timings and controls

The [headless trial](seam/query.csv) repeats each batch nine times. For a 4 km world the median was 19.25 ms to generate both regions, 99.5 µs to find and measure the hollow, 41.7 µs for the fixed cut, measurement and return, and 22.46 ms to regenerate and restore the edited pair. Full inventory evaluation cost 6.62 ms. Provider storage was 1,195,696 bytes before edits. The district checkpoint grew from 84 to 104 bytes in this trial. The balance printed 0 m³. The chart footprint and point batch stay fixed in the 16 and 64 km controls. Synchronous return can still hitch.

### Gallery visibility

A ray starting inside the upper gallery can test the subtractive planes first. If it hits a confirmed rock face while still within 12 m of the centre along X, the protected solid excludes a nearer chart boundary. [Both recipes](../../tests/basin_quality.cpp) have explicit checks for that assumption. A ray leaving the band or failing to hit still consults the chart. The first trial skipped eight pixels of indirect shadow per upper frame on grazing misses. Requiring a hit removed those differences.

With the HUD hidden, I compared full-resolution RGB frames against `SPATIAL_BASIN_REFERENCE=1`. **Zero differing pixels** in each of four 1920 × 1080 views in each game. The controls were the sealed wall, centred default cut, centred 2.5 × 3.5 m rounded cut at +25% and lower wash. These are eight paired views on one GPU. They cannot establish equivalence for every direction or driver. The gallery above also includes earlier diagnostic captures taken during development.

[Microvoxel CSV](seam/grid.csv) · [Traditional 3D CSV](seam/mesh.csv) · [Host](../../client/diagnostics/pacing_study.inl). Release, Windows, GeForce RTX 4070 Ti SUPER, immediate presentation, uncapped, 12 warmup frames and two 75-tick samples per pose. GPU is the mean of both pipeline means in ms. FPS is the mean host loop rate. P95 is the worse of the two 95th percentiles of frame intervals in ms.

| Pose | Grid GPU | FPS | P95 | Mesh GPU | FPS | P95 |
|---|---:|---:|---:|---:|---:|---:|
| approach | 5.04 | 174 | 6.50 | 4.90 | 178 | 6.71 |
| mesa | 5.23 | 170 | 6.48 | 5.18 | 171 | 6.54 |
| blocked | 2.01 | 385 | 2.99 | 2.02 | 383 | 3.00 |
| primary | 0.48 | 980 | 1.32 | 0.48 | 995 | 1.31 |
| sun | 0.79 | 748 | 1.65 | 0.79 | 749 | 1.65 |
| full_chart | 13.27 | 72 | 15.07 | 13.31 | 71 | 15.20 |
| placed | 3.46 | 237 | 4.91 | 3.45 | 236 | 4.89 |
| breach | 2.78 | 296 | 3.88 | 2.77 | 297 | 3.88 |
| seam | 5.86 | 153 | 7.16 | 5.87 | 153 | 7.13 |
| far | 4.62 | 185 | 6.06 | 4.61 | 186 | 6.09 |
| gates | 4.29 | 198 | 5.77 | 4.32 | 197 | 5.82 |

**blocked** and **full_chart** use the same geometry, lights and view in the current binary. The shortcut reduced GPU time by about **85%** in this pose. **primary** omits secondary rays, **sun** adds the sun ray and **placed** includes the three sky probes and a local light. **breach** uses the default opening. **seam** looks along the wash below it. The historical [GEO2b](Red_Basin.md) grid approach and seam took 4.20 and 4.93 ms, respectively. Both became more expensive. The gallery saving doesn't apply throughout the landscape.

### First frame

Interactive launches used the normal presentation policy with a 60 FPS cap. The [startup timer](../../client/renderer/vulkan/preview.cpp) records nested Vulkan work, and the host measures game setup through retirement of the first frame. The repeat used the full-scan flag at the distant starting view. These are individual observations after rebuilding the shader and on immediate relaunch. There was no manual cache flush. All times are ms.

| Client and log | Terrain | Relief atlas | Module read | Compute pipeline | Total |
|---|---:|---:|---:|---:|---:|
| [Grid first](seam/microvoxel-first.txt) | 25.95 | 322.38 | 0.30 | 22,573.6 | 23,319.2 |
| [Grid repeat](seam/microvoxel-repeat.txt) | 26.65 | 326.75 | 0.29 | 3.96 | 677.6 |
| [Mesh first](seam/traditional_3d-first.txt) | 26.34 | 324.39 | 0.29 | 22,523.2 | 23,302.9 |
| [Mesh repeat](seam/traditional_3d-repeat.txt) | 26.99 | 324.81 | 0.29 | 4.27 | 681.6 |

Pipeline creation accounts for most of the first-run delay. No explicit pipeline cache or shader split was introduced. To repeat from the Release build directory, run these commands in a fresh PowerShell session. Close each interactive client before opening the next one.

```powershell
.\opening_tests.exe
.\basin_quality_tests.exe
.\terrain_view_tests.exe
.\strata_bench.exe --basin
$env:SPATIAL_STARTUP = "1"
$env:SPATIAL_FPS = "60"
foreach ($client in "microvoxel","traditional_3d") {
    Start-Process -FilePath ".\$client.exe" -ArgumentList "--terrain" -Wait
    $env:SPATIAL_BASIN_REFERENCE = "1"
    Start-Process -FilePath ".\$client.exe" -ArgumentList "--terrain" -Wait
    Remove-Item Env:SPATIAL_BASIN_REFERENCE
}
$env:SPATIAL_BASIN_LIGHTS = "1"
$env:SPATIAL_PRESENT = "immediate"
$env:SPATIAL_FPS = "0"
foreach ($client in "microvoxel","traditional_3d") {
    Start-Process -FilePath ".\$client.exe" -ArgumentList "--basin-study" -Wait
}
```

Use **H** to hide the HUD and **F12** to capture the views. For the lower wash press **Enter** and **Period** six times. For the diagnostic comparison, press **B** once for unlit colour, twice for normals and four times for sky visibility. Toggle **M** on the normal view to see the face normals. The benchmark outputs use the usual basin filenames. Keep separate copies when comparing experiments.

Release suites passed **102/102** with Vulkan, **102/102** with CPU clearing and **80/80** in the engine-only configuration. The two client runs above used Vulkan.
