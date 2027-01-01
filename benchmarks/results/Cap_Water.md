# G2 · Water over a shaped lip

28 December 2026 · after `c6d7bd6` · [Control](../../examples/cap_water.hpp) · [Checks](../../tests/cap_water.cpp) · [Driver](../cap_water.cpp) · [240 samples](2026-12-28-cap-water.csv) · [Original static dish and depth maps](Sculpting.md#a-shaped-storage-boundary)

With 1,000 kg in the shaped depression, removing the same wedge released **793.46 kg** into an 8 m² basin in one minute, versus **644.71 kg** into a 1 m² basin. The smaller receiver flooded the notch and the two surfaces settled at the same elevation. Starting the wide receiver almost full made water move in the opposite direction.

This headless comparison covers parts of S-07, S-08, S-10 and F-18. It exercises the eight facets of the [G1 dish](../../examples/sculpt.hpp) as actual hydraulic support. Keep the [playable geological survey](Terrain_Water.md) separate until a shaped bed also supports its ownership, transport and editing contracts.

## Owners and edit

The 2 × 2 m dish has a central low point at 0 m. Four [TerrainCaps](../../game/terrain/terrain_boundary.cpp) supply bed elevation, free volume, solid displacement and the two edges on the north side. Across that side a vented, rectangular [settled basin](../../engine/simulation/water/basin.cpp) starts at z = 1 m. Its floor is at 0 m. Both basins have a 1 m exterior rim. Each holds its own liquid mass and sensible heat at 1,000 kg/m³. The source starts with 1,000 kg at 18 °C. The receiver starts empty except in the reverse case.

1. Lower the middle north vertex from 1 m to 0.5 m. The missing solid measures 0.25 m³. A revisioned intact or cut state represents the wedge. No water moves during the edit. At fixed mass the water level drops to 0.923661 m because excavation adds space.
2. Only 1/6 m³ fits below the first spill point now. The geometry still contains 1.25 m³ below the **exterior** rim. Water above the notch flows at a finite rate. Each 1/60 s step integrates the pressure difference across the submerged and free parts of the opening. The two sides exchange exactly one accepted [Liquid](../../engine/simulation/water/water.hpp) batch. The batch carries the donor's current specific heat content. A step cannot cross the equal-level solution or lower the donor below the sill.
3. To return the wedge, check the intact capacity before committing the edit. A stale revision, duplicate edit or insufficient room leaves the state unchanged. The reverse case rejects a return after just one tick. Both pools remain available for replay.

The control assumes immediate levelling inside each pool and direct transfer at the shared edge. The rectangular receiver has no extra outlets. There is no momentum, free-fall delay, gas compression, moving bed, erosion, solid thermal exchange or mechanical energy accounting. This is a two-state geometry trial. It provides neither general connectivity discovery nor detached wedge ownership.

## Physical and numerical checks

| Run | Receiver | Mass in dish at 2 s | At 8 s | At 60 s | Final levels, dish / receiver |
|---|---|---:|---:|---:|---:|
| Free discharge | 8 m², empty | 679.35 kg | 384.97 kg | 206.54 kg | 0.53709 / 0.09918 m |
| Backwater | 1 m², empty | 679.35 kg | 387.75 kg | 355.29 kg | 0.64471 / 0.64471 m |
| Repair after 2 s and reopen after 8 s | 1 m², empty | 679.35 kg | 679.35 kg | 355.29 kg | 0.64471 / 0.64471 m |
| Reverse | 8 m², 7,600 kg at 4 °C | 1,058.96 kg | 1,058.96 kg | 1,058.96 kg | 0.94263 / 0.94263 m |

The **first step** sends 3.95587 kg into either empty receiver. In the reverse case 2.00652 kg enters the dish. The first two seconds of the free and backwater releases agree because both tail levels are below the sill. Repair raises the source surface from 0.80613 to 0.87908 m and stops the transfer for six seconds. By 60 s the free discharge is still active.

The notch width is four times the elevation above the sill. Let d be the submerged height above the sill and x the height above the higher of the sill and the lower surface. Integrating the horizontal opening strips weighted by the square root of relative head gives the equivalent area

```text
A = 4 (d²/2 + 2dx/3 + 4x²/15)
```

[hydraulicVolume](../../engine/simulation/water/water.cpp) evaluates the old-head volume with effective area 0.43 A, head magnitude x and gravity 9.81 m/s². The coefficient is experimental. The tests independently sum 65,536 thin strips read from actual edge slopes. Free, submerged and reverse transfers agree within 10⁻⁹ m³ per sampled step.

For the wide free discharge there is also a time-dependent control. The cut triangles give V(h) = 4h³/3 − 2 max(h − 0.5, 0)³/3. With u = h − 0.5 above the sill, the derivative is 2u² + 4u + 1. Integrating the volume change divided by the discharge law gives

```text
F(u) = 4 sqrt(u) − 8 / sqrt(u) − 2 / (3 u^(3/2))
k = 0.43 (16/15) sqrt(2g)
elapsed = (F(initial u) − F(current u)) / k
```

Over 3,600 steps the numerical surface and stored mass stayed within **0.4 mm and 0.8 kg** of the independent inverse-time solution. At 60 s the exact solution holds 206.568 kg. This compares time integration under the chosen law. Laboratory calibration remains open.

The largest mass and sensible heat residuals across the four runs and both implementations were **3.64 × 10⁻¹² kg** and **2.24 × 10⁻⁷ J**. Tests also check pressure above the facets, dry and out-of-support samples, recovery, rejection of a damaged checkpoint and rejection of a resealed impossible geometry. CPW1 stores both liquids, their initial total, receiver area, revision and tick. Revision parity identifies the two possible beds. Each sampled restart reproduced 20 further steps byte for byte. CPW1 is local to this experiment.

A separate exploratory sweep of 2,000 fractional receiver footprints found four cases where the old save re-encoded identically but later steps diverged by rounding. Converting the receiver geometry through kilograms lost one bit of area. Saving its one-metre-depth volume directly recovered identical future states throughout the repeat sweep. The [fractional footprint test](../../tests/cap_water.cpp) preserves one such input and compares the next 50 steps after reload.

## Capacity work

The direct control re-integrates the four caps at each query in a 48-step level inversion. The second path rebuilds a two-coefficient cubic when the lip changes. Its coefficients come from the cap volumes at the sill and exterior rim. This reduction assumes one central minimum, one possible lower lip vertex and an unchanged diagonal. The tests compare 1,025 levels on each bed against direct clipping. The maximum mass difference between the two advancement paths across all recorded ticks was under 5 × 10⁻¹³ kg.

| Condition | Direct mean µs | Cached mean µs | Cached p50 / p95 / p99 / max µs | Cached µs per simulated second |
|---|---:|---:|---:|---:|
| Free discharge | 4.560 | 0.596 | 0.6 / 0.7 / 0.7 / 1.6 | 35.78 |
| Backwater | 4.063 | 0.386 | 0.3 / 0.6 / 0.7 / 1.3 | 23.18 |
| Repair | 3.723 | 0.355 | 0.3 / 0.6 / 0.7 / 1.9 | 21.27 |
| Reverse | 3.878 | 0.342 | 0.3 / 0.4 / 0.6 / 1.3 | 20.55 |

Windows x64, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, C++20, `-O3 -DNDEBUG`. Five rotated passes of four scenarios, direct then cached, 60 simulated seconds per run. Each table value is the median of the five run statistics. Timing includes level inversion, accepted transfer and limiting. Resting ticks count. Clock overhead matters at this scale. Raw rows separately time setup, edits, checkpoint and restore. Each owner tracked 248 B including the receiver vectors and both paths used the same structure. Checkpoints occupied 80 B. These figures exclude allocator overhead, stack, the control trace and the test harness. No rendering or disk writes are timed.

Two optimized executions reproduced the same 21 non-timing fields in all 240 rows. The focused test passed with trap-mode undefined-behaviour checks in the test and header code, linked to uninstrumented Release libraries. From a configured Release build, run

```powershell
cmake --build build --config Release --target cap_water_tests cap_water_bench
ctest --test-dir build -C Release -R "^cap_water$" --output-on-failure
.\build\cap_water_bench.exe | Set-Content -Encoding Ascii build/cap-water.csv
```

Keep the direct facets as the geometry control and retain the cached inversion for this bounded case. A larger trial must detect additional minima and disconnected areas before sharing a surface. The [SpatialLab guide](../../docs/research/SpatialLab.md) led to a read-only review of the sibling environmental water volumes proposal on independent storage and head. This study uses the local C++ implementations and no external code or measurements.
