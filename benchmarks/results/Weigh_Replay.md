# Weighing timber and iron at two survey sites

31 December 2026 · MAT-08 · [Replay](../../tests/weigh_replay.cpp) · [Mass calculation](../../engine/simulation/motion/compound_mass.hpp) · [Material transfer](../../engine/materials/transfer.cpp)

**The 28.166199 kg load split into a 27.136230 kg remainder and a 1.029968 kg offcut.** Both contained oak and iron. The offcut held 0.494385 kg of oak and 0.535583 kg of iron. Mass, centre and all six independent tensor components matched direct integration through the split, movement, reload and reassembly.

## Specimen and survey

The test reads a first plank from the [workshop](../../game/gameplay/workshop.cpp) BAY1 material records and an iron tile from slot 2 of the [forge](../../game/gameplay/hearth.cpp) FRG1 records. The plank measures 1.15625 × 0.21875 × 0.171875 m at 600 kg/m³. The 7.8125 mm thick tile at 7,800 kg/m³ sits on its upper face, starting at local (0.8125, 0.21875, 0) m. A rectangular cut runs from (0.9375, 0.125, 0.0625) to (1.03125, 0.2265625, 0.15625) m. Its entire footprint is occupied.

Each [WQ7 survey](Crown_Water.md) supplies Ice Gate and Great Bend terrain samples. A downward provider pick confirms the owner at each site. The station sits 1.25 m above the highest of 25 nearby columns. The initial origin was (−1358.5, 125.25, −1589.5) m. The offcut moved to (−1456.5, 44.25, 463.5) m under different yaw and tilt. A material checkpoint embeds the unchanged 29,520-byte survey record. The combined record grew from 30,200 to 31,256 bytes with the split and move. Reload reconstructed both owners and independently resampled their sites. The receipt returned to its original frame, rejoined the plank and passed another restart.

## Independent check

For each original material box the control applies Simpson weights 1, 4, 1 on each axis. The 27 weighted points integrate the quadratic moments exactly up to floating-point rounding. The control clips the tool against each original box using coordinate extrema. It subtracts those integrals for the remainder and uses them directly for the offcut. Neither the accepted fragment decomposition nor the engine's reported centre enters the control. A second pass about the integrated centre evaluates angular momentum at three unit angular velocities. Explicit sine and cosine rotations repeat the check in world axes.

| Material-frame observation | Whole or rejoined | Remainder | Offcut |
|---|---:|---:|---:|
| Mass, kg | 28.166198731 | 27.136230469 | 1.029968262 |
| Centre X, m | 0.603544511 | 0.589089912 | 0.984375000 |
| Centre Y, m | 0.117751884 | 0.114695355 | 0.198281250 |
| Centre Z, m | 0.085359784 | 0.084448275 | 0.109375000 |
| Ixx, kg m² | 0.197339126 | 0.188007591 | 0.001782135 |
| Iyy, kg m² | 3.210722748 | 3.053549511 | 0.001508743 |
| Izz, kg m² | 3.270929828 | 3.107166920 | 0.001782135 |
| Ixy, kg m² | −0.075108483 | −0.042322474 | 0 |
| Ixz, kg m² | 0.005179895 | 0.014957237 | 0 |
| Iyz, kg m² | 0.001707011 | 0.003774501 | 0 |

The offcut layers share a rectangular footprint, so all three off-diagonal entries vanish in the material frame. All entries are about each part's own centre. The absolute tolerance per scalar was 10⁻¹⁰ in its reported units. The largest numerical difference in either saved run was 3.56 × 10⁻¹⁵ or less. Per-material inventories, total volume and first moments also passed.

An overhanging cut, a one-fragment limit and an overlapping placement all failed without changing the corresponding checkpoint. A retained reader still weighed the original plank and tile. A damaged combined checkpoint failed decoding. After rejoining, the offcut no longer had a separate owner and its ID remained reserved.

## Scope and reproduction

The two client saves held the same survey. The test uses grid geometry for the Microvoxel capture and mesh geometry for Traditional 3D. The generated control also checks the box provider. The combined load is an isolated workshop specimen assembled from the two source recipes. It does not withdraw stock from a live cabin, add a weighing tool to either game, simulate transport or establish interruption-safe disk publication.

Windows x64 Release, LLVM MinGW Clang 23.1.8. The generated control passed in 0.93 s.

```powershell
cmake --build build-sp-replay --target weigh_replay_tests
ctest --test-dir build-sp-replay -R '^weigh_replay$' --output-on-failure
.\build-sp-replay\weigh_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
