# Regional associations

30 December 2026 · [Geographical formations](Geographical_Formations.md) · [Coverage by ID](Formation_Coverage.md) · [Regional trials](#regional-trials) · [Worked sequences](#worked-sequences) · [Research index](README.md) · [Implementation inventory](../Capability_Inventory.md#terrain-and-geology)

**A region can have several descriptions at once.** A coastal mountain range could be volcanic in origin, glaciated in its upper valleys and forested at lower elevations. A cold desert and a warm coast can both have dunes. Their sand can share a recipe while their neighbours, underlying rock and internal deposits differ.

These associations are **proposed authoring combinations** for dry terrain. They provide no prediction of present water, vegetation, soil saturation, weather or suitability for life. The regional IDs identify examples for design reviews. They never select a terrain provider, allocate cells, set a stock or grant implementation status.

## Choosing the ingredients

The [EPA ecoregion framework](https://www.epa.gov/eco-research/ecoregions-north-america) works at nested extents. [BCcampus on terrestrial biomes](https://pressbooks.bccampus.ca/environmentalissues/chapter/3-3-terrestrial-biomes/) relates broad vegetation patterns to climate. The [USDA field book](https://www.nrcs.usda.gov/sites/default/files/2025-01/Field-Book-for-Describing-and-Sampling-Soils-v4.pdf#page=205) supplies a complementary vocabulary for landscapes, local positions and materials. Use those perspectives independently when composing the examples below.

| Question | Authoring input | Continuity to check |
|---|---|---|
| Where does the region fit? | World frame, extent, neighbouring uplands, ocean boundary and reference elevation | Valleys meet at compatible heights. A tile edge cannot create a coastline. |
| What rock is present? | Host units, contacts, folds, faults, resistance contrasts and fracture orientations | A marker bed can be followed across a boundary, including where buried or offset. |
| What terrain history matters? | Uplift, incision, former ice paths, abandoned channels, deposition order | Later cuts reveal earlier units. Past ice need not imply current ice. |
| What is the local form? | Relief, slope breaks, exposure, passage levels, roof spans and adjacent low points | Check the occupied intervals and side openings at the seam. |
| What overlies the rock? | Spatially varying soil, rubble, loess, sand, peat or ice thickness | A zero-thickness deposit ends cleanly. Cutting through it reveals its actual host. |
| Where can space connect? | Surface divides, closed rims, drainage direction, subterranean openings and marine reach | Verify both a path and a blocked alternative. Unavailable coverage leaves the answer open. |
| What setting is intended? | Climate, seasonality, altitude, aspect, coastal exposure, wetness potential and ecological descriptors | The same rock can extend under multiple settings. A change of label alone leaves the cross-section intact. |
| How busy should it be? | Ordinary terrain extent, repeated forms, places where a focal feature is plausible | Compare a quiet stretch with a focal point. Repeated tile-centre landmarks indicate a placement problem. |

Each row below groups compatible **possibilities** under a persistent regional example ID. The other codes refer to the [formation table](Geographical_Formations.md#how-to-use-this-catalogue). Use a different combination when an explicit geology or history calls for it.

## Cold, upland and glaciated settings

[NSIDC on frozen ground](https://nsidc.org/learn/parts-cryosphere/frozen-ground-permafrost/science-frozen-ground) and [glaciers](https://nsidc.org/learn/parts-cryosphere/glaciers) describe different stores of ice. [Arctic landscapes](https://www.nps.gov/im/arcn/permafrost.htm) and [Glacier National Park](https://www.nps.gov/glac/learn/nature/glacial-geology.htm) illustrate different scales of inherited relief. See [ice and cold ground](Geographical_Formations.md#ice-and-cold-ground) and [uplands](Geographical_Formations.md#uplands).

| ID | Setting | Ordinary ground and insertions | Transition or counterexample to try |
|---|---|---|---|
| RA-01 | Polar ice cover | Buried MT-01 ridge, broad IC-14 cap and a local IC-15 ice front | Expose a rocky summit above the cap. Keep ice thickness independent of bedrock relief. |
| RA-02 | Permafrost lowland | PL-01 plain, IC-11 polygons, a few IC-12 pingos or IC-13 hollows where ground history permits | Try a frozen surface with no ice mounds, then an inherited drained basin. |
| RA-03 | Tundra | PL-02 swells, scattered PL-04 exposed slabs and PL-07 depressions | Continue the ground into RA-06 without introducing a cliff at the vegetation boundary. |
| RA-04 | Alpine tundra | MT-08 high plain or MT-05 saddle, RK-15 angular slopes and bare rock | Add IC-02 only to a flank with a suitable glacial history. |
| RA-05 | Alpine mountains | MT-01 belt with MT-02 massifs, MT-04 spurs, MT-05 passes and deep FL-01 valleys | Compare a V-shaped valley with an inherited IC-01 trough and IC-03 hanging side valley. |
| RA-06 | Taiga or boreal forest | Rolling PL-02 uplands with gravel IC-07 ridges and IC-08 hollows on formerly glaciated ground | Insert peat basins only where the drainage setting supports them. Keep rocky uplands dry in the descriptor. |
| RA-07 | Former glacier foreland | Bands of IC-05 ridges, IC-06 hills, IC-07 outwash and isolated IC-09 erratics | Let a younger FL-06 channel cut through an older moraine. The foreland can now carry grassland. |

## Forests and open country

The [Olympic temperate rain forests](https://www.nps.gov/olym/learn/nature/temperate-rain-forests.htm) illustrate forested river valleys within a coastal mountain setting. [Great Plains geology](https://www.nps.gov/articles/greatplainsprovince.htm) includes both extensive plains and local uplands. [South China Karst](https://whc.unesco.org/en/list/1248) is a useful example of major tropical and subtropical relief in soluble rock. See [plains](Geographical_Formations.md#plains) and [drainage](Geographical_Formations.md#drainage).

| ID | Setting | Ordinary ground and insertions | Transition or counterexample to try |
|---|---|---|---|
| RA-08 | Temperate deciduous forest | PL-02 hills, small FL-04 ravines and a wide FL-08 valley floor | Expose PL-04 rock at a shoulder while retaining the soil mantle downslope. |
| RA-09 | Temperate rainforest | FL-01 valleys between MT-04 spurs, sheltered gullies and a low alluvial corridor | Carry a flank to CO-02 cliffs or widen the corridor onto a low coast. |
| RA-10 | Tropical rainforest | Choose broad PL-01 lowlands, weathered MT-08 uplands or a large FL-06 corridor | Substitute KA-09 ridges only on suitable host units. Volcanic ground is another option. |
| RA-11 | Tropical seasonal forest | PL-02 undulations, PL-03 ridges, FL-04 side valleys and seasonal low areas | Continue the same beds into open RA-13 savanna. Vary cover independently. |
| RA-12 | Open woodland | Low PL-02 hills, PL-04 exposures, sheltered shallow valleys | Place a weathered RK-08 tor only where coherent rock reaches the surface. |
| RA-13 | Savanna | Broad PL-01 ground, occasional MT-10 residuals and a few PL-07 hollows | Let most sightlines cross ordinary ground. Allow an escarpment only at a real structural break. |
| RA-14 | Prairie or temperate grassland | PL-01 plain or PL-02 swells, PL-06 silt and an inset PL-08 river corridor | Include shallow IC-08 hollows in a formerly glaciated sector. Test a second sector without them. |
| RA-15 | Steppe | Long PL-02 slopes, PL-03 low residuals, FL-05 washes and FL-14 basins | Let one basin terminate in DR-11 and another drain through a saddle. |
| RA-16 | Mediterranean setting | Stony MT-06 slopes, exposed RK-07 ledges, FL-05 dry valleys and gravel terraces | Extend one ridge to a CO-04 cape. Inland test cases can omit the sea entirely. |

## Structure, aridity and deposit supply

Geological settings can underlie several climate examples. [NPS arid landscapes](https://www.nps.gov/subjects/geology/arid-landforms.htm) include products of episodic runoff as well as wind. The [Badlands example](https://www.nps.gov/articles/000/badl-geologic-formations.htm) shows how earlier deposits contribute to later relief. The [NPS karst guide](https://www.nps.gov/subjects/caves/karst-landscapes.htm) and [volcano types](https://www.nps.gov/subjects/volcanoes/types-of-volcanoes.htm) give distinct constraints for cavities and volcanic topography. See [dry landscapes](Geographical_Formations.md#dry-landscapes), [exposed rock](Geographical_Formations.md#exposed-rock), [karst](Geographical_Formations.md#underground-and-karst) and [volcanic terrain](Geographical_Formations.md#volcanic-terrain).

| ID | Setting | Ordinary ground and insertions | Transition or counterexample to try |
|---|---|---|---|
| RA-17 | Hot sandy desert | DR-01 sheet with a DR-02 or DR-03 field. Change to DR-04 or DR-06 where the directional history changes. | Leave exposed DR-09 corridors. An interdune hollow does not guarantee an oasis. |
| RA-18 | Hot rocky desert | DR-09 gravel, DR-10 pediments, FL-07 fans and an MT-09 plateau remnant | Cross the old beds with FL-02 canyons. Use an RK-11 window only where a fin survives. |
| RA-19 | Cold desert | Gravel over a closed FL-14 basin with low DR-11 flats, thin DR-01 sand and scattered hard outcrops | Preserve a cold dry floor without glacial features unless earlier ice is specified. |
| RA-20 | Badlands | Soft layered hills dissected by DR-12 gullies, with surviving MT-09 remnants | Carry the same beds into less dissected ground. Put RK-10 hoodoos in a resistant cap interval. |
| RA-21 | Karst province | Carbonate host with KA-07 sinks, KA-03 voids, KA-10 pavement or KA-09 towers | A carbonate contact can stop a cave while the forest or grassland continues. |
| RA-22 | Volcanic province | Choose VO-01 shield or VO-02 composite cone. Add VO-07 flows, VO-08 tubes or VO-11 ash where justified. | Cut a later valley to expose VO-09 sheets. A separate VO-04 basin can remain dry. |
| RA-23 | Folded sedimentary belt | Parallel MT-12 ridges and weaker intervening valleys, dipping RK-07 ledges | Cut a transverse FL-02 gorge exposing several repetitions of one unit. |
| RA-24 | Fault-block interior | MT-13 blocks and RK-02 scarps beside MT-14 basin fill | Compare an FL-07 apron over rock with a DR-10 exposed platform of similar slope. |

## River corridors and lowlands

The [Lower Mississippi](https://www.nps.gov/locations/lowermsdeltaregion/natresources.htm) offers many adjacent channel and floodplain forms. [EPA wetland types](https://www.epa.gov/wetlands/classification-and-types-wetlands) and [NPS non-tidal settings](https://www.nps.gov/subjects/wetlands/nontidal.htm) show why substrate and water source matter. See [wet lowlands](Geographical_Formations.md#wet-lowlands). Water source is only a scenario annotation here.

| ID | Setting | Ordinary ground and insertions | Transition or counterexample to try |
|---|---|---|---|
| RA-25 | River and floodplain | FL-06 meanders inside an FL-08 plain. Add FL-10 bars, FL-11 old bends and FL-09 terraces. | Place an FL-15 lobe behind a bank breach, keeping the abandoned channel partly buried. |
| RA-26 | Freshwater marsh | WL-01 shallow bowl, gradual WL-08 banks and WL-07 seasonal shelves | Retain a low outlet. A neighbouring depression can have a higher sill. |
| RA-27 | Swamp or forested floodplain | WL-03 low backswamp behind a levee, WL-04 channels and raised patches | Compare an isolated forested basin with low ground connected to a river. |
| RA-28 | Bog | WL-05 organic deposit over older mineral ground. Rain-fed context and optional raised centre. | Compare the organic surface profile with the hidden basin below it. |
| RA-29 | Fen | WL-06 sloping peat, low transverse ridges and a potential upslope mineral input | Keep similar relief to RA-28, change the annotated water source and compare substrate. |
| RA-30 | Seasonal pool network | PL-07 hollows or WL-07 pools at several elevations in a meadow or woodland | Lower one shallow sill. Adjacent hollows can connect while a third stays isolated. |

## Maritime settings

[NOAA estuary types](https://oceanservice.noaa.gov/education/tutorial_estuaries/est04_geology.html) include drowned valleys and glacial inlets. [Rocky coasts](https://www.nps.gov/articles/rocky-coast-landforms.htm), [depositional shores](https://www.nps.gov/articles/sandy-coast-landforms.htm) and [reef settings](https://oceanservice.noaa.gov/facts/threecorals.html) offer different responses to the same reference elevation. See [coasts](Geographical_Formations.md#coasts).

| ID | Setting | Ordinary ground and insertions | Transition or counterexample to try |
|---|---|---|---|
| RA-31 | Rocky coast | CO-01 shore, CO-02 platform and CO-04 headlands with sheltered coves | Test a local CO-03 arch and a detached stack in the same resistant unit. |
| RA-32 | Sandy coast | CO-07 beach, DR-05 dunes and CO-08 spit where sand can accumulate | Close part of a bay with a CO-09 barrier while leaving an inlet. |
| RA-33 | Estuary and salt marsh | CO-10 drowned lower valley, fine flats and WL-02 creek margins | A barrier can restrict the mouth. Compare the sheltered basin with an exposed shore. |
| RA-34 | Deltaic coast | CO-11 lobes over submerged relief, WL-09 flats and abandoned outlets | Preserve a through channel beside a low, sealed basin. An estuary need not have a delta. |
| RA-35 | Fjord region | IC-01 trough meets CO-06 inlet. Add steep sidewalls and IC-03 hanging tributaries. | Keep the entrance sill shallower than the inner basin. Compare with a branching ria. |
| RA-36 | Island or archipelago | CO-12 chain on a shared submerged ridge, a VO-13 flank or fragmented continental rock | Different islands can share submerged rock. Trace CO-13 to the deeper margin. |
| RA-37 | Reef-associated coast | CO-14 fringing or detached carbonate rim enclosing a lagoon | Compare a reef beside high ground with an atoll around a lagoon. No reef growth is implied. |

## Regional trials

The 37 associations describe possible combinations. The [WQ2 eastern landscape](../../benchmarks/results/Landscape.md) placed ingredients from five of them in six survey provinces. WQ3 brings this to eight associations in nine provinces. Province labels summarize nearby relief. A single grade, mountain axis or material unit can continue across a change of label. The associations below give **partial matches**. Climate, vegetation and geological history still need independent evidence.

| Inspect in Terrain | Related design | Present relationship | Open comparison |
|---|---|---|---|
| Crown Range and Foothills | RA-05 | MT-01 crest belt, MT-03 peaks and MT-04 spurs descend into MT-06. | Compare an actual walking pass with the low point of the skyline. |
| Rolling Downs | RA-14 | PL-02 swells with local PL-03 knolls, PL-04 rock exposures and PL-07 hollows. | Check which of the shallow hollows close after all overlapping relief is applied. |
| Ochre Bluffs | RA-20 | MT-09 remnants and DR-08 ribs among gullies and DR-12 broken relief. | Trace a marker bed through an incision. The present simplified cover cannot establish the proposed sedimentary sequence. |
| Dry Fork | RA-25 | The FL-05 graded gravel wash and FL-09 benches provide the bed for a [128 m flowing reach](../../tests/dry_fork.cpp) in WQ3. | Connect the reach to additional surveyed sections and test overtopping. |
| High Tarns | RA-30 | The FL-13 saddle between two pools and the separate FL-14 hollow exercise the proposed connection test. | Check seasonal inflow and a second outlet. The present trial uses a finite water reserve. |
| Kettle Vale | RA-07 | WQ3 adds IC-06 aligned low hills, a sinuous IC-07 gravel crest, an outwash apron and IC-08 hollows. | Compare deeper deposits, stonier cores and free boulders. |
| Amber Sands | RA-17 | Repeated DR-03 asymmetric ridges cross a DR-01 sand sheet below the older bluffs. | Compare the fixed four-metre mantle with exposed interdune bedrock. |
| Reed Hollow | RA-26 | A dry WL-01 basin has low clay ground, WL-08 hummocks and a grassy bank. | Compare seasonal recharge and vegetation against the dry geometric control. |
| Ice Gate | RA-05, RA-07 | The IC-01 trough has steep shoulders, lateral IC-05 gravel ridges and a breached terminal arc. | Trace loss of deposited volume across a developing outlet. |
| Folded Hills | RA-23 | MT-12 has resistant exposed faces where asymmetric ridges meet the steeper side of a fold. | Match a traced sediment surface through every eroded face. |
| Great Bend and Old Channel | RA-14, RA-25 | A gently graded PL-01 sediment plain has a wandering FL-06 incision, dry FL-08 levees and a nearby FL-11 clay depression. | Test whether floodwater reaches the abandoned bend, then check recession. |
| Doline Field and Limestone Gate | RA-21 | KA-07 bowls and KA-01 entrances occur in limestone. A KA-04 chamber includes KA-11 mineral projections and a KA-06 opening to the sky. | Test ventilation through a partial shaft excavation. |

The [three WQ3 trials](../../benchmarks/results/Regional_CPU.md) vary elevation, warmth tendency and moisture tendency across the existing region. Those inputs affect initial heights and the material of the top layer. The hills, sand and deposits remain in the generated material record after admission. A player excavation never reapplies a biome to the changed ground. Atmospheric and water inventories remain separate.

### Territory template

WQ6 adds [Crown Massif](../../benchmarks/results/Regions.md). A mountain group can span multiple habitat pockets within broad high country. The regional map derives broad classes from mean altitude and climate. The 37 associations remain suggestions for composition.

WQ5 uses [overlapping relief and climate fields](../../benchmarks/results/Watershed.md) and a separate map of nine potential habitats. Apply the [scale guide](../Terrain_Scales.md#regional-scale) to recognizable areas. Count islands and repeated occurrences separately from habitat types. The earlier layout is a saved control.

WQ4 overlays a [sixteen-territory plan](../../benchmarks/results/Territories_CPU.md#follow-the-plan) on the 4 × 4 km survey. The labels supply approximate regional character across different seeds. Shared, irregular transition bands feed neighbouring relief profiles in the west. The [measured widths](../../benchmarks/results/Territories_CPU.md#recognizable-width-and-transitions) and transition areas refer to dominant territory labels. The region names and warmth and moisture tendencies have no direct effect on water ownership or meteorology.

The western extension uses metre cells with real soil, rock, pockets, copper and an open gallery. The eastern landscape retains its separate triangular supports. A [raised bank](../../tests/delta.cpp) on the eastern Dry Fork divides flowing water from an FL-08 floodplain, whose behaviour can be compared with the dry western controls. A landmark in one of these regions establishes only the tested variant of its association.

See [repeated placements](Formation_Coverage.md#read-the-totals), [per-province area and material](../../benchmarks/results/regional/area.csv) and [shared-edge tests](../../tests/landscape.cpp). Red Basin remains an earlier [RA-18 and RA-20 comparison](../../benchmarks/results/Red_Basin.md). Volcanic and maritime trials remain open. Reed Hollow covers only the dry landforms of a wetland setting.

## Worked sequences

These proposed runs use the [formation test method](Geographical_Formations.md#from-a-record-to-a-test). Each still needs a fixture and independent measurements.

### From a mountain front to a dry lake

Start in RA-24. Displace a dipping marker bed, then cut a wash through the high block. Spread an FL-07 fan from the outlet onto the low block. Carry the buried marker beneath the fan and finish at a DR-11 lake bed. Place DR-02 dunes only where a sand blanket was assigned. Test three excavations with similar visible slopes, one in bare rock, one in gravel over rock and one in sand over older lake fines. A material ledger should distinguish all three.

### Two routes through one ridge

Place a carbonate band across an RA-08 valley. Author a lower KA-05 channel and an upper KA-04 side chamber crossing over it. Keep a thin continuous floor between them. Cut a KA-06 vertical throat beside the crossing across a regional join, leaving its neighbour closed. Query routes in both directions before and after opening, undoing and reloading. The upper walking route, the lower channel and the first light path need separate evidence.

### A quiet plain with a significant bank

Start with an RA-14 plain and insert one RA-25 meander. Put an old channel behind a low levee and grade a wetland shelf into its far side. Keep the valley visually subtle. Measure the minimum cut required for a connection between the channel and the shelf. A display optimization can simplify a distant bank only if the small crest, stock and associated free space remain available to authoritative queries.

### A coastline with a buried history

Build an RA-05 range, carve a trough and leave a tributary lip. Choose a reference sea elevation that intersects the trough but leaves its shoulders above that level. Transition to RA-35 at the flooded end and RA-09 on one flank. Compare the exterior-connected low space at two elevations. Test a low basin behind a higher rock rim as a negative control. Its floor can lie below the reference sea without a path to the ocean.
