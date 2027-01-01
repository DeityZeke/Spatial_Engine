# Clearing and irrigating a surveyed grove

31 December 2026 · S-25 trial · [Plot model](../../examples/grove_water.hpp) · [Replay](../../tests/ecology_replay.cpp) · [Rain and snow supply](Weather_Replay.md)

**On day 38 the irrigated clearing with viable seeds reached the woodland classification.** The dry clearing stayed dry. Irrigating the same plot without seeds left it open. A cold plot with seeds also failed to establish cover. These are accelerated model responses. The experiment changes a headless canopy estimate and leaves the displayed trees and Terrain checkpoints unchanged.

## From the survey to the root zone

The replay rebuilt the [forest stand](../../game/vegetation/forest.cpp) from the admitted landscape and saved geology. It counted woody instances by 64 m plot, excluded undergrowth and checked the committed material beneath every root. It estimated each crown's radius as 32 model cells times the instance scale. Summed projected area selected the same 73-tree plot in all three worlds. The representative weather station was at (1176, 107.8125, 1172) m.

The estimate converts projected crown area divided by ground area, *a*, to cover using 1 − exp(−*a*). Starting cover was 24.93%. Soil at the roots gave a 24 mm available capacity in the nominal 10 cm root layer. This is an illustrative storage model. The forest geometry supplies the initial estimate only.

The trial ran the full 42-hour weather history. The plot received 4.4153 mm of local runoff. The nearest 30 higher plots supplied 141.8472 mm of stored irrigation water measured over the receiving area. The replay emptied all 31 source stores before the trial. It assumes an ideal collection and delivery system. The weather history supplies the temperature of 21.041 °C and a vapour column of 6.7444 kg/m². During the 60 subsequent days the outdoor boundary stays fixed and receives evaporation and transpiration. There is no further rain.

## Paired histories

With free wind of 4 m/s, the original canopy reduced modelled local wind to 3.026 m/s and took 4.108 Pa of pressure drop. Removing it raised wind to 4 m/s and reduced drag to zero. After day one the intact plot retained 3.408 mm of water and the clearing retained 2.889 mm. By day ten both had exhausted their shallow stores.

Irrigation began on day 11 with a request of 2 mm/day, bounded by free soil capacity and remaining supply. The warm seeded and unwatered clearings were identical through day ten. The cold comparison kept the same seeds, water allocation and vapour column at 2 °C. Values below are from day 60. ET includes cumulative soil evaporation and plant transpiration. Wind uses the canopy at the beginning of that day.

| Treatment | Soil mm | Tank mm | ET mm | Transpired mm | Cover % | Wind m/s | Drag Pa | Classification |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| Original canopy, dry | 0 | 141.847 | 4.415 | 0.053 | 5.88 | 3.681 | 1.470 | Dry scrub |
| Cleared, dry | 0 | 141.847 | 4.415 | 0.00028 | 0.20 | 3.988 | 0.058 | Dry scrub |
| Cleared, irrigated | 23.349 | 68.989 | 53.924 | 10.325 | 94.75 | 2.045 | 7.090 | Woodland |
| Irrigated, no seeds | 22.474 | 43.056 | 80.733 | 0 | 0 | 4 | 0 | Open ground |
| Irrigated, cold | 24 | 122.262 | 0 | 0 | 0 | 4 | 0 | Cold heath |

The seeded warm plot drew 298.427 m³. Every day the test reconciled soil, tank, evaporation and transpiration against the original atmospheric water, untouched stores and east-boundary export. Independent controls exercised an emptying tank, full soil, saturated air and rejection of negative irrigation.

## Limits

The wind calculation balances dynamic pressure with a quadratic canopy loss. A separate check sums the remaining pressure and drag. Shade and local wind affect evaporation. Seed availability, light, fertility, water and temperature limit recruitment. Drought reduces cover. Each day moves the rolling means 10% toward the latest temperature, saturation and cover. Means below 5 °C classify as cold. Otherwise saturation below 12% classifies as dry, then cover of at least 35% qualifies as woodland. Other conditions classify as open. The labels describe these plot conditions and have no influence on growth.

The trial covers one selected patch with prescribed boundaries. Growth is a dimensionless cover change on an accelerated schedule. No wood, carbon, nutrient or individual-tree life cycle is simulated. Pressure loss is a local estimate without a coupled wind solver. The test omits physical irrigation channels, groundwater and persistent vegetation edits.

## Reproduction

Windows LLVM MinGW Release. Generated wild seed 3701 and both captured surveys passed with identical plot outcomes.

```powershell
cmake --build build-sp-replay --target ecology_replay_tests
ctest --test-dir build-sp-replay -R '^ecology_replay$' --output-on-failure
& .\build-sp-replay\ecology_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
