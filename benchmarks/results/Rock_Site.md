# I2d · Limestone arch and shaped spill

29 December 2026 · [Specimen](../../examples/rock_site.cpp) · [Tests](../../tests/rock_site.cpp) · [Benchmark](../rock_site.cpp) · [42 measured rows](2026-12-29-rock-site.csv) · [G2 hydraulic control](Cap_Water.md)

Cutting a **0.25 m³ wedge** halfway down the rim exposes a V-shaped outlet. With 940 kg in the dish and 400 kg downstream the first step sends 3.50 kg outward. Starting with 180 kg in the dish and 3,600 kg downstream sends 3.43 kg back through the same opening. Returning the stone stops both flows.

This bounded experiment covers parts of F-08, F-18, F-31, S-07, S-08 and S-10. The two wet supports occupy just 8 m² inside the 9 × 18 m specimen. The remainder is dry. Existing [GEO1](Geology.md) saves and metre-bed water studies retain their own geometry.

## Reproduce the spill

In either [Terrain client](../../client/application/windows.cpp) press **F6** to enter the [limestone view](../../client/presentation/rock_view.inl). Use **1** for the arch, **2** for the notch or **3** for an overhead view. Press **P** to pause before cutting. **X** moves the wedge into stock. Watch the bowl level drop while the water totals remain unchanged. **N** advances one step. **P** resumes continuous exchange. **R** returns the same wedge.

**Home** starts over with the low receiver. **U** starts over with the high receiver. Try **U**, **X** and watch for a negative rate as the dish fills from downstream. Use **F5** to save, **F9** to load paused, and **F6** to leave. Saves are separate for each client.

## Physical support and operations

The authored sections run from z = −5 to +13 m. Tilted courses, recesses, spalls, narrow shelves and an arch between z = 4.1 and 9.5 m form a closed limestone solid. The floor, passage, soffit and crown admit multiple intersections on a vertical line. The colours distinguish exposed layers within one rock type. The exterior sides and base are section cuts.

The solid uses a triangle boundary with one uniform interior. Its 383 vertices, 1,149 edges and 766 oriented faces include the eight [TerrainCap](../../game/terrain/terrain_boundary.cpp) facets of the dish and the floor and walls of a 4 m² [settled basin](../../engine/simulation/water/basin.cpp). The [G2](../../examples/cap_water.hpp) support defines both the cap diagonals and available water volume. The centre of the common rim at z = 1 m drops from 1 to 0.5 m, moving five triangles. Storage below the exterior rim rises from 1 to 1.25 m³. Only 1/6 m³ now fits below the first spill. The submerged opening widens by 4 m for every metre above the new sill.

- `scene()` and `surface()` expose the same triangle coordinates for spatial queries and display. `sample()` uses the exact half-open bed and receiver support within the wet region. Elsewhere it uses the orientation of the first crossing along an oblique ray. Use off-surface probes there. Exact tangencies and shared edge hits outside the wet region have no general solid ownership guarantee.
- `edit(expectedRevision, true)` exchanges the wedge for an `Inventory` receipt bound to this specimen. At 2,600 kg/m³, 860 J/(kg K) and 12 °C it holds **650 kg, 559 kJ/K and 6.708 MJ** relative to 0 °C. The retained solid changes from 805.822851 to 805.572851 m³. Returning the wedge consumes the receipt and requires room for the remaining water. Duplicate edits, stale revisions and inadequate capacity leave the previous state intact. Starting another trial replaces the entire fixture.
- `advance()` exchanges water every 1/60 s. The dish and receiver own the finite water and its sensible energy. Each pool levels immediately. `waterSurface()` clips the current level against the same cap triangles, draws the receiver and closes only the exposed liquid face at the opening. There is no separate inventory in that face. The pressure-driven G2 exchange has no momentum or flight delay.
- `RCK1` stores the trial, material, receipt volume, last signed discharge and a [CPW1](../../examples/cap_water.hpp) checkpoint. The inner record supplies the geometry revision, elapsed ticks, receiver area and both inventories. Restore validates the receipt against the cut and checks the original finite supply, area and water heat. The format fixes the section geometry and material policy. Future changes to either need a new version. The receipt is a single local entitlement to return the wedge. Loose fragments, external stock transfers, mixed geology and heat exchange remain outside this test.

## Physical checks

For each shape the tests pair every directed edge with its reverse, check for noncoplanar edge crossings and probe both sides of every face. They trace a clear ray through the passage and a second ray into its roof, then compare signed tetrahedral volume with an independent integral of projected x widths.

Six 256 × 256 quadratures use the engine's `Obstacles` accelerator to cast separate downward rays against the stone and the water surfaces. The largest absolute error against the water inventory was **0.0240 kg**. The largest depth difference at those probes was below 5 × 10⁻¹⁵ m. These checks concern the delivered CPU triangles. Raster precision and arbitrary cuts require separate checks.

Each trial waits one simulated second with the intact rim and zero flow. Cut, advance once, return before the 32nd step and reopen before the 100th step. The following measurements include 1,201 steps after the cut. During repair the signed rate stays zero. Restart after the first step and every ten subsequent steps reproduces uninterrupted checkpoint bytes.

| Trial | First m³/s | Final m³/s | Final dish m | Final receiver m |
|---|---:|---:|---:|---:|
| Low receiver | +0.210297 | +0.004729 | 0.588406 | 0.267209 |
| High receiver | −0.205585 | 0 | 0.786657 | 0.786657 |

The tests also reject corrupted records and recomputed checksums enclosing missing or misidentified receipts. The [G2 checks](../../tests/cap_water.cpp) cover an overfull dish refusing repair. Both I2d presets admit repair throughout their normal trajectories.

## Headless cost

Build `rock_site_tests` and `rock_site_bench` in Release. Run the test and redirect the benchmark's standard output to CSV. This run used LLVM MinGW Clang 23.1.8, C++20, `-O3 -DNDEBUG`, Windows x64 and a Ryzen 7 7800X3D. Each table entry is the median of seven passes. Each pass repeats eight fresh 1,200-step runs with edits immediately before steps 1, 31 and 100. Timings include per-step inventory checks. Each saved state round-trips byte for byte. Peak water errors were 5.46 × 10⁻¹² kg and 2.39 × 10⁻⁷ J.

| Path | Low receiver ns/step | High receiver ns/step | State B | Save B |
|---|---:|---:|---:|---:|
| G2 alone | 517 | 325 | 248 | 80 |
| I2d with stock | 495 | 314 | 296 | 112 |
| I2d plus level reads and wet surface construction | 1,669 | 1,157 | 296 | 112 |

The control and fixture use identical G2 exchange and produce matching accumulated dish readings. Small timing differences provide little evidence of a speed difference. The final path additionally reads both levels, accesses the shared stone face count and constructs the wet triangles every step. It excludes GPU publication and drawing. Median I2d save and restore took 1.30 and 1.16 µs in the low receiver case, 0.96 and 1.08 µs in the high case.

The first fixture took 120.2 µs including preparation of both shapes. The [allocation meter](../allocation_meter.hpp) counted 269,952 B of retained ordinary heap requests shared by all sites for these two sets of coloured faces and matching `Scene` items. The static containers themselves, allocator overhead, GPU storage and test accelerators are excluded. State bytes include the object and its private ordinary heap requests. Advancement and the three edits allocated nothing after setup. Building the wet surface added one 1,920 B temporary request per call.

Caching both shapes is practical for this single cut. More independent edits would require shared unchanged surfaces and local replacement of the affected faces. This fixture establishes one sloping bed exchanging through one opening with one vented receiver. It cannot discover arbitrary hydraulic connectivity under overhangs or through three-dimensional caves.
