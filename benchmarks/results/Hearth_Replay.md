# Shield, forge and pan at two survey sites

31 December 2026 · HEAT-06 through HEAT-09 · [Replay](../../tests/hearth_replay.cpp) · [Hearth](../../game/gameplay/hearth.cpp) · [Survey stations](Weigh_Replay.md)

**A non-contact shield intercepted half the incident power. A full shutter stopped the two-plate exchange. The wax charge retained its liquid fraction through restart, and moving the hot pan reversed its contact heat flow.** All checks passed on a fresh seed 3701 survey and both [WQ7 client captures](Crown_Water.md).

## Incident radiation

At Ice Gate a 0.5 m square receiver faced a point source 0.5 m above it. A similarly oriented, half-scale shield halfway along the path covered half the source's view of the receiver. The fixture used the hearth's 9 kW hemispherical budget. [Visible solid angle](../../engine/geometry/surfaces.cpp) used 128 × 128 midpoint samples per rectangle.

| Incident power | W |
|---|---:|
| Unobstructed receiver | 1,153.70669 |
| Intercepted at the half shield | 576.85132 |
| Reaching the receiver behind it | 576.85335 |
| Reaching the receiver behind both halves | 0 |

The open estimate and the sum of intercepted and transmitted power each agreed with their controls within 0.03 W. The open control used the exact centred rectangle solid angle, 4 atan(ab / (h √(h²+a²+b²))) with half widths a and b. Withheld geometry made the visibility result incomplete.

In the actual hearth fixture a stone moved to the shelf with positive separation from the copper plate. The plate absorbed 109.509 W when open and zero when covered. The stone absorbed 374.938 W. Those powers include different materials and projected areas. The initially isothermal plate's first-step energy change matched its direct absorption in each case.

## Secondary radiation

At Great Bend two iron pan specimens used the decoded range dimensions and properties. Their 0.3125 m square faces sat one side length apart, each with emissivity 0.82. There was no contact, external input or bath. With initial temperatures of 260 and 12 °C, the cold plate gained 55.26158 J in one second. The analytical parallel-square view factor and fourth-power temperature law predicted 55.19647 J, a 0.118% difference. [RadiantExchange](../../engine/simulation/heat/radiation.cpp) sampled 16 points per face axis. Swapping temperatures reversed the transfer. An opaque shutter in the gap or equal temperatures yielded zero. The sum of plate energies agreed within 10⁻⁷ J.

## Partial melt and restart

The forge heated a 0.2243042 kg wax charge on the central iron support at half intensity. At 56 °C and liquid fraction 0.40006568 it moved to the shelf. The replay extracted the actual fourth material checkpoint, placed the charge at Ice Gate and saved it at an elevated midpoint with the survey embedded. Reload preserved the exact checkpoint, pose and liquid fraction. Both branches moved to Great Bend.

Cooling against a prescribed 12 °C receiver at 7 W/K removed 16,627.345 J. The material stayed at 56 °C while the liquid fraction declined. Cooling continued to 54.992 °C after complete solidification. At every step energy agreed with mass times 2,100 J/(kg K) times temperature above 0 °C plus 180,000 J/kg times liquid mass. The uninterrupted and restarted final records matched byte for byte. This is a fixed-geometry phase change with prescribed motion and no heat exchange during transit.

## Hot pan to cool support

The empty range pan sat over the centre burner for 30 s at full intensity. It moved to the cooler left plate, survived a hearth reload and cooled for 15 s with the burner off. The pan retained its domain, energy and 25.6641 °C temperature across the move. After cooling it measured 20.6199 °C. The Great Bend support check found one full contact face at each position. The contact area, half-thickness resistances and interface resistance independently predicted the sign and magnitude of pan input, from +1,510.074 W to −1,395.996 W.

| Energy over 45 s | J |
|---|---:|
| Supplied to all solids | 201,499.1976 |
| Increase in the four solids | 200,003.1687 |
| Net transfer to two air layers | 1,072.9423 |
| Net transfer to wall | 423.0866 |

At 60 Hz each step checked the change in sensible energy using the range density, specific heat, individual volumes and temperatures. The [two air layers](../../engine/materials/layers.hpp) and wall advanced with the corresponding fluxes in a closed room. Each cumulative balance stayed within 10⁻⁵ J. The pan reload was local to the hearth while the room stayed in memory.

## Limits and reproduction

The two captures contain identical survey state. A downward pick validates each station. The translated radiation and contact fixtures use measured site origins. The stove and room solvers use local frames. No terrain-driven fuel, weather, transport dynamics, outdoor airflow or new playable installation is implied. The trial used a dry pan and a simplified burner. It leaves the original archives unchanged.

Windows x64 Release, LLVM MinGW Clang 23.1.8. The generated control passed in 0.57 s.

```powershell
cmake --build build-sp-replay --target hearth_replay_tests
ctest --test-dir build-sp-replay -R '^hearth_replay$' --output-on-failure
.\build-sp-replay\hearth_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
