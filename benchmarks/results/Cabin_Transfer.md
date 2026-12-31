# A warm wall and a new doorway

31 December 2026 · [Headless world check](../../tests/cabin_transfer.cpp) · [Carpentry](../../games/clearing/carpentry.cpp) · [Panel exchange](../../games/clearing/panel_heat.cpp) · [Wall controls](../../tests/wall_trial.cpp)

**The transferred panel kept its material identity and stored heat. It supplied 7.74062 J to the second room in the next 1/60 s.** The first cabin's vacant wall socket accepted a sliding door. Its fine render triangles, walk barrier and air queries agreed on when the passage opened.

The generated WQ7 survey and both seed 3701 [Crown saves](Crown_Water.md) supplied accepted terrain elevations at X −87 and −67 m, Z 640 m. Each anchor had rock 10 mm below and air 10 mm above. The two local cabin worlds used these translations for a shared shelter step. The original survey checkpoint stayed identical throughout.

## GEO-10 · Transfer

The first cabin started with a mounted wall and the second with its spare on the rack. A prescribed 20 MJ pulse raised the first panel's inner face to 35.4905 °C. While detached it had no indoor exchange. The test placed it in the other cabin and returned the spare to the first rack. Each panel kept its own material domain, region supports, per-region joules, total energy, volume and mass. The warm panel weighed 664.07 kg. Both broad-face temperatures survived the handoff exactly.

The source room received zero panel heat in the next step. The destination received the sum of its two room-side heat rates times the step within 10⁻⁷ J. The decrease in panel energy matched the room and outdoor exchanges within 10⁻⁵ J. The tests repeated on the generated control and the two saved clients.

## GEO-09 · Door replacement

The test placed the fine indexed sliding-door triangles across the vacant west socket with two jambs and a header. The backing run supplied the walk barrier. The test rebuilt the air openings and obstacle index from the resulting scene. A straight ray through the doorway, an obstacle query and 80 walking steps all distinguished a mounted wall or closed leaf from an open socket or open door.

| Client | Closed area m² | Open area m² | Floor elevation m |
|---|---:|---:|---:|
| Microvoxel | 0 | 2.72546 | 0.078125 |
| Traditional | 0 | 2.72952 | 0.075 |

Both open areas matched the 166/128 m width times the clearance beneath the 279/128 m header within 10⁻⁸ m². The difference follows the clients' floor elevations.

## Limits and reproduction

This is a test-local exchange between two World owners. Village saves still require their original panel per plot. There is no saved cross-lot transfer, continuous hauling, foundation fitting, GPU capture or new player command. The cabin anchors use sampled terrain heights. The underlying ground has no cabin collision or heat coupling.

Windows x64 Release, LLVM MinGW Clang 23.1.8. CTest ran the generated case in 1.96 s. The additional command reads both local client captures.

```powershell
cmake --build build-wqland --target cabin_transfer_tests
ctest --test-dir build-wqland -R '^cabin_transfer$' --output-on-failure
.\build-wqland\cabin_transfer_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
