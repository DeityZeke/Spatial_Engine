# G1 · Sculpted solids

28 December 2026, following `1fdb5b5`. [Shape definitions](../../examples/sculpt.hpp) · [CPU inspection](../../examples/sculpt_draw.hpp) · [Tests](../../tests/sculpt.cpp) · [Driver](../sculpt.cpp) · [60 timing rows](2026-12-28-sculpt.csv) · [Art guide](../../examples/VOXEL_ART_DIRECTION.md#sculpting-and-scale)

**Keep this as an offline authoring and geometry control.** A lattice of partial solids can carry an irregular branch, a sharp cut, a chipped edge and small masonry details. The fine version needs only two temporary sample planes during extraction, but took 0.84–2.15 seconds per specimen. The arch alone would need about 158 MB if every triangle were retained literally. Test incremental extraction and the existing compact asset vocabulary before considering live editing.

| Root structure | Worked opening |
|---|---|
| ![Broken tree and spreading roots](sculpt/roots-full.jpg) | ![Cut stone arch](sculpt/arch-full.jpg) |

## Inspect the specimens

These images come from the C++ triangle output. The study uses an offline orthographic inspection camera, a directional depth map, a simple concavity term and world-space pigment. Select any plate for a larger preview. No game renderer or external art was used to create the plates. The playable clients retain the existing terrain and [native asset inspections](../../games/clearing/README.md). This study has no game controls.

- The granite specimen has a split, a chipped shelf, intersecting planes and a rounded spur.
- The trunk's tapered segments join into a fork with broken tips. Check the knot and the spaces between the spreading roots.
- Eleven wedge stones and a carved key sit above dressed courses. A real opening separates the piers. Coarse versions lose joints and trim.
- The shoulder of the slope breaks through the turf as two irregular shelves. A separate squared trench cuts through the ledge. The initial inspection showed a missing trench. Its subtraction now uses coordinates relative to its centre. A regression checks both the opening and the floor.

The first two columns sample the same function at the same 62.5 mm pitch. Compare those before judging the finer sampling in the third. The fourth shows a scripted 190 mm radius scoop in the fine solid. Each restored view comes from the saved uncut fixture. The shadows do not establish mechanical stability.

| Specimen | Cubes · 16/m | Facets · 16/m | Restored · 128/m | Excavated · 128/m |
|---|---|---|---|---|
| Granite | [![Granite, Cubes · 16/m](sculpt/boulder-cube.jpg)](sculpt/boulder-cube.jpg) | [![Granite, Facets · 16/m](sculpt/boulder-coarse.jpg)](sculpt/boulder-coarse.jpg) | [![Granite, Restored · 128/m](sculpt/boulder-full.jpg)](sculpt/boulder-full.jpg) | [![Granite, Excavated · 128/m](sculpt/boulder-cut.jpg)](sculpt/boulder-cut.jpg) |
| Trunk | [![Trunk, Cubes · 16/m](sculpt/roots-cube.jpg)](sculpt/roots-cube.jpg) | [![Trunk, Facets · 16/m](sculpt/roots-coarse.jpg)](sculpt/roots-coarse.jpg) | [![Trunk, Restored · 128/m](sculpt/roots-full.jpg)](sculpt/roots-full.jpg) | [![Trunk, Excavated · 128/m](sculpt/roots-cut.jpg)](sculpt/roots-cut.jpg) |
| Arch | [![Arch, Cubes · 16/m](sculpt/arch-cube.jpg)](sculpt/arch-cube.jpg) | [![Arch, Facets · 16/m](sculpt/arch-coarse.jpg)](sculpt/arch-coarse.jpg) | [![Arch, Restored · 128/m](sculpt/arch-full.jpg)](sculpt/arch-full.jpg) | [![Arch, Excavated · 128/m](sculpt/arch-cut.jpg)](sculpt/arch-cut.jpg) |
| Cut slope | [![Cut slope, Cubes · 16/m](sculpt/slope-cube.jpg)](sculpt/slope-cube.jpg) | [![Cut slope, Facets · 16/m](sculpt/slope-coarse.jpg)](sculpt/slope-coarse.jpg) | [![Cut slope, Restored · 128/m](sculpt/slope-full.jpg)](sculpt/slope-full.jpg) | [![Cut slope, Excavated · 128/m](sculpt/slope-cut.jpg)](sculpt/slope-cut.jpg) |

### Shape and material checks

The close view spans 0.984 m. The normal frames above span 2.48 or 2.78 m. Side views look down across the form. Neutral views remove pigmentation, silhouettes isolate occupancy and unlit views remove lighting from the material.

| Specimen | Close | High side | Neutral | Silhouette | Unlit |
|---|---|---|---|---|---|
| Granite | [![Granite, Close](sculpt/boulder-near.jpg)](sculpt/boulder-near.jpg) | [![Granite, High side](sculpt/boulder-side.jpg)](sculpt/boulder-side.jpg) | [![Granite, Neutral](sculpt/boulder-clay.jpg)](sculpt/boulder-clay.jpg) | [![Granite, Silhouette](sculpt/boulder-outline.jpg)](sculpt/boulder-outline.jpg) | [![Granite, Unlit](sculpt/boulder-paint.jpg)](sculpt/boulder-paint.jpg) |
| Trunk | [![Trunk, Close](sculpt/roots-near.jpg)](sculpt/roots-near.jpg) | [![Trunk, High side](sculpt/roots-side.jpg)](sculpt/roots-side.jpg) | [![Trunk, Neutral](sculpt/roots-clay.jpg)](sculpt/roots-clay.jpg) | [![Trunk, Silhouette](sculpt/roots-outline.jpg)](sculpt/roots-outline.jpg) | [![Trunk, Unlit](sculpt/roots-paint.jpg)](sculpt/roots-paint.jpg) |
| Arch | [![Arch, Close](sculpt/arch-near.jpg)](sculpt/arch-near.jpg) | [![Arch, High side](sculpt/arch-side.jpg)](sculpt/arch-side.jpg) | [![Arch, Neutral](sculpt/arch-clay.jpg)](sculpt/arch-clay.jpg) | [![Arch, Silhouette](sculpt/arch-outline.jpg)](sculpt/arch-outline.jpg) | [![Arch, Unlit](sculpt/arch-paint.jpg)](sculpt/arch-paint.jpg) |
| Cut slope | [![Cut slope, Close](sculpt/slope-near.jpg)](sculpt/slope-near.jpg) | [![Cut slope, High side](sculpt/slope-side.jpg)](sculpt/slope-side.jpg) | [![Cut slope, Neutral](sculpt/slope-clay.jpg)](sculpt/slope-clay.jpg) | [![Cut slope, Silhouette](sculpt/slope-outline.jpg)](sculpt/slope-outline.jpg) | [![Cut slope, Unlit](sculpt/slope-paint.jpg)](sculpt/slope-paint.jpg) |

Some fine seams on the arch still show small serrations. The procedural bark and the rock split reveal the sampling pattern at short range. Fresh cut colour is a diagnostic finish. The geographic site, cave support, game inventory and MVX shape registry remain unchanged.

## What owns the shape

The candidate is a procedural solid local to this experiment. Its four prescribed constructions have one optional subtractive edit apiece. The exact target geometry of each extraction is a piecewise affine field at the chosen pitch. The continuous authoring functions place nodes and the zero crossing cuts each simplex. Curves become facets. This does not preserve every feature of the source function. The parent shape, code version, sampling pitch and edit determine the result.

- One trial uses 128 intervals per metre, exactly 7.8125 mm or eight engine address increments. The 16 and 64 trials are separate reconstructions. Changing pitch can close joints and change mass, so these are distinct experiments. The game pitch remains open.
- At each lattice node the program evaluates either the uncut form or its difference with the spherical cutter. Six tetrahedra share a body diagonal in each cube. Adjacent cubes agree on each face diagonal. Inside means negative and exact zero nodes are displaced to +1e−10 to avoid ambiguous cuts. All crossings use a common order from solid to air. The one-inside and three-inside cases yield a triangle. Two-inside yields a planar quadrilateral split into two triangles.
- [Spatial Scene](../../engine/spatial/spatial.hpp) consumes these same triangles for ray checks. An independent local field evaluation orders the three fractional coordinates to locate the containing tetrahedron. The signed tetrahedral integrals of oriented faces give enclosed volume, first moments and vertical inertia about the centroid. Illustrative uniform densities in kg/m³ are 2,710 for the rock, 630 for wood, 2,300 for the arch and 1,850 for the slope. Cosmetic moss and surface bands have no separate physical quantity.
- The prescribed solids and clip operation come from C++ functions. The 16-byte SCL1 test checkpoint uses the [record helpers](../../engine/persistence/records.hpp) for a version, form, cut flag and checksum. It reproduces the recipe. Supply the same pitch on extraction. It stores no mesh, editable node array or material receipts. Invalid identity, cut flags, framing or checksum reject. This is a private regression record. Production model authoring still uses the [stove and shape table](../../game/presentation/inspection.cpp). No shape IDs or MVX asset formats changed.
- The cube control places full cubes around the negative samples and emits only exposed faces. It differs from the existing MVX partial shapes, which can express oriented wedges, partial heights and beveled corners. The fixture uses spatial triangles for arbitrary cuts. No equality claim applies between this experiment and a cooked MVX object.

## Measurements

Windows x64, Ryzen 7 7800X3D, LLVM MinGW C++20 `-O3 -static`, one thread. The driver ran three passes, reversing case order on the second pass. It includes evaluating the nodes, discovering mixed cells, extracting geometry, computing integrals and releasing the scratch vectors. It excludes drawing, recording and the additional correctness sweep. Each case gave the same printed volume across passes. Other development work ran on this host. Three samples establish a range, insufficient for reliable tail estimates.

| Form | 16/m cubes m³ | 16/m facets m³ | 64/m facets m³ | 128/m facets m³ | At 128/m, kg | Vertical kg·m² | Removed m³ |
|---|---:|---:|---:|---:|---:|---:|---:|
| Granite | 1.84741 | 1.89130 | 1.87854 | 1.87896 | 5,091.98 | 1,569.92 | 0.02173 |
| Trunk | 0.56348 | 0.57265 | 0.58879 | 0.58963 | 371.47 | 48.01 | 0.01522 |
| Arch | 0.96973 | 0.93521 | 0.96478 | 0.95868 | 2,204.95 | 1,043.18 | 0.01871 |
| Slope | 2.11890 | 2.21010 | 2.22232 | 2.22305 | 4,112.64 | 2,256.52 | 0.01690 |

| Form | 16/m cube / facet median ms | 64/m median ms | 128/m min / median / max ms | Fine mixed cells | Fine triangles | Full expanded MB |
|---|---:|---:|---:|---:|---:|---:|
| Granite | 2.00 / 2.72 | 113.3 | 833 / 838 / 907 | 225,779 | 1,486,600 | 107.04 |
| Trunk | 4.79 / 5.29 | 282.6 | 2,143 / 2,151 / 2,155 | 165,084 | 1,016,492 | 73.19 |
| Arch | 2.39 / 3.16 | 156.2 | 1,138 / 1,166 / 1,222 | 307,728 | 2,191,184 | 157.77 |
| Slope | 2.09 / 3.06 | 126.5 | 872 / 1,030 / 1,090 | 261,308 | 1,886,120 | 135.80 |

The transient capacities for two XZ planes are 21,648 / 332,304 / 1,319,952 B at 16, 64 and 128 per metre. The recipe instance is 8 B in this build, excluding the shared program, shape constants, checkpoint, local stack and allocator. The fine sweep still visits 15.81 or 26.30 million possible cells. It retains neither a full dense volume nor a global triangle array. Expanded MB means triangle count × 72 bytes divided by 1,000,000, a hypothetical unindexed output cost. The optional full drawing pass separately allocates 16 B per pixel across 1,152², 896², 672² and 416² sample buffers, about 44.1 MB. No GPU bandwidth, working-set peak or game frame time is inferred.

### Correctness and limits

The [tests](../../tests/sculpt.cpp) check all 14 cut sign configurations, mass integrals on a unit cube, paired edges, outward direction, cut and restore and the arch's positive clearance. The 16/m sweeps compare vertical first hits to the unmeshed interpolant. A separate 128/m test narrows a cut-rock ray to intersecting bounds and checks the signs on either side. At 128/m, 55,272 face-centre probes across the intact and cut forms gave a maximum absolute interpolated residual below 2.2 × 10⁻¹⁵. The corresponding maximum departure from the original authoring function was about 0.00976 in **field units**. These functions need not be true distance functions. Neither statistic bounds world-space geometric error against an ideal curve. The full fine shells have a small vector area residual. Exhaustive paired-edge checks ran at 16/m. The focused tests passed in a direct optimized build and with trap-mode undefined-behaviour instrumentation on the test and header implementations. The linked Release engine libraries were uninstrumented. No cross-platform claim.

The cutter removes support locally while this benchmark recomputes the whole object. It records the changed volume. Independently owned fragments, thermal state, support failure, collision response and aggregate game inventory are outside the fixture.

## A shaped storage boundary

The [existing TerrainCap](../../game/terrain/terrain_boundary.cpp) supports a separate exact shape control. Four one-metre squares meet at a centre node at 0 m. All perimeter vertices start at 1 m. Two affine triangles per square describe the floor, using the existing diagonal. The first map shows the area with positive depth at first spill. Lower one outside vertex to 0.5 m. The second map shows the resulting lower shoreline. Colours show analytical depth in a static capacity test.

| Intact lip · 1 m | Lowered lip · 0.5 m |
|---|---|
| ![Closed dish](sculpt/dish-full.jpg) | ![Dish after removing material](sculpt/dish-cut.jpg) |

The first dish holds **1 m³** at spill and reaches 0.5 m with 0.125 m³. The change removes **0.25 m³** of solid while reducing capacity at spill to **1/6 m³**. Integration subtracts each cap's solid volume from the corresponding horizontal layer. A separate 200 × 200 ray integration through Scene checks the result within 0.0002 m³. Above-capacity level requests reject. This establishes a useful single-valued floor control. No liquid owner advances in this study. Keep GEO1 for the integrated experiment until physical support, versioned excavation, multiple layers, material transfer and dynamic discharge can share a shaped boundary.

## Reproduce

From a configured Release build in the checkout, run

```powershell
cmake --build build --config Release --target sculpt_tests sculpt_bench
ctest --test-dir build -C Release -R "^sculpt$" --output-on-failure
.\build\sculpt_bench.exe | Set-Content -Encoding Ascii build/sculpt.csv
.\build\sculpt_bench.exe build/sculpt-plates
```

The last command writes lossless PPM views to the selected directory. The gallery uses reduced JPEG exports. The offline rendering and numerical checks do not demonstrate in-client rendering of these specimens.
