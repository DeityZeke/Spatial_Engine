# Outcrop excavation and restart

31 December 2026 · [Integrated replay](../../tests/outcrop_replay.cpp) · [Capability register](../../docs/Capability_Inventory.md) · [Earlier chisel](Chisel.md) · [Crossing cuts](Union.md) · [Ramp](Wedge.md)

The current V7 dry outcrop passed the same material, undo and geometry checks on a generated wild survey and on the two seed 3701 client saves. Only the first shot uses the crosshair. The dense and buried cases supply precise tool boxes to the same Terrain carving command. They test the geometry and history that the games use, without requiring a clear camera path to every buried cube.

## LAND-13

The aimed half-metre cube at (−106, −4.5625, 629) recovered **0.0123937 m³ sandstone and 0.0727410 m³ shale**. The rest of the tool volume was already air. Returning the stroke restored the original material.

The separate solid reference reads four original elevations directly from the chart and verifies the one-metre footprint and diagonal. Its 8 × 8 × 8 subcells align with the two beds and all subsequent tool planes. For each triangle it integrates the positive part of the height above the lower and upper limits of a cell and subtracts the two integrals. A lone positive corner contributes a smaller triangle whose edge fractions come from the two level crossings. A lone negative corner contributes the corresponding correction to the mean height. This counts actual rock on the sloping face, including subcells that were only partly occupied.

| Dense history | Result per input |
|---|---:|
| Attempts | 224 |
| Accepted | 113 |
| Accepted with less than the full tool volume | 89 |
| Accepted with measurable overlap against previous receipts | 78 |
| Refused without changing the district record | 111 |
| Recovered volume | 0.0779762 m³ |

Each accepted stroke was checked against the remaining solid for volume, mass, thermal capacity and energy by bed, using the shared material constants. Two independent sample points in each of the 512 subcells checked client occupancy. Restart preserved the ordered tools and recovered stock. All 113 returns stepped through the expected inventory in reverse and restored the sampled original surface. A separate reconstruction using 369 disjoint 62.5 mm cubes gave the same stock and point classifications. The overlapping history added 904 B to the survey checkpoint and the disjoint history added 2,952 B.

## LAND-14 and LAND-15

The buried control spans 0.75 m on each axis from (−106.25, −9.875, 631.75). The two half-metre tools cross the clay and sand boundary at −9.5 m. Their central X section lies at −105.875 m. A 45° ramp alone opened 0.125 m² through that section. The box alone opened 0.25 m². **Both orders opened 0.3046875 m²**, including 0.1484375 m² below the bed boundary.

The volume reference divides each 62.5 mm cube into two triangular prisms along the only ramp orientation. It counts removed halves by material and counts a half-square on the shared face only when both adjacent halves are empty. The client space query and shared aperture graph matched the independent values through each cut, a refused repeat, restart and each reverse operation. The combined cut removed 0.0751953125 m³ clay and 0.0859375 m³ sand. The occupied remainder was 0.2607421875 m³. Both original receipts survived restart in the proper order.

A second control used cubic client cuts exclusively. The lower bound omits cubes split by the ramp and the upper bound includes them. Both include every box cube. Rebuilding each case from a full survey checkpoint preserved the measured volumes and openings.

| Tool history | Strokes | Checkpoint growth (B) | Removed (m³) | Opening (m²) |
|---|---:|---:|---:|---:|
| Ramp and box | 2 | 16 | 0.1611328125 | 0.3046875 |
| 125 mm inner | 79 | 632 | 0.154296875 | 0.296875 |
| 125 mm outer | 86 | 688 | 0.16796875 | 0.3125 |
| 62.5 mm inner | 646 | 5,168 | 0.15771484375 | 0.30078125 |
| 62.5 mm outer | 674 | 5,392 | 0.16455078125 | 0.30859375 |

Halving the pitch halved the gap in each material volume and each measured area. The exact result equalled the midpoint at both pitches because every split cell has equal halves. This equality depends on the chosen alignment and slope.

## Reproduction and scope

Build the Release `outcrop_replay_tests` target with clearing enabled. The default test generates the survey. The additional run here used LLVM MinGW Release and the paired 29,520 B Vulkan captures.

```powershell
./build-wqwater/outcrop_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The replay runs the shared game commands headlessly. These results apply to the current V7 outcrop and horizontal beds. They exclude the older V5 disjoint-only recipe, arbitrary tool orientations, wet excavations, display costs and the full journal limit.
