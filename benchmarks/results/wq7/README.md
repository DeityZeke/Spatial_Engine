# Tree silhouettes before and after voxelization

**All 24 revised views passed the 99% overlap check.** Scores ranged from 99.30% for the front of the willow to 99.89% above the fir. The willow's hanging sprays retain the most visible extra area. In its front view, 1,548 rays hit only the packed tree and 163 hit only the source.

The [front](forest-front.png), [side](forest-side.png) and [overhead](forest-top.png) sheets compare all eight tree models at a common scale. Each species has a continuous source, a reconstruction from the packed library and a map of the silhouette differences. In the map, orange marks lost area and blue marks added area. The pale green area belongs to both.

![Front views of the eight source trees, their packed models and silhouette differences](forest-front.png)

## Measurement

The [CPU comparison](../../forest_compare.cpp) reads the [generator's](../../../game/vegetation/forest.cpp) original limb endpoints, radii and foliage centers. It solves a tapered frustum and two hemispherical caps per limb, plus ellipsoid intersections for the foliage. The reference takes the nearest surface across all primitives. It uses neither the generator's distance samples nor its projection masks.

The other path decodes nonempty bricks from the actual library, counts their occupied cells and checks the counts against the producer. It intersects each ray with the packed cell and its local clipping plane. Both paths show the canonical model above its ground line at local Y = 12. The horizontal axes are X in front, Z from the side and X from above. The overhead view has +Z up. Individual instances can have different rotations and scales in play.

Each projected cell has a regular 4 × 4 grid of rays at subcell centers. The [raw counts](forest-compare.csv) record rays that hit both models, the source alone or the packed tree alone. Overlap equals common hits divided by the sum of those three counts. The sheets average four rays into each displayed pixel. A fixed camera-relative light and diagnostic species colors make the surfaces readable.

## Iterations and cost

| Model and boundary representation | Lowest overlap | Highest overlap | Views reaching 99% |
|---|---:|---:|---:|
| [Original models with rounded corners](forest-rounded.csv) | 95.72% | 98.66% | 0 of 24 |
| [Original models with tangent planes](forest-tangent-trial.csv) | 98.70% | 99.78% | 20 of 24 |
| [Adjusted models and curvature correction](forest-compare.csv) | 99.30% | 99.89% | 24 of 24 |

The baseline used revision `19127db7f905d2a2b40ea94d731a3044c823e3b2`. Its decoder reflected shape 6's sixteen packed planes into each boundary cell's indicated octant. The first tangent trial used centered differences at ±0.001 cell and a single quantized plane. Ash and willow failed from the front and side. The ash reached Y = 229.41 in a 224-cell-high grid. The oak also extended to Z = −3.44 despite passing the overlap check in the tangent trial.

The revised generator shortened the ash height parameter from 153 to 146 and reduced the oak lean parameter from 7 to 4. It estimates curvature using samples at ±0.25 cell to limit excess area around fine sprays. Each comparison uses its own source model, so the oak and ash scores combine changes to the model and the conversion. The check now tests each foliage ellipsoid against the full 160 × 224 × 160 model bounds independently of the silhouette score.

[Five alternating runs per version](forest-build.csv) measured construction of the full eleven-entry library on a Ryzen 7 7800X3D, Windows x64, LLVM-MinGW C++20 with `-O3 -DNDEBUG`. Median times rose from 380.28 ms to 636.11 ms. Packed data rose from 24,456,748 to 26,310,188 bytes. Each fresh process timed one `clearing::forest::Library(false)` constructor with a steady clock and counted four bytes per output word. These measurements exclude stand placement, rendering, CPU allocator overhead, GPU uploads and the comparison tool. Other work could run concurrently.

## Reproduction

Use an existing Release CPU build with the clearing enabled. The executable links the landscape fixture and reads the game generator in its own translation unit. It requires no renderer. The directory argument exports three unlabeled BMP files and a CSV for the current generator. The optional [Windows formatter](../../forest_sheet.ps1) uses .NET System.Drawing to label the rasters and save the PNGs without rescaling. The check mode writes the CSV to standard output and returns failure for any foliage overflow or view below 99%.

```powershell
cmake --build build-cpu --target forest_compare --config Release
.\build-cpu\forest_compare.exe build-cpu/tree-sheet
.\benchmarks\forest_sheet.ps1 build-cpu/tree-sheet benchmarks/results/wq7
.\build-cpu\forest_compare.exe --check
```

The sampled silhouette metric can miss subpixel holes and interior errors. It does not test depth, color fidelity, wind, cast shadows, perspective views, far-distance simplification or GPU traversal. The game's cell-center projection checks use a different grid and should be reported separately.
