# Ridge edits and moving landings

30 December 2026 · [Integrated replay](../../tests/ridge_control_replay.cpp) · [Water capability register](../../docs/Capability_Inventory.md) · [Ridge geology](Land_Replay.md)

## WATER-11

The same paused survey received 19,000 kg at the upper pool. The client cut the channel, raised the dam with two original parcels at tick 240, cut the bypass at 330 and removed the dam at 480. Each step advanced 1/60 s. The gauges sum the three unit-area columns immediately below each route at Z 22 through 24. The main channel lies at X −881 and the bypass at −882. Flow is positive toward Z 22.

| Observation | Main water (kg) | Bypass water (kg) | Main if last operation omitted (kg) |
|---|---:|---:|---:|
| Before dam | 1,076.05 | 0 | — |
| Immediately after dam | 1,316.56 | 0 | — |
| 90 ticks later | 746.90 | 0 | 1,647.80 |
| 150 ticks after bypass | 969.78 | 1,216.57 | 949.50 |
| 120 ticks after removal | 1,650.78 | 1,583.33 | 1,208.66 |

The first jump equals half the water displaced by the lower parcel. Flow through the main gauge stopped and the downstream stretch receded. The bypass carried 862.26 kg/s while the main gauge still read zero. After removal both routes carried water, with 802.50 kg/s through the main gauge. Each control continued a copy of the same numerical field from immediately before the corresponding operation. These are transient comparisons within the 16 × 17 survey. The test does not assume the impounded water could never overtop the dam.

The next table reports single Release CPU measurements from the two saved games in grid / mesh order. Edit time includes hydraulic and geological acceptance, inventory and invalidation. Rebuild time covers warm material pages and the neighbouring corner projections. Every sample in the affected channel strip agreed with the authoritative material after admission. A second preparation found no changes.

| Operation | Edit (µs) | Rebuild (µs) | Material range (B) | Corner pages |
|---|---:|---:|---:|---:|
| Channel | 187.2 / 183.1 | 94.3 / 97.3 | 2,048 | 6 |
| Dam | 32.6 / 36.5 | 58.1 / 56.3 | 1,024 | 4 |
| Bypass | 134.7 / 131.0 | 94.2 / 93.6 | 2,048 | 6 |
| Remove | 31.3 / 31.7 | 56.8 / 56.4 | 1,024 | 4 |

## WATER-12

An aimed excavation lowered the landing at (−881, 18) from 45 to 44 m. The second branch returned the same stone before launch. The third also returned it and then excavated it again while the leading batch was airborne. All three saved at tick 20 and continued alongside an uninterrupted copy. The two low-floor branches also tried to put the block back under the falling water. Both attempts left every checkpoint byte unchanged. The survey reserves an active target against an upward edit even before it wets.

| Landing | First contact tick | Receiver at tick 180 (kg) | Receiver heat (J) |
|---|---:|---:|---:|
| Low | 57 | 0.316786 | 15,890 |
| Raised before launch | 49 | 44.6411 | 2,239,200 |
| Lowered during flight | 57 | 0.316786 | 15,890 |

Starting at 48 m, the first batch carried 0.791311 kg and 39,692.2 J. An independent free-fall calculation with 9.81 m/s² and the current dry bed predicted all three contact ticks. No water reached the landing earlier. The deposited mass and heat at first contact equalled the original batch. Both full client records matched at contact and at tick 180 across restart.

The audit reads WTR3 and NAT2 inventories directly. It checks the 272 beds against accepted geology, compares each mass with the observed depth and sums the supply, collector, columns and flying batches. Total error stayed below 10⁻⁶ kg and 0.001 J. The water starts at 12 °C. These are checks of retained sensible heat with a uniform supply. The test adds no heat exchange or mixed-temperature model.

## Reproduction

Build `ridge_control_replay_tests` with clearing enabled. The default test generates a seed 3701 wild survey. The additional run here used LLVM MinGW Release and both 29,520 B client captures, then compared final water records and landing measurements against that generated case.

```powershell
./build-wqwater/ridge_control_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The continuations use the shared Terrain commands headlessly. The measurements exclude Vulkan work, disk I/O, input latency and display cost.
