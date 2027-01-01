# Two natural pools and a cut through the divide

I2b · 28 December 2026 · after `c6d7bd6` · [Headless data](2026-12-28-twin-pools.csv) · [World replay](Twin_Replay.md) · [Controls](../../games/clearing/README.md#terrain)

**The same opening can discharge, stop or reverse.** Six seconds after cutting, a full north pool sent 0.243 m³/s across the divide with the south initially empty. Starting the south half full reduced that to 0.085 m³/s. With the south full and the north empty, 0.243 m³/s travelled the other way.

| North drains through the first cut | Returning the block isolates the two pools |
|---|---|
| ![Southbound flow](twin-pools/open.jpg) | ![Closed ridge](twin-pools/closed.jpg) |
| **Alternate opening** | **South drains back toward the north** |
| ![Second outlet](twin-pools/bypass.jpg) | ![Flow reversal](twin-pools/reverse.jpg) |

## Play

Open [Microvoxel Terrain](../../games/microvoxel/README.md) or [Traditional 3D Terrain](../../games/traditional_3d/README.md) from a fresh launch.

1. Press **J F X**. The left pool fills. Removing one cubic metre of soil opens the first connection. Wait several seconds.
2. Press **F5**, then **R**. The cut closes. Each side keeps its own water. **F9** reloads the open connection.
3. Press **R V X** to close the main cut, aim at the other crest cell and open it. **U** fills the south from the reserve. **[** withdraws up to 3 m³ from the north. Watch the signed crossing rate change direction.
4. **I** shows the balance. **P** pauses, **N** steps. **T** recovers all water, leaving the excavations. Use **R** once per outstanding cut. To see a drop, start with **O X** before **J F X**. **O** aims at the receiving bed.

The gallery includes an ordinary closure in Traditional 3D and a second run with the deeper landing in Microvoxel. The [replay](Twin_Replay.md) describes that second sequence precisely.

## Why this site

The previous [hillside](Terrain_Water.md) descends past the supported area. Simply shutting its boundary would put a hidden dam across a slope. Searching the same seed for two naturally closed terraces with removable shared rim cells found a pair near (291, 266). Their floors are at 50 m, with a common first lip at 51 m. North covers 6 m², south 8 m². GEO1 already supplies both hollows. No generator changes or placed walls are involved.

[Survey parameters](../../examples/twin_pools.hpp) fix the viewpoints, metering points and numerical window. The [water owner](../../game/terrain/terrain_water.cpp) checks both original terraces and their capacities, rejects overlaps and certifies continuous current bed support on a 22 × 16 m patch. All boundary beds must reach at least the original rim. The trial has a closed outer stencil and no perimeter sink. The only available supply is the combined 14,000 kg at 12 °C. Excavating extra space never creates water. The older **7** site retains its collector, previous checkpoint format and measurements. Use **T** before selecting another water site. One active site is supported per survey.

Both inlets meter instantaneous test pours or withdrawals up to the original rim or available liquid. Excavating (291, 50, 266) or (292, 50, 267) creates an ordinary wettable bed. One-cell returns must displace all water into immediate neighbours with space, without landing conflicts. An overfull local return fails atomically even when distant space remains. Lowering (291, 49, 267) adds 1 m³ of capacity and enough clearance for actual airborne transfers.

[W6a transport](../../engine/simulation/water/natural_water.cpp) advances at 60 Hz. Current heads over each sill and donor limits determine individual face transfers. The previous step's flow is a measurement. It never drives the next step. The HUD sums signed transfers crossing z = 267 at launch, positive to the south. A drop in flight has left its donor but has yet to reach the other surface. North and south volumes are measured on the original footprints. Other wetted beds are accounted under cuts. The solver has no directional momentum, wind or heat exchange. The [W6d control](Basin_Channel.md) retains momentum in a guided reach. This short passage uses the simpler face law with actual terrain and an independent settled-volume comparison.

## Results

Mass in kg, measured at 60 s except for the signed crossing at 6 s. The dam and bypass cases restore the main block immediately after the 6 s sample. The bypass opens at 12 s. At the end of the listed trials there are no pending drops. The remainder of 14,000 kg is in reserve.

| Condition | Flow at 6 s m³/s | North | Other beds | South | Northern / southern probe m |
|---|---:|---:|---:|---:|---:|
| South empty | +0.243 | 2,401.87 | 400.02 | 3,198.12 | 50.400 / 50.400 |
| South half full | +0.085 | 4,001.69 | 666.68 | 5,331.63 | 50.667 / 50.667 |
| Both full | 0 | 5,598.49 | 933.27 | 7,468.24 | 50.933 / 50.933 |
| Only south filled | −0.243 | 3,198.43 | 533.26 | 4,268.31 | 50.533 / 50.533 |
| Dam | +0.243 | 3,926.54 | 0 | 2,073.46 | 50.655 / 50.259 |
| Dam then bypass | +0.243 | 2,401.86 | 400.02 | 3,198.13 | 50.400 / 50.400 |
| Landing deepened | +0.231 | 2,001.60 | 333.34 | 3,665.06 | 50.333 / 50.333 |
| Both cuts from start | +0.222 | 2,251.76 | 749.99 | 2,998.26 | 50.375 / 50.375 |

Two open cuts delivered 2,117.47 kg to the south by six seconds versus 2,059.88 through one cut. They also filled a second cubic metre of channel space and reduced the remaining head. An instantaneous rate alone can hide the earlier transfer. Even with both pools full, opening a dry cut first takes water from both sides.

[Engine tests](../../tests/twin_pools.cpp) compare all 15 joined bed levels in the single-cut cases with a freshly discovered W1 settled basin within 1 mm. With 6 m³ the analytical equilibrium is 50 + 6/15 = 50.4 m. The two cuts give 50 + 6/16 = 50.375 m. Stepwise mass and sensible heat residuals across all cases stayed below **5.46 × 10⁻¹² kg** and **4.77 × 10⁻⁷ J**. These are checks on conservation and equilibrium. The discharge coefficient and transient response still need calibration.

## Costs and reproduction

Windows x64 Release, Ryzen 7 7800X3D, Clang 23 LLVM MinGW. Build with `cmake --build build --config Release --target twin_pools_tests twin_pools_bench`. Run `ctest --test-dir build -C Release -R "^twin_pools$" --output-on-failure` and `build\twin_pools_bench.exe` for CSV. The [driver](../twin_pools.cpp) rotates nine cases through three passes and records cumulative timing statistics at 0.5, 1.5, 6, 12, 30 and 60 s. All 54 case/time checksums repeated exactly. A second landing run unloads both hydraulic regions during a fall and restores them in reverse order.

| 60 s workload | Mean µs | p50 | p95 | p99 | Max | Peak tracked B |
|---|---:|---:|---:|---:|---:|---:|
| South empty | 1.806 | 0 | 5.9 | 10.7 | 25.3 | 19,184 |
| South half full | 0.864 | 0 | 5.7 | 5.8 | 14.4 | 19,184 |
| Both full | 0.304 | 0 | 0.1 | 5.8 | 17.5 | 19,184 |
| Reverse | 1.399 | 0 | 5.7 | 6.0 | 15.2 | 19,152 |
| Dam then bypass | 2.040 | 0 | 6.9 | 10.7 | 16.8 | 19,184 |
| Deeper landing | 2.147 | 0.1 | 7.1 | 11.6 | 23.4 | 21,488 |

Values are medians of the three pass statistics. The 60 s means include rest, often below timer resolution. Over the first six seconds with the south empty, mean / p50 / p95 were 7.20 / 5.6 / 10.7 µs. Over the full minute this cost 108.35 µs per simulated second. Discovery took 236.6 µs, excavation 213 µs and the final 8,608 B WTR2 took 34.7 / 258.9 µs to encode / restore in memory. These timings exclude disk I/O, rendering and auditing. Retained water bytes include vector capacity. Temporary copies, scratch, geology, allocator overhead and regional payloads are separate. This tiny site cannot establish river-scale cost.

**Next test.** Connect unequal floors through a longer reach with a real overflow destination. Compare current and head against W6d, choose a strategy for unavailable receivers and account for any deferred crossing before attempting simultaneous catchments.
