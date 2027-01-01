# GEO2f · Slopes, corners and fitting terrain to shapes

29 December 2026 · [Shape controls](../../examples/shape_profiles.hpp) · [Ray and volume tests](../../tests/profiles.cpp) · [Generator comparison](../profiles.cpp) · [Fit data](profiles/fit.csv) · [Bend data](profiles/bends.csv)

**Keep explicit diagonals and complete edge profiles.** For the dune, shared fractional elevations produced better geometry in less space than a restricted set of native boundary cubes. On the tower, even a fitted diagonal can bridge the intersection of two slopes. Keep the [intersection control](Mesa.md) for testing that case.

This is a headless experiment. It changes no [native cell ID](../../engine/geometry/cell_shapes.hpp), asset, survey or save. The fitted geometry alone supplies queries and volumes during each trial. The author function supplies the input and the error reference. No fitted result here replaces an existing material inventory.

## What do four corner heights describe?

Raise any subset of a unit square's four corners. Bits 0 to 3 correspond to (0,0), (1,0), (0,1) and (1,1) in XZ. Each footprint owns the material from zero up to the surface, with one half-open owner on a shared horizontal edge. A diagonal connects either corners 0 and 3 or corners 1 and 2. The two triangles partition the footprint. With 0 and 3 raised, changing the diagonal moves the centre height from 1 to 0 and changes the occupied fraction from **2/3 to 1/3**. All four exterior edges remain identical.

The tests compare the corner description against native upper clipping planes after swapping or reflecting local axes. These transforms apply only to the experiment. One raised corner with an incident diagonal agrees with shape 3. Two adjacent raised corners agree with shape 2. Three raised corners with the diagonal opposite the low corner agree with shape 8. The full cell agrees with shape 0. Shape 7 supplies the half-rise control. Empty and opposite-high arrangements have no single boundary template in this subset.

Two extruded cliff controls join a flat, shallow, ordinary and steep slope to a vertical panel, then reverse the progression. A run of one with rise √2 − 1 gives 22.5°. Swapping run and rise gives 67.5°. The binary half-rise and reciprocal give 26.565° and 63.435°. Both versions use explicit triangles for the vertical face. Sideways, downward and upward queries hit the intended faces.

## A bend can change material

Take the interpolated height `t` and connect samples of `t + b × t × (1 − t)` with straight segments. The strength `b` lies in [−1, 1]. The end heights stay fixed. A negative bend cuts a recess and a positive bend adds a bulge. For each base triangle, bands perpendicular to the gradient split the occupied support into disjoint prisms. The emitted faces describe the top of a terrain column, including any area at the zero-height datum. A convex hull across the recess would overstate its volume.

| Segments | Exposed triangles | Triangle payload | Recess fraction | Bulge fraction | Peak height error |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 2 | 144 B | 0.500000 | 0.500000 | 0.250000 |
| 2 | 6 | 432 B | 0.375000 | 0.625000 | 0.062500 |
| 4 | 14 | 1,008 B | 0.343750 | 0.656250 | 0.015625 |
| 8 | 30 | 2,160 B | 0.335938 | 0.664063 | 0.003906 |
| 16 | 62 | 4,464 B | 0.333984 | 0.666016 | 0.000977 |

Here the slope rises from 0 to 1 in X and the bend magnitude is 1. Errors compare 257 evenly spaced positions with the ideal quadratic. The C++ descriptor occupies 16 bytes. The table counts raw double-precision triangle payload if expanded. It excludes indices, materials and renderer buffers. Changing the segment count changes the physical volume. For lossless refinement, retain each existing linear segment and subdivide it in place. Sampling the ideal curve again requires an explicit material change.

**Neighbour agreement.** The two sides must agree at the union of all edge breakpoints. Between these points both sides are linear, so this test also covers the intervals. The tests reject incompatible two- and four-segment curves even where the endpoints agree. They also test a matching edge against its subdivided coordinate sequence. Full coarse-to-fine cell reconstruction remains open.

**Independent checks.** The suite covers 16 masks × two diagonals × five segment counts × five strengths × four side lengths (7.8125 mm, 125 mm, 1 m and 4 m). Across 3,200 cases, 259,200 vertical [Scene](../../engine/spatial/spatial.cpp) rays check explicit triangles against direct evaluation. Winding, projected area, complemented heights and cubic volume scaling are checked separately. The volume oracle integrates the linear triangle and adds the bend integral for each non-flat triangle. For a unit footprint each such triangle contributes an extra `b × (1 − 1/n²) / 12` at n segments. The profile tests use an absolute tolerance of 1e−10 after normalization.

## Generator fitting

The [dune and tower](../../examples/red_basin.hpp) are isolated over a 24 m square with base Y = 0. The dune uses width and reach 9 m and height 1.25 m. The tower uses the foreground buttress dimensions, radius 3.1 m, rise 7.4 m and skew −0.32. Both centres are displaced to (12.125, 11.875) m. Compare 0°, 30° and 45° at horizontal pitches 1, 0.5 and 0.25 m. The narrow test covers one material beneath a single surface.

| Method | Retained description | Limits |
| --- | --- | --- |
| Templates | One byte of whole cubes below one byte of boundary mask per column. Query the actual native planes. | Round shared heights to the cube pitch. Reject the whole fit if a footprint spans multiple levels or needs opposite highs. |
| Compact | One byte per shared station at 1/16 m intervals. Fixed diagonal. | The nonnegative local height must fit in 15.9375 m after rounding. |
| Fixed | Two bytes per shared station at 1/1024 m intervals. Fixed diagonal. | Local height must fit in 16 bits after rounding. |
| Adaptive | Fixed plus one diagonal byte per footprint. | Choose the smaller absolute error at the footprint centre. Ties keep the original diagonal. |

Each column under the fitted surface contributes its actual volume. Integrate linear pieces by triangle averages and native pieces by their template volumes. Cross-check both with the four triangles connecting each edge to the measured centre. This fan covers either diagonal exactly. Test adjacent columns at both endpoints and midpoint on every edge. The fitted edges in this comparison are straight. The bend experiment above needs the stronger breakpoint test.

### Measured examples

0° cases. Time columns give median CPU microseconds for generation, a complete sweep of 66,049 height queries and one volume integration.

| Formation | Pitch | Fit | Peak error | Volume error | Retained B | Build µs | Query µs | Volume µs |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dune | 1 m | Templates | 489 mm | −18.071 m³ | 1,280 | 8.9 | 219.6 | 0.5 |
| Dune | 1 m | Compact | 68 mm | −0.050 m³ | 753 | 8.9 | 426.5 | 1.1 |
| Dune | 1 m | Fixed | 61 mm | −0.015 m³ | 1,378 | 8.5 | 413.6 | 1.0 |
| Dune | 1 m | Adaptive | 47 mm | −0.006 m³ | 1,954 | 14.2 | 416.1 | 1.0 |
| Tower | 0.25 m | Templates | 682 rejected footprints | — | 18,560 | 108.6 | — | — |
| Tower | 0.25 m | Compact | 353 mm | −0.071 m³ | 9,537 | 77.7 | 419.5 | 18.6 |
| Tower | 0.25 m | Fixed | 343 mm | +0.005 m³ | 18,946 | 71.8 | 408.7 | 15.0 |
| Tower | 0.25 m | Adaptive | 342 mm | −0.035 m³ | 28,162 | 127.7 | 419.4 | 15.7 |

- **Native template coverage.** All nine dune fits succeeded. The template path answered the first dune sweep fastest, partly because only 36 of 576 columns had shaped tops. All nine tower fits failed, even at the finest pitch. Decreasing the size of a cube also shortens its available vertical rise. A stack with several shaped cubes per column could handle additional cases and needs separate continuity checks.
- **Diagonal selection.** At 45° and 1 m on the dune the adaptive diagonal improved peak error from 77 to 36 mm, yet absolute volume error grew from 0.000042 to 0.162 m³. Use the centre rule only as an approximation during generation. It cannot authorize reinterpreting existing stock.
- **Limits of the evidence.** The 63 complete fits have no overhangs, inclined materials, edits or prior state. These results leave arbitrary compound cells, mixed-resolution neighbours, persistent edits and GPU profile cost open. The test compares parameterized corners and a restricted native subset. It does not rank the full native shape library.

### Reproduction

Windows Release, LLVM MinGW, Ryzen 7 7800X3D. Medians of 13 calls. Construction includes generation, rounding, array allocation and destruction. Validation of the completed surface runs separately. Retained bytes include the fit object and all vector capacities. Templates temporarily need the additional shared station buffer listed under `scratch_B`. Rejected rows count the partially built arrays and omit physical results. Memory figures exclude allocator overhead, stack, process and GPU resources.

Height errors use a 257 × 257 midpoint sweep. Signed volume error is fitted minus the generated reference estimated by 1,024 × 1,024 midpoint samples. The largest absolute change from the 512 × 512 estimate was 0.000477 m³. This is a convergence check without a rigorous error bound.

```powershell
cmake --build build --target profiles_tests profiles_bench
.\build\profiles_tests.exe
.\build\profiles_bench.exe
.\build\profiles_bench.exe --bends
```
