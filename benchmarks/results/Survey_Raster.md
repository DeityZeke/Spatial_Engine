# A mixed raster window on the saved gully

**VIEW-11** · [Driver](../ren_survey.inl) · [Earlier REN controls](Renderer_Comparison.md)

![Two material and slope markers over the gully](wq7/ren-site-1.png)

On both WQ7 archives, a 129 × 129 sample window centred at western pick 18 supplies actual GEO1 relief, material and surface normals. Two triangular prisms form a separate draw in the same depth buffer. One changes height and material. These markers test off-grid triangles alongside regular strips. They are temporary rendering inputs with no effect on the water, atmosphere or authoritative survey.

| Terrain input | Vertex and index payload |
|---|---:|
| Explicit positions | 659,472 B |
| Implied grid, lists | 526,344 B |
| Implied grid, strips | 265,736 B |

Each path adds 768 B of explicit exception vertices plus up to eight bytes of alignment. The host stages the full buffer. A **384-byte device copy** replaces the second prism. Its first frame matched a complete reupload exactly in each layout. Three cameras showed 7,413 / 7,602 / 7,345 changed pixels. Across both states, all layouts agreed to one byte level per channel against expanded vertices. The two archives returned identical preview files. The offscreen check uses the existing REN driver on an RTX 4070 Ti SUPER. The image is a diagnostic surface projection. Steep bands at the holes are interpolated height samples. This representation loses undercuts.

Run from the project root with games and Vulkan enabled.

```powershell
cmake --build build --target ren_comparison_bench
./build/ren_comparison_bench.exe build build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
