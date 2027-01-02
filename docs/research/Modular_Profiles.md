# G1a · Compatible boundary profiles

[G1f section experiment](../../benchmarks/results/g1f/README.md) compares the real quantized field against independent disks over four orientations and four offsets. Narrow branches lose their centreline in this representation. Local taper and native component frames are useful for close inspection. The results leave the regional representation decision open.

[Campaign 01](../Spatial_Engine_Game_First_Roadmap.md) · [Owner assignments](../todo/Outstanding_Work.md) · [Authoring guide](../Make_Voxel_Object.md) · [Measured profile cases](../../benchmarks/results/g1a/profiles/README.md)

**IN-19.** Can repeated geometric sections form a more coherent perimeter than independent local fits at the same pitch? Compare the original cube stamp, the [C3i fitter](../../tools/voxel_profiles.hpp) and assemblies of compatible runs. The owner observed stepping even where the C3i sampled mean radial error had fallen. Hold nominal dimensions, pitch, materials, view and illumination constant where possible. Measure directional reversals, endpoint agreement, worst radial error, cavity, true occupied volume and the cost of working with the model. A single average error cannot certify the silhouette.

## Recovered terrain construction

The C++ history at [fed0fb6](https://github.com/DeityZeke/Spatial_Engine/commit/fed0fb6e03e4973b3ce971d41baabff121510d63) contains the [GEO2f slope comparison](../../benchmarks/results/Profiles.md). The closest implementation of the owner's S-curve idea is the [extruded cliff test](../../tests/profiles.cpp), function `cliff`. There is no need for a historical native shape named S-curve to reconstruct that comparison. The fixture joins nine straight sections and extrudes them across an explicit depth. Each section has two triangles. The vertical panel is genuine geometry. Horizontal, downward and upward probes check the join sequence.

| Section, lower terrace to upper terrace | XY increment | Heading at k = ½ | Heading at k = √2 − 1 |
| --- | --- | ---: | ---: |
| Flat | (1, 0) | 0° | 0° |
| Shallow | (1, k) | 26.565° | 22.5° |
| Diagonal | (1, 1) | 45° | 45° |
| Steep | (k, 1) | 63.435° | 67.5° |
| Wall | (0, 1) | 90° | 90° |
| Steep, diagonal, shallow, flat | Repeat the first four increments in reverse order | 63.435° to 0° | 67.5° to 0° |

The rise is 5 + 2k and run is 6 + 2k. The change in turning direction makes this an S-shaped ascent. A convex perimeter uses the monotone part, then carries the turn forward into the next quarter. Reversing the order again would introduce an unintended inflection. The older [terrain profile](../../examples/shape_profiles.hpp) also supports a different construction. It subdivides the height function t + b·t·(1−t) above two base triangles. This gives a recess or bulge with fixed endpoints. Its diagonal still matters. Two opposite high corners admit volumes of ⅓ and ⅔ in a unit footprint with identical edge heights.

The [stacked-fit follow-up](../../benchmarks/results/Stack_Fit.md) at [c83f9b7](https://github.com/DeityZeke/Spatial_Engine/commit/c83f9b72dd48aaa38f08ace96f80ce16618f28dd) shows why independent slope copies can fail. Repeating a one-metre wedge in four vertical cells can preserve the sum of volumes and place the material at the wrong height. Clip the agreed run to its cells. A half-rise in the first cell requires its continuation from half to full height in the second. Check both against one line. [LAND-12](../Capability_Inventory.md#terrain-and-geology) remains a terrain control. Asset work gives it no additional world coverage.

## Compact geometry and analytical controls

The [modular brush](../../tools/voxel_modular.hpp) places oriented [native sections](../../engine/geometry/cell_shapes.hpp) on the cross-section. The diagrams label shape IDs before orientation. `Q` denotes quarter 16, `S` side 17, `C` corner 18 and `■` an ordinary full cell. The table below gives analytical controls independent of the cell clipper.

```text
      two                 three
    ┌───┬───┐           ┌───┬───┬───┐
    │ Q │ Q │           │ C │ S │ C │
    ├───┼───┤           ├───┼───┼───┤
    │ Q │ Q │           │ S │ ■ │ S │
    └───┴───┘           ├───┼───┼───┤
                        │ C │ S │ C │
                        └───┴───┴───┘
```

For a regular inscribed polygon with n facets at radius r, the total area is nr² sin(2π/n)/2. The maximum radial shortfall at a facet midpoint is r(1−cos(π/n)). At diameter two, r = 1. Only the 16-facet case below describes the compact brush. The other rows compare idealized subdivisions. See the [geometry trials](../../benchmarks/results/g1a/profiles/README.md) for measured query costs and the distinction between numerical and placed controls.

| Exterior facets | Lines per quarter | Area in square cells | Maximum radial shortfall in cells | Area deficit relative to disk |
| ---: | ---: | ---: | ---: | ---: |
| 8 | 2 | 2.82843 | 0.07612 | 9.97% |
| 16 | 4 | 3.06147 | 0.01921 | 2.55% |
| 32 | 8 | 3.12145 | 0.00482 | 0.64% |
| 64 | 16 | 3.13655 | 0.00120 | 0.16% |

The three-cell cross-section inscribes the same 16 directions at radius 1.5. Its expected area is 6.88830 square cells. The two outer lines covering each side cell meet on the axial midpoint. Across the unit width of the side, each descends with slope magnitude tan(π/16) for half a cell. The area per side is 1 − tan(π/16)/4 ≈ 0.95027. Subtracting the full centre and four sides leaves 0.52180 per corner. The two-cell quarter instead occupies 0.76537. Replacing a three-cell corner with that quarter would put material outside the agreed perimeter.

## Paper control for ten cells

This is an analytical check of the proposed run lengths, independent of a brush's size selection. Use a radius of five cells. From the top to the right, successive positions are (0,5), (1,5), (3,4), (4,3), (5,1) and (5,0). The two shallow runs of length one advance by half a cell each. Exchanging the axes gives the steep section. Four quarter turns and merging collinear ends give 16 exterior facets. Trapezoids under one quadrant sum to 5 + 9 + 3.5 + 2 = 19.5 square cells. The full area is **78**, compared with 25π for the ideal disk. For pitch h and depth n cells the solid volume is 78nh³. A bore needs its own inner boundary and a disjoint wall.

The farthest vertex is at √26 and the nearest face is at 11/√5. The radial range is 4.91935–5.09902 cells, despite the area differing from the disk by only about 0.69%. Scaling these positions preserves relative error and increases absolute error. Repeating the horizontal run alone changes proportions. Compact, odd and larger diameters require their own measured comparison. Do not infer a perfect circle or a universal tolerance from this example.

For larger diameters the implemented quadrant has an axial run A, B copies of (2,−1), C copies of (1,−1), B copies of (1,−2) and the reflected axial run. A + 3B + C must equal the radius. The brush searches integer B and C under its minimum-run constraints. The axis absorbs a half unit at odd diameters. The score compares the worst outward vertex excess and inward supporting-line shortfall. A matching rotated pair of low ramp 7 and high ramp 15 carries the 1:2 line across a cell join. Repetition adds placements of existing sections. Straight segments meeting without a change of direction count as one visual facet.

For a hollow assembly, take the same support directions for both concentric outlines. At radius r the distances along the axis, the unit (1,2) direction and the unit diagonal are r, (A+2r)/√5 and (A+B+r)/√2 respectively. Compare the outer minus inner supports along **all three** directions and their reflections. A difference of at least √2 everywhere suffices to prevent both perimeters cutting the open interior of one unit square. The square has diameter √2. For example, the twelve-cell outline (A,B,C) = (1,1,2) and eight-cell bore (1,1,0) differ by 2, 4/√5 and √2 respectively. Two cells of nominal wall here give less than two cells of perpendicular thickness at a bevel. Use the actual clipped volume for material.

At larger radii, judge the accepted straight runs against the silhouette and the nominal curve separately. In the [128-cell control](../../benchmarks/results/g1a/profiles/README.md), coherent runs remove the sampled backward turns, yet increase mean absolute radial error from about 0.07 to 0.62 cells. For a precision bore or mating part, set a dimensional tolerance first. If the large-scale deviation is visible on the reference objects, compare a second direction between the axial and shallow runs before adding finer uniform detail. Require a new seam, volume, editing and timing comparison at the same dimensions.

## Compatibility checks

- For piecewise linear edges, `Profile::joinsEast` evaluates heights at the union of both edge breakpoint sets in the same direction. Equality there implies equality within each linear interval. A reflected edge can require reversing the parameter. The [seam cases](../../tests/profiles.cpp) include mismatched bend and subdivision despite matching endpoints.
- For volumes, compare the occupied section on each side of a shared face in one frame. Test equality where material continues and the intended open portion where it ends. Curvature can have deliberate corners. A closed loop must preserve intended winding, extent and cavity. Positive overlap needs rejection or a defined single-owner union. Boundary contact alone has no volume. See [contact and traversal](../Spatial_Addressing_and_Query_Contracts.md#4-contact-intersection-and-traversal-semantics).
- Check [native occupancy](../../engine/geometry/cell_shapes.hpp), integrated volume and ray hits against an independent cross-section. Use [G1a cases](../../tests/modular_profiles.cpp) alongside the [C3i controls](../../benchmarks/results/c3i/maker/README.md). Distinguish analytic error against the requested form from conservation of the accepted cells. A rendered normal or smoothed colour carries no volume.
- Preserve accepted geometry across save and reopen without the component source. Keep component placement, derived faces, material binding and in-world edits distinct. Recheck [GEO-06, GEO-07, GEO-08 and GEO-11](../Capability_Inventory.md#geometry-and-editable-assets) against their original controls. Shape authoring by itself never establishes a new in-world cut or receipt.
- As a later comparison, retain an unchanged analytic section or assembly with explicit editing ownership and refine only changed regions. Compare footprint, preparation, targeting, hot edits, display and restart against the same final occupied model. A small recipe alone does not establish a lower total cost.

## Botanical consumer

The supplied [modular botanical proposal](../Modular_Shared_Botanical_Geometry.md) distinguishes a reusable shape, its placement in a specimen, a persistent specimen and a prepared display group. Campaign 01 can test a tapered stem, blade or petal and a second arrangement through the maker. Keep attachment position, local direction and scale reproducible. A visible petal of about 1/256 m is an art reference. Physical thickness, mass and aerodynamic response need explicit definitions. If a later consumer accepts nonuniform scale, require transformed normal and inertia checks, volume scaling by the absolute determinant and unique ownership where a collar intersects a branch.

Campaign 05 compares whole prepared specimens, repeated references and grouped assemblies at equal coverage and visual error. Preserve seed, species recipe and stable part identity through reordering. A patch can contain independent plants, a common root or a colony. A draw batch cannot decide which. Campaign 07 tests support loss, subtree transfer and recovery with the existing timber controls. Keep [IN-16 and IN-17](Comparative_Research_Register.md#internal-experiments) open until those comparisons. A single flower model cannot establish either result.
