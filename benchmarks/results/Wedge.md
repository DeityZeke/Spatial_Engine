# GEO2j · Carving a ramp and a step in layered rock

29 December 2026 · [Controls](../../games/clearing/README.md#terrain) · [CPU, memory and material checks](Wedge_CPU.md) · [Geometry contract](../../docs/Spatial_Information_and_Representation.md#sloped-excavations) · [Box control](Union.md)

![Illuminated section of shale and sandstone cut with a wedge and box in Traditional 3D](wedge/jLight.jpg)

## Two cuts in either order

Start **Terrain.cmd** in either game with a fresh survey. Press **Delete** once, then **I**. Keep the camera still. Try the first sequence, undo twice with **R R**, then try the second. Both start at 500 mm in box mode if you press **]** after undoing the first sequence.

| Order | First stroke | Second stroke | Total | After one undo |
| --- | --- | --- | --- | --- |
| Wedge then box | **Y X** takes [28.533 L](wedge/jFirst.jpg) | **[ Y X** adds [7.612 L](wedge/jPickBox.jpg) | [36.144 L](wedge/jDone.jpg) | Incline remains |
| Box then wedge | **[ X** takes 12.978 L | **] Y X** adds [23.166 L](wedge/jSecond.jpg) | [36.144 L](wedge/jDoneOther.jpg) | [Small box remains](wedge/jOldBox.jpg) |

Both leave three current pieces and recover **32.627 L of shale and 3.517 L of sandstone**, weighing **89.727 kg**. The HUD rounds each reading independently. The terrain's original slope cuts through both tool envelopes, so even the first stroke can yield less than the tool's full volume.

The [mint outline](wedge/jAim.jpg) follows the selected tool. **C** opens the section through the center of the last stroke. After the first sequence the [side view](wedge/jMixedSide.jpg) shows the step meeting the incline. Press **T** for the [front view](wedge/jMixedFront.jpg) or **W S** to move the side slice. A section through the larger tool can miss the smaller step. **C** returns to the face. **F5** replaces the current client slot. **F9** [replays the commands](wedge/jBack.jpg) and selects the latest accepted tool size and shape.

For the finest example start fresh, press **Delete** four times, **[** six times and **Y**. The [7.8125 mm wedge](wedge/jTiny.jpg) removed 0.052 mL at this contact. [Section after the cut](wedge/jTinySlice.jpg). Both clients were played with isolated slots through both orders, undo, reload, travel, lighting and the fine cut. Earlier V6 saves loaded, refused the new tool and retained undo.

## Evidence and bounds

- The [native plane](../../engine/geometry/cell_shapes.hpp) defines a 45° incline rising along local +Z. It works at every existing chisel size, in grid and centered placement. The service clips the remaining rock by layer and charges only material still present. [Half-cell masks](../../tests/wedge_cuts.cpp) check mixed histories and undo. A separate buried 500 mm pair recovered **169.921875 L** in either order. [CPU cost and independent volume checks](Wedge_CPU.md)
- [Survey tests](../../tests/chisel.cpp) check contact on the incline, movement into it, clearance when restoring a cut, travel and reload. Ground following in an open shaft rises 100 mm over 100 mm of horizontal travel. A lantern in the older cavity can stay during undo. A lantern in rock about to return blocks it. Opening the section cannot bypass the return position check.
- This is one dry 8 × 10 × 8 m patch on A. The playable budgets are 4,096 strokes and 1,024 active pieces. Horizontal beds, a fixed chart and one ramp orientation are required. Carving recovers laboratory stock. Spending it before undo, changing the substrate, curved tools and interactions with water or air remain open.

## GPU contacts and publication

[Raw wedge checks](wedge/gpu.csv) · [Driver](../chisel_hits.cpp) · [Shader](../../client/renderer/shaders/chisel.glsl)

The GPU fixture deliberately moves the 500 mm wedge across page boundaries. The lower corners of the box and wedge are (−106, −4.5625, 629) and (−105.875, −4.6875, 629.25) m. Both orders leave eight pieces including five ramps across six pages. Each publishes 160 B. A shape bit fits into the existing 16 B record. Above 32 pieces both kinds share a page directory. The 32 → 33 → 32 transition sent 544 → 696 → 544 B. Each save command still occupies eight bytes.

For each of ten cases, cast 10,000 rays from the front, 10,000 obliquely and 10,000 from above. The two mixed orders produced bit-identical depths and sampled material IDs across those views. Each undo recovered the prior packed image and observations. Additional rays from inside pieces test the direction of the incline normal.

| Agreement check | Samples | Failures |
| --- | ---: | ---: |
| New contact rays, including directed rays | 300,960 | 0 missed or beyond 1 mm |
| Eye and 0.25 mm behind contact | 300,960 pairs | 0 material disagreements |
| Section at faces and offsets of ±0.5 mm | 3,312 | 0 disagreements |
| Incline normals | 960 | 0 wrong directions |

The [earlier controls](Union.md#contact-checks) reproduced all 681,233 ray results, giving **982,193** comparisons in total. The largest contact distance discrepancy was **0.122786 mm**. In the first wedge run two samples rounded across a boundary near Z = 629.25 m. Evaluating the displaced ray in local coordinates corrected both. The tolerances stayed fixed. These checks establish agreement with the accepted chart at the sampled positions.

## Rendering cost

[Microvoxel data](wedge/grid.csv) · [Traditional 3D data](wedge/mesh.csv) · [Study driver](../../client/diagnostics/pacing_study.inl)

Windows 10, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, Vulkan Release, 1920 × 1080, uncapped immediate presentation. Values are milliseconds. GPU time is the mean of two warm 75-tick passes per static view. Loop P95 is the higher of the two pass percentiles. The HUD is hidden. The measurement excludes input, live clipping, uploads, saving and startup.

| Scene | Microvoxel GPU | Loop P95 | Traditional 3D GPU | Loop P95 |
| --- | ---: | ---: | ---: | ---: |
| intact | 4.158 | 5.605 | 4.159 | 5.510 |
| box | 4.131 | 5.437 | 4.175 | 5.387 |
| box_wedge | 4.208 | 5.534 | 4.141 | 5.465 |
| wedge | 4.202 | 5.509 | 4.225 | 5.587 |
| wedge_box | 4.179 | 5.460 | 4.218 | 5.588 |
| wide | 4.299 | 5.463 | 4.300 | 5.605 |
| box_512 | 4.634 | 5.984 | 4.594 | 5.952 |
| mixed_512 | 4.719 | 5.971 | 4.721 | 6.027 |
| wedge_512 | 4.636 | 6.038 | 4.778 | 6.085 |

The front views use the two interactive cuts. The overview uses the same 512 separated fine-tool locations for every variant. The mixed case alternates 256 boxes and 256 wedges. It cost about **0.42 ms** above the intact overview in each game. These short runs cannot resolve small differences reliably. Reported device allocation stayed at 37,025,712 B. Compute pipeline creation took 26.39 and 26.61 s on the timing launches. Subsequent cached starts were much faster. Driver cache state was uncontrolled.

## Reproduction

From a configured Windows Release build with Vulkan, use a fresh PowerShell session at the repository root. The [headless measurements](Wedge_CPU.md#reproduction) have separate commands.

```powershell
cmake --build build --target strata_band_tests wedge_cuts_tests chisel_tests chisel_hits microvoxel traditional_3d
ctest --test-dir build -R 'strata_band|wedge_cuts|chisel' --output-on-failure
.\build\chisel_hits.exe build/chisel_hits.spv --wedge
.\build\chisel_hits.exe build/chisel_hits.spv --overlap
.\build\chisel_hits.exe build/chisel_hits.spv
$env:SPATIAL_FPS='0'
$env:SPATIAL_PRESENT='immediate'
$env:SPATIAL_STARTUP='1'
$env:SPATIAL_WEDGE_STUDY='1'
.\build\microvoxel.exe --basin-study
.\build\traditional_3d.exe --basin-study
```

The pacing study writes `wedge-basin-pace-grid-immediate-off.csv` and `wedge-basin-pace-mesh-immediate-off.csv` beside the executables.
