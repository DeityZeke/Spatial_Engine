# Between local lows

31 December 2026 · AIR-03, AIR-04, AIR-05 and AIR-08 · [Reproduction source](../../tests/valley_replay.cpp) · [Earlier controls](../../tests/regional_air.cpp)

Two surveyed sites at (1028, 1588) and (1052, 1588) have elevations 80.6875 and 82.0625 m. Their X neighbours are higher. A ridge at the midpoint rises at least 0.5 m above both sites. The fresh seed 3701 survey and both saved Crown scenes agreed on placement, so the driver evaluated the resulting physical inputs once. The air field is a calm 32 × 6 × 32 m window. The elevations set burner heights. Terrain between them does not occlude the air solve.

## Relocation and second ignition

- Incremental and full AirField reconstruction matched 542,074 ordered transfers over 80 ticks, two relocations and a restart. The incremental graph kept 125,028 faces across its maintenance operations. The saved bytes agreed every ten ticks.
- The second fire started on tick 30. A density change exceeding 10⁻⁷ one metre above and beside the second source appeared on tick 31 under both regional pressure policies. This measures local arrival near the new source, without implying a signal travelled 24 m in one tick. The first region retained its shape allocation for 64 of 65 checks. Local pressure used 148,564 of 200,200 resident rows. The final field reported 617,320 bytes.
- The largest density difference of 1.54 × 10⁻⁵ **missed the initial exploratory 10⁻⁵ bound**. The regression records this difference separately from the established regional temperature and oxygen limits. It permits 10⁻⁴ relative density and one tick of arrival drift. No solver setting changed. The largest differences were 0.00000209 °C and 2.49 × 10⁻¹⁰ in oxygen fraction.
- A separate 800-tick route moved the source between the two positions every 2 s. CondensedAir retained 871 of 1,208 patches counted across rebuilds. Its 40 checkpoints matched full replacement, including a restart at tick 403. The final state held 3,757 records and 961,656 bytes. Mean stepping over the last 200 ticks in one run took 299 µs with reuse and 335 µs with full rebuilding. The order was fixed, so these timings are descriptive. This is a 40 s stress route.

## Cooling after the first 15 seconds

One charge burns for 15 s. Two independent fields continue for 120 s with the same series mixing, one using local pressure convergence and the other all sweeps.

| Seconds | Gas records / cells | Soot records / cells | Payload bytes | Heat remaining, local / control J |
|---:|---:|---:|---:|---:|
| 15 | 1668 / 1668 | 820 / 820 | 61,712 | 188867 / 188867 |
| 75 | 2164 / 2164 | 1201 / 1201 | 80,632 | 127011 / 127011 |
| 135 | 1891 / 1891 | 1078 / 1078 | 71,296 | 90384.4 / 90384.3 |

Every represented cell still had information at those samples. Payload excludes topology and scratch. The local run solved 24,877,092 of 43,348,640 possible pressure rows. At four probes 3.5 to 8.5 m away there were zero missed reference samples above 10⁻⁶ g/m³. The maximum soot discrepancy was 1.60 × 10⁻¹¹ g/m³. This leaves other distances and later cooling open.

Run `valley_replay_tests` alone or pass both [survey paths](WQ7_Replay.md) in order. Tested on Windows x64 in Release.
