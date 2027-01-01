# C3h-II desktop and integration checks

1 January 2027 · Spatial Engine 0.1.4:0 · Windows x64 · [Report](../../../docs/Consolidation_Report.md#c3h-ii) · [Maker controls](../../../docs/Make_Voxel_Object.md) · [Placement](../../../game/gameplay/Authored_scene.md)

## From editable cells to a shared scene

[MakerDesktop.ps1](../../../tests/MakerDesktop.ps1) opened the actual Win32 application, used the shape and material tiles, edit fields, combos and buttons, then saved through the native dialog. Each new object started blank. The stove run opened a file copy of the reference. Each run launched the tool again on the saved MVX, dragged horizontally, then vertically and panned. The operator inspected the resulting views. This is automated graphical participation with visual review. Owner acceptance and a high-DPI device matrix are outstanding.

| Definition | During creation | Finished | After reopening | Riverlands |
|---|---|---|---|---|
| [Stool](../../../game/content/objects/stool.mvx) | [Stretchers and wedges](maker/stool-frame.png) · [seat preview](maker/seat-preview.png) | [Brass pins](maker/stool-final.png) | [Opposite angle](maker/stool-reopened.png) · [above](maker/stool-high.png) | [501](world/stool.png) · [505](world/second-stool.png) |
| [Mug](../../../game/content/objects/mug.mvx) | [Interior before adding handle](maker/mug-open.png) | [Handle](maker/mug-final.png) | [Side](maker/mug-reopened.png) · [rim](maker/mug-high.png) | [502](world/mug.png) |
| [Flower](../../../game/content/objects/flower.mvx) | [Oriented leaves](maker/flower-leaves.png) | [Bloom](maker/flower-final.png) | [Side](maker/flower-reopened.png) · [petals](maker/flower-high.png) | [503](world/flower.png) |
| [Stove copy](../../../game/content/objects/stove.mvx) | [Original](maker/reference-front.png) · [paint](maker/stove-paint.png) | [Edited](maker/stove-final.png) | [Turned](maker/stove-reopened.png) · [top](maker/stove-high.png) | [504](world/stove.png) |

The stool needed four equally spaced legs, clear openings and a stepped rim. Numeric XYZ stamping, cylinder footprints and a framing preview made it possible to repeat the same dimensions and inspect the proposed seat. In the first run the seat preview extended beyond the viewport. Preview now frames the proposed stamp with the object. The 52-cell seat diameter is 406.25 mm.

A cylinder alone closed the mug. A ring footprint stacked around the filled base preserved a real cavity. The handle uses box strokes, opposing rounded cuts and wedges. The first game camera showed too little of the opening. The revised approach scales its height and offset to the piece and moves the player safely to the front apron on walking.

The flower uses a 1/256 m grid, a narrow cylindrical stem and mirrored runs of wedge cells turned twice about Y. Single-cell leaf sections and stepped edges leave room between the two leaves. The bloom uses repeated ellipsoid stamps and a half-slab accent. The authoring file contains the resulting static cells. It has no plant growth, independent leaves or wind response.

The reference required shaped admission and palette-preserving paint. At (0,82,36) the GUI changed palette index 4 to 11 on an oriented wedge. [Reversing that single entry](../../../tests/voxel_mesh.cpp) recovered all 1,079,179 original bytes. [Validation output](maker/validation.txt) includes the original, changed word and digests of all four GUI outputs. Repeating creation after the interface and preview optimizations matched all four shipped files byte for byte.

## Colour and geometry

| Variation off | Variation on |
|---|---|
| ![Uniform stool](maker/uniform.png) | ![Varied stool](maker/varied.png) |

The same coordinates, palette and orientation give the same RGB8 gain in the [CPU path](../../../game/content/authored.cpp) and [game shader](../../../client/renderer/shaders/mvx_volume.glsl). Two local triangular waves modulate channels together by at most 6.25 percent before rounding. There is no per-frame noise. Compare the grain on the [close stool](world/stool.png), [rotated stool](world/second-stool.png) and [wider scene](world/stove.png). Lighting, shadows and projection differ between renderer and editor.

[Native results](voxel/README.md) cover all 360 template and orientation combinations, negative coordinates, full stove preservation, seven imports, allocation estimates and the CPU preview comparison. [Scene timings](scene.csv) cover single, shared and mixed definitions. The GPU image for the four definitions and five instances occupies 9,724,776 bytes including the directory. Placement uses one upload per client startup. The game traverses the same native volume code as inspection. Active world ticks require no separate numerical solve for fixed geometry.

## Release, Debug and desktop checks

[All 246 Release tests](final-tests.txt) passed. [Seven Debug tests](debug-final.txt) covered waterwheel, mill ownership, sessions, MVX, preview and placement. [Desktop receipts](world/embedded.txt) and [dedicated traditional-profile receipts](world/network.txt) cover all five views and the original size comparison. The motion repeat found 49/49 and 50/50 displayed walking intervals changing with average speeds of 2.404 and 2.402 m/s. [Listen](listen.txt), [packaged dedicated](dedicated.txt) and [Studio](studio.txt) exercised mills after object integration. See [installation evidence](mills/README.md) for the earlier isolated pair and trio runs, hydraulic work, reload, visible overlap and frame costs.

The 1920 × 1080 embedded grid runs below used the 60 Hz cap. Each sweep included eight alternating 350 ms arrow holds. The [mug](world/mug.csv) and [stove](world/stove.csv) each had 168 redraws out of 169 frames. These are nearest-rank statistics for scene_reused = 0. All entries are milliseconds. The trace includes raw sample fields for scheduling, render preparation and memory. The simulation column measures client work and cannot establish dedicated server or network time. Do not sum overlapping phases.

| Sweep and metric | Median | P95 | P99 | Maximum |
|---|---:|---:|---:|---:|
| Mug GPU compute | 1.930 | 3.241 | 3.523 | 3.616 |
| Mug draw and present | 1.861 | 2.313 | 3.539 | 9.094 |
| Mug interval | 17.006 | 17.737 | 18.924 | 24.107 |
| Stove GPU compute | 4.022 | 6.131 | 8.395 | 9.925 |
| Stove draw and present | 2.157 | 2.950 | 3.405 | 9.328 |
| Stove interval | 16.925 | 17.680 | 18.005 | 24.015 |

Peak working sets were 226,283,520 and 226,287,616 bytes. The calibration platform excludes terrain and forest traversal. These samples do not measure the cost of placing arbitrary assets throughout a forest. The earlier overlapping watermill profile exceeded the typical combined-world GPU budget.

## Repeat

Use a configured Release build containing the tools, application, service, shaders and object directory. Run desktop tests serially on an interactive Windows desktop. Each creation command defaults to a new folder inside the chosen build. Game tests use separate temporary saves. The script uses the Windows file picker and English control layout from this run.

```powershell
foreach ($name in 'stool','mug','flower','stove') {
    .\tests\MakerDesktop.ps1 -Build build-ii -Case $name
}
.\tests\SizeComparison.ps1 -Build build-ii -Objects -Profile -Motion
.\tests\SizeComparison.ps1 -Build build-ii -Objects -Network -Traditional
.\tests\RiverMills.ps1 -Build build-ii -Mode Studio
.\tests\RiverMills.ps1 -Build build-ii -Mode Listen -Traditional
.\tests\RiverMills.ps1 -Build build-ii -Mode Dedicated -Traditional
```
