# Lanterns on a survey ledge

**VIEW-01** · [Trial](../../tests/pitch_replay.cpp) · [Standalone workshop study](../../examples/voxel_scale/README.md)

![Left to right 2, 4, 8 and 16 mm lamps at the near and far scales](wq7/pitch-grid.png)

The loop vanishes at 15.625 mm. The nominal 8 mm lamp preserves its outline but has breaks near the upper corners. The 4 mm option keeps the loop visible with about an eighth of the packed storage of the 2 mm lamp. The tested 4 m view makes some differences hard to see. This is a reason to check thin and load-bearing features separately. It leaves the working pitch open.

| Pitch (mm) | Occupied cells | Packed bytes | Build (ms) | Height (px) | Loop pixels | Silhouette IoU | Trace (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1.953125 | 1,328,324 | 5,698,232 | 43.73 | 226 / 84 | 550 / 80 | 97.67 / 99.58% | 6.20 / 2.39 |
| 3.90625 | 167,124 | 723,384 | 5.95 | 225 / 84 | 514 / 68 | 97.25 / 98.39% | 7.10 / 2.51 |
| 7.8125 | 20,612 | 91,768 | 0.84 | 225 / 84 | 389 / 52 | 93.75 / 93.77% | 5.51 / 2.29 |
| 15.625 | 2,628 | 12,472 | 0.12 | 180 / 67 | 0 / 0 | 89.10 / 89.18% | 6.24 / 2.37 |

Paired columns give the near and far views. Each crop has 240 × 288 parallel rays at the central plane scale of a 720 pixel focal length from 1.5 and 4 m. One horizontal run of deposited rock supports four centres at half-metre spacing. The camera recentres for each comparison. The backdrop is diagrammatic. No terrain shading or occlusion is measured. Both 29,520-byte client archives gave the same plate and remained unchanged.

The workshop dimensions include 12 mm rails, an analytic 10 mm wire loop and a tapered cap. The [SX1 packed traversal](../sx_ray.hpp) uses ordinary centre-sampled cells here. These provide a coarse control for the clipped trees in the [forest comparison](wq7/README.md). The silhouette check integrates continuous outer intervals per ray independently of the voxel grid. The far image samples fewer boundary points and can miss small defects. View-dependent scores make no guarantee about mechanical connectivity.

Timings from the grid capture on the Windows Release build. Construction includes sampling and packing once. Bytes are the traversal object's counted storage, excluding the input list. Trace is the median of five CPU passes per crop with precomputed rays. Small differences include run variation. Use `pitch_replay_tests` for the generated control, then supply input and output pairs to retain plates.

```powershell
./build/pitch_replay_tests.exe build/wq7final/Terrain/grid.srv build/pitch-grid.ppm build/wq7final/Terrain/mesh.srv build/pitch-mesh.ppm
```
