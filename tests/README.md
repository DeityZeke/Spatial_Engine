# Acceptance tests

Run the [build and test commands](../README.md#build-and-play). The following are early checks against parts of the [catalog](../docs/Verification_and_Benchmarking.md). Passing them does not qualify an entire phase.

| Target | Scope and controls |
|---|---|
| [foundation_tests](foundation.cpp) | F-01 to F-04, F-15, F-17, F-34 and S-11 subsets. Signed boundaries and rejections, one-cell cut from a 10 m cube, 729 small cuts against explicit cell membership, analytical heat and rain controls, and [opening](../docs/Verification_and_Benchmarking.md#shared-opening-fixture) with grid, triangle and mixed geometry. Verify hit identity, distances, a retained closed copy, negative translations and a gap before a known hit. |
| [environment_tests](environment.cpp) | Standalone reaction, chamber, transfer, rollback and obstacle checks with no game dependency. |
| [clearing_tests](clearing.cpp) | F-08, S-11 and S-19 subsets. Both host styles exercise the doorway, collision, repeated scene observation, foliage clearance and 100 seconds of fixed inputs. Compare flow, smoke and temperature order under wind and ventilation changes. Check 12 L stored and 0.5 L spilled from 12.5 L supplied. |
| [Window tours](../games/clearing/windows.cpp) | Optional Windows Vulkan inspection. Use `Build.ps1 -Tours` or run each executable with `--tour output-directory`. Drive the shared window keyboard handler, verify interactions, capture the composed frames and exit. Inspect doorway, hearth, flue, ventilation, lamp, collector and creek visually. No image equality or performance claim. |

Keep raw numerical conservation tests separate from reconciliation fault tests. There is no global ledger or automatic repair in these experiments.

## Independent environment tests

Use the [engine-only build](../src/README.md#environmental-module) to exclude both games and Vulkan. A separate 12 m³ chamber supplies its own source, temperatures and vents. Full output is 900 W. At 15% oxygen a one-second sealed step adds 450 J and 0.005 tracer units and consumes 0.001 equivalent m³ of oxygen. Zero oxygen stops the reaction. With both layers initially depleted and the vents reopened, lower-layer oxygen reached 13.38%, 17.27%, 18.67% and 19.31% at 15-second intervals. Power rose from zero to 838 W in 60 seconds.

Two translated chambers exchange smoke and retain one initial unit across rooms, pending emissions, active clouds and dispersion within 1e-10. Repeated read-only observations leave the replay unchanged. Reject duplicate state, a later invalid volume limit, a later negative lifetime and missing obstacle coverage during transport. Verify unchanged counters and inventories and resume against a clean replay.

Compare 3,362 mixed-scene segment queries with linear traversal. Repeat overhead interception, edge escape and removal with analytical boxes, grid solids and triangle surfaces. The clearing test additionally tracks the same cloud through 0.6 seconds with and without the canopy, reverses wind and checks both tracer ledgers. Rejecting a second cabin also preserves the first cabin's time, smoke and rain collection.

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
- Night, rain, wind and a fire with the door and window closed reproduced about 0.060 smoke after 120 seconds under the old 99% capture cap. With the flue open and the original intake clear, both hosts now have zero smoke indoors throughout that run. Reducing intake area to one quarter produced over four units of smoke with fixed fire power. With oxygen coupling the same run produces about 2.41 units. After shutdown, stored heat falls.
- Burn for 25 seconds with the door, window and damper shut. Compare eye height and transmission while paused. Extinguish the fire, keep the flue blocked, open the door and compare high and low windows from identical states. After 10 seconds the high opening left 1.141 units of smoke in both hosts. The low opening left 1.406 in the grid cabin and 1.404 in the triangle cabin. Clear areas match within each host.
- Both window tours capture the rainy hearth, standing and crouched views, and both window positions. The rising and descending boundary and temperature probes are also checked headlessly.

## Oxygen and combustion

[Foundation controls](foundation.cpp) compare the layer update with a hand-calculated transfer. Starting with 2.0 and 0.5 equivalent m³ of oxygen, the fixture admits 0.5, exhausts 0.2, transfers 0.2 upward and consumes 0.15. Expect 2.2 below and 0.45 above. Check both volume limits and reject overdrafts and invalid exterior fractions without changing the room.

[Clearing controls](clearing.cpp) start with 75 m³ of air at 20.9% oxygen. Each step checks that initial oxygen plus imported oxygen equals remaining, exported and consumed oxygen within 1e-9 equivalent m³. At full power the accelerated hearth consumes 0.045 equivalent m³/s and supplies 21 kW and 0.065 smoke units/s. Compare the first ten seconds against linear depletion. With the flue blocked, halving the timestep must change final inventory and normalized fire power by less than 0.001 each. Zero oxygen must suppress heat and smoke even with ignition enabled.

Windows runs on 2026-12-22, daytime with default wind and the door and window closed for 120 seconds, followed by 25 seconds with both open in the clear-flue case.

| Measurement | Grid | Triangle |
|---|---:|---:|
| Blocked flue, fire power at 120 s | 31.86% | 31.86% |
| Clear flue, fire power at 120 s | 51.66% | 51.71% |
| Clear flue, mouth oxygen at 120 s | 16.308% | 16.310% |
| Mouth oxygen after cross ventilation | 19.416% | 19.410% |
| Fire power after cross ventilation | 100% | 100% |

In clear air, check that oxygen strain slows the player while smoke exposure, cough and smoke strain stay zero. Both [Vulkan tours](../games/clearing/windows.cpp) repeat the clear-flue comparison at night in rain, check pause and recovery, and capture `full-fire`, `rainy-hearth` and `fresh-air`.

## Breathing and plume checks

[Clearing tests](clearing.cpp) compare simultaneous standing and crouching samples during six seconds of smoke descent. Check that the standing player coughs, slows and recovers in clean air while lifetime exposure stays recorded. A single doorway with zero net volume flow must still emit smoke from its upper band when its lower band admits air.

For each host and both wind directions, verify the emitting side, a puff beneath the eave, motion past the roof, nonzero exterior concentration and persistence after closure. A clear flue and ample intake should produce only chimney smoke. The [playthrough](../games/clearing/README.md#breathing-and-outdoor-smoke) shows both paths.

## Smoke re-entry

[Foundation controls](foundation.cpp) numerically integrate a parcel, test its compact support and split an oversubscribed parcel between competing requests in a 1 to 3 ratio. Geometry checks distinguish blocked, divided and unavailable panels. [Clearing controls](clearing.cpp) also divide and cover a newly exposed gap with geometry from the other provider.

For an initially clean room check that emitted plus received smoke equals room inventory plus gross exhaust. Across all rooms check that emitted smoke equals indoor, pending, airborne and dispersed inventories combined to within 1e-9 tracer units. Gross exhaust includes repeated crossings. Each parcel can be drawn down only once per transfer.

The Windows run on 2026-12-22 accumulated smoke with a blocked flue for 31 seconds, opened both passages for six seconds and reversed the wind for 1.5 seconds. Closing both passages instead gave zero return. Calm air with the warm cabin produced simultaneous high exhaust and low inflow at both openings.

| Tracer returned after reversal | Grid | Triangle |
|---|---:|---:|
| Window becomes inlet, authored roof (d81e514) | 0.08138 | 0.08118 |
| Door becomes inlet, authored roof (d81e514) | 0.04911 | 0.04896 |
| Window becomes inlet, local geometry (39bd05d) | 0.05038 | 0.04959 |
| Door becomes inlet, local geometry (39bd05d) | 0.03672 | 0.03737 |
| Window becomes inlet, shared geometry and masked intake | 0.04990 | 0.04909 |
| Door becomes inlet, shared geometry and masked intake | 0.03656 | 0.03716 |

The earlier run was saved before extraction. All other printed single-room controls for opening areas, purge, temperature-dependent draft, oxygen, power and high versus low openings matched at reported precision. The changed cloud trajectories alter concentrations at the intake samples. These differences establish sensitivity to geometry. They do not establish physical accuracy.

The separate two-cabin test places an unlit receiver uphill at offset (−4.8, 5.1, −5.4) m. After 30 seconds of buildup the burning cabin vents through the door in reversed wind. Both cabins solve pressure independently. After 12 seconds the receiving player's exposure was 0.00132 on grid and 0.00135 on triangles in game concentration × seconds (0.00236 and 0.00240 at 39bd05d, 0.00274 and 0.00271 at d81e514). A closed receiving window or a cabin outside the plume gave zero. This tests translated, aligned rooms with outdoor tracer transfer. It includes shared obstructions. Exterior heat transport remains open.

## Shared obstructions

[Independent tests](environment.cpp) put a screen only in the receiving region, translate both sites and compare analytical boxes, grid solids and triangle meshes. Force a parcel's free-space radius through the screen. Its centre stays on the source side, masked density across the screen is zero, same-side density is positive and the inlet receives nothing. Open a gap during observation, check the retained prior snapshot, then advance and verify crossing, delivery and total tracer within 1e-10. Unknown space in front of a known blocker rejects a probe in either placement order. Unknown space behind it is irrelevant. A failed sampling step publishes no changes.

The [playable ridge](../games/clearing/README.md#two-cabins-on-the-ridge) places the unlit receiver at (−5.25, 4.875, −5.5) m on a stone terrace. The [clearing test](clearing.cpp) repeats each layout from a clean reset. Both cabins have opposing openings, reversed wind and blocked flues. The receiver has identical initial pressure bands for all screens. The following results cover 720 steps at 60 Hz after 30 seconds of lower cabin buildup.

| Screen | Grid first arrival | Triangle first arrival | Grid received | Triangle received |
|---|---:|---:|---:|---:|
| Sealed | None | None | 0 | 0 |
| Seven boards removed | 4.23 s | 4.10 s | 0.02584 | 0.02659 |
| Removed | 3.75 s | 3.67 s | 0.04170 | 0.04406 |

Check the combined tracer budget every step to 1e-9. Also remove boards during the sealed run, require no inventory change at the edit and verify intake within two seconds. The Vulkan tour edits at eight seconds, so its arrival clock differs from these fresh starts. Setup and 720-step CPU timings printed by the test are diagnostics, including conservation checks and excluding rendering. They cannot establish frame rate or general scalability.

## Window resize regression

On an interactive Windows desktop run `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tests\Resize.ps1` after building. The [probe](Resize.ps1) selects each game's own Win32 window by process and class, then samples the centre pixel of the starting scene for one second at each size. Keep the window visible and the camera stationary. The old presenter occasionally exposed a black centre while painting bars. With retained painting both games produced zero black samples at 1280 × 720, maximized 2560 × 1377, 1034 × 796 and 1444 × 526 on the development machine. This targets intermittent black clears. It cannot diagnose all driver, monitor or timing artifacts.
