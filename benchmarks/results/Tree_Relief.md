# Carved bark and folded foliage · 31 December 2026

Press **;** in Terrain to choose a stand. **Shift + ;** alternates between wood and foliage. The camera is free after each jump. Move sideways for parallax or press **H** to hide the overlay.

## Matched views

Seed 3701, Microvoxel, Vulkan. Each row uses the same observer pose. The left column uses the original WQ7 tree library on the Riverlands layout.

| Before | After |
| --- | --- |
| ![Original redwood trunk](tree-relief/Redwood-bark-before.jpg) | ![Deep channels down the redwood roots](tree-relief/Redwood-bark.jpg) |
| ![Original oak spray](tree-relief/Oak-spray-before.jpg) | ![Oak leaves and gaps between folded blades](tree-relief/Oak-spray.jpg) |
| ![Original oak trunk](tree-relief/Oak-bark-before.jpg) | ![Carved oak buttress](tree-relief/Oak-bark.jpg) |
| ![Solid weeping willow sprays](tree-relief/Willow-before.jpg) | ![Hanging willow foliage with openings](tree-relief/Willow.jpg) |
| ![Original birch canopy](tree-relief/Birch-spray-before.jpg) | ![Birch leaf detail](tree-relief/Birch-spray.jpg) |

Traditional 3D uses the same library. See the [birch trunk](tree-relief/Birch-bark.jpg), [redwood foliage](tree-relief/Redwood-spray.jpg), [ash](tree-relief/Ash.jpg), [pine](tree-relief/Pine.jpg), [fir](tree-relief/Fir.jpg) and [acacia](tree-relief/Acacia.jpg).

## Geometry and limits

- The [authoring model](../../game/vegetation/forest.cpp) still determines the trunk, root flare, forks, crown and overall proportions. [Secondary cuts](../../game/vegetation/forest_detail.inl) subdivide 81,133 wood cells into 4 × 4 × 4 tiles. Distorted longitudinal channels and shorter cross cuts remove wood, including parts of formerly full cells. Birch has shallower broken horizontal marks. Detail tapers out above the lower limbs and excludes fine branches.
- Within the old spray volumes each species uses eight shared 32³ patches. Each contains eight twig stamps with angled blades. The blades have thickness, tapered sides and a folded cross section. The stamps wrap through the patch edges to break up the horizontal gaps in the first trial. Some tips and stems end at a patch or envelope boundary. Adjoining stamps do not guarantee a connected botanical skeleton.
- These are clipped voxels in shared model space. Before the instance transform the nominal 1/16 m parent pitch gives 15.625 mm wood cells and 7.8125 mm foliage cells. The instance scales vary, including larger redwoods. Subcell planes shape the faces. There is no uniform 1 mm volume. The [shader](../../client/renderer/shaders/forest.glsl) traverses the cuts for primary and shadow rays. It also varies pigment with recess depth.
- Full blades give way to thin oriented slabs at roughly 13–20 m by patch. Beyond 124 m the old envelope takes over. Carved bark switches to the coarser stem after about 70 m. The thresholds use ray travel, including the path to the shadow origin. Fine leaves can shimmer and changes of detail can be visible. These are visual assets. Tree collision, cutting, materials and wind obstruction remain open.
- The library grew from 26,310,188 to 41,230,484 bytes. Only 712,556 bytes remain in its current reserved range. A wider collection will need a storage review. Each instance still shares its species model. The regional tile index now bounds the actual rotated corner radius and height, shrinking the seed 3701 placement packet from 3,781,328 to 3,409,580 bytes for the same 34,810 trees. Earlier [Riverlands](Riverlands.md) packet sizes predate this change.

## Verification

The [forest test](../../tests/forest.cpp) reads [the packed payload](tree-relief/geometry.txt), checks the envelope stored behind each bark pointer, detects voids and partial cuts, traces vertical runs in each foliage stamp and verifies reduced plates and the bounds of occupied cells. For oak, 427 formerly full parent cells had at least one empty subcell. Of 8,192 vertical lines through the oak stamps, 350 were clear and 5,955 crossed multiple separated layers. These are occupancy counts before clipping each leaf face. The [24 WQ7 comparisons](tree-relief/envelopes.csv) still check the underlying **envelope**. They do not measure the overlap of individual perforated crowns.

Both clients were exercised with the stand and close-up controls, atlas, flight and HUD. The first birch cuts looked like regular rings. Breaking them into shorter sections retained more pale bark. The original close inspection of the fir landed among low branches. The revised camera looks for clearance below them.

## Rendering cost

Windows Release, RTX 4070 Ti SUPER, 1920 × 1080, Riverlands seed 3701. Run either client with `--terrain-study`. The [route](../../client/diagnostics/terrain_study.inl) captures the atlas and then cycles the eight species. GPU milliseconds below show median / 95th percentile, nearest rank. The flight has 241 frames. The other columns use passes 1 through 6 after arrival, matching logged camera coordinates across runs. This leaves 48 stand frames, 18 trunk frames (oak, ash and redwood) and 48 crown frames. Each trace is a single run. Short samples and the first stand after map rendering show substantial variability.

| Trace | Flight | Stand | Trunk | Crown |
| --- | ---: | ---: | ---: | ---: |
| [Original](tree-relief/pre-grid.csv) | 18.31 / 21.02 | 14.96 / 42.32 | 15.36 / 17.85 | 15.89 / 19.57 |
| [First bark](tree-relief/bark1-grid.csv) | 18.94 / 21.15 | 15.55 / 25.63 | 16.67 / 17.95 | 16.19 / 20.99 |
| [First blades](tree-relief/blade1-grid.csv) | 24.88 / 31.20 | 19.42 / 29.99 | 18.01 / 21.17 | 25.40 / 28.91 |
| [Wrapped patches and slabs](tree-relief/blade2-grid.csv) | 21.53 / 26.99 | 15.63 / 46.57 | 17.28 / 20.51 | 20.01 / 26.19 |
| [Tighter bounds](tree-relief/wood3-grid.csv) | 19.83 / 25.66 | 13.78 / 57.31 | 15.31 / 16.96 | 18.63 / 24.80 |
| [Final Microvoxel](tree-relief/woodfinal-grid.csv) | 19.37 / 25.26 | 12.88 / 51.88 | 15.47 / 17.90 | 18.58 / 22.98 |
| [Final Traditional 3D](tree-relief/woodfinal-mesh.csv) | 19.99 / 25.81 | 12.87 / 19.64 | 14.48 / 15.78 | 18.38 / 23.01 |

The final pass extends carving higher up the forks and reuses shared lattice samples within each brick. Microvoxel's first frame through retirement rose from 1.01 s to 3.25 s, including generation, upload and other startup work. The final flight still exceeds the 16.67 ms budget. Check startup and foliage aliasing alongside steady GPU time before adding more model variants.
