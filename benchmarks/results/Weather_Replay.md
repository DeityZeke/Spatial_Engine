# Rain, snow and thaw over the eastern survey

31 December 2026 · [Regional model](../../examples/regional_weather.hpp) · [Replay](../../tests/weather_replay.cpp) · [Crown survey](Crown_Water.md)

**A 42-hour cold front left 10,820.54 m³ of collected runoff in each archived survey.** At hour 18 the same water budget included 9,520.10 m³ of snow and 1,142.94 m³ of ice. Both frozen stores melted by hour 42. Volumes throughout are liquid water equivalents.

The trial read the committed surface of a generated wild seed 3701 world and both saved worlds. Each of 24 × 24 plots covers 64 × 64 m. One station per plot uses the in-plot offset of the Crown pass. [Geology](../../game/generation/territories.cpp) supplies elevation-dependent warmth and a moisture tendency. The model converts these to an explicit starting vapour inventory and a local temperature offset. Grid and mesh archives share the raised pass. The terrain saves stayed byte-identical.

## Where the water went

Each archived run began with 27,393.407 m³ of vapour. The table gives the volumes in m³ at the ends of three forcing periods. The last column counts cloud that left the east boundary.

| Hour | Vapour | Cloud | Snow | Ice | Surface film | Collected | Exported |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 6 | 23,239.627 | 328.110 | 240.503 | 0 | 1,142.939 | 2,378.134 | 64.095 |
| 18 | 13,726.952 | 402.527 | 9,520.099 | 1,142.939 | 0 | 2,378.134 | 222.756 |
| 42 | 15,947.587 | 237.378 | 0 | 0 | 0 | 10,820.537 | 387.905 |

Over the full interval 3,521.073 m³ fell as rain and 9,520.099 m³ as snow. Freezing converted 1,142.939 m³ of surface film to ice. Melting released 10,663.038 m³ and evaporation returned 2,220.635 m³ to vapour. These are transfers between the stores above.

| Crown station at (472, 1044) m | Ground m | Hour 18 °C | Snow mm | Ice mm | Hour 42 collected mm |
|---|---:|---:|---:|---:|---:|
| Generated | 103.9375 | −9.1555 | 3.8313 | 0.6610 | 3.5749 |
| Grid and mesh saves | 107.9375 | −9.2995 | 3.7722 | 0.7500 | 3.6074 |

## Model and controls

* A 1,200 m air column starts at 16 °C with relative humidity equal to 0.55 plus 0.45 times local moisture. The hourly reference temperature is 7 °C for six hours, −10 °C for twelve hours and 18 °C for a day. Local temperature adds 16 times the departure of warmth from 0.5. Some high plots therefore see snow during the first period.
* Each hour 35% of existing cloud moves one plot east. Excess vapour above the [liquid saturation curve](../../engine/simulation/water/water.cpp) condenses. The trial holds the 0 °C saturation endpoint below freezing. Cloud above 0.2 mm precipitates at up to 2 mm/h. Negative temperatures send precipitation to snow and freeze available film. Positive temperatures melt snow then ice. Phase change uses an illustrative 12 W/(m² K) heat transfer and 334 kJ/kg of fusion heat. Film evaporates at up to 0.12 mm/h with humidity deficit and drains above 0.75 mm.
* Every hour the replay reconciles the whole water budget, frozen inventory, liquid transfers and phase energy. It sums 2,257 kJ/kg of vapour and −334 kJ/kg of frozen water relative to liquid, then checks the difference against the signed latent exchange with the prescribed boundary. It omits sensible heat and atmospheric feedback.
* An isolated half-millimetre freeze releases 167 kJ/m². The equal warm pulse melts loose snow before the underlying ice. A finite cloud pulse crosses exactly 24 plots and exits once. The empty region stays dry through cooling. A warm comparison never freezes. A malformed final store rejects the entire tick without publishing earlier changes.

This headless prototype uses prescribed thermal forcing and fractional cloud transport. It does not simulate storm formation, ice thickness, snow drift or hydraulic routing. Collected water remains in each plot's finite store. No water enters the existing lake, river or Terrain save owners.

## Reproduction

Windows LLVM MinGW Release. The generated CTest and both archived replays passed.

```powershell
cmake --build build-sp-replay --target weather_replay_tests
ctest --test-dir build-sp-replay -R '^weather_replay$' --output-on-failure
& .\build-sp-replay\weather_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
