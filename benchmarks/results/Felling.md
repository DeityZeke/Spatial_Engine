# WQ10 · Sloped ground and falling timber

31 December 2026. Both Terrain clients use these rules in Riverlands. The two playable changes are [LAND-26 and LAND-27](../../docs/Capability_Inventory.md#terrain-and-geology). The original [WQ9 trial](Vegetation.md) remains a baseline.

## Cut an oak

1. In Terrain press **Ctrl + semicolon**. Tap **Ctrl + X** four times while aiming near the base. The first hit fixes the cut side. Only the notch has entered stock.
2. Press **Ctrl + semicolon** again during the fall to see the whole tree. For a slow inspection, pause with **P** before cutting, step with **N**, save with **F5**, and resume with **P**. **F9** restores the pose, motion and stock.
3. At **Settled**, press **Ctrl + semicolon**, then **Ctrl + X**. Let the remaining wood find support before the next cut. Repeat for all three sections. An assisted close-up pulls back after the cut so the moving crown can pass through its old position. A free-flight camera stays put.
4. **Semicolon** selects another stand. Aim within four metres to try the tool without using the camera shortcuts.

| Falling in Microvoxel | Restored in Traditional 3D |
| --- | --- |
| ![Oak leaning across the prairie during a paused fall](felling/fall.jpg) | ![Restored oak still attached to its hinge](felling/reload.jpg) |
| ![Crown on the ground with a supported trunk](felling/land.jpg) | ![First section removed and the crown resting lower](felling/take1.jpg) |
| ![Final wood balance with only the stump remaining](felling/stump.jpg) | ![Balance after restoring the completed harvest](felling/stock.jpg) |

The oak exposed 1.411 m³ of chips and left 39.660 m³ in the log. The display rounds each quantity separately. After three recoveries stock reached 41.072 m³. The lee probe went from 4.00 m/s on release to 2.47 m/s after landing and back to 4.00 m/s once the obstruction moved. Both games ran the fall, mid-flight reload, recutting, final reload, atlas, slope cut and ground walk with keyboard input. Images are reduced client captures.

## What the ground owns

**Backtick**, then **G**, takes you to the prairie. Look down and press **M**. Cut with **X**, toggle **M** and put the cut back with **R**. **G** in the world follows the ground.

| Parcel inspection | Same cut in relief | Returned |
| --- | --- | --- |
| ![Sloped facets and an open metre parcel](felling/dig.jpg) | ![The same hole surrounded by grass](felling/exposed.jpg) | ![Unbroken surface after restoration](felling/restored.jpg) |

* Ordinary western [GEO1 columns](../../game/terrain/land_skin.hpp) keep their original material keys. The shared height comes from two triangular faces per square of neighbouring metre-centre stations. Translate every material interval vertically by the difference between that height and its original rounded top. This preserves the volume of every parcel, including the single cubic metre removed by a cut. It does not require a mesh or a new voxel field per square metre.
* [CPU rays](../../game/terrain/terrain_skin.cpp) split at column boundaries, station lines and triangle diagonals. A straight segment within a triangle is also straight in translated material space. Walking, flight clearance, tree placement, ground cover, log support, digging and placement use this surface. Returning a parcel checks the player's position and the lamp in the same material coordinates.
* The [terrain shader](../../client/renderer/shaders/terrain.comp) uses the matching intersection rule within 16 m of a western camera, beyond the 14 m reach of the tool. Conservative maxima over 4 m squares in unused stencil bits skip clear air. Dark grid lines mark parcel boundaries and gold lines show facets. Normal viewing interpolates shading and adds grass. Farther out, the original visibility approximation and distant relief remain. The underground section viewer is a material diagnostic.
* Eastern stations still use their own four-metre triangular provider, including live grades. A retired map can answer support queries from its last published stations. Shaped sites keep their providers. Dedicated water and air fixtures and the original entrance and gallery tours keep metre-cell boundaries. River surfaces, distant silhouettes and lighting queries have separate approximations. This milestone does not replace the regional water model.
* SRVB bit 13 marks poses on sloping ground. An unmarked Riverlands save can move an old low eye or lamp only if it was in air and is now obstructed, followed by full validation. Previously credited stumps stay harvested. [Both archived WQ7 files](felling/riverlands.txt) round-tripped on their original layout. The WQ9 low-flight case is a constructed compatibility fixture.

[Independent height and ray check](../../tests/land_skin.cpp) on seeds 3701, 7793 and 9013 compared direct recipe barycentrics and bisected descending lines with prepared and uncached queries. The largest former rounded-top discrepancy was **0.761453 m** over 1,536 points. Maximum CPU errors were below 2 × 10⁻¹⁴ m for support and 3 × 10⁻¹¹ m for 1,536 ray distances. Prepared picks averaged 0.51–0.54 µs in these samples. These are numerical comparisons at chosen sites. They establish neither survey accuracy nor per-pixel GPU precision. See [raw results](felling/land_skin.txt) and [ground cover](felling/ground_cover.txt).

## One wood balance

[Harvest](../../game/vegetation/harvest.cpp) uses the original placement key, occupied wood cells and local rigid frames. Each owner retains the rows of the shared specimen it still carries. The cut plane splits the rooted stump, chips and log. Energy from a small initial angular speed and gravity drives rotation about the cut lip. On impact the solver loses energy, releases the hinge, and can rock about a further contact until the supports bracket the centre of mass. Removing wood or changing support can wake a settled piece. The 60 Hz tick runs independently of the view.

| Seed 3701, 32 completed trees | WQ9 | WQ10 |
| --- | ---: | ---: |
| Wood credited at 128 strokes | 601.772 m³ | 32.7837 m³ |
| Credit after all 96 log sections | already credited | 601.772 m³ |
| Warm owner time per stroke | 0.126 µs | 0.381 µs |
| Survey with 32 finished cuts and one partial stem | 2,464 B | 4,128 B while logs exist |
| Survey after recovery | 2,464 B | 2,464 B |

[WQ9 sample](vegetation/harvest.txt) and [WQ10 sample](felling/harvest.txt) are separate runs. A live log adds 52 bytes to a cut record. The unrelated partial stem brings total final stock to 602.708 m³. [Owner tests](../../tests/harvest.cpp) count wood independently, reject double recoveries and damaged saves, replay during rotation and rocking, compare live and retired terrain, and lower a support. The batch covered 696 ticks including recuts, averaging 57.30 µs per batch tick with a changing active set. Initial angles on settlement ranged from 0.626 to 1.841 radians from vertical.

[Tool tests](felling/harvest_view.txt) cover eight species, 32 standing strokes, 24 settled cuts and 2,691 moving probe updates. Mean costs were 102.2 µs, 339.9 µs and 9.21 µs respectively. The probe reuses the five-ray obstacle query with nearby stem approximations and a fixed 4 m/s crosswind. It measures shelter locally. Regional wind, audio and weather are unchanged.

[Packet replay](felling/log_packet.txt) applied partial transfers for an oak and a redwood to an independent mirror. The first pair published 250,244 B including the tile directory. The next 248 changed ticks sent 15,680 B total, at most 108 B in one tick. Standing trees, stumps and moving logs reuse one specimen library. The 8,192 simultaneous log cap is a client packet limit. No extra survey device allocation was needed.

### Limits

* Rotation and subsequent rocking stay in one plane. Up to 15 supporting wood samples represent the three sections. The solver uses angular limits, gravity and inelastic contact. Branch tips and foliage can penetrate the ground. Trees currently pass through other trees and the player. Ground support takes the highest surface, so cave interiors and overhangs need a separate contact treatment.
* Wood uses occupied parent-cell volume. Bark incisions and leaf detail are visual. The attached foliage count follows its section. The test transfers 4,242,456 foliage cells to a released count. There are no individually persistent falling leaves, litter locations, wind transport, regrowth, crafting or free cuts along a branch.
* Next compare these supports with denser shape queries, test tree-to-tree contact, locate released foliage, and revisit conifer sprays and spacing at matched canopy cover. Preserve the original wood balance across those changes.

## Renderer measurements

Windows Release, Vulkan FIFO, RTX 4070 Ti SUPER, 1920 × 1080. GPU timestamps cover the whole terrain dispatch. Each flight has 241 samples. Static habitat medians omit pass zero and use six frames. These are ordinary surveys without moving logs. They do not predict frame rate during a harvest or the cost on other hardware.

| GPU ms | [WQ9 grid](felling/wq9.csv) | [WQ10 control](felling/control.csv) | [Same build with -Os](felling/optimized.csv) | [Final grid](felling/grid.csv) | [Final mesh](felling/mesh.csv) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Flight median | 20.49 | 26.72 | 10.59 | 10.18 | 10.10 |
| Flight p95 | 22.40 | 30.47 | 13.07 | 12.54 | 12.45 |
| Prairie | 18.28 | 22.35 | 7.70 | 6.77 | 6.31 |
| Marsh | 13.79 | 19.54 | 5.56 | 5.42 | 5.36 |
| Understory | 16.44 | 20.14 | 7.96 | 7.60 | 7.90 |
| Flowers | 20.08 | 25.88 | 9.32 | 8.55 | 9.13 |
| Dry steppe | 12.25 | 15.79 | 5.58 | 4.92 | 5.44 |
| Eastern grass | 13.81 | 16.52 | 5.89 | 5.93 | 5.23 |
| Eight stands p95 | 49.89 | 47.63 | 30.17 | 33.33 | 30.00 |

The stand row pools 48 frames across the eight selected trees. Some dense views still exceed the 16.67 ms frame budget. The marsh stop uses the updated ground height in WQ10. The survey allocation stayed at 91,106,032 bytes across all runs.

The main gain comes from enabling the glslang SPIR-V optimizer on Terrain. The matched WQ10 comparison isolates that build change. Geometry and timber increased the cost of the unoptimized path. glslang 16.7.0 produced a larger module, 1,722,808 bytes versus 497,028. The [65 capture pairs](felling/pixels.csv) differed at 58,556 of 134,784,000 pixels, including 26,056 with a channel difference above 8. The section view accounted for 20,826 changed pixels. Close foliage and edge pixels can differ. These captures are visually comparable with no claim of bit identity.

The [original exact walk](felling/unbounded.csv) took 28.39 ms median on the route. [Skipping clear patches](felling/skip.csv) reduced it to 26.77 ms. An [extra occupancy mask inside each tree brick](felling/mask.csv) measured 26.75 ms and a [tighter tree bounds and high-camera trial](felling/tight.csv) measured 27.35 ms. Both alternatives were dropped because the full tours showed no consistent gain. These exploratory controls preceded the final atlas camera adjustments.

## Reproduce

Build the Windows clients normally and run `ctest --test-dir build --output-on-failure`. Use `build\microvoxel.exe --terrain-study` and `build\traditional_3d.exe --terrain-study` serially with no field-study override. Preserve each `tour.csv` and the PPM files under the executable's survey folder before rerunning. Configure with `-DSPATIAL_OPTIMIZE_TERRAIN=OFF` and rebuild to compare the unoptimized shader or use glslang without optimizer support. Set the option back to `ON` to restore the default. For the image comparison, use absolute differences of corresponding RGB channels in each 1920 × 1080 capture, with any nonzero channel counting once per pixel.
