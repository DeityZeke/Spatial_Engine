# Moving shade at the gully and the ridge

**VIEW-13, VIEW-14, VIEW-16 and VIEW-17** · [Client study](../../client/presentation/survey_light.inl) · [Terrain shader](../../client/renderer/shaders/terrain.comp) · [Scalar page checks](../../tests/terrain_corners.cpp) · [Earlier illumination](Terrain_Light.md)

Both Windows clients ran from their own [saved Crown survey](WQ7_Replay.md) on the RTX 4070 Ti SUPER. The comparison build compiles the ordinary functions with extra observation modes. Normal play excludes the additional rays. No camera or light movement writes back to the source file.

## Closing and opening the roof

A 128 × 128 array of samples spans 4 m × 4 m under the western gully roof at y = 46.875 m. The lamp is fixed just above it. The test takes two adjacent metre cubes into stock and returns them in reverse order, moving the blocking edge in one-metre increments. It shifts the probe array, leaves the region by 138 m and returns. Each client checked seven arrays, or 114,688 samples per channel.

| State at the original array | Unblocked lamp segments | Clear vertical paths |
|---|---:|---:|
| Closed | 414 | 2,304 |
| One cut | 1,503 | 3,328 |
| Adjacent cut too | 3,614 | 4,352 |
| Return second stone | 1,503 | 3,328 |
| Return first stone | 414 | 2,304 |

- The CPU splits each light segment at every integer plane, sorts intersections and samples geology between them. This tests the shader's exact cell walk with the same 2 mm starting bias. No visibility bits differed. The moving blocker here is the roof edge. A continuously moving loose object and the relief view's approximate soft shadow remain outside this check.
- Direct column heights agreed with every retained vertical sky bit. Independent trilinear interpolation from the eight surrounding material samples agreed within one byte. During development the comparator initially extended the **highest remaining solid** into the carved space. The renderer extends only the original surface cell. Using the geological column top, then reading the current occupancy at that location, resolved the mismatch without changing the shader.
- With the inspection light and wind overlay off, the first cut raised the blue channel by more than two levels at 60,751 pixels in Microvoxel and 59,825 in Traditional 3D. The second cut changed the frame again. Replacing each piece reproduced the prior 1920 × 1080 frame byte for byte. The test covers the existing diffuse sky approximation. It does not isolate all changes in geometry from lighting or validate multiple light bounces.
- Rebuilding the visible pages after decoding the checkpoint reproduced every compared frame exactly within each client, including the return after eviction. The ordinary host also kept the checkpoint unchanged across the comparison.

## Moving entrance and skyline

The camera moved 0, 3 and 10 m east from each starting point. Every fourth row and column supplies 129,600 samples in each pose. A 4 × 4 subpixel retrace estimates terrain coverage at each of those pixels. Errors below sum absolute differences of 8-bit coverage fractions in sampled pixel units. The two clients gave identical counts. This uses the same surface tracing routine with denser angular sampling, so it measures coverage error against the rendered surface.

| East offset | Ridge primary | Ridge with selective sampling | Entrance, both |
|---|---:|---:|---:|
| 0 m | 41.81 | 18.19 | 16.75 |
| 3 m | 39.86 | 18.13 | 19.88 |
| 10 m | 44.74 | 19.25 | 7.02 |

The near entrance classifies hits within 32 m. The distant filter leaves that classification alone. The fixed-route regression requires fractional samples, primary error below 55, selective error below 60% of primary on the ridge and unchanged near coverage. These are measured limits for these six views. Distant edges at workgroup boundaries can still be missed. Neither a sparse pixel survey nor equality on restart rules out shimmer between poses.

## Reproduce

Use the single-configuration desktop build. Keep the additional shader next to the executables.

```powershell
cmake --build build --target survey_rays microvoxel traditional_3d
.\build\microvoxel.exe --survey-light build/wq7final/Terrain/grid.srv build/cave-grid
.\build\traditional_3d.exe --survey-light build/wq7final/Terrain/mesh.srv build/cave-mesh
```
