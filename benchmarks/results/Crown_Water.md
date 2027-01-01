# Crown Massif · WQ7 regional water

30 December 2026 · [Source](../../examples/crown_water.cpp) · [Tests](../../tests/crown_water.cpp) · [Driver](../crown_water.cpp) · [114 rows](crown_water.csv) · [Reed Hollow control](Regions.md)

On the default seed, raising a natural pass held 40.01 m³ near the upstream pocket after 30 seconds. The original surface held 24.24 m³ there. At the lower bank the same intervention reduced the local amount from 11.65 to 0.92 m³. All three treatments released 120 m³ from the same finite spring by then.

## Accepted support

The survey follows the steepest of the six incident triangle edges in western Crown Massif. It ranks descending chains by length, drop, pocket depth, separation from competing saddles and fit across provider seams. A qualifying pocket has a unique low neighbour above it and a lower landing beyond that neighbour. The search selects a 256 × 256 m window of the accepted wild recipe. A seed lacking a qualifying saddle can use a descending feeder with no certified spill. Without a long enough descent the experiment stays dry.

Each of 16 sheets owns 64 × 64 m of facets. It freezes an independent 17 × 17 station source with a material and geometry stamp. Adjacent records repeat the common rim. One editable knot updates all incident revisions in one transaction. The host may discard the generating landscape and retire or readmit each decoded sheet. Hydraulic preparation takes current elevations from decoded stations or reconstructs from that sheet's frozen source and accepted edit. The generation pass still begins with one complete Landscape. These are independent frozen records within one process. Generation and networking remain separate work.

The potential spill search visits local station records on demand. Changing the seam invalidates the entire answer and the incident hydraulic evidence. Any unavailable sheet conservatively prevents a global answer. The physical solver uses only available facet profiles and positive wetted openings, with no access to the route proposal. The outside edges of the numerical window have zero exchange. The landscape continues outside them. There is no added rim or exterior export.

## Physical response

| Seed | Natural / raised / cut spill, m | First natural seam, s | First litre at pocket / lower bank, s | Lower bank at 30 s, natural / raised / cut, m³ |
|---|---|---|---|---|
| 3701 | 103.9375 / 105.5 / 103.8125 | 0.3 | 7.8 / 12.2 | 11.652 / 0.919 / 16.458 |
| 7793 | 122.375 / 122.75 / 121.75 | 1.2 | 7.5 / 13.0 | 0.136 / 0.009 / 3.848 |
| 9187 | 195.9375 / 197.1875 / 195 | 2.1 | 6.0 / 7.1 | 1.982 / 0.922 / 3.831 |

The two local gauges each sum the six incident facets. Such gauges can overlap. Use the 16 disjoint owner columns plus the reserve for total water. The 2,400 m³ tank delivers up to 4 m³/s at 12 °C. Each crossing moves mass and sensible heat between owners exactly once. The first seam time counts any positive transfer, including thin films. At 600 s the three natural trials held 2,400 m³ each despite 13,627, 9,712 and 8,300 m³ of gross crossings. No separate in-flight inventory persists beyond the 100 ms sweep.

The supported embankment raises the saddle by 4 m using a 64 m³ kit matched to the cover of the six incident facets. The cut lowers it by 4 m and returns the parcel to local stock. Each operation re-inverts the affected wet columns in place, refusing any stage more than 6 m above the new lowest corner. The kit and cut are mutually exclusive. All three raised surfaces have an alternative pass below the top of the embankment. Filling reduces downstream supply without sealing the catchment. In both altered runs the terrain returned to its original shape at 30 s with current water intact. This tests one supported earthwork. Structural response, erosion, overhanging dams, retained momentum and transfer to an axial reach remain open.

## Agreement and cost

The joined control uses a single accepted station array, dense liquid slots and a complete face scan. The sheet run allocates 32 × 32 m water pages independently, reconstructs internal faces from [wet rows](../../engine/spatial/activity_mask.hpp), and schedules explicit north and east page boundaries. Both use the same deterministic order, sloping aperture flux and pre-step limits. Competing receivers share the donor. The spring competes with inward flow for available capacity. All participating batches are staged before any owner commits.

The 57 paired samples matched byte for byte, including through 900 s on each natural control. Sheets retired after 1 s and returned in reverse order after 30 s. The largest sampled errors were 8.39 × 10⁻⁹ kg and 0.000474 J or less. Tests separately clip wet polygons, union submerged corners at and below the spill level, inject allocation failures on the first three page admissions for seed 3701, check overfill refusal, hold an unavailable owner, reject corrupt or incompatible records and restart between sweeps. These cover bounded parts of F-08, F-11, F-12, F-18, S-08 and S-24.

| Seed at 600 s | Wet facets / under 1 mL | Wet pages / sheets | Joined / regional bytes | Included scratch bytes | Joined / regional µs per host tick, 300–600 s |
|---|---|---|---|---|---|
| 3701 | 1,448 / 622 | 23 / 9 | 499,964 / 357,900 | 212,992 | 44.38 / 45.92 |
| 7793 | 2,149 / 865 | 30 / 11 | 647,420 / 534,606 | 360,448 | 61.47 / 68.45 |
| 9187 | 4,186 / 2,743 | 45 / 14 | 1,007,868 / 958,228 | 720,896 | 103.79 / 121.36 |

The regional run saved memory while costing more CPU in all three intervals shown. Small positive films can keep much of a steep sheet active. The work ledger dominates the high-density case. Keep the joined control and investigate compact participant accounting before adopting a density switch.

Reproduce with Release targets `crown_water_tests` and `crown_water_bench` in the clearing build. Captured on a Ryzen 7 7800X3D with LLVM MinGW, one run per treatment. Timing includes the six 60 Hz host calls per sweep and arrival probes, excluding checkpoint checks, geometry edits and initial generation. Each timing spans the previous row for the same seed, trial and layout to the current row. Construction includes the bounded survey and source capture, about 4.1–4.6 ms here. Retained sizes include vector capacities, frozen sources, decoded sheets, hydraulic evidence and reusable sweep scratch. They exclude allocator overhead, temporary snapshots, the initial 189,420 B descent table, transient spill queue and search labels, and any host or rendering storage.
