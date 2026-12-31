# Cutting a bent tile across the surveyed tower ridge

31 December 2026 · [World trial](../../examples/survey_ridge.hpp) · [Independent checks](../../tests/survey_ridge.cpp) · [Red Basin replay](Basin_Replay.md) · [Tower](Tower.md) · [Geography](Geography.md)

**The two client saves and the generated control produced identical local terrain records after cutting the same surveyed ridge.** The additional cut removed 1.2109375 m³. Giving the existing bed sequence a dip changed the recovered mass by 0.53743 kg and preserved the cut geometry. Reloading the local record reproduced the materials, stock, inclined contacts and opening across both owners.

This is a bounded, headless trial of LAND-08, LAND-10 and LAND-12. It uses the playable survey's accepted terrain and a separate local record. Normal play, the terrain generator and the survey save format remain unchanged.

| Seed 3701 source | Original bytes | After the ordinary tower cut | Local record |
|---|---:|---:|---:|
| Generated WQ7, natural Crown pass | 2,060 | 2,076 | 556 |
| Microvoxel, raised Crown pass | 29,520 | 29,536 | 556 |
| Traditional 3D, raised Crown pass | 29,520 | 29,536 | 556 |

## LAND-08 · Work directly on the saved ridge

Each run first used the Terrain crosshair at the tower foot. The ordinary cut lowered the station at X −82.5 m, Z 645 m by 625 mm. The test saved and restored this changed survey before importing the surrounding 5 × 8 m strip. The original cut remains part of the input surface and earns no local stock.

The strip covers X −86 to −81 m and Z 641 to 649 m within the mixed northern chart. Two joined Strata owners meet at Z 645 m. Their working coordinates follow the original survey. One run kept the accepted horizontal bed interfaces. A second kept their elevations at the cut station and gave them gradients of ⅛ along X and ¹⁄₁₆ along Z. The inclined variant introduces local material changes up to its boundary. No transition of those interfaces into the surrounding horizontal beds was attempted.

| Local cut | Removed m³ | Increase in opening between owners, m² |
|---|---:|---:|
| Bent tile | 1.171875 | 1.09375 |
| Tile plus picked station | 1.2109375 | 1.25 |

The final stock weighed **2,828.532755 kg** with horizontal beds and **2,827.995324 kg** with inclined beds. Independent space partitions measured the volume lost from each material on each side. Both agreed with the providers' receipts.

## LAND-10 · Preserve the wall and skirt

The host chart includes a roof, fitted stations and the tower's two intersecting planes. The imported strip contains the roofless, unwarped part of the ridge. The trial reconstructs both contributors at each source vertex. At each new quarter-metre station it interpolates the two contributors along the source edge or diagonal, then takes the higher value. This retains the crease where the slopes meet between stations.

At 6.25 cm spacing the test compared 10,240 interior positions with the original chart and a separate cut-depth calculation. At each position it checked height and four material samples before cutting, after the imprint, after a picked cut and again after reload. An exterior ring and probes in the cave, passage, mesa, eastern sheet and below the crop checked delegation to the original world.

On the western boundary one unmodified host region abutted both imported owners. A free-space graph found the same two opening areas as the unmodified host alone, and a path between points on opposite sides. These physical checks ran before cutting and after reload. The world record after the ordinary tower cut, including the eastern checkpoint, stayed byte-identical through the local experiment.

## LAND-12 · One editable profile on the surface

The [Geography shape tool](../../examples/shape_inspector.hpp) supplied a one-metre tile with opposite high corners on the main diagonal, mask 9, positive bend and four bands. Here the heights specify excavation depth. A quarter-metre fringe returns to the existing surface. The test then cast a downward ray onto the edited slope and lowered the selected shared knot another 625 mm.

The independent check used a depth of 1 − d² at the tile's quarter-metre stations, where d is the absolute difference between the two local coordinates. It interpolated over the small triangles and integrated the station contributions. A station inside the crop contributes its depth times 1/16 m² across all incident triangles. A station on the common edge contributes its depth times ¼ m to the opening. The measured volume and area changes above agreed within 10⁻⁸ in their respective units.

## Failure and restart

Both providers stage the whole stroke before publication. Leaving only 250 mm of rock at the last deep corner on the second side forced the imprint to fail after the first side had been staged. Both records remained unchanged. Invalid depth, off-grid positions and cuts on the outside boundary also failed.

The local SRG1 record stores the bed choice and two Strata records bound to their input layouts. Replacing the parent invalidated local reads until readmission. The test rejected the pristine parent lacking the initial cut, a damaged record, and both combinations of pre-cut and post-cut halves with a renewed outer checksum. The checks exercise bounded parts of F-03, F-08 and F-11. They cover one fixed site, one tile orientation and synchronous CPU publication. Rendering, gameplay controls, distributed commits and general tile placement remain outside the trial.

## Reproduction

Windows x64 Release with LLVM MinGW Clang 23.1.8. CTest exercises the generated control. The additional command includes the two local raised-pass [Crown saves](Crown_Water.md). Local checkpoints round-trip in memory.

```powershell
cmake --build build-wqland --target survey_ridge_tests
ctest --test-dir build-wqland -R '^survey_ridge$' --output-on-failure
.\build-wqland\survey_ridge_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
