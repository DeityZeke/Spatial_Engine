# Bed intersections and stacked passages

29 December 2026 · [Strata](../../game/terrain/strata.cpp) · [Passage](../../game/terrain/rock_passage.cpp) · [Basin](../../examples/basin_site.hpp)

## What owns the rock

For each nonuniform terrain triangle the two potential solid intervals are [bottom, floor) and [soffit, crest). GEO2's original recipe keeps the base and cap material attached to that horizontal cell. The new option gives a chart its own ordered list of horizontal bed bases. A point in solid belongs to the highest bed base at or below its elevation. Two charts sharing the same beds can expose a continuous seam despite having different revision histories. The terrain surface and cut history stay independent of this choice.

A face can intersect several beds. Its representative material is taken at the centroid. A ray hit resolves the actual contact height on the solid side, including the case where a horizontal top lies precisely on a bed boundary. A preview that paints an entire triangle with its representative colour loses this distinction. The [bed tests](../../tests/rock_beds.cpp) sample both sides of the crossing and the boundary itself.

## Integrated amounts

Sort the three heights of a linear surface as a ≤ b ≤ c. To integrate the part above Y, the following values are **mean heights** over its projected triangle.

| Range | Mean height above Y |
|---|---|
| Y ≥ c | 0 |
| b ≤ Y < c | (c − Y)³ / (3(c − a)(c − b)) |
| a < Y < b | (a + b + c − 3Y) / 3 + (Y − a)³ / (3(c − a)(b − a)) |
| Y ≤ a | (a + b + c − 3Y) / 3 |

The cubic terms follow from two edge ratios and the mean height of a triangular wedge. Flat edges use branches that avoid the zero denominator. Subtract the lower graph from the upper graph and multiply by projected area to get the volume above a bed plane. Each successive bed receives the difference across its two planes. The same operation on an edit's old and new triangles allocates removed stock by material. Only incident triangles contribute. When a roof pinches out in a bedded chart, lowering its floor leaves the adjoining roof surfaces in place to prevent unaccounted material changes.

An independent check clips the **closed shell** against the bed planes and integrates signed tetrahedra with their common vertex in the clipping plane. Artificial sides and base exist only for this accounting check. At the shared region boundary those sides include separate rock spans and leave the passage open. The tests pair directed shell edges, check per-material retained plus removed volume, mass, heat capacity and energy, and repeat the checks after recovery and undo. They also restore a fixed 44-byte historical GEO2 checkpoint. Layer, boundary and owner changes participate in the new recipe signature.

## Independent checks

| Test | Result |
|---|---|
| One metre pyramid split halfway down | 0.125 m³ coal and 0.875 m³ shale |
| Three 0.875 m cuts into a sloping floor, ceiling and top | 2.625 m³ transferred, 40.875 m³ retained |
| Plug through an intact reference wall | 11 m³ per half, 22 m³ total |
| Same opening through a partially occupied wall with inclined top and a pre-existing cavity | 12 − 1/12 m³ transferred |
| Dry basin plug | 16.75 m³ sandstone, 3.75 m³ limestone and 1.50 m³ shale, or 52,360 kg |

The [passage tests](../../tests/passage.cpp) compare the five pre-existing [native shape 5 tangent planes](../../engine/geometry/cell_shapes.hpp) to both shoulders of the upper passage. Shape 2 supplies its mirrored straight chamfers through the reversible wall. The intact reference uses a 6 × 6 m rounded section, radius 1.5 m, extending 17 m on each side of the web. Its independent section integral gives about 1,192.01 m³ removed. Real portal slopes change that amount. The plug calculation uses a 3 × 4 m section with two 1 × 1 m triangular corners removed and 2 m thickness.

The basin test checks a lower gap under the upper passage, a material seam crossing the region boundary, two isolated local edits, an unobstructed line through the opened web and restoration in both region orders. An eye or lamp in the closing space rejects the return. A valid individual chart record containing a cut in the protected corridor fails district restore.

## Reproduction and scope

```powershell
cmake --build build --config Release --target rock_beds_tests passage_tests
ctest --test-dir build -C Release -R "^(rock_beds|passage)$" --output-on-failure
```

Local Windows x64 Release checks use floating-point arithmetic with explicit tolerances. The geometric integrals are analytical. The models retain horizontal beds and one shaped cross-passage with a protected footprint. The evidence covers solid and void geometry, blocked and clear sight lines, local material changes and recovery. It leaves arbitrary vein orientation, overlapping cuts within the corridor, structural response, fluid conveyance and gas exchange open.
