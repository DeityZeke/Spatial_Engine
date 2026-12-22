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

| Sash travel | Grid | Triangle |
|---|---:|---:|
| 0% | 1.000 | 1.000 |
| 25% | 0.581 | 0.584 |
| 50% | 0.352 | 0.354 |
| 75% | 0.235 | 0.237 |
| 100% | 0.177 | 0.178 |

At 0% the door and intake have equal external pressure in this fixture. The test checks exponential decay for each measured exchange rate and a maximum absolute difference of 0.005 between hosts. Grid snapping changes the area slightly. These are simulated results under the [clearing assumptions](../games/clearing/README.md#scope).
