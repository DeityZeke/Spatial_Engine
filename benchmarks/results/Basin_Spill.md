# W2b settled and spreading water

27 December 2026 · following e23edda · [Raw runs](2026-12-27-w2b-basin-spill.csv) · [Protocol source](../basin_spill.cpp) · [Engine](../../engine/simulation/water/basin_spill.hpp) · [Controls](../../tests/basin_spill.cpp) · [W1](Settled_Basin.md) · [W2](Finite_Spill.md)

A finite W1 donor fed W2 twice. Between releases, the receiving field could hand its inventory to W1 and retire its dense tiles. **For a 2 × 2 pond on a simple 256² bed, retained storage fell from 2,362,936 to 776 bytes.** Preparing and expanding the compact owner cost more time than 20 simulated seconds of quiet updates saved. The complete run including one save took 6.60 ms versus 4.71 ms at the median.

## Ownership and guarantees

`BasinSpill` holds one tray owner at a time. The caller asks for qualification on a rest transition. If the candidate fails, the original `SpillField` remains available. A successful transition retires its dense storage. The replacement `SettledBasin` owns the tray's mass and sensible heat. The separate tank, clock and overflow receipt survive the transition. Closing a valve while a packet is aloft still prevents condensation.

The settled owner uses a small set of open rectangular columns. Its aggregate waterline and temperature approximate the detailed state. A run contains the floor and signed differences in kg and joules from this projection. These differences partition the inventory. Counting them as additional stock would double-count water. A candidate must reconstruct both doubles exactly at each tile. Detailed reads apply those differences. A future edit expands the current inventory and residuals into W2. The earlier detailed array has already been retired.

- Qualification merges identical adjacent rows, then equal floors inside each strip. It rejects walls, more than 1,024 resulting rectangles and any shape outside W1's connectivity assumptions.
- No tile may change wet/dry status. Maximum local departure from the shared projected depth is 0.1 mm and the temperature budget is 10⁻⁶ °C. These are bounds on the approximation before residuals. The residuals preserve the exact samples. The candidate also has to reduce retained dynamic storage.
- Admission reads all represented tiles. W1 validation is quadratic in the rectangle count. Re-expansion allocates all W2 tiles again. This is a bounded single-owner experiment. It does not automatically discover connected catchments in a world.

## Independent checks

A separate W1 donor supplies measured batches into an empty W2 tank. The caller chooses the transfer amount and destination. No source-to-tank head law or transit is simulated. The existing W2 gravity discharge and packet flight begin at the tank. The tests compare every flow step with a separately initialized W2 control, including a mid-flight valve closure. They sum source, tank, packets, tray and excess. Insufficient stock and an occupied tank leave both parties unchanged. The pressure head of the first pond follows directly from its 4 kg mass and 0.25 m² wet area.

Other controls cover 20 repeated transitions, 1,000 quiet ticks, SPL1 restore, an edit after restoration, an unspent tank and a nonempty overflow account. Rejections include a wall, a ridge, a shallow film that would spread into a dry tile, mixed temperatures, accumulated slope and a tiny owner where storage would grow. The rejection checks compare the original checkpoint before and after the attempt.

## Experiment

Build in Release with a configured Windows toolchain. Reproduce at the repository root.

```powershell
cmake --build build --target basin_spill_tests basin_spill_bench
ctest --test-dir build -R '^basin_spill$' --output-on-failure
build/basin_spill_bench.exe
```

Windows 10 Pro 19045, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8 x64, one thread, master v0.3. Both methods use the same W2 active frontier and normal rest shortcut. The control keeps the detailed owner allocated throughout. Each case runs one warm pair and five recorded pairs, alternating order. The process checks both the resting and final SPL1 byte images on each pair. No physical correction, rendering, disk I/O or save publication. The unpinned host's monotonic clock measures elapsed wall time.

The finite donor starts at 8 kg and 20 °C above the tank. The tank's floor is 1.5 m high, area 0.04 m² and effective outlet 0.01 m². Tiles are 0.25 m square and the rim is at 1 m. The trial stages 4 kg in the tank and runs to rest. The candidate attempts qualification once. Both paths advance 1,200 quiet ticks at 60 Hz and encode a resting save. The second 4 kg batch wakes the field. A floor edit changes which area can fill. The experiment runs to rest again, retaining detailed tiles for the last comparison.

The pond occupies the corner 2 × 2 cells, with the rest of the represented terrain at 0.3 m. The edit lowers one adjacent tile to pond floor height. The alternative flat case starts with an 8 × 8 level bed and raises a tile by 0.1 mm. In both, falling packets target X = 1, Z = 1. The benchmark sums the two completed inventories at rest. Separate tests audit in-flight quantities.

## Results

Medians of five runs per method, times in µs. Wake includes the second feed and floor edit. Control runs retain W2 throughout. The rejected case keeps W2 after qualification.

| Bed | W2 bytes | Candidate rest bytes | Qualification | Wake | W2 total | Candidate total |
|---|---:|---:|---:|---:|---:|---:|
| Pond 16² | 12,856 | 776 | 3.6 | 2.0 | 63.1 | 68.3 |
| Pond 64² | 151,096 | 776 | 51.1 | 34.1 | 332.2 | 524.7 |
| Pond 256² | 2,362,936 | 776 | 746.9 | 490.3 | 4,714.8 | 6,602.9 |
| Flat 8², rejected | 12,312 | 12,312 | 2.3 | 0.2 | 941.5 | 939.0 |

The three pond sizes shared the same water history. The first release settled in 70 ticks and the second in 78. Six row-major runs sufficed for each bed because most of the ground was dry and uniform. A plain W1 projection would have changed some tile depths by up to 0.06872 mm, with 8.59 g summed absolute mass differences. Signed residuals preserved the original distribution. All twenty measured pairs matched at both checkpoints. Across the four fixtures the largest measured inventory error was below 5.4 × 10⁻¹⁵ kg.

In the flat case the largest departure from a single waterline was 0.498 mm despite local W2 rest. A uniform projection would have changed the distribution by 0.766 kg summed over absolute differences. That counts both sides of redistribution. Leaving the active representation allocated preserved this slope. It still skipped all quiet hydraulic solves.

For the largest case, candidate totals ranged from 6.34 to 7.03 ms and W2 controls from 4.64 to 4.97 ms. Median encoding cost was 4.67 ms versus 4.14 ms. Median idle time over all 1,200 updates fell from 5.4 to 1.6 µs. The main opportunity in these short trials is storage for long-lived quiet water on compressible beds.

The CSV includes setup, both active phases, qualification, idle time, resting save encoding and wake including the edit. Total time adds these intervals and excludes untimed inventory checks, the second comparison image, memory release at run end and logging. The projection columns count maximum absolute depth error and the sum of absolute mass differences before applying corrections. Zero there on the control means no projection was attempted.

Retained bytes include the owner and allocated vector capacities. They exclude the separate donor, allocator overhead, temporary geometry, qualification scratch, save buffers and process peak. During qualification, the detailed owner and candidate temporarily coexist. During wake a new field is created alongside the old compact state. The compact state encodes ordinary SPL1 by expanding into a temporary field. This keeps the existing restart format and inherits its payload size. The largest image exceeds the ordinary 1 MiB file budget.

The useful next comparison is a compact save record and local wake for a real shoreline. Keep a full expansion as the oracle, including disturbances that change connectivity across the whole basin.
