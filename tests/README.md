# Acceptance tests

Run the [build and test commands](../README.md#build-and-play). The following are early checks against parts of the [catalog](../docs/Verification_and_Benchmarking.md). Passing them does not qualify an entire phase.

| Target | Scope and controls |
|---|---|
| [foundation_tests](foundation.cpp) | F-01 to F-04, F-15, F-17, F-34 and S-11 subsets. Signed boundaries and rejections, one-cell cut from a 10 m cube, 729 small cuts against explicit cell membership, analytical heat and rain controls, and [opening](../docs/Verification_and_Benchmarking.md#shared-opening-fixture) with grid, triangle and mixed geometry. Verify hit identity, distances, a retained closed copy, negative translations and a gap before a known hit. |
| [clearing_tests](clearing.cpp) | F-08, S-11 and S-19 subsets. Both host styles exercise the doorway, collision, repeated scene observation, foliage clearance and 100 seconds of fixed inputs. Compare flow, smoke and temperature order under wind and ventilation changes. Check 12 L stored and 0.5 L spilled from 12.5 L supplied. |
| [Window tours](../games/clearing/windows.cpp) | Optional Windows Vulkan inspection. Use `Build.ps1 -Tours` or run each executable with `--tour output-directory`. Drive the shared window keyboard handler, verify interactions, capture the composed frames and exit. Inspect doorway, hearth, flue, ventilation, lamp, collector and creek visually. No image equality or performance claim. |

Keep raw numerical conservation tests separate from reconciliation fault tests. There is no global ledger or automatic repair in these experiments.

## Cabin ventilation check

The [foundation tests](foundation.cpp) check measured area across a one-cell change, incomplete coverage and equal-pressure controls. The [clearing tests](clearing.cpp) compare both providers with a sliding window, an added blocker of the other geometry type, an obstructed shaft, limited makeup air, a taller stack and reversed wind. They also check counterflow at a tall opening, thermal response and the smoke inventory.

Run `build/clearing_tests.exe` to print the 30-second comparison. The door is open, the flue blocked, the fire off and the air at 12 °C inside and out. Start with one unit of smoke and the default wind. The table gives the fraction remaining in the Windows run on 2026-12-22.

| Sash travel | Grid, two layers | Triangle, two layers | Earlier grid, one zone | Earlier triangle, one zone |
|---|---:|---:|---:|---:|
| 0% | 1.000 | 1.000 | 1.000 | 1.000 |
| 25% | 0.586 | 0.590 | 0.581 | 0.584 |
| 50% | 0.362 | 0.365 | 0.352 | 0.354 |
| 75% | 0.247 | 0.249 | 0.235 | 0.237 |
| 100% | 0.189 | 0.190 | 0.177 | 0.178 |

At 0% the door and intake have equal external pressure in this fixture. The two-layer run starts with equal concentrations in both layers and checks that halving the timestep changes remaining smoke by less than 0.001. The absolute difference between hosts must stay below 0.005. The separate single-zone control retains the exponential decay check. Grid snapping changes the area slightly. These are simulated results under the [clearing assumptions](../games/clearing/README.md#scope).

## Layer checks

- A stationary control, an insulated 5,000 J pulse, transfers at both volume limits and invalid steps exercise [layer transport](../src/layers.hpp). Check the combined energy of both air volumes and the lining. During gameplay, include fire input, net exterior heat loss, directly captured smoke and ventilated smoke.
- Night, rain, wind and a fire with the door and window closed reproduced about 0.060 smoke after 120 seconds under the old 99% capture cap. With the flue open and the original intake clear, both hosts now have zero smoke indoors throughout that run. Reducing intake area to one quarter produces over four units of smoke. After shutdown, stored heat falls.
- Burn for 25 seconds with the door, window and damper shut. Compare eye height and transmission while paused. Extinguish the fire, keep the flue blocked, open the door and compare high and low windows from identical states. After 10 seconds the high opening left 1.141 units of smoke in both hosts. The low opening left 1.406 in the grid cabin and 1.404 in the triangle cabin. Clear areas match within each host.
- Both window tours capture the rainy hearth, standing and crouched views, and both window positions. The rising and descending boundary and temperature probes are also checked headlessly.

## Breathing and plume checks

[Clearing tests](clearing.cpp) compare simultaneous standing and crouching samples during six seconds of smoke descent. Check that the standing player coughs, slows and recovers in clean air while lifetime exposure stays recorded. A single doorway with zero net volume flow must still emit smoke from its upper band when its lower band admits air.

For each host and both wind directions, verify the emitting side, a puff beneath the eave, motion past the roof, nonzero exterior concentration and persistence after closure. A clear flue and ample intake should produce only chimney smoke. The [playthrough](../games/clearing/README.md#breathing-and-outdoor-smoke) shows both paths.

## Smoke re-entry

[Foundation controls](foundation.cpp) numerically integrate a parcel, test its compact support and split an oversubscribed parcel between competing requests in a 1 to 3 ratio. Geometry checks distinguish blocked, divided and unavailable panels. [Clearing controls](clearing.cpp) also divide and cover a newly exposed gap with geometry from the other provider.

For an initially clean room check that emitted plus received smoke equals room inventory plus gross exhaust. Across all rooms check that emitted smoke equals indoor, pending, airborne and dispersed inventories combined to within 1e-9 tracer units. Gross exhaust includes repeated crossings. Each parcel can be drawn down only once per transfer.

The Windows run on 2026-12-22 accumulated smoke with a blocked flue for 31 seconds, opened both passages for six seconds and reversed the wind for 1.5 seconds. Closing both passages instead gave zero return. Calm air with the warm cabin produced simultaneous high exhaust and low inflow at both openings.

| Tracer returned after reversal | Grid | Triangle |
|---|---:|---:|
| Window becomes inlet | 0.08139 | 0.08121 |
| Door becomes inlet | 0.04971 | 0.04956 |

The separate two-cabin test places an unlit receiver uphill at offset (−4.8, 5.1, −5.4) m. After 30 seconds of buildup the burning cabin vents through the door in reversed wind. Both cabins solve pressure independently. After 12 seconds the receiving player's exposure was 0.00274 on grid and 0.00271 on triangles in game concentration × seconds. A closed receiving window or a cabin outside the plume gave zero. This tests translated, aligned rooms with outdoor tracer transfer. It excludes a shared obstacle field, exterior heat transport and rendering the second cabin.
