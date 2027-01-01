# I2c · Spill, backwater and diversion between three hollows

28 December 2026 · after `1038e82` · [Client replay and gallery](Ridge_Replay.md) · [Dry survey](Reach_Site.md) · [Raw timings and inventories](2026-12-28-ridge.csv) · [Controls](../../games/clearing/README.md#terrain)

**Open the reach with Z, F, Space in Terrain.** Return two cubic metres of excavated stone with **Tab** after four seconds. The level rises upstream. Open it again two seconds later for a surge, or leave it in place and press **V** to give the water another way around it. A high enough surface can cross the dam or the adjacent shelf.

## Rapid refill and slow drainage · 29 December 2026

The **T** command recovers water and leaves the excavated channel open. A quick **Z F F** after recovery used to close the application at some timings. A 22-tick gap reproduced the failure on the 35th step after the first fill. The shared [face flux](../../engine/simulation/water/channel_flux.hpp) rounded the discharge to zero on a receding wet edge while a separately rounded pressure and momentum expression still gave the dry neighbour an impulse. This failed the existing momentum bound. The launcher paused after the process exited.

The corrected calculation splits forward and reverse transport, cancels opposing speeds before adding the gravity wave speed and uses those same transport terms for momentum. The hydrostatic term uses the factored difference of squared depths. The dry-cell check and water inventory are unchanged. The [channel test](../../tests/channel.cpp) checks a receding film in both directions against the analytical numerical flux. The [reach test](../../tests/reach.cpp) covers ten refill spacings including two presses on one tick, recovery, continued transport and restart. The [client test](../../tests/terrain_view.cpp) recovers a diverted site and repeats a fill after 22 ticks.

**Why the old HUD could appear stuck.** On the open channel with a second fill at 30 seconds, the upper footprint held 64.59 L after six minutes. It was still releasing 0.367 L/s. Those values rounded to 0.06 m³ and +0.00 m³/s. One minute later it held 47.15 L. The flow slows as the layer thins. Quantities under 0.1 m³ and rates under 0.1 m³/s now use litres and L/s, with traces below half a millilitre or half a millilitre per second displayed as zero. The water tint fades continuously at shallow depths. No remaining inventory is discarded.

[![Slow drainage on Traditional 3D after loading the six-minute survey](ridge/draining.jpg)](ridge/draining.jpg)

Both clients ran the closed-basin double fill, excavation, top-up, slow-drain save reload, recovery, rapid refill and final recovery. The repeated 24-second client tours matched at all 80 common times. The original measurements below and the [original replay trace](Ridge_Replay.md) predate the arithmetic change. Binary checkpoints across builds can differ. In a rerun the current case first reached 1 kg in the west hollow at tick 745 instead of 744 and stored 1.82183 m³ there after 24 s. No save format changed.


[![Looking down the excavated reach](ridge/open.jpg)](ridge/open.jpg)

## What moves

The [survey marks](../../examples/river_reach.hpp) identify three real depressions, the gauge positions and convenient batches of dig commands. The [water owner](../../game/terrain/terrain_water.cpp) reads the current beds and tests support below exposed sides. No command sets a flow path, a target hydrograph or a receiver's fill time.

* The seed 3701 window has 16 × 17 metre columns. The upper depression at 48 m holds 19 m³ to its first lip. The 3 and 10 m² hollows below share a 45 m floor and a natural sill at 46 m. These footprints stay fixed for accounting. Water outside them belongs to the remaining reach. All three share a 32 m³ inventory at 12 °C including reserve, airborne liquid and any perimeter collection.
* The playable cut at x = −881 from z = 17 through 24 removes 22 whole GEO1 parcels. Beds change from 49, 49, 50, 49, 49, 47, 46, 46 to 48, 45, 45, 45, 45, 45, 45, 45 m. The earlier [ten-parcel dry test](Reach_Site.md) only checked a path downhill. The parallel cut reaches 45 m along x = −882, z = 20 through 24.
* A batch stages both owners and the client's return order. A failed member leaves them unchanged. An ordinary local edit recertifies its affected column. Lowering the minimum extends the support check to the entire patch. A distant edit changes the geology revision without rebuilding local support. Returns move at most one cubic metre per block to adjacent open columns and keep the overlying liquid. An incoming drop at the insertion or missing original stone can prevent a return.
* The [current update](../../game/terrain/terrain_current.cpp) uses the same [hydrostatic face calculation](../../engine/simulation/water/channel_flux.hpp) as the W6d channel, on two axes with tangential momentum carried by the donor. Each column owns horizontal momentum in kg m/s. A 1/60 s tick can split into smaller steps using a step limit of 0.21 m divided by the maximum over cells of the sum of component speed and wave speed. At a drop exceeding 0.75 m the outgoing mass and sensible energy enter the existing ballistic flight inventory until contact. Rates at faces count departure. A receiver's inventory counts landing.
* At a jet, impact or displaced return, horizontal momentum can be lost. Bed forces react on the terrain. Mechanical losses do not heat the water here. These checks close mass and sensible heat only. A single free surface per column excludes submerged passages, overhangs in the active layer, spray and shaped beds. The outer collector limits the domain. It stayed empty in these runs.

## Comparison on identical excavations

Run `cmake --build build --target reach_bench reach_tests`, then `build\reach_bench.exe` for CSV and `ctest --test-dir build -R "^reach$" -V` for [regressions](../../tests/reach.cpp). Windows x64 Release, LLVM MinGW, Ryzen 7 7800X3D. The [driver](../reach.cpp) measures three passes in fixed order of 1,440 ticks per case. The table uses nearest-rank p50 and p95 of 72 one-second **mean** advancement times per case. Individual tick maxima are in `peak_us`. Discovery, batch edits, observations, persistence and rendering fall outside that timing. The clock includes ordinary host activity.

| Case | First kg in lower pool, s | First kg west, s | West at 24 s, m³ | Advance p50 / p95, µs |
|---|---:|---:|---:|---:|
| Existing head-driven transfer | 4.03 | 16.63 | 0.780 | 7.10 / 16.26 |
| Horizontal current | 2.40 | 12.40 | 1.822 | 13.72 / 24.55 |
| Current with 3 m³ already below | Prefilled | 6.82 | 4.483 | 12.85 / 20.50 |
| Return dam at 4 s, reopen at 6 s | 2.40 | 9.62 | 1.822 | 13.37 / 14.99 |
| Return dam at 4 s, divert at 6 s | 2.40 | 6.10 | 5.757 | 8.56 / 8.72 |
| Store only nonzero currents in both regions | 2.40 | 12.40 | 1.822 | 14.32 / 17.34 |

The first two cases start with 19 m³ above and dry receivers. All timing thresholds refer to water present in a hollow. The first open-face rate matches ½√9.81 m³/s for the local numerical flux. At the middle face between z = 19 and 20 the current still carried up to 0.698 m³/s against a surface rise exceeding 0.1 mm. Raising the receiving head yielded a minimum of −0.179 m³/s. Head-only transfer lacks this inertial carry. The current costs more and adds useful behaviour. Neither method is a calibration to a measured stream.

At 6 s the upstream gauge with the dam read 46.532 m and 0.359 m³/s versus 45.640 m and 1.028 m³/s open. One second after reopening it carried 1.784 versus 0.865 m³/s. The two-second dam also changed when the west side first got wet. The test measures backwater and release. It leaves the time to full equilibrium open.

## Persistence and residency

WTR3 binds the ordered current components and existing water inventory to GEO1. Restart validates both owners, including zero momentum on dry support. The two older water sites retain WTR1 and WTR2. The [tests](../../tests/reach.cpp) change either region to ordered records of nonzero current, restore mid-flight, change both beds and residence, then compare canonical bytes with fully retained current every ten ticks over 1,200 ticks and again at the end. Beds, mass, heat, face links and flight ownership stay live throughout. This is exact compression of one field. Full hydraulic owner eviction remains the earlier, suspended [two-region experiment](Twin_Pools.md).

At 24 s the current arrays fell from 4,352 to 1,776 B and total tracked water storage from 58,256 to 55,680 B. This excludes temporary dense stepping arrays, geology, allocator overhead and the renderer. Keep dense current in the clients while the sparse experiment has higher median cost here.

Over all six short cases peak absolute inventory discrepancies stayed below 7.64 × 10⁻¹¹ kg and 4.06 × 10⁻⁶ J. The longer test runs 36,000 steps per case, checks balances each step and round-trips a snapshot every second. Two runs toggle the dam every eight seconds with periodic attempts to add water above and withdraw below. A third route opens in the last run.

| 600 s case | Dam changes | Final kg error | Final J error | Collected kg |
|---|---:|---:|---:|---:|
| Open | 0 | −4.37e−11 | −1.91e−6 | 0 |
| Cycled | 75 | +1.67e−10 | −5.48e−6 | 0 |
| Cycled with diversion | 75 | −7.64e−11 | +1.19e−6 | 0 |
