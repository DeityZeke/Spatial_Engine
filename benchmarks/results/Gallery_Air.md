# Western limestone gallery · WQ7 dry air

30 December 2026 · [Fixture](../../examples/gallery_air.cpp) · [Tests](../../tests/gallery_air.cpp) · [Driver](../gallery_air.cpp) · [72 measurements](gallery_air.csv) · [Earlier north arch](Regions.md)

The connected component includes both entrances, the chamber under the skylight and an eastern blind branch on all three organic seeds. At 6 m/s prescribed drive on seed 3701, closing the north entrance raised the amount of tracer remaining after 120 s from 7.83 to 930.31 g with 8 m mixing regions. Closing the skylight instead left 7.97 g. These measurements use the headless control. Both Terrain clients now expose this model with **Shift+0**. The existing [TerrainAir](../../game/terrain/terrain_air.cpp) arch trial remains the playable wind control.

## Geometric evidence

The survey uses a 136 × 48 × 224 m window located from the two geological views for the limestone gate and skylight. The lower bound is 80 m elevation. A flood from the chamber follows actual face-connected GEO1 free cells. An exterior neighbour must have an unobstructed vertical path to the sky. Sky columns within 18 m of the skylight axis extend the measured interior to elevation 120 m. Other sky connections more than 45 m north or south of the gate's aim point belong to those portal groups. The remaining sky faces belong to the shaft group. The cropped outer planes are closed.

Each connected portion of an 8 m or 4 m cube is a separate mixing region. A pillar that divides a cube therefore creates separate inventories. Shared area counts each exposed square-metre face once. The portal measurements include multiple orientations. They describe the boundary of the selected gas domain, which can exceed a single cross-section normal to the tunnel. A second ungrouped flood from the pulse location using bulk material reads and independent sky queries matches the connected volume and all three opening areas.

| Seed | Connected m³ | North / south / shaft m² | Regions at 8 / 4 m | Signed shaft m³/s at 8 / 4 m | Tracer remaining at 30 s, g at 8 / 4 m |
|---|---|---|---|---|---|
| 3701 | 102,872 | 456 / 543 / 203 | 396 / 2,239 | −618.81 / −592.47 | 456.89 / 349.03 |
| 7793 | 89,252 | 301 / 463 / 207 | 379 / 2,028 | −455.55 / −507.35 | 617.80 / 554.00 |
| 9187 | 99,470 | 391 / 411 / 204 | 406 / 2,224 | −37.04 / +9.11 | 561.87 / 552.81 |

Positive flow leaves the gallery. **Seed 9187 changes net shaft direction under refinement.** The opening geometry agrees at both scales. Mixing, conductance and pressure resolution affect the result. No reliable net direction is established there.

## Drive and transported inventory

The [projection solver](../../engine/simulation/air/flow_projection.hpp) used by TerrainAir supplies a linear, steady unit response. Conductance is measured face area divided by mixing pitch. Prescribed exterior velocity potentials at unit drive are +92, −92 and +6 for north, south and skylight respectively. Changing drive between ±6 m/s rescales the response. Ideal shutters suppress the actual faces of one opening group or isolate the terminal region of the side gallery. Each shutter change projects the whole network again. With only one external potential the exact steady solution is still air.

[Gas](../../engine/simulation/air/air_field.hpp) stores ambient-equivalent air and oxygen volumes, excess sensible energy relative to 12 °C and a passive tracer. The experiment uses 1.2 kg/m³ for dry air. A single test deposits 1,000 g of tracer and 100 kJ near the north side of the chamber or at the blind end. Upwind exchange every 50 ms takes only from pre-step gas. Substeps bound simultaneous withdrawals for either direction. External inflow is ambient, with individual outgoing receipts at each opening. The tracer has no buoyancy, combustion, condensation or mechanical feedback. There is no air–water coupling.

For seed 3701 at 8 m with all openings active, the mean signed fluxes were −2,441.16, +3,059.97 and −618.81 m³/s. Closing the skylight changed the north and south fluxes to −2,713.53 and +2,713.53 m³/s. The blind release left 966.81 g at the terminal region after 120 s. Isolating that region kept all 1,000 g there. Across all recorded cases maximum absolute balance errors were below 5.1 × 10⁻⁷ kg air, 5.8 × 10⁻⁸ m³ oxygen equivalent, 2.5 × 10⁻¹⁰ g tracer and 2.9 × 10⁻⁸ J. Unit-flow imbalances stayed below 8.7 × 10⁻¹² m³/s.

## Reproduction and limits

Build and run Release targets `gallery_air_tests` and `gallery_air_bench`. A single LLVM MinGW run on a Ryzen 7 7800X3D compared six controls at both resolutions across three seeds. At 8 m capture and projection took 28.5–32.8 ms, at 4 m 33.3–35.8 ms. Open trials over seconds 30–120 averaged 0.82–1.60 and 9.24–10.93 µs per 60 Hz host tick respectively. Timings exclude saving and the replay check. Retained vector capacity in the copied open trials was 58,192–62,320 B and 321,304–356,080 B. This excludes temporary source sampling, the 5,849,088 B discovery label array, flood queues, receipt, projection scratch, allocator overhead and scene history.

Restart reconstructs geometry and projection, retaining the clock, drive, shutters, pulse state, local inventories and boundary accounts. All 36 continuations from 30 to 120 seconds matched uninterrupted checkpoint bytes. Tests separately restart between updates and reverse the drive. The original benchmark remeasured the entire connected component on every changed geological source. It can reuse the response and gas when the membership and aperture receipt matches, including after history expiry. A one-cell floor excavation changes measured volume by 1 m³ before activation. Once occupied inventories have advanced or received a pulse, that change refuses the staged edit. Gas displacement and remapping across changed solid support remain open.

The [combined world trial](Combined_Replay.md) now compares the exact ordered addresses of removed cells in the gallery footprint, from the sampled floor through all overhead cells. The regional recipe fixes the extent and depth. Matching recipe, seeds and those addresses preserve all discovery inputs even after journal expiry. A change inside that support still requires full discovery. The list is reconstructed on load, including from existing saves, and counts toward tracked storage. Capturing it scans at most the bounded geological edit set. The comparison tests include a changed floor hidden behind more remote edits than fit in the journal.

This checks bounded portions of F-08, F-11, F-12, F-18 and S-24. It does not establish a calibrated atmospheric model, gas displacement or general ventilation through shaped apertures.
