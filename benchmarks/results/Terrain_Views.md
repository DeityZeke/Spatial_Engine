# Survey in pictures

[Measurements and limits](Terrain_Refinement.md) · [Try these views](../../games/clearing/README.md#terrain) · [Camera sequence](../../client/diagnostics/terrain_study.inl) · [Per-frame trace](2026-12-28-terrain-tour.csv)

Both games ran the same route at 1920 × 1080. These exports compare Microvoxel at `0bc24fe` and after refinement. Select a picture to open its 800 × 450 preview. Run the tour for lossless full frames. The comparison isolates the combined change at matching poses, with the same seed and lens. The differences include geometry, materials and light.

## Sites

Watch the grass climbing the slope, the lighter sand, the shoulder of the cliff and the opening in the hillside. The copper and section views check what stays familiar. Stair steps remain at some interior material boundaries. The coarse gap view can leave small dark spots in a distant valley.

| View | Initial survey | Refined survey |
|---|---|---|
| Valley from the ridge | [![Initial Valley from the ridge](terrain/original-ridge.jpg)](terrain/original-ridge.jpg) | [![Refined Valley from the ridge](terrain/refined-ridge.jpg)](terrain/refined-ridge.jpg) |
| Aerial relief | [![Initial Aerial relief](terrain/original-high.jpg)](terrain/original-high.jpg) | [![Refined Aerial relief](terrain/refined-high.jpg)](terrain/refined-high.jpg) |
| Hillside at eye level | [![Initial Hillside at eye level](terrain/original-grass.jpg)](terrain/original-grass.jpg) | [![Refined Hillside at eye level](terrain/refined-grass.jpg)](terrain/refined-grass.jpg) |
| Dry lake bed | [![Initial Dry lake bed](terrain/original-bed.jpg)](terrain/original-bed.jpg) | [![Refined Dry lake bed](terrain/refined-bed.jpg)](terrain/refined-bed.jpg) |
| Across the fault | [![Initial Across the fault](terrain/original-fault.jpg)](terrain/original-fault.jpg) | [![Refined Across the fault](terrain/refined-fault.jpg)](terrain/refined-fault.jpg) |
| Rock face | [![Initial Rock face](terrain/original-rock.jpg)](terrain/original-rock.jpg) | [![Refined Rock face](terrain/refined-rock.jpg)](terrain/refined-rock.jpg) |
| Entrance from the approach | [![Initial Entrance from the approach](terrain/original-approach.jpg)](terrain/original-approach.jpg) | [![Refined Entrance from the approach](terrain/refined-approach.jpg)](terrain/refined-approach.jpg) |
| Threshold | [![Initial Threshold](terrain/original-mouth.jpg)](terrain/original-mouth.jpg) | [![Refined Threshold](terrain/refined-mouth.jpg)](terrain/refined-mouth.jpg) |
| Chamber and vein | [![Initial Chamber and vein](terrain/original-cave.jpg)](terrain/original-cave.jpg) | [![Refined Chamber and vein](terrain/refined-cave.jpg)](terrain/refined-cave.jpg) |
| Copper seam | [![Initial Copper seam](terrain/original-ore.jpg)](terrain/original-ore.jpg) | [![Refined Copper seam](terrain/refined-ore.jpg)](terrain/refined-ore.jpg) |
| After two removals | [![Initial After two removals](terrain/original-cut.jpg)](terrain/original-cut.jpg) | [![Refined After two removals](terrain/refined-cut.jpg)](terrain/refined-cut.jpg) |
| Same cuts in cells view | [![Initial Same cuts in cells view](terrain/original-cells.jpg)](terrain/original-cells.jpg) | [![Refined Same cuts in cells view](terrain/refined-cells.jpg)](terrain/refined-cells.jpg) |
| Section | [![Initial Section](terrain/original-section.jpg)](terrain/original-section.jpg) | [![Refined Section](terrain/refined-section.jpg)](terrain/refined-section.jpg) |

## One hillside at eight distances

Distances are measured along the sight line to a fixed point on the original relief. Ground along the ray can obscure that point. Compare how the older close hillside breaks into stripes. The latest view retains a more continuous slope with a fine grain near the camera.

| View | Initial survey | Refined survey |
|---|---|---|
| 1 km | [![Initial 1 km](terrain/original-slope1000.jpg)](terrain/original-slope1000.jpg) | [![Refined 1 km](terrain/refined-slope1000.jpg)](terrain/refined-slope1000.jpg) |
| 500 m | [![Initial 500 m](terrain/original-slope500.jpg)](terrain/original-slope500.jpg) | [![Refined 500 m](terrain/refined-slope500.jpg)](terrain/refined-slope500.jpg) |
| 250 m | [![Initial 250 m](terrain/original-slope250.jpg)](terrain/original-slope250.jpg) | [![Refined 250 m](terrain/refined-slope250.jpg)](terrain/refined-slope250.jpg) |
| 100 m | [![Initial 100 m](terrain/original-slope100.jpg)](terrain/original-slope100.jpg) | [![Refined 100 m](terrain/refined-slope100.jpg)](terrain/refined-slope100.jpg) |
| 50 m | [![Initial 50 m](terrain/original-slope50.jpg)](terrain/original-slope50.jpg) | [![Refined 50 m](terrain/refined-slope50.jpg)](terrain/refined-slope50.jpg) |
| 20 m | [![Initial 20 m](terrain/original-slope20.jpg)](terrain/original-slope20.jpg) | [![Refined 20 m](terrain/refined-slope20.jpg)](terrain/refined-slope20.jpg) |
| 5 m | [![Initial 5 m](terrain/original-slope5.jpg)](terrain/original-slope5.jpg) | [![Refined 5 m](terrain/refined-slope5.jpg)](terrain/refined-slope5.jpg) |
| 1 m | [![Initial 1 m](terrain/original-slope1.jpg)](terrain/original-slope1.jpg) | [![Refined 1 m](terrain/refined-slope1.jpg)](terrain/refined-slope1.jpg) |

## Crossing the former transition

Frames 40, 44 and 48 on approach. The return poses at 200, 196 and 192 reproduced each refined image byte for byte in both clients. This checks path dependence at those poses. It cannot rule out shimmer during motion.

| View | Initial survey | Refined survey |
|---|---|---|
| 50 m | [![Initial 50 m](terrain/original-edge40.jpg)](terrain/original-edge40.jpg) | [![Refined 50 m](terrain/refined-edge40.jpg)](terrain/refined-edge40.jpg) |
| 47.6 m | [![Initial 47.6 m](terrain/original-edge44.jpg)](terrain/original-edge44.jpg) | [![Refined 47.6 m](terrain/refined-edge44.jpg)](terrain/refined-edge44.jpg) |
| 45.2 m | [![Initial 45.2 m](terrain/original-edge48.jpg)](terrain/original-edge48.jpg) | [![Refined 45.2 m](terrain/refined-edge48.jpg)](terrain/refined-edge48.jpg) |

## A playable test of the physical boundary

Traditional 3D, **7** and **X**. Mint highlights the cells that could hold the first layer. Amber marks one path to lower ground. **R** returns the soil. The basin is dry in both captures.

| Before excavation | With one cubic metre in stock |
|---|---|
| [![Closed basin](terrain/pond.jpg)](terrain/pond.jpg) | [![Path after excavation](terrain/spill.jpg)](terrain/spill.jpg) |
