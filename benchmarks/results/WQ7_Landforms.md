# WQ7 · Following the eastern valleys

30 December 2026 · [Generator](../../examples/landforms.cpp) · [Authoring controls](../../examples/landforms.hpp) · [Checks](../../tests/landforms.cpp) · [Raw runs](wq7_landforms.csv) · [Catalogue](../../docs/research/Formation_Coverage.md) · [Earlier comparison](Regions.md)

The new `wild` recipe changes the height or material of **1.235 km²** on the original eastern triangle sheet on seed 3701. It keeps the rugged Crown Massif, Dry Fork, High Tarns and Reed Hollow controls. The terrain beyond the 1,536 m square sheet still belongs to the earlier providers. [Natural water at Crown Massif](Crown_Water.md) has its own evidence. The other depressions and channels below start dry.

## Walk the route

Start fresh Terrain in either game. **Apostrophe** moves to the next view. Coordinates use the survey's horizontal X and Z axes in metres. All positions sample the accepted ground. The tour recovers the same base poses from a retired and readmitted landscape.

| Stop | Eye X, Z | What to follow |
|---|---|---|
| 0 · Willow Reach | 1044, 1736 | The low meadow faces the Crown spurs. Shallow pools interrupt the older terrace. |
| 1 · Old Meanders | 1124, 1696 | A dry channel splits around a gravel bar. A levee notch opens onto a sandy lobe and the older bend has unequal end plugs. |
| 2 · Lost Ice Pass | 944, 820 | Follow the main trough to the elevated tributary. A lip and scoured bowl mark the junction. |
| 3 · Chalk Downs | 1136, 876 | Two sets of fractures interrupt the limestone pavement. The adjacent hollows merge into a lower floor. |
| 4 · Cinder Crown | 1296, 888 | Radial gullies dissect the rim of a dry caldera. A younger dome rises inside. A plug and ridge project from the outer slope. |
| 5 · Black Tongue | 1536, 936 | Trace two overlapping cooled lobes from the breach. Compare the high granular cone and crater with the low ring and pit on the opposite flank. |
| 6 · The Labyrinth | 1404, 1240 | Three narrow incisions descend across tilted sandstone. Follow the joints to the retreating cliff edge. |
| 7 · Sunken Flats | 1464, 1460 | Broken hoodoos stand above the merging gravel fans. A low clay flat occupies the basin below. |
| 8 · Amber Sea | 1364, 1676 | A hollow between long crests, a star with five arms and a parabolic blowout break up the sand sheet. |
| 9 · Rift Panorama | 1388, 1412 | Compare the mountain front, slot walls, outlying rock and low-gradient apron from above. |

The arrangement draws on [regional associations](../../docs/research/Regional_Associations.md) RA-05, 14, 17–22 and 25–27. The districts share a warped regional surface. The river axis controls its channel, banks and gravels. The eroded table determines slot positions and their fan mouths. Wind-aligned crests spread across the lower apron. These are geometric trials. The material model still has one four-metre cover above granite. Where a specialist rock is absent, granular cover, gravel and granite serve as proxies. No buried flow contacts, loose blocks, ice, salt, lava, new caves or geological evolution are simulated.

## Generation and controls

The [WQ6 rugged pass](../../examples/uplift.cpp) supplies the mountain range. A second authoring pass builds the other provinces at 4 m spacing. It routes a drainage proxy along the six edges incident at each interior station in the glacial, volcanic and sandstone districts. Each high-to-low contribution is available before its receiver is evaluated. The pass uses the original downhill slope and six-neighbour mean. Granite resists change more than loose material. Local minima have no downhill receiver. Equal elevations never exchange contributions, so sort order at ties has no effect. The temporary area counts are discarded before the surface is used. This pass neither debits nor creates water.

To preview, construct a `formations::LandformBlueprint` and call `preview(g)` with a regional organic `Geology`. The accepted recipe uses exactly the same builder and frozen defaults. Preview adjustments do not change a running world. Rise and relief are in metres, joint spacing is measured across strike, strike is horizontal X shift per Z metre, incision and diffusion are dimensionless shaping gains. The defaults are 144, 130, 38, 0.17, 0.16 and 0.10 respectively. Disabling incision and diffusion changes 33,216 stations on 3701. These are artist controls, with no physical calibration. Invalid parameters and incompatible survey controls reject before a result is returned.

## Exposed coast

Set `SPATIAL_REGION_SEED=1` and start a fresh survey. Use **Apostrophe** six times to reach Riven Cape, then follow Gannet Stacks, Three Mouths and Gull Spit. A seeded choice selects an exposed former coast in approximately a quarter of the wild worlds. The control seeds 3701, 7793 and 9187 retain the inland margin. The preview also accepts `Margin::shore` and `Margin::inland` for paired comparisons at one seed.

The headland narrows into a neck above a branching inlet. Lower remnant stacks rise on a common shelf. A sandy delta builds outward from the meadow. Farther along the shore a recurved spit ends before the barrier, leaving low mudflats and channels behind it. A separate limestone rim has an eastern gap and a lower centre. The reference height of 92 m describes the former shore in this recipe. The generated ground is dry. The comparison involves no tides, marine water, reef growth, groundwater or coastal erosion during play.

The first exterior-path check found **zero** reachable edge columns. A broad blend into earlier uplands raised a sill across the low pass. Narrowing the blend at the pass preserves the original boundary stations while letting the shelf meet them lower down. The independent probe now starts at X 1736, Z 1120 m. It visits triangle edges strictly below 92 m and continues through adjoining metre columns whose first free elevation is below that level. The older columns come from the same fixed geology seed for all three trials.

| Region seed | Joined shelf stations | Reached X 1999 columns | Largest detached rise in stack / barrier windows, stations | Openings at X 1500 m |
|---|---:|---:|---:|---:|
| 1 | 16,792 | 230 | 70 / 338 | 3 |
| 4 | 17,175 | 230 | 64 / 277 | 3 |
| 6 | 17,029 | 230 | 63 / 228 | 3 |
| Same seeds with inland margin | 0 | 0 | 0 / 0 | 0 |

Counts stop at the survey window and do not establish a global ocean. The bay, inner barrier flat and open centre of the limestone rim all connect to the shelf at the reference level. The western point on the rim has limestone cover and lies higher. Each detached rise is a connected group of stations above that level, excluding groups touching the measurement boundary. These tests cover variants of [RA-31–37](../../docs/research/Regional_Associations.md) within the existing shared sheet. Terrain area is unchanged.

## Shape checks

The independent [sublevel test](../../tests/landforms.cpp) joins the corners at or below a comparison height on each of the two triangles in every cell. A component touching the measurement box boundary is ineligible. The table counts stations in the largest remaining component. An arbitrary test level describes a geometric cut. It gives neither filled volume nor the elevation of first overflow.

| Feature and level, m | 3701 | 7793 | 9187 | Rugged, all three |
|---|---:|---:|---:|---:|
| Cinder crater · 215 | 84 | 85 | 77 | 0 |
| Caldera · 199 | 648 | 696 | 592 | 1 |
| Plunge bowl · 121 | 44 | 40 | 36 | 0 |
| Playa · 74 | 914 | 747 | 806 | 0 |
| Chalk depressions · 127 | 571 | 538 | 433 | 0 |
| Meadow pools · 87.5 | 24 | 43 | 76 | 0 |

All 33 cross sections at Z 1,032–1,160 m in the slot probe find gravel with both flanks more than 26 m above it at a 12 m offset. None pass on rugged. This establishes a narrow floor on each section. A continuous walk or flow between rows would require a separate test. In the first irregular cone revision a low breach drained the default crater at 215 m. Raising the rim around the displaced vent restored closure. Earlier views also showed too much symmetry in the sandstone residuals. The revised profiles vary joint spacing, broken stems, shoulder width and cap retreat.

The checks cover bounded portions of F-08 and F-10. They compare three fresh builds against preview, reverse station reads, cache round trips, dry hydraulic margins and the full original mountain strip through X 812 m. Every existing generation version retains its own builder. No independent generation of the new districts in separate tiles is claimed.

## Cost and area

Build the Release targets `landscape_tests` and `landforms_tests`. Run both tests, then `landforms_tests profile` for the [paired CSV](wq7_landforms.csv). Six alternating construction orders per seed on the project's Ryzen 7 7800X3D, Windows x64 and LLVM MinGW Clang 23.1.8. Timings are medians for the complete Landscape constructor after Geology setup, excluding the comparison, survey packet, application and renderer.

| Seed | Changed stations | Triangles with height or cover change | Changed cover alone or with height | Changed area, km² | Rugged ms | Wild ms |
|---|---:|---:|---:|---:|---:|---:|
| 3701 | 76,234 | 154,345 | 82,306 | 1.234760 | 51.49 | 74.11 |
| 7793 | 76,371 | 154,643 | 83,862 | 1.237144 | 51.80 | 74.28 |
| 9187 | 76,937 | 155,829 | 82,820 | 1.246632 | 51.31 | 74.06 |

Each triangle covers 8 m² in plan. A change in any corner height or in its lower-index cover counts once. A label alone earns no area. Both decoded sheets retain 592,900 bytes each for 148,225 stations. Temporary construction arrays and allocator overhead are excluded. The total shaped footprint stays at 2.359296 km² within the 16 km² world. New geography here replaces earlier generated stations in fresh worlds. It adds no area to the earlier [8.322432 km² regional footprint](World.md).
