# GEO2f · Where two slopes meet

29 December 2026 · [Play Geography](../../games/clearing/README.md#geography) · [CPU contacts, volumes and costs](Joint_CPU.md) · [Corner and fitting experiments](Profiles.md) · [Geometry contract](../../docs/Spatial_Information_and_Representation.md#intersecting-floors)

**The same stations now describe a cleaner edge.** In the Geography lab, a tower rises from a gentler apron. Previously each station kept the higher of those two heights, then one plane bridged them. The intersection disappeared between stations. Keeping the two slopes through the crossing reduced the maximum height error at the west foot from 41.5 to 4.2 cm. On the opposite face it fell from 31.9 to 2.4 cm.

| Same viewpoint, ⅓ m spacing | Joined slopes, ⅓ m spacing |
| --- | --- |
| ![Wavy lower edge of the light limestone bed](joint/jointRef.jpg) | ![Limestone above the joined wall and apron](joint/jointWest.jpg) |
| ![Crest broken by changes in grid alignment](joint/jointRefA.jpg) | ![Crest following the meeting of two faces](joint/jointCrest.jpg) |

### Try the two cases

Open **Geography.cmd** for [Microvoxel](../../games/microvoxel/README.md) or [Traditional 3D](../../games/traditional_3d/README.md). Press **4 End** to see the limestone and **5 End** to look along the crest. **Tab** steps through the refined and coarse controls and back to joined slopes. Each choice has its own cuts. Use **N** for two more variants of each formation.

| Split mesa | Alpine arête |
| --- | --- |
| ![Overview of the two towers and split mesa](joint/jointWhole.jpg) | ![Bedded rock on the flanks of the ridge](joint/jointAlp.jpg) |
| ![Coarse 1 m control at the tower](joint/jointCoarse.jpg) | ![Coarse 1 m control at the crest](joint/jointCoarseA.jpg) |
| ![Crossed triangles and the visible intersection at the foot](joint/jointClip.jpg) | ![The crest crossing the seam between owners](joint/jointCrease.jpg) |

The middle row uses the original 1 m control. The last row shows the diagnostic after four presses of **B**. Red and blue distinguish the two sides of a split triangle. Gold marks the meeting line and the regional seam. The 3D controls show real surface positions. The diagnostic only adds colour.

## What changed

The [authoring recipe](../../examples/formation.hpp) supplies two heights. [Strata](../../game/terrain/strata.cpp) retains the selected height at each station plus signed differences on the endpoints of crossing edges. The mesa takes the higher face, a union of rock rising from the same bottom. The arête takes the lower face, the intersection of its two flanks. The operation works regardless of the geological names. Clipping a triangle at the equality line gives disjoint footprints with a shared edge. There is no overlapping stock or hidden wall.

The [earlier orientation trial](Geography.md) and [Red Basin placement trial](Fit.md) preserve narrow features by aligning the geometry. Here even the correctly placed stations can straddle a change in slope. We kept the regular grid and the previous baselines. A separate [diagonal control](Mesa.md) improved one tower face and worsened the other.

The [alpine recipe](../../examples/formation.hpp) joins two unequal slopes along a curving crest. Across three variants the worst height error on the crest fell from **0.2183 m to 0.0112 m**. Each [crest run](joint/crest.csv) samples 769 positions on the authored centre line from Z −12 to +12 m at 1/32 m intervals. A vertical first hit cross-checks every column, including the owner transition. This tests the authored shape of a rock ridge. Glacial formation processes remain outside the trial.

### Lighting stays separate

| Face normals | Shading normals |
| --- | --- |
| ![Two individual planes at each crossing](joint/jointFace.jpg) | ![Interpolated normals within each face](joint/jointShade.jpg) |
| ![Flat lighting retains the limestone edge](joint/jointFlat.jpg) | ![Normal lighting retains the same edge](joint/jointWest.jpg) |

An early play pass showed little triangular lighting patches where flat shading met blended shading. The [packer](../../game/presentation/strata_view.hpp) now accumulates the two contributors independently on crossed triangles. It combines the adjacent owner's normals across the join and keeps the existing angular and group checks. The [shader](../../client/renderer/shaders/geography.comp) selects the fan on the visible side. **B** also provides an entirely flat-lit view. Normals do not move the contact, shadow origin geometry, cut or material boundary. This is a local classification. A general material-transition system, artist-authored crease weights and guaranteed shading continuity at multiway junctions remain open.

## Cut and reload

| Local tower edit | Across the regional join |
| --- | --- |
| ![Sandstone and limestone removed from the tower](joint/jointStock.jpg) | ![Arête excavation reloaded with shares in both owners](joint/jointABload.jpg) |
| ![The tower cut restored from disk in the mesh client](joint/jointReplay.jpg) | ![Both owners after undo](joint/jointClean.jpg) |

At **4 End**, press **I X**. A 0.625 m station cut removed 69.444 litres of rock weighing 165.162 kg. The inclined limestone accounted for 14.467 litres, the two sandstone layers for the rest. [Section after the cut](joint/jointSection.jpg). At **5 J X** each owner contributed 34.722 litres. **F5** replaces the active game's one lab slot. **F9** reloads its recipe and cuts at the overview. Use **End** or **J** to revisit the corresponding view and **R** to undo.

Picking uses the original support triangle's weights. Moving both contributors together leaves their intersection fixed in plan. The new edge heights participate in the vertical extents, bed integrals and base checks. In [independent integration](Joint_CPU.md) the largest retained difference per rock stayed below 9 × 10⁻¹⁰ m³. The starting volume changes between recipes. A different cut and material mix are expected when the shape changes. A saved cut keeps its own geometry.

Both clients ran through selections, sustained movement, cuts, sectioning, saving, reloading and undo. We also loaded earlier two-cut aligned ridge saves in both clients. Each recovered 142.7 kg, then 71.3 kg remained after one undo. Nine matched HUD-free poses including both controls and the two crease diagnostics were byte-identical between clients. The gallery uses reduced JPEG previews of 1920 × 1080 captures.

## Shape vocabulary and fitting

The [reference study](Profiles.md) tests all 16 binary corner arrangements with both diagonals, rotations or reflections, signed bends and complete shared edge profiles. The same raised corners can enclose ⅓ or ⅔ of a cube depending on the diagonal. A concave recess and convex bulge can share endpoints while enclosing different volumes. Adjacent curved edges must also agree between their endpoints. Two stepped slope sequences include explicit vertical faces. The capped ridge retains the shape 5 reference. No native shape ID, MVX file or asset interpretation changed.

The separate generator study produced **63 valid fits in 72 trials**. The restricted native subset rejected all nine steep tower fits. In the 1 m unrotated dune case, shared 1/16 m heights used 753 tracked bytes and gave a 68 mm peak error, compared with 1,280 bytes and 489 mm for the restricted templates. This supports keeping fractional heights for broad slopes. A fitted diagonal alone still misses the tower intersection. The fitted candidates remain numerical controls. Converting an edited volume into fine cells without changing its contents, carving a new plane independently, and stitching arbitrary curved profiles across different resolutions remain unverified.

## Performance and verification

Windows x86-64 Release, LLVM MinGW, Ryzen 7 7800X3D and RTX 4070 Ti SUPER. [Microvoxel data](joint/grid.csv) · [Traditional 3D data](joint/mesh.csv). Immediate presentation, hidden HUD, 1080p. Each view has an initial draw, ten warmup draws and two 80-frame passes. Times below are the average of the two GPU means and the larger of the two wall-frame p95 values in ms. Provider capacity and packed bytes come from the grid runs. A previous edit and undo can change retained vector capacity even on the same geometry.

| View | Surface | Providers B | Packed B | Grid GPU | Grid p95 | Mesh GPU | Mesh p95 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| tower | 1 m | 100992 | 86628 | 1.133 | 2.10 | 1.149 | 2.11 |
| tower | ⅓ m | 852096 | 757092 | 2.821 | 3.85 | 2.814 | 3.84 |
| tower | joined | 858240 | 757092 | 2.821 | 3.83 | 2.836 | 3.82 |
| plateau | 1 m | 103216 | 86628 | 1.369 | 2.32 | 1.374 | 2.32 |
| plateau | ⅓ m | 854320 | 757092 | 3.858 | 5.03 | 3.922 | 5.04 |
| plateau | joined | 858608 | 757092 | 3.952 | 5.05 | 3.876 | 5.11 |
| arete | 1 m | 100992 | 86628 | 1.143 | 2.08 | 1.132 | 2.13 |
| arete | ⅓ m | 852096 | 757092 | 3.048 | 4.16 | 3.055 | 4.21 |
| arete | joined | 860288 | 757092 | 3.060 | 4.16 | 3.063 | 4.12 |

The joined tower's initial two-provider footprint grew by **6,144 bytes** over the refined version. The packed chart stays at 757,092 bytes. The roofless projection uses spare height and normal fields. A single edit still uploads 324 bytes. The trial keeps both owners resident, copies a changed owner for staging and excludes allocator and driver overhead from provider and projection counts. The raw rows also record first draw, renderer allocation, assembly and upload preparation. The shader is common to all rows. These timings isolate the representation choice within this build.

A west foot ray took 0.144 → 0.356 µs vertically and 2.067 → 3.114 µs along the contour plane. Swapping the order of the two fine-grid trials reversed their apparent cut speed advantage. [Both run orders](Joint_CPU.md) remain part of the evidence. No edit speedup is claimed. Startup was about 223 ms for the grid study and 274 ms for the mesh study, with uncontrolled driver caches. These measurements do not resolve the long first launch of the separate Terrain pipeline.

[GPU probes](joint/hits.csv) compare the [client traversal and floor lookup](../fit_hits.comp) with CPU first hits and columns using the same float inputs. The [driver](../joint_hits.cpp) tests refined and joined surfaces at both sites before and after cutting. Each pass uses 4,096 vertical and 8,192 opposing oblique rays. Across 98,304 rays there were zero misses, maximum contact discrepancy 0.0583 mm and maximum column discrepancy 0.00234 mm. This bounds these sampled views only. Arbitrary grazing rays and geometry beyond this chart need separate checks.

[Analytic tests](../../tests/folds.cpp) check 64 rotated, translated and reflected cases with both envelopes, shared edges, oriented closed volume, hidden extrema, opposing rays, inclined beds, rejection and replay. [Lab tests](../../tests/geography.cpp) also check both owners and sparse versus complete contributor samples across the six new variants. [Profile checks](../../tests/profiles.cpp) include 259,200 independent rays. Release suites passed 108/108 Vulkan, 108/108 CPU clearing and 85/85 engine-only. The historical mesa control and the 120,000-ray Red Basin comparison reproduced their recorded CSV rows.

### Reproduce

Use a configured Release Vulkan build from the project root. The GPU driver and study require the Windows Vulkan path.

```powershell
cmake --build build --target joint_bench joint_hits profiles_bench microvoxel traditional_3d
.\build\joint_bench.exe --crest
.\build\joint_bench.exe --tracks
.\build\joint_bench.exe
.\build\joint_bench.exe --reverse
.\build\joint_hits.exe build/joint_hits.spv
.\build\profiles_bench.exe
.\build\profiles_bench.exe --bends
$env:SPATIAL_STARTUP='1'
$env:SPATIAL_FPS='0'
$env:SPATIAL_PRESENT='immediate'
foreach ($game in 'microvoxel','traditional_3d') {
    $exe = (Resolve-Path ".\build\$game.exe").Path
    Start-Process -FilePath $exe -ArgumentList '--geography-study' -Wait
}
```

## Next decision

Keep joined slopes as the default in Geography specimens 4 and 5. Other representations retain their roles. The tower's second foot still has up to 10.9 cm sampled error. The two-plane method preserves the intersection of its sampled contributors, leaving errors within those contributors.

**GEO2g** should test a dry tower in a separate Red Basin recipe. A survey chart can contain roofs and fitted rows. Current folds require a fully roofless joined chart and share the GPU fields used by roofs. A local version needs explicit separation from the neighbouring roof and fitted patch, checked edits and bounds, compatible traversal, independent stock and earlier save replay. Until those checks pass the persistent site stays on recipe 3. Water and atmosphere remain paused.
