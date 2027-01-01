# G1a · Compatible modular sections

1 January 2027 · Windows x64 Release · 0.1.6:0 · [Research question and terrain precedent](../../../../docs/research/Modular_Profiles.md) · [Brush](../../../../tools/voxel_modular.hpp) · [Executable checks](../../../../tests/modular_profiles.cpp)

![Measured upper faces of three modular disks and three ways to build the same tube](sections.svg)

The diagram projects the upper cap of each occupied [preview hull](../../../../tools/voxel_preview.inl) directly from the test objects. Its colours label pieces. The pale lines show cell boundaries and have no occupied width. Each column in the upper row uses its own scale. The lower row holds the pitch, diameter and wall setting fixed.

## What improved

At furniture scale, the main improvement was **consistency of direction**. The first tube and disk examples below use the C3i per-cell fitter. Their corresponding G1a rows use repeated shallow slopes and diagonals. Every sampled modular exterior turns in one direction. Straight pieces line up. The circular target remains an approximation. A precision bore needs its own error budget.

| Section | Sampled normal runs | Backward turns | Peak adjacent radius change | Mean absolute radius error | Maximum radius error | Occupied area |
|---|---:|---:|---:|---:|---:|---:|
| 26 tube, fitted | 126 | 44 | 0.294 | 0.067 | 0.258 | 151.496 |
| 26 tube, modular | 16 | 0 | 0.010 | 0.114 | 0.339 | 162 |
| 52 disk, fitted | 234 | 92 | 0.377 | 0.066 | 0.395 | 2,125.600 |
| 52 disk, modular | 16 | 0 | 0.023 | 0.258 | 0.509 | 2,110 |

[Raw measurements](profile.csv) include the centre-selected cube control and bore results. Lengths here are cells. Areas are square cells. The query fixture fires 2,048 equally spaced rays per outline, offset from lattice seams. Outside probes point inwards. Bore probes start in the central opening. The first-hit face supplies a planar normal. A run ends when successive normal dot products fall below 0.99999. The reversed winding count uses the sign of the planar cross product and a 0.00001 tolerance. Each loop includes the closing join. Peak adjacent change measures successive radii at this angular spacing. Very short faces can be missed. The modular run count also has to match the reference polygon. Individual native cell faces and GPU draw calls are separate counts.

## Vocabulary, joins and scaling

The [geometry service](../../../../engine/geometry/cell_shapes.hpp) retains all 15 earlier shapes. The six additions are a high half of a 1:2 ramp, a quarter disk, a three-cell disk's side and corner, a simplex and a trihedral bevel. Each is one canonical set of half spaces with 24 available orientations. Radius, tint, orientation, repeated part and derived face are separate from shape identity.

- Diameter two uses four copies of a quarter of an inscribed 16-gon. Diameter three translates the same outer support lines to four side and four corner cells around a cube. Occupied area scales by 2.25. At a depth of six cells their measured volumes are 18.369 and 41.330 cubic cells respectively.
- From diameter four the brush searches integral shallow-run count B and diagonal-run count C. A = D/2 − 3B − C sets the leading and trailing axial run. An odd diameter puts two half runs across the middle cell. Shallow runs start at D = 7. At D ≥ 9 each quadrant includes all five directions. Candidate selection minimizes the worst radial deviation of vertices and supporting lines under these constraints. It preserves the owner's 10-cell example exactly.
- A tube reverses the inner boundary. Its setting subtracts twice the wall value from the outside diameter. The minimum wall setting is two and the minimum bore is four. A flat can be closer to the bore than the nominal setting. An arch or grip selects half of the same even-diameter tube and extrudes it. The straight ends are available for attachment.
- A rim is a single chamfer course on an octagon. A tapered rod carries that section through an arbitrary straight length followed by a 1:1 taper over the wall setting. A knob intersects three orthogonal octagonal extrusions. These families use integral offsets. A 16-direction column and an octagonal cap can form a visible ledge. Match sections for flush joins.

| Diameter | Distinct templates | Occupied placements | Exterior facets | Area | Mean radius error | MVX bytes |
|---:|---:|---:|---:|---:|---:|---:|
| 2 | 1 | 4 | 16 | 3.061 | 0.013 | 1,384 |
| 3 | 3 | 9 | 16 | 6.888 | 0.019 | 1,426 |
| 4 | 2 | 16 | 8 | 14 | 0.110 | 1,458 |
| 8 | 3 | 60 | 12 | 52 | 0.068 | 1,624 |
| 10 | 4 | 88 | 16 | 78 | 0.044 | 1,696 |
| 16 | 4 | 216 | 16 | 202 | 0.107 | 1,888 |
| 25 | 4 | 517 | 16 | 491 | 0.124 | 2,248 |
| 32 | 4 | 832 | 16 | 798 | 0.184 | 2,500 |
| 64 | 4 | 3,244 | 16 | 3,178 | 0.331 | 5,153 |
| 128 | 4 | 12,892 | 16 | 12,766 | 0.619 | 14,493 |

All table entries describe a single layer. Multiply area by extrusion depth in cells and divide by the cube of cells per metre for cubic metres. A tube's actual material volume uses its accepted area difference. Nominal circle area cannot determine the transfer. The four templates at larger sizes are cube, diagonal wedge and the two halves of a shallow run. The disk at 128 cells reaches 1.304 cells of sampled peak radial error. Increasing diameter alone cannot remove this facet error.

[Parameterized controls](controls.csv) instead retain one quadrant's line normals and mirror radial queries into it. At diameter two the 8, 16, 32 and 64 facet controls measured peak shortfalls of 0.07612, 0.01921, 0.00481 and 0.00120 cells. The normal arrays require 32, 64, 128 and 256 payload bytes respectively, excluding metadata. Only the 16-facet compact profile was implemented as occupied native sections. The analytic controls answer central radial queries and have no world placement, clipping, editing or rendering contract. Their timings cannot predict a complete assembly's cost.

## Verification

The [test](../../../../tests/modular_profiles.cpp) integrates triangular faces of preview hulls and compares the signed volume with the actual game clipper. Whole-outline controls derive area from four oriented polygon sectors and intersection distance from the support lines. Every solid diameter from 2 to 256 and each two-cell wall from 8 to 256 is checked for area. The support-gap sweep covers every admissible bore and verifies separation of at least √2 along all facet directions. This prevents two independently clipped boundaries from entering the same open unit square. Native cells partition their domain without positive-volume overlap.

Across the representative 3D cases the test checks all 24 rotations. It compares vertices of adjoining occupied caps against their opposing faces in both directions, including transitions across negative chunk boundaries. The taper oracle integrates the narrowing square minus four corner triangles. The knob oracle uses inclusion and exclusion of the three diagonal cuts per octant. Each object round-trips through MVX. Local removal and undo must restore byte identity and agree with full boundary preparation. Bounds, wrong proportions, unsupported bores, excess placement volume and invalid rotations are rejection controls. This scope leaves arbitrary mesh seams and whole-model support to their respective owners.

## Shape fidelity in three dimensions

The [knob comparison](knobs.csv) shoots 2,048 approximately equal-area directions from outside using a golden-angle sequence. Each modular hit must agree with direct intersection against six axial and twelve diagonal support planes. The legacy controls use the existing ellipsoid centre mask and a stack of C3i fitted disks at the nearest even diameter of each layer midpoint. The latter is a composition of the old cylinder brush. Tests use a common centre across all layers and count occupied native cells. These synthetic objects have a different chunk alignment from the saved art.

| Diameter | Ideal volume | Knob volume | Knob mean / peak error | Fitted layer mean / peak | Cube mask mean / peak |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 4.189 | 2 | .222 / .293 | .174 / .490 | .221 / .715 |
| 6 | 113.097 | 120 | .115 / .434 | .212 / .705 | .251 / .720 |
| 18 | 3,053.63 | 3,882 | .730 / 2.161 | .214 / .678 | .233 / .780 |

At diameter two a single template supplies all eight octants, with substantial underfill. At diameter six the knob had the smallest sampled radial errors. At eighteen the four-template knob has 27.1% excess volume against a sphere. It works as a deliberate brass facet design. For a closer sphere at that size, stacked fitting is a better starting point. The stored quantity and mass always use the occupied knob.

## Costs

Times are median microseconds from 31 warmed iterations of each headless operation. The [CSV](profile.csv) also includes P95, placement counts and inner and outer radial statistics. Authoring creates the brush, applies all occupied words, and destroys the temporary object. Preview derives the whole boundary. Editing removes one targeted cell and undoes that removal with the editor's normal boundary path. Ray time divides the total for an outside sweep by 2,048. It excludes normal classification.

| Case | Author | Preview | Edit and undo | Ray | Author allocations | Requested bytes |
|---|---:|---:|---:|---:|---:|---:|
| 2 disk, modular | 1.2 | 7.9 | 23.6 | 0.058 | 6 | 66,396 |
| 3 disk, modular | 1.3 | 8.3 | 19.7 | 0.055 | 6 | 66,396 |
| 26 tube, fitted | 129.8 | 17.6 | 38.1 | 0.061 | 14 | 69,608 |
| 26 tube, modular | 8.7 | 14.9 | 32.7 | 0.054 | 6 | 66,396 |
| 52 disk, fitted | 333.2 | 79.1 | 61.8 | 0.065 | 26 | 274,808 |
| 52 disk, modular | 34.9 | 76.1 | 41.4 | 0.061 | 18 | 263,484 |
| 128 disk, fitted | 2,023.7 | 470.6 | 509.8 | 0.074 | 70 | 1,052,184 |
| 128 disk, modular | 434.8 | 471.3 | 516.5 | 0.071 | 62 | 986,140 |

The transient modular brush retains dimensions and runs in constant space. Saving a finished object still materializes ordinary cells. The centred test crosses the X and Z chunk seams, so both compact disks retain four 16 KiB blocks before serialization. Moving the same disk wholly into one block would change that comparison. Allocation counts cover ordinary C++ requests during the measured operation and exclude allocator overhead, retained caches, operating system memory, GUI display and GPU work. The results favour this brush for authoring coherent facets. Preview and local edits still depend on the expanded object. The largest disk did not show a faster edit.

[Diagonal collision and volume sweep](outlines.csv) · [Release](release.txt) · [Debug](debug.txt). The perimeter sums the four polygon quadrants. Inward and outward errors are nonnegative sampled distances from the target radius. Each pair times one player-box hit and one miss. The closest box corner lies 0.1 cell to either side of the diagonal support inside the broad bounds. The actual static display walker runs its shaped-cell clipping query. The volume pass sums cached fractions by traversing every occupied chunk. The two timing columns give median and P95 microseconds for 101 warm iterations. This isolates the display query and excludes movement, terrain and the workshop guide.

## Reproduce

Build the Release target `modular_profiles_tests` with game tests enabled. The default run checks correctness. In PowerShell, capture text with explicit encoding.

```powershell
.\build-g-profiles\modular_profiles_tests.exe
.\build-g-profiles\modular_profiles_tests.exe --profile | Set-Content profile.csv -Encoding ascii
.\build-g-profiles\modular_profiles_tests.exe --controls | Set-Content controls.csv -Encoding ascii
.\build-g-profiles\modular_profiles_tests.exe --knobs | Set-Content knobs.csv -Encoding ascii
.\build-g-profiles\modular_profiles_tests.exe --outlines | Set-Content outlines.csv -Encoding ascii
.\build-g-profiles\modular_profiles_tests.exe --diagram | Set-Content sections.svg -Encoding ascii
```
