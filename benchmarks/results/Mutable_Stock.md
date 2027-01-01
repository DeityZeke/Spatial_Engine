# Compact excavation and local heating

28 December 2026 · Following `1fdb5b5` · [Intact comparison](Terrain_Storage.md) · [Receipt owner](../../examples/terrain_receipts.hpp) · [Heating and validation](../../examples/mutable_stock.hpp) · [Checks](../../tests/mutable_stock.cpp) · [Driver](../mutable_stock.cpp) · [Three runs](2026-12-28-mutable-stock.csv)

**Retain as a headless experiment.** We tested whether a few units could change physically while thousands of other cuts stayed compact. For 8,192 cuts, the prefix directory tracked 142,720 B cold, 149,336 B after heating one unit and 551,808 B after heating 64. Accounting for ordinary live heap requests plus the owner object raised that last figure to 621,952 B. A small number of independent pieces still fits this approach. Their thermal state, publication history and restore work become material costs as the number of pieces increases.

## Responsibility at a cut

1. Dig one occupied signed metre cell. As in I1h, a sparse record identifies the source hole, material and stable excavation ID. The selected rock's versioned unit properties come from GEO1. The pooled balance sums independent complete units. Reading a parcel gives an immutable handle without changing ownership.
2. Split one pooled unit into an independent [MaterialAssembly](../../engine/materials/transfer.hpp). Remove its quantity from the pooled balance. The hole remains, with its source and ID. Only the assembly now stores that unit's independent physical state. Account for it once in the total inventory. At this point an unchanged piece can still rejoin the pool and be returned to its original cell.
3. Apply positive integral joules over one second to the lower half of each axis in local coordinates. The [thermal solver](../../engine/simulation/heat/thermal.cpp) refines the heat field to eight half-metre cubes and conducts heat across their shared faces. Geometry stays one cubic metre. The experiment accepts up to 50 MJ in total per piece. This bound keeps inputs exactly countable at the tested scale. It is an experimental limit, with no melting or chemistry model here.
4. Check ID, original support and expected owner revision before advancing a private copy. Stage its field changes in the stock journal. Publish the new immutable handle, revised total and journal together. Previous readers keep their old handle. The thermal change leaves the terrain hole and pooled balance alone.
5. A hot piece cannot rejoin cold stock or return to the terrain. A direct duplicate split, stale pulse, reused address with the wrong ID and an unsupported energy input all fail before publication. No implicit heat disposal occurs. A cold neighbour can be returned and re-excavated with a new identity.

All movement here is a transfer of ownership. Pieces have local coordinates only. The demonstrated change is local heating. Free motion, wetness, cooling, fracture, detached subsets, remapping changed material into terrain and final consumption require additional contracts. Heating occurs only on request. There is no free-running thermal timeline.

## Checkpoint and controls

The unmodified GEO1 image remains valid for eligible intact stock. RCT1 covers the previous separate cold objects and larger counts. Once heat is applied, **MST1** stores one checked payload with the signed source records, generation, ownership transitions, pulse count, energy and a nested [MaterialCheckpoint](../../engine/persistence/checkpoint.hpp) per changed unit. Each nested record binds the material to the outer revision, seed, address and ID. Decoding validates the original material and support, layout, identity pose, ledger and field revisions. It rebuilds cold units and pooled and total balances, then checks the recorded sum. The production GEO1 loader rejects this experimental format. The terrain and liquid clients keep their original geological stock owner.

[Tests](../../tests/mutable_stock.cpp) compare six cuts to GEO1, check the first corner rise against input divided by one eighth of the unit heat capacity and the next neighbour rise against conduction through a 0.25 m² face over 0.5 m. They also compare 40 more pulses after restore with the uninterrupted owner and with an assembly taken independently from GEO1. Encoded material states matched at every step. Tests exercise old readers, exact geometry hits, journal retirement, a failure after preparing a hot assembly, truncated and resealed malformed inputs, stale nested generations and a different valid assembly substituted into a receipt. A maximum 32,768-cut prefix record with all 64 independent units heated reloaded into the signed representation and re-encoded byte for byte.

This exercises parts of F-06, F-11, F-20, F-32 and S-24 within a single-writer fixture. It does not verify durable file publication, concurrent updates, general multi-owner recovery or simulation in the shared world. The [SpatialLab guide](../../docs/research/SpatialLab.md) led to a read-only check of the sibling's `docs/Sandbox.3C.md`. Its distinction between local heating and aggregate energy motivated separate checks here. No external code or benchmark numbers enter this experiment.

## Measurements

From a configured Release checkout, run the following from the repository root.

```powershell
cmake --build build --config Release --target terrain_storage_tests mutable_stock_tests mutable_stock_bench
ctest --test-dir build -C Release --output-on-failure -R "^(mutable_stock|terrain_storage)$"
.\build\mutable_stock_bench.exe
```

The [CSV](2026-12-28-mutable-stock.csv) adds a pass number to each run. Windows x64, Ryzen 7 7800X3D, LLVM MinGW Clang, C++20, direct compilation with `-O3 -DNDEBUG -static` against the Release environment and spatial libraries. One thread, ordinary allocator instrumentation active. Three runs of 21 samples per case produced matching non-timing fields on all 92 rows per run. The tables give the middle of the three per-run medians. The raw data also shows means, nearest-rank p95, p99 and worst times. With 21 samples p99 is the maximum. Host activity and CPU clocks were uncontrolled. A focused trap-mode UBSan run instrumented the test, geology, checkpoint, thermal and transfer translation units. The remaining support libraries were uninstrumented.

Excavate in increasing signed X then Z at y = −256. The 8,192-unit slab spans 64 × 128 columns. Select one unit per equal interval of the cut sequence. The earlier [storage study](Terrain_Storage.md) covers scattered positions. The driver here uses clustered granite, 2,710 kg/m³ and 790 J/(kg K). The 64 selected units in the main comparison each receive a 2 MJ pulse then 16 further 1 kJ pulses. The supplied energy totals 129,024,000 J.

| Batch, 8,192 cuts and 64 selections | GEO1 µs | Signed µs | Prefix µs |
|---|---:|---:|---:|
| Dig all | 27,653.6 | 14,804.4 | 15,275.6 |
| Encode cold | 512.6 | 457.3 | 589.2 |
| Read 64 cold handles | 4.8 | 61.2 | 59.2 |
| Split 64 independent owners | — | 183.3 | 165.9 |
| First 64 pulses with stock publication | — | 215.0 | 207.2 |
| Next 1,024 pulses | — | 3,634.4 | 3,583.7 |
| Encode hot | — | 861.4 | 981.5 |
| Restore hot | — | 2,914.4 | 3,154.9 |
| Reject 64 merges and returns | — | 6.1 | 5.0 |

GEO1 provides a cold control and prebuilt handles. Restoring its cold stock took 15,774.5 µs. Heating copies of 64 of its assemblies took 116.0 µs separately, excluding stock publication. The copies were discarded. The production owner cannot accept their changed states. Comparing that stage directly to a full transfer would omit the journal and inventory work.

| Phase for 8,192 prefixed cuts | One selected, retained B | 64 selected, retained B | 64 selected, peak extra B |
|---|---:|---:|---:|
| Dig | 142,720 | 142,720 | 151,808 |
| Split | 144,800 | 275,840 | 141,824 |
| First heat | 146,080 | 350,592 | 91,336 |
| After 16 further pulses each | 150,432 | 621,952 | 285,912 |
| Reload with fresh observation history | 136,568 | 297,344 | 623,360 |

Retained bytes count ordinary live C++ heap requests since construction plus the owner size. The reload window begins after allocating the save. Peak extra bytes count the largest increase in heap requests during that phase, including any surviving storage. Separate `tracked_B` uses the existing per-owner storage estimates, which omit some shared allocations. For example, the cold GEO1 control reported 8,266,344 tracked B and 17,506,920 retained B. Unmeasured columns are zero. Exclusions include over-aligned allocations, allocator metadata, stacks and process overhead.

The cold images all occupied 196,644 B. One hot assembly produced 197,664 B and 64 produced 260,412 B. Peak extra heap while encoding 64 hot pieces was 609,792 B prefixed versus 413,184 B signed. The prefix encoder sorts into a temporary signed sequence. Reload discards derived history while preserving the field state and revision. In the 1,024-pulse batch, preparing new assemblies and staging histories still requested 61,440 allocations on either path.

**Decision.** Keep the current GEO1 control for integrated water. In the compact trial, keep an individual assembly around for repeated use. Repeated cold reads pay reconstruction cost. A single excavation itself favoured GEO1 at 1.5 µs versus 2.2 µs prefixed. For 8,192 cuts and just one selected unit, splitting took 4.4 µs and the first thermal update 5.6 µs prefixed. Before considering deployment, compare larger active sets, longer-lived readers, localized journal staging, reversible cooling and a real changed-material handoff.
