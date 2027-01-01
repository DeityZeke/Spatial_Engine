# The settlement under changing light and diagnostic load

**VIEW-06, VIEW-07, VIEW-10 and RUN-05** · [Client check](../../client/presentation/survey_settlement.inl) · Timing records for [Microvoxel](wq7/settlement-grid.csv) and [Traditional 3D](wq7/settlement-mesh.csv)

![Modular settlement at night](wq7/town-street.jpg)

The test takes a route from the western relief on each captured Terrain survey. Five heights on that transect set the camera heights over the modular village's level datum. The twenty lots belong to the village experiment. The survey stays unchanged. The run does not place foundations on a slope or stream the settlement into ordinary Terrain.

| Open | Closed | Lantern off |
|---|---|---|
| ![Open door](wq7/town-start.jpg) | ![Closed door](wq7/town-door.jpg) | ![Darkened entrance](wq7/town-lamp.jpg) |

- Traversing the route in both directions drew 2,300 instances in full mode. GPU and regional modes agreed at 1,827 / 1,758 / 1,753 / 1,769 / 1,823 visible instances. Both produced identical 1920 × 1080 images to the full draw at those views. The program also checks regional visibility on return.
- At the fixed door view, tiled selection reduced light candidates from 321,600 to 28,626, then 24,188 with the door shut and 16,148 with the lantern off. At each step, shadow rays and light hits matched exhaustive lighting. The final pixels were identical. This checks the two door poses.
- One door changed exactly one 112-byte instance. Microvoxel republished 6,720 bytes of scene pages versus 3,464,240 for a full rebuild. Traditional 3D republished 36,640 versus 4,295,760. After eviction and full replacement, the frame matched exactly. Full page uploads took 2.60 / 3.29 ms on this run.

## Profiler cost

![Diagnostic pass](wq7/town-diagnostics.jpg)

Both passes started from the same twenty-lot state. Each advanced 32 ticks at one tick per frame with a door change halfway through. One pass suppressed both HUD and profiler. The second recorded 32 samples and displayed both. The final village archives matched byte for byte within each provider. A 60 Hz application cap was requested. The means below exclude the first three frames in each pass. Times are milliseconds.

| Client and display | Simulation | Publication | Draw and retire | GPU raster | GPU compute | Cap wait |
|---|---:|---:|---:|---:|---:|---:|
| Grid hidden | 0.441 | 0.062 | 6.534 | 0.254 | 5.761 | 9.942 |
| Grid shown | 0.424 | 0.057 | 7.745 | 0.256 | 5.803 | 8.665 |
| Mesh hidden | 0.447 | 0.397 | 12.122 | 0.258 | 9.096 | 6.157 |
| Mesh shown | 0.410 | 0.403 | 13.105 | 0.258 | 9.122 | 5.056 |

Publication includes scene preparation and its uploads. Light and optical updates happen in draw. Upload counters include scene, placement, light and optical writes. GPU phases overlap host timings. The extra frame retirement, fixed ordering, small sample and concurrent test activity limit performance conclusions. This run used Windows, FIFO presentation and an RTX 4070 Ti SUPER.

```powershell
$env:SPATIAL_FPS = '60'
./build/microvoxel.exe --survey-settlement build/wq7final/Terrain/grid.srv build/place-grid
./build/traditional_3d.exe --survey-settlement build/wq7final/Terrain/mesh.srv build/place-mesh
```
