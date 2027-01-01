# Finite water on excavated terrain

I2a · 28 December 2026 · Windows x64 Release · Ryzen 7 7800X3D · Clang 23, LLVM MinGW

[Controls](../../games/clearing/README.md#terrain) · [Time series](2026-12-28-terrain-water.csv) · [Independent replay and client timings](Terrain_Water_Replay.md) · [Dry baseline](Terrain_Refinement.md) · [Driver](../terrain_water.cpp)

## Play the experiment

Open [Microvoxel](../../games/microvoxel/README.md) or [Traditional 3D](../../games/traditional_3d/README.md). Press **7**, **F**, then **X** without moving the aim. A full basin holds 12 tonnes of water. The cut recovers 1.35 tonnes of soil. Follow the spill with **0** and press **I** for the water balance. Wait a few seconds, save with **F5**, close the gap with **R**, then load with **F9**. Watch the outgoing rate and the moving water continue. Closing the gap stops new releases while the water already downhill keeps going.

| Filled to the lip | Three seconds after digging |
|---|---|
| ![Standing water](water-site/filled.jpg) | ![Breach through the rim](water-site/opened.jpg) |
| **Six seconds downstream** | **After returning the soil** |
| ![Water falling from the shelf](water-site/drop.jpg) | ![Repaired rim](water-site/closed.jpg) |

**Change the destination.** From a fresh start press **K**, **X**, **7**, **F**, **X**. Wait 25 seconds and return to **K**. The first cut makes a deeper pool where the water lands. At 60 seconds the collector has received **984.70 kg less** than on the unmodified slope. The difference remains in the simulated water. To repeat, **T** recovers all water including drops and collected stock, then **R** twice puts both soil parcels back, newest first. Move clear of the returning block if needed.

![The landing after deepening it by one metre](water-site/catch.jpg)

## What owns the water

The [survey](../../game/terrain/terrain.cpp) creates one [TerrainWater](../../game/terrain/terrain_water.cpp) on the first successful pour. The seed 3701 experiment covers 22 × 16 square metres, x in [−216, −194) and z in [−23, −7), inside the 4 km square [GEO1 world](Geology.md). The original [terrace](../../game/terrain/terrain_boundary.cpp) around (−211, −16) and W1 capacity define the pump footprint and initial reserve. Twelve 1 m² columns over a 52 m bed hold 12 m³ to the lip at 53 m. The same reference footprint measures remaining source mass even after a breach. No prescribed route sends liquid from that footprint to the drop.

- The current geology supplies all bed heights. Each column must have air above the bed and continuous support down to one cell below the lowest bed in the patch. A missing bed, exposed undercut, incomplete inlet or invalid extent fails qualification. Deeper caves outside this interval have no hydraulic role.
- The reserve starts at 12,000 kg and 12 °C. Fill and withdrawal are instantaneous test operations, limited by available stock and space or water at the inlet. The command cursor prevents a repeated transfer from spending the same input again. An explicit recovery ends the trial and releases its active storage.
- [NaturalWater](../../engine/simulation/water/natural_water.cpp) keeps an individual pool per square here. The older [flat grouping](Natural_Water.md) remains available in its lab. Merging equal-height neighbours immediately on breach would move water to the far shelf without travel time. Instead, at 60 Hz each face compares old heads, applies the hydraulic volume law with effective area 0.43 times the submerged height over the sill for a metre of width, and shares the finite donor allowance. A parcel received this step cannot immediately supply the next edge.
- Clearance exceeding 0.75 m from the donor bed to the receiving level produces an airborne batch. It leaves the donor once and carries its own volume, heat, age and destination until it meets the receiving surface. At the patch perimeter an explicit collector takes landed water. It can receive at most the original reserve. This is an absorbing experimental boundary. A high downstream lake cannot push water back through it.
- The ledger sums reserve, inlet, other surface cells, airborne and collected water. Outlet, shelf and lower are disjoint bed and adjacency categories outside the inlet. Net discharge is the signed sum across inlet faces. **I** reports mass and sensible heat residuals. Accounting covers water heat relative to 0 °C at fixed specific heat. No mechanical energy balance, temperature exchange with soil, momentum, rain, seepage or evaporation is claimed.

## Terrain changes and recovery

**X** at **7** takes (−206, 52, −15) into stock. The act of cutting moves no liquid. About 31.24 kg enters the newly empty cell on the first step. Another pair of cuts can open an independent path. An edit in the patch prepares a detached owner and water state, rechecks support throughout the small patch, updates the affected floor and invalidates stale rates. Stock and water publish together by nonthrowing moves. Returning a cell moves its water into available adjacent space below the new top. Insufficient space or an incoming flight targeting that cell blocks replacement. This is a conservative one-cell rule with a fixed neighbour order. It does not solve arbitrary intrusion or impact. For edits outside the certified boundary the same terrain owner commits directly and advances the revision. The flow stencil stays intact.

**Persistence.** Dry saves keep the existing SRV1 bytes. Wet SRV2 contains those survey bytes with GEO1, pause and ledger flags, plus WTR1 tied to the geology revision and content checksum. WTR1 records the site, command cursor, reserve, collector and resolved NAT2 state including time, flows, pools and flights. NAT1 controls remain readable through the shared codec. Loading reconstructs support from the recovered owner and verifies the water state before installing it. Rest is re-evaluated. The checksum detects accidental mixing and corruption. This is a single-writer local checkpoint. See the [failure tests](Terrain_Water_Replay.md) and [save slots](../../games/clearing/README.md#save-slots).

## Release measurements

Build the Release tree, then run `cmake --build build --target terrain_water_bench` and `build\terrain_water_bench.exe`. The executable writes CSV to stdout. Seven cases, three rotated passes, 3,600 advances each. Each row at 1, 6, 12, 30 and 60 seconds includes cumulative step statistics, inventory and restart checks. All **35** scenario and time combinations yielded one WTR1 checksum each across passes. Every sampled checkpoint re-encoded exactly and matched six further advances of a direct copy.

| Condition at 60 s | Inlet kg | Lower kg | Flying kg | Collector kg | Depth at landing m |
|---|---:|---:|---:|---:|---:|
| Intact | 12,000.00 | 0 | 0 | 0 | 0 |
| Rim cut | 1,586.29 | 2,139.22 | 32.05 | 7,198.48 | 0.077 |
| Deepen landing before cut | 1,586.10 | 3,124.46 | 31.89 | 6,213.79 | 1.077 |
| Close at 6 s | 8,884.93 | 716.71 | 4.01 | 2,236.12 | 0.017 |
| Also open bypass at 12 s | 1,712.32 | 2,446.35 | 39.09 | 6,452.25 | 0.086 |

The table omits the outlet and shelf. For a full balance at 6 s with the cut open, the inlet held 8,501.42 kg, outlet 485.92, shelf 2,424.14, lower terrain 497.53, flight 90.92 and collector 0.07. Net outflow was 0.413 m³/s. Maximum absolute residuals over all steps were **1.35 × 10⁻¹⁰ kg** and **6.20 × 10⁻⁶ J**. All 105 checkpoint checksums matched a rerun after the adjacent-displacement fix described in the [replay report](Terrain_Water_Replay.md). The driver rejects residuals at 10⁻⁶ kg or 0.001 J. These errors measure bookkeeping. Calibration of the discharge law remains open.

| Case | Mean µs | p50 | p95 | p99 | Max | µs per simulated second | Peak tracked B |
|---|---:|---:|---:|---:|---:|---:|---:|
| Intact | 0.031 | 0 | 0.1 | 0.1 | 11.4 | 1.86 | 18,640 |
| Rim cut | 17.912 | 18.2 | 29.1 | 31.0 | 53.9 | 1,074.70 | 96,080 |
| Deeper landing | 17.783 | 18.4 | 21.2 | 30.5 | 48.3 | 1,066.99 | 96,080 |
| Close | 16.410 | 17.0 | 18.7 | 26.9 | 40.8 | 984.58 | 95,312 |
| Bypass | 17.279 | 18.2 | 19.6 | 30.2 | 48.8 | 1,036.75 | 96,176 |
| One distant cut per second | 17.097 | 18.1 | 18.8 | 22.4 | 44.4 | 1,025.84 | 96,080 |
| Read all surfaces every step | 95.884 | 94.9 | 100.4 | 149.7 | 165.1 | 5,753.01 | 96,080 |

Each value is the median of the three pass statistics. Zero reflects timer resolution. The final row adds 352 surface lookups and comparisons per tick, with the same water result. It measures redundant queries only. Keep the certified beds. Active patches still scan the whole stencil and allocate working buffers. Resting patches advance their clock cheaply. Tracked bytes cover the resident water object and its vector capacities. Transient copies, step scratch, geology, allocator overhead, checkpoint bytes and presentation are separate.

For the open case, median discovery took 194.2 µs, fill 10.1 µs and the cut 196 µs. At 60 s the water object tracked 95,280 B. A 44,152 B WTR1 took 141 µs to encode and 317.5 µs to restore in memory including validation against the owner. Step timings exclude commands, profiling, balance audits, checkpoint tests, file I/O and graphics.

## Scope and next check

Keep this bounded coupling for the shared terrain. The drop, intervening shelf and editable receiving depression begin I2b. Next replace one collector boundary with a finite communicating basin. Raise tailwater above the connecting sill, close and reopen the upstream route, then unload and restore both reaches in different orders. Use the [channel and lake control](Basin_Channel.md) where backwater matters. Independent page eviction, reflected waves, multiple underground levels, shaped terrain and unrestricted catchment discovery remain open. The [sculpted cap](Sculpting.md), [mutable stock](Mutable_Stock.md) and [compact rendering](Renderer_Comparison.md) trials have separate evidence and no authority over this site's bed or inventory.
