# Red Basin · two dry passages at different heights

29 December 2026 · GEO2b after `e477435` · [Play](../../games/clearing/README.md#terrain) · [Bed and passage integrals](Rock_Beds.md) · [Spatial contract](../../docs/Spatial_Information_and_Representation.md#connected-charts-and-subtractive-geometry) · [LAND-06](../../docs/Capability_Inventory.md#terrain-and-geology)

![Looking into the lower wash from region A](red_basin/redwide.jpg)

**Take the low road.** In a fresh Terrain survey press **Enter G** and hold **W**. The clay bed continues under the rock, over the regional boundary and past the skylight. Looking back, you can see the older Stone gates through the opening.

| Halfway through | Looking up | Looking back from B |
|---|---|---|
| ![On foot below the divide](red_basin/redmidway.jpg) | ![Cut through the roof](red_basin/redsky.jpg) | ![Reverse view through the divide](red_basin/reversepath.jpg) |

**Then cut across the top.** Press **Enter Tab** to stand at the second tunnel. Press **X** and **I**, then **G** and walk forward for about three seconds. Press **R** while still in the passage to close it behind you. Save the open state with **F5** and reload with **F9**. In the section views the opening changes only the top route.

| West approach | At the wall | After excavation |
|---|---|---|
| ![Native shoulder profile](red_basin/redportal.jpg) | ![Rock between two galleries](red_basin/redweb.jpg) | ![A view all the way through](red_basin/redcut.jpg) |
| ![Both routes with a wall](red_basin/sealed.jpg) | ![Open upper route](red_basin/openprofile.jpg) | ![Light at the opening](red_basin/glowplaced.jpg) |

## What changed in the world

The new 128 × 128 m district lies at X [−160, −32), Z [608, 736) in the existing 4 km survey. The wash runs along Z. The higher route runs along X at Z 672. The two are separated by solid stone. The central wall runs across the higher route. A column can now meet ground, lower passage, rock, upper passage, rock and sky. A single height or one roof cannot represent that stack.

| From the mesa | From outside the district |
|---|---|
| ![Terraces, pillars, wash and debris](red_basin/redmesas.jpg) | ![Distant silhouette and terrain apron](red_basin/farred.jpg) |

The [catalogue](../../docs/research/Geographical_Formations.md) contains **132 entries across ten families**. The [regional guide](../../docs/research/Regional_Associations.md) describes **37 settings**, including rocky desert RA-18 and badlands RA-20. Both give sources alongside examples. These are research and authoring guides. This district is a hand-composed dry example, with no inferred climate or erosion.

The [local library](../../examples/red_basin.hpp) supplies **six** composable relief profiles. Counts refer to inputs before mutual occlusion, sampling or blending. They produce one persistent, playable composition. None of the six has independent validation of its natural formation process. Two route geometries have separate quantitative tests, the wash under the divide and the shaped crossing. The remaining catalogue ideas are candidates. There is no implemented catalogue-wide generator.

| Profile | Inputs in this site | Related catalogue form | How it works |
|---|---:|---|---|
| Terraced mesa | 8 | MT-09 | Skewed, notched ledges with different spans and slopes |
| Jointed buttress | 17 | RK-06 | Intersecting faces, broad foot and chipped crown |
| Talus fragment | 15 | RK-15 | Sloping planes near the steep margins |
| Curved dune | 4 | DR-02 | Longer stoss slope and shorter lee side |
| Wash | 1 | FL-05 | Wandering thalweg, shoulders and a downstream hollow |
| Divide | 1 | RK-11, KA-06 | Stepped ridge, tapered opening and skylight |

Positions, central crossing, palette, bed sequence and dimensions are authored. Varying radius, height and skew gives related outcrops. The profiles combine by envelope, then the wash and approaches cut into it. The apron blends to the existing procedural relief. A dune profile changes support, but exposed material still follows the horizontal beds. There is no mobile sand layer or automatic rockfall. This is a larger continuous district. The distant view also shows how concentrated the high relief remains.

## Shared geometry and separate owners

[Native asset inspection](../../game/presentation/inspection.cpp) and [rock sections](../../game/terrain/rock_passage.cpp) share [cell plane definitions](../../engine/geometry/cell_shapes.hpp). Shape 5 supplies five tangent planes on each mirrored quarter-round shoulder of the 6 m wide upper gallery. Shape 2 supplies the 45° corners of its narrower breach. These planes clip rock, camera paths, rays and stock. The round is a planar approximation. No resampling of a dense microvoxel solid or conversion of the whole terrain into native cells takes place.

The [district](../../examples/basin_site.hpp) reuses [Strata](../../game/terrain/strata.hpp) for the wash, floor, soffit and crest. Each side owns 150 × 99 knots over 128 × 64 m. Interior station steps range from 0.25 to 2 m. Interior heights snap to 1/1024 m. Sloping faces interpolate continuously, and the outer rim retains its original heights. Two compact intervals describe each chart column before the passage subtraction. Fifteen ordered bed bases select six materials by elevation inside solid rock. A contact can read shale where a face centroid reads sandstone.

- **Seam.** Row Z 672 is identical on both sides. B owns a point exactly there. Ordinary cuts cannot move the rim, seam or vertices influencing the upper passage. The original causeway at Z 608 matches at all 104 of its stations. Accounting caps never enter traversal. An 80 m centreline traversal and return at 0.1 m steps stay below the roof. A separate 1 cm centreline probe found 6.602 m minimum clearance where a roof is present.
- **Edits.** The third and fourth views on the **Period** tour each let **X** lower one knot by 0.625 m and transfer 0.15625 m³ of clay. Each has a separate revision, undo and stock. The wall instead has a shared revision and fixed cut through 2 m of rock. Cross-sectional area is 3 × 4 − 2 × ½ = **11 m²**. Both halves supply 11 m³ each. The 22 m³ transfer contains **16.75 m³ sandstone, 3.75 m³ limestone and 1.50 m³ shale**, totalling **52,360 kg**. No material from the pre-existing void is credited. The independent [volume checks](Rock_Beds.md) include a partly hollow sloped control.
- **Recovery.** SRV5 seals the older SRV4 payload with both chart records, owner and recipe checks, and the aperture state and revision. SRV1–4 retain their original layouts. A bad participant, cut in a protected area or incompatible generator fails validation. A return cannot close over the eye or placed light. Undo returns stock to the originating geometry. There is no portable inventory or arbitrary placement.
- **Residency.** A headless reader captures one generation between edits. It can retire either decoded side and restore that side using the saved edits. A retained reader still sees the original wall after the edit. Missing coverage is unknown even inside the geometric opening. The live clients pin both charts. This trial does not implement concurrent background admission, incremental coarse replacement or general cross-owner transactions.

![Independent regional cuts and the separate shared stock, Traditional 3D](red_basin/redstock.jpg)

## Cost and reproduction

Windows x64 Release, Ryzen 7 7800X3D, RTX 4070 Ti SUPER. The [CPU driver](../strata.cpp) times nine batches and checks the results outside the timer. From the build directory run `strata_bench.exe --basin` after building the optional `strata_bench` target. Omit the flag to repeat the previous [chart, obstacle index and dense comparisons](Strata_Queries.md).

| CPU work, 4 km world | Median | Maximum | Allocation calls per batch |
|---|---:|---:|---:|
| Generate and validate both regions | 20.55 ms | 20.92 ms | 86 |
| 65,536 uniform random material probes | 5.44 ms | 5.79 ms | 0 |
| 128 floor cut and return pairs, warm history | 450 µs | 458 µs | 8,448 |
| Open, measure the two halves from scratch, close | 41.5 µs | 46.3 µs | 2 |
| Full retained inventory after both edits | 6.32 ms | 6.41 ms | 4 |
| Admit edited A then retire | 10.32 ms | 10.57 ms | 43 |
| Admit B then retire while retaining A | 10.29 ms | 10.51 ms | 40 |
| Serialize district with one local cut and open wall | 1.1 µs | 1.7 µs | 21 |
| Regenerate pair and restore in reverse order | 24.07 ms | 24.84 ms | 139 |

[Final data](red_basin/query.csv) · [Earlier heap-backed clipping](red_basin/heap.csv). Both versions restrict the integration to projected cells near the passage. Using a bounded convex polygon scratch array reduced the uncached wall calculation from 471.9 to 41.5 µs and from 13,069 to two heap calls. The HUD reuses the receipt on subsequent frames. The full retained ledger fell from 18.30 to 6.32 ms. These measurements exclude rendering and input. The initial retained volume is 249,649.992147 m³. The difference after one local cut and the shared breach, including both stocks, was 2.91 × 10⁻¹¹ m³.

The two provider estimates total **1,195,696 B** at creation and 1,204,424 B with warm history and one outstanding local cut. The district record grows from 84 to 100 B. These counts exclude the outer survey, display copies and generator. Peak additional tracked heap during paired restore was 3,363,880 B. A read with one edited half decoded reported 597,872 B of provider storage, rising to 1,195,720 B with both. Retiring a side releases its chart allocations while retaining the compact record. These figures are estimates of owned data, separate from process working set.

At logical widths of 4, 16 and 64 km the pair occupied the same provider bytes. Generation medians were 20.55, 20.45 and 20.42 ms. The same 65,536 probes took 5.44, 5.40 and 5.43 ms. This varies **logical extent** while holding active detail fixed. It leaves many simultaneously visible or changing districts unmeasured.

### Rendering and presentation

[The projection](../../game/presentation/basin_view.hpp) joins both charts into one 150 × 197 display grid with one copy of the seam. The full upload is 1,064,312 B including beds and shoulder planes. A typical single edit sends 324 B. The last editable row on A can send 216 B while B supplies the shared normals. Multiple edits on one side before drawing trigger a full upload. The wall state travels in a camera parameter with no new geometry upload. [Traversal](../../client/renderer/shaders/strata_view.glsl) intersects the chart triangles and clips the gallery planes, then queries obstruction for the sun, three sky directions and an optional local light. GPU tests use float precision and small offsets. CPU geometry owns the cuts.

| Normal groups | Facet normals |
|---|---|
| ![Shaded wash](red_basin/redwide.jpg) | ![Facet comparison](red_basin/redfacets.jpg) |

The [metre world and smoothed relief](Terrain_Views.md) retain their excavation and far-view roles. Smoothing alone cannot open a passage or expose a bed. [F6 limestone](Rock_Site.md) remains a separate specimen with a hydraulic control. [Stone gates](Gorge.md) can already carry a roof and a walkable floor. The new district adds the second route and material intervals. The silhouettes survive **M**. Soft ground benefits from blended normals while the stepped rock and chamfers read well with hard edges. Some triangulation remains visible on the banks and the skylight lip. The distant district still stands out against broad, smoother terrain.

Run each client serially from a Release build, with the same desktop and Vulkan driver.

```powershell
$env:SPATIAL_PRESENT = "immediate"
$env:SPATIAL_FPS = "0"
foreach ($client in "microvoxel","traditional_3d") {
    foreach ($mode in "--basin-control","--basin-study") {
        Start-Process -FilePath ".\$client.exe" -ArgumentList $mode -Wait
    }
}
```

The [host](../../client/diagnostics/pacing_study.inl) draws 12 warmup frames per pose followed by two 75-tick passes at 1920 × 1080 with labels hidden. The control uses the same new shader and buffer reservation with Stone gates present and the paired district absent. Poses fall back above ground if obstructed. Control wall and breach views have no new geometry to cut. Visibility and occlusion change substantially, so these are scene costs. GPU values are the mean of the two pipeline means in ms. FPS is the mean loop rate with the district. P95 is the slower pass's 95th percentile frame interval in ms.

| Pose | Grid control | Grid basin | FPS | P95 | Mesh control | Mesh basin | FPS | P95 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| approach | 7.45 | 4.20 | 179 | 6.45 | 7.06 | 4.30 | 173 | 6.65 |
| mesa | 2.59 | 4.68 | 164 | 7.08 | 2.57 | 4.69 | 162 | 7.18 |
| blocked | 7.00 | 11.88 | 75 | 14.67 | 7.11 | 11.93 | 74 | 14.94 |
| breach | 7.03 | 11.63 | 76 | 14.35 | 7.04 | 12.00 | 74 | 14.76 |
| seam | 10.22 | 4.93 | 159 | 7.44 | 9.95 | 5.22 | 151 | 7.59 |
| far | 3.12 | 4.29 | 176 | 6.52 | 3.07 | 4.28 | 176 | 6.57 |
| gates | 3.77 | 4.00 | 186 | 6.29 | 3.89 | 3.95 | 188 | 6.26 |

[Grid control](red_basin/unextended-grid.csv) · [Grid district](red_basin/basin-grid.csv) · [Mesh control](red_basin/unextended-mesh.csv) · [Mesh district](red_basin/basin-mesh.csv). Every pass reports 37,025,712 B in tracked renderer allocations, up 1,152,512 B from the previous build's reservation. Driver allocations are outside this count. The upper wall costs about 12 ms of GPU time. Even the gate view with the district disabled is slower than the historical 2.8 ms run. A dedicated comparison of shader variants is warranted. The first runs of the district sequence took roughly 41–44 seconds from launch to exit versus 20–23 seconds for the subsequent control sequences. This includes 17.5 seconds of measured loops, setup, shader preparation and warmup. Cold startup remains noticeable. These timings do not isolate compiler time.

## Verification and what comes next

The [bed](../../tests/rock_beds.cpp), [passage](../../tests/passage.cpp) and [walking](../../tests/terrain_view.cpp) regressions cover clipped inventories, both admission orders, missing or mismatched owners, protected edits, two-way travel, obstruction, partial uploads against full reconstruction and a corrupt nested record. Windows Release passed **100/100 Vulkan, 100/100 CPU client and 78/78 engine only**. Both clients were opened and driven through the two routes, cuts on each side, a failed return inside the wall, successful return outside, save and resume, sections, lighting and older terrain, waterfall and gully views. With the HUD hidden, the 1920 × 1080 wall frames matched byte for byte across clients, after undo and again after reloading the open state.

**Environmental readiness.** In a fixed prism from −18 to +34 m, the integrated geometric complement of the original rock is about 602,318.01 m³. It includes open sky. The excavation adds 22 m³, connecting the upper passages through 11 m² of clear area. These quantities alone give neither enclosed air volume nor water capacity. A water consumer needs connected submerged storage versus level, local sills, wet faces and safe redistribution when a cut closes. Air needs connected free subvolumes, clipped interface areas and joint changes of those measures when obstructions move. Lighting rays establish local visibility only. Existing [water and gully controls](Terrain_Integration.md) stay on their original terrain.

**Recommended GEO2c.** Keep the paired charts for broad sculpted relief and shared planes for the local feature. The vocabulary supports this shoulder and chamfer. It leaves arbitrary intersections, branching tunnels, tilted seams and shapes beyond the two tested templates open. Try a variable player-directed seam cut through a sloping sill. Measure actual wetted capacity and connected openings as geometry, test admission and rejection with an absent side, then publish to the playable view. A branching gully with a terrace and a talus fan would test the same contracts in less spectacular terrain. Keep active water and wind changes paused until these measures survive edits and recovery.
