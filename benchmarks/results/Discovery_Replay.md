# Tower, cabin and moving cargo

31 December 2026 · [World check](../../tests/discovery_replay.cpp) · [Region index](../../engine/spatial/regions.hpp) · [Visibility](../../engine/geometry/visibility.hpp) · [Candidate discovery](Spatial_Discovery.md)

**Every grouped visibility mask and every cargo candidate set agreed with exhaustive tests.** The run used a generated WQ7 control and the seed 3701 microvoxel and traditional [Crown saves](Crown_Water.md). A real ModularVillage cabin and movable siding panel shared the survey frame for these headless queries. The cabin's local origin was placed at the accepted elevation at X −87 m, Z 640 m. This placement tests discovery only. The village keeps its own save and the trial makes no construction or foundation claim.

## SP-07 · Visibility before and after local edits

The test took 3,904 triangle bounds from the Red Basin chart around the tower, together with the focused cabin's shell supports and panel bound. It rebuilt the index after the actual Terrain tower cut, then moved the siding panel to its rack and rebuilt again. The terrain cut changed 35 visibility bits across 24 horizontal views. The subsequent panel move changed the cabin mask in both styles.

| Input | Cabin bounds | Individual tests without pruning per stage | Skipped initially | Skipped after terrain cut | Skipped after panel move |
|---|---:|---:|---:|---:|---:|
| Generated and saved grid, each | 580 | 430,464 | 76,481 | 76,481 | 77,366 |
| Saved mesh | 3,665 | 726,624 | 83,538 | 83,538 | 93,849 |

Counts sum the 8, 16, 32 and 64 m leaf sizes. The control tested all eight corners of every projected box against four camera planes, using the renderer's tolerance. The grouped path used complete regional supports and the CPU visibility predicate on the surviving entries. Comparisons use transient slots within each stage. They cover conservative frustum selection, excluding occlusion and GPU drawing.

Reload recovered the edited terrain bounds. Discovery preserved the 20-house village checkpoint and the edited survey checkpoint. The eastern record stayed unchanged. Repair and returning the panel recovered the original support arrays.

## SP-08 · Moving cargo

A 2 × 3 × 2 stack of 250 mm boxes translated along X, Y and Z against the edited rock bounds and the racked panel. Eight positions per axis per target included flush contact and offsets one engine tick to either side. Each of the 48 placements also included the other target and nearby terrain faces.

The independent control compared interval intersections on all three axes for every pair. Fixed-X sweep, adaptive sweep and hierarchy returned the exact closed candidate set without duplicate pairs. Each target and axis included clear separation, exact face contact and positive-volume overlap. Across the moving stack against the selected target there were 27 face contacts and 51 positive overlaps per run. The separate material-support validator accepted touch and rejected positive overlap. These are discrete broad-phase samples. Shape contact and continuous collision require additional checks.

## Reproduction

Windows x64 Release with LLVM MinGW Clang 23.1.8. CTest ran the generated grid case in 0.43 s. The additional run used both local client captures.

```powershell
cmake --build build-wqland --target discovery_replay_tests
ctest --test-dir build-wqland -R '^discovery_replay$' --output-on-failure
.\build-wqland\discovery_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
