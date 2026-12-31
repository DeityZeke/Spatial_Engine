# Formation coverage in Terrain and Geography

WQ6 · [Design catalogue](Geographical_Formations.md) · [Regional choices](Regional_Associations.md#regional-trials) · [Western territories](../../benchmarks/results/Territories_CPU.md) · [Eastern districts](../../benchmarks/results/Regional_CPU.md) · [Capability inventory](../Capability_Inventory.md#terrain-and-geology)

Use this page to find **which variant exists, where to try it and what has been checked**. The design catalogue owns all names and proposals. Each ID below includes the whole proposal by reference. The status applies only to the variant described here. The [64 acceptance criteria](../Implementation_Status.md) and engine capability inventory retain their own evidence and maturity.

## Read the totals

Count each ID once per column. The same form may occur in several places, and one generator may supply several forms. For example, the five Geography families contribute multiple IDs because the fin can have a saddle and the mesa specimen includes towers and ledges. The corner inspector builds test assemblies and adds no landform IDs.

<!-- formation totals -->
| Family | IDs | Trial or verified | Family recipe | Headless | Geography | Terrain | Edits | Verified | Active water | Active air |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| MT | 14 | 8 | 8 | 8 | 2 | 8 | 8 | 1 | 0 | 0 |
| RK | 15 | 8 | 5 | 8 | 3 | 8 | 8 | 3 | 0 | 0 |
| FL | 15 | 10 | 8 | 10 | 0 | 10 | 9 | 5 | 4 | 1 |
| KA | 15 | 9 | 8 | 9 | 0 | 9 | 9 | 4 | 0 | 0 |
| DR | 13 | 5 | 4 | 5 | 1 | 5 | 5 | 1 | 0 | 0 |
| PL | 8 | 5 | 5 | 5 | 1 | 5 | 5 | 0 | 0 | 0 |
| IC | 16 | 6 | 5 | 6 | 1 | 5 | 6 | 2 | 0 | 0 |
| VO | 13 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| CO | 14 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| WL | 9 | 2 | 1 | 2 | 0 | 2 | 2 | 2 | 0 | 0 |
| Total | 132 | 53 | 44 | 53 | 8 | 52 | 52 | 18 | 4 | 1 |

**35 trials and 18 scoped verifications** have a shape to inspect. Local editing applies to 51 IDs in Terrain and 1 more in Geography alone. The register also lists 8 related controls missing a key property and 71 proposals.

**31 catalogue IDs** describe variants on the eastern sheet. Of those, 20 have evidence only here. Look for DR-01, DR-03, DR-08, DR-12, FL-09, FL-14, IC-06, IC-07, IC-08, MT-01, MT-02, MT-03, MT-04, MT-06, PL-03, PL-04, PL-07, RK-08, WL-01, WL-08.

**14 catalogue IDs** also occur in the [western survey](#western-survey). Look for FL-06, FL-08, FL-11, IC-01, IC-05, KA-01, KA-03, KA-04, KA-06, KA-07, KA-09, KA-11, MT-12, PL-01. Count the eastern and western versions of FL-08 once in the overall total.

The [placement control](../../benchmarks/results/regional/placements.csv) counts separate inputs for twelve profiles. Each input has one primary ID here, even when its relief also contributes to another form. The [WQ2 control](../../benchmarks/results/landscape/placements.csv) retains the earlier results.

| Profile | Primary ID | Placed | Changed at least one station |
|---|---|---:|---:|
| peak | MT-03 | 12 | 12 |
| spur | MT-04 | 12 | 12 |
| mesa | MT-09 | 9 | 9 |
| gully | FL-04 | 268 | 266 |
| tor | RK-08 | 93 | 88 |
| knoll | PL-03 | 76 | 72 |
| hollow | PL-07 | 35 | 35 |
| fin | DR-08 | 118 | 118 |
| drumlin | IC-06 | 12 | 12 |
| kettle | IC-08 | 5 | 5 |
| hummock | WL-08 | 28 | 28 |
| dune | DR-03 | 7 | 7 |
| Total | — | 675 | 664 |
<!-- end formation totals -->

### What earns a mark

- **Planned** means a researched authoring proposal. **Related** points to a useful control missing an essential property. Neither earns implementation credit. **Trial** means the stated shape is present. **Verified** requires an independent check of the specific narrow claim in the evidence cell. No row certifies the whole geological process, every variant or all occurrences.
- **Recipe** indicates a reusable profile or generation rule (**Family**) or a configuration authored for one location (**Site**). A fixed location can contain instances of a reusable profile. **Headless** records construction by a noninteractive test or benchmark, including a complete site generated as a unit. A dash means no evidence claimed.
- **Lab** gives the **Geography.cmd** number. **Terrain** gives the persistent survey owner. **Base** uses original GEO1, **West** its western extension, **Gorge** the shaped causeway, **Red** the joined district and **East** the eastern landscape. **Solid** records the corresponding material representation. **Cells** are GEO1 volumes, **Beds** are Strata solids, **Sheet** is the eastern surface over its substrate and **Mixed** indicates more than one representation across specimens.
- **Edit** and **Save** report a supported local operation and saved edit scope in Geography (**Lab**), Terrain (**World**) or **Both**. **Stock** denotes a saved water balance on a protected bed. Edit credit means that the tool applies to that kind of terrain. It gives no permission to edit every flank, cave roof or surface. See the tests for the individual occurrences exercised.
- **Boundary** records a dedicated environmental geometry probe. **Dry** tests geometry alone. **Water** or **Air** requires evidence for the corresponding consumer. **Active** records actual liquid inventory or air movement at a named occurrence. A measured geometric depression in Kettle Vale earns no hydraulic credit from High Tarns.

## Implementation evidence

### Western survey

WQ4 uses [procedural, excavatable columns](../../src/territories.cpp) on the western side. The [territory controls](../../tests/territories.cpp) check the earlier moving reach, page order, edits, save recovery and a walkable floor through a new limestone gallery. [Measurements](../../benchmarks/results/Territories_CPU.md) compare three seeds. Open the Terrain map with **Backtick**. Press **1** for a glacial trough, **2** for tilted ridges, **3** and **4** for the alluvial plain and **5** through **9** for the carbonate outcrop, passage and skylight. The western plain has dry relief only. FL-08 earns hydraulic credit separately at Dry Fork in the east.

### Eastern landscape

In fresh WQ3 worlds the [regional profiles](../../benchmarks/results/Regional_CPU.md) add drumlins and kettles around a winding esker, low hummocks over a shallow clay bowl and transverse dunes below sandstone bluffs. Ordinary grading applies throughout their interiors. Use **Page Up** and press **,** once for Amber Sands, again for Reed Hollow and a third time for Kettle Vale. Earlier saves keep their original terrain. Only a [bounded reach](../../tests/dry_fork.cpp) of the wash carries the new flowing water. That reach has its own controls and a protected grading margin.

[LandscapePlan](../../examples/landscape.hpp) drives [station generation](../../examples/landscape.cpp). The eight original placement kinds feed the surrounding profiles. Peaks and spurs reinforce a wandering mountain spine. Gullies cut across rock and soil. Mesas and fins rise out of dissected terrain. Knolls, hollows and tors interrupt rolling ground. The gravel wash, benches and broad slopes are continuous controls across tile edges. [Tile checks](../../tests/landscape.cpp) and [population measurements](../../benchmarks/results/Landscape_CPU.md) compare these results with direct generation. Count placements separately from accepted relief. An overlapping, flattened or blended input need not yield a unique hill.

The [Terrain tools](../../games/clearing/uplands.cpp) lower eligible interior stations by 250 mm per stroke. The saved history records the sequence of stations to replay. The outer edge and lake area stay protected. Only the prescribed divide operation can change the bed between the two main pools. The [survey replay test](../../tests/range_replay.cpp) combines a dry cut at the shared tile corner X 1216 m, Z 1536 m with the wet divide and compares loaded geometry and water with the saved state. These limits apply to fresh surveys with the eastern landscape. [Earlier survey saves](../../games/clearing/terrain.cpp) retain their original owners.

[Lake beds](../../examples/lake_beds.hpp) contribute two larger curved hollows and one smaller, isolated depression. [Lake ownership](../../examples/lakes.hpp), [checks](../../tests/lakes.cpp) and [measurements](../../benchmarks/results/Lakes_CPU.md) cover one group. The dry hollows elsewhere do not inherit these measurements. See [hydraulic topology](../Spatial_Engine_Design_v0.3.md#82-typed-topological-relationships) for the distinction between shape and connection.

### Earlier survey

- **Base** · [GEO1](../../src/geology.cpp) generates the river corridor, scarp, rock units, two-level passages, independent fracture and enclosed room. [Generation and flood tests](../../tests/geology.cpp) and [cave movement](../../tests/terrain_view.cpp) cover specific controls. The [windy gully](../../benchmarks/results/Terrain_Air.md), [natural pools](../../benchmarks/results/Twin_Pools.md) and [cascade](../../benchmarks/results/Ridge.md) use separate survey locations.
- **Gorge** · [Stone gates](../../examples/strata_site.hpp) share material, lower route, roof and exposed top in one [walkable chart](../../benchmarks/results/Gorge.md). [Volume checks](../../tests/strata.cpp) cover both occupancy and local excavation. The column cluster has a common plinth.
- **Red** · [Red Basin](../../examples/red_basin.hpp) supplied eight mesa profiles, 17 buttresses, 15 talus inputs, four dunes, a wash and a divide in the [earlier population audit](../../benchmarks/results/Red_Basin.md). [East mesa](../../benchmarks/results/Fit.md), [tower](../../benchmarks/results/Tower.md) and [adjustable passage](../../benchmarks/results/Seam.md) extend that work. The [WQ1 chamber](../../benchmarks/results/Wet.md) is excavated by prescribed strokes. Its wet results apply to those cuts. The natural caves retain their separate evidence.

### Geography laboratory

[Geography](../../benchmarks/results/Geography.md) offers **1** fin, **2** dunes, **3** rolling land, **4** split mesa and towers and **5** alpine crest. [Lab recipes](../../examples/formation.hpp) use the [lofted fin](../../examples/ridge.hpp), dune and mesa profiles and intersecting slopes. [Edit and replay tests](../../tests/geography.cpp) exercise each family. The [compound intersection study](../../benchmarks/results/Joint.md) compares the mesa foot with the arête. A saved laboratory specimen belongs to its own frame.

## Coverage by design ID

### Uplands

[Design proposals](Geographical_Formations.md#uplands)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| MT-01 | Mountain range | Verified | Family | Yes | — | East | Sheet | World | World | — | — | [Several rises and intervening lows](../../tests/landscape.cpp) on a 1.536 km mountain belt. |
| MT-02 | Massif | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Crown Massif](../../benchmarks/results/Regions.md) uses a tilted uplift core and subsidiary ridges. Counts of station highs do not establish distinct named peaks. |
| MT-03 | Peak, summit, rocky apex | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Faceted summit profiles](#eastern-landscape). Some placements can merge. |
| MT-04 | Ridgeline, mountain spur | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Slanted tapering spurs](#eastern-landscape) on one mountain front. |
| MT-05 | Saddle, pass, col | Trial | Family | Yes | 1 | East | Mixed | Both | Both | — | — | [Saddle on the third fin](#geography-laboratory) and East skyline lows. Walking passes unverified. |
| MT-06 | Foothills, piedmont | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Decaying shoulder](#eastern-landscape) between the spine and lower relief. No fan deposits. |
| MT-07 | Mountain escarpment, steep face | Planned | — | — | — | — | — | — | — | — | — | — |
| MT-08 | Plateau, high plain | Planned | — | — | — | — | — | — | — | — | — | — |
| MT-09 | Mesa, butte | Trial | Family | Yes | 4 | Red, East | Mixed | Both | Both | — | — | [Terraced mesas](#earlier-survey) and [stepped remnants](#eastern-landscape). Buried bed correlation remains open. |
| MT-10 | Inselberg, residual mountain | Planned | — | — | — | — | — | — | — | — | — | — |
| MT-11 | Dome mountain | Planned | — | — | — | — | — | — | — | — | — | — |
| MT-12 | Folded mountains, cuesta, hogback | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Folded Hills](../../src/territories.cpp) uses dipping resistant faces and long backs, with a shared perturbation of the subsurface bands. |
| MT-13 | Fault-block mountains, horst and graben | Planned | — | — | — | — | — | — | — | — | — | — |
| MT-14 | Elevated basin, intermontane basin | Planned | — | — | — | — | — | — | — | — | — | — |

### Exposed rock

[Design proposals](Geographical_Formations.md#exposed-rock)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| RK-01 | Cliff, bluff, crag, rock face | Trial | Family | Yes | — | Red, East | Mixed | World | World | — | — | [Cliff shoulders](#earlier-survey) and stepped eastern rock faces. Local cuts in Red and grades in East. |
| RK-02 | Fault scarp | Related | — | — | — | — | — | — | — | — | — | [Fault relief](../../src/geology.cpp) lacks a matching offset of a measured marker bed. |
| RK-03 | Jointed cliff, exposed fractures, fissures and crevices | Related | — | — | — | — | — | — | — | — | — | [Mesa notches](../../benchmarks/results/Fit.md) do not establish an open fracture set. |
| RK-04 | Fins, slabs, projecting spines | Verified | Family | Yes | 1 | East | Mixed | Both | Both | — | — | [Analytic cap and volume](../../tests/ridge.cpp) for the straight fin. East has elongated ribs. |
| RK-05 | Columnar jointing, polygonal columns | Trial | Site | Yes | — | Gorge | Beds | World | World | — | — | [Angular pillars](#earlier-survey) with joined bases. Internal joint opening remains untested. |
| RK-06 | Pinnacle, needle, spire, stone pillar, rock tower | Verified | Family | Yes | 4 | Red | Beds | Both | Both | — | — | [Two-plane tower intersection](../../tests/geography.cpp) at the skirt. [Red outcrop](../../benchmarks/results/Tower.md) reuses the profile. |
| RK-07 | Ledges, natural stair-like strata | Trial | Family | Yes | 4 | Gorge, Red, East | Mixed | Both | Both | — | — | [Setback ledges](#earlier-survey) on the apron and mesa. The East steps model relief alone. |
| RK-08 | Tor, rounded granite dome, weathered rock mass | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Rounded tor](#eastern-landscape) with granite exposed at stronger rises. No joint geometry. |
| RK-09 | Balanced rock, pedestal rock, mushroom rock | Planned | — | — | — | — | — | — | — | — | — | — |
| RK-10 | Hoodoo | Planned | — | — | — | — | — | — | — | — | — | — |
| RK-11 | Natural arch or window | Verified | Site | Yes | — | Gorge, Red | Beds | World | World | — | — | [Separate routes above and below the arch](../../tests/terrain_view.cpp). |
| RK-12 | Stream-cut natural bridge | Related | — | — | — | — | — | — | — | — | — | [Dry bridge](../../examples/strata_site.hpp) lacks an identifiable abandoned meander. |
| RK-13 | Overhang, rock shelter, alcove | Related | — | — | — | — | — | — | — | — | — | [Through vault](../../benchmarks/results/Gorge.md) gives a roof control. Blind recess comparison pending. |
| RK-14 | Detached boulder, buried block, boulder field | Planned | — | — | — | — | — | — | — | — | — | — |
| RK-15 | Talus slope, scree field | Trial | Site | Yes | — | Red | Beds | World | World | — | — | [Sloping talus relief](#earlier-survey). Solid apron without individual loose blocks. |

### Drainage

[Design proposals](Geographical_Formations.md#drainage)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| FL-01 | Broad valley, narrow valley, V-shaped valley | Trial | Family | Yes | — | Base, East | Mixed | World | World | — | — | [Declining valley axis](../../src/geology.cpp) and [Dry Fork](#eastern-landscape). GEO1 metre cuts and local East grades. |
| FL-02 | Canyon, gorge, barranca | Trial | Site | Yes | — | Gorge, Red | Beds | World | World | — | — | [Dry gorge](#earlier-survey) and winding lower canyon. No automatic current. |
| FL-03 | Slot canyon | Planned | — | — | — | — | — | — | — | — | — | — |
| FL-04 | Ravine, gully, tributary notch | Verified | Family | Yes | — | Base, East | Mixed | World | World | Air | Air | [GEO1 gully](../../tests/terrain_air.cpp) only for airflow and roof edits. East adds dry gullies. |
| FL-05 | Intermittent channel, dry wash, wadi, dry riverbed | Verified | Family | Yes | — | Red, East | Mixed | World | World | Water | Water | [Gravel bed](../../tests/landscape.cpp) falls over 311 rows. One [128 m segment](../../tests/dry_fork.cpp) carries finite liquid. Red has a [dry hollow](../../benchmarks/results/Seam.md). |
| FL-06 | River valley, meander belt and stream channel | Trial | Family | Yes | — | Base, West | Cells | World | World | — | — | [Curved incised corridor](../../tests/geology.cpp), tested for a downstream drop only. [Great Bend](../../src/territories.cpp) adds a dry incision on a low plain. |
| FL-07 | Alluvial fan, merged fans or bajada | Planned | — | — | — | — | — | — | — | — | — | — |
| FL-08 | Floodplain and natural levees | Verified | Family | Yes | — | East, West | Mixed | World | World | Water | Water | [Dry Fork](../../tests/delta.cpp) checks the crossing over a raised bank and receipt on a floodplain. [Great Bend](../../src/territories.cpp) has separate dry levees. |
| FL-09 | River terrace, gravel terrace | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Dry Fork benches](#eastern-landscape). Gravel cover, no graded fill history. |
| FL-10 | Point bar, gravel bar, braided reach | Planned | — | — | — | — | — | — | — | — | — | — |
| FL-11 | Oxbow depression, abandoned channel, chute cutoff | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Old Channel](../../src/territories.cpp) forms a curved clay depression beside the younger incision. [Four transects](../../tests/territories.cpp) check an open neck and a drop greater than two metres. Hydraulic isolation remains untested. |
| FL-12 | Waterfall escarpment and plunge pool | Related | — | — | — | — | — | — | — | — | — | [Cascade](../../benchmarks/results/Ridge.md) models falls over steps. A scoured plunge pool remains open. |
| FL-13 | Watershed divide, drainage saddle, linked basins | Verified | Family | Yes | — | Base, East | Mixed | World | World | Water | Water | [GEO1 divide](../../tests/twin_pools.cpp) and [High Tarns](../../tests/lakes.cpp). [Reed Hollow](../../tests/watershed.cpp) discovers multiple depressions and passes on one bounded sheet. |
| FL-14 | Closed basin | Verified | Site | Yes | — | East | Sheet | — | Stock | Water | Water | [Third pond](../../tests/lakes.cpp), isolated within the supported stages. No subterranean drains in this owner. |
| FL-15 | Crevasse splay | Planned | — | — | — | — | — | — | — | — | — | — |

### Underground and karst

[Design proposals](Geographical_Formations.md#underground-and-karst)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| KA-01 | Cave mouth, collapsed entrance | Verified | Family | Yes | — | Base, Gorge, Red, West | Mixed | World | World | — | — | [Cave entry under the scarp](../../tests/terrain_view.cpp) and [two new entrances](../../tests/territories.cpp). |
| KA-02 | Fracture cave, narrow passage | Trial | Family | Yes | — | Base | Cells | World | World | — | — | [Subsurface fracture](../../src/geology.cpp) beneath the upper network. |
| KA-03 | Dissolution cave, cave network | Verified | Family | Yes | — | Base, West | Cells | World | World | — | — | [Two connected levels](../../tests/geology.cpp) and [gallery path](../../tests/territories.cpp). No dissolution process. |
| KA-04 | Chamber, underground hall, side room | Verified | Family | Yes | — | Base, Gorge, West | Mixed | World | World | — | — | [Connected and sealed chambers](../../tests/geology.cpp) distinguished with an independent flood. [Skylight Hall](../../tests/territories.cpp) has a roof, a traversable floor and a blind side passage. |
| KA-05 | Underground canyon, channel and basin | Related | — | — | — | — | — | — | — | — | — | [Dry wash under the vault](../../benchmarks/results/Seam.md) lacks a second incision inside a wider route. |
| KA-06 | Shaft, vertical chimney, skylight | Verified | Family | Yes | — | Base, Gorge, Red, West | Mixed | World | World | — | — | [GEO1 shaft reachability](../../tests/geology.cpp), [shaped skylights](#earlier-survey) and [open and roofed portions of a new chamber](../../tests/territories.cpp). |
| KA-07 | Sinkhole, doline, natural well | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Doline field](../../src/territories.cpp) uses irregular clay-floored basins on limestone. A dip alone supplies no evidence of a connection. |
| KA-08 | Coalescing depressions, large enclosed karst plain | Planned | — | — | — | — | — | — | — | — | — | — |
| KA-09 | Tower karst, cones, karst pinnacles and stone forest | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Cone Karst](../../benchmarks/results/Watershed.md) varies spacing, fluting, height and flank breadth. Stone forests remain open. |
| KA-10 | Limestone pavement, clints and grikes | Planned | — | — | — | — | — | — | — | — | — | — |
| KA-11 | Cave columns, stalactites, stalagmites | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Opposing limestone tips](../../src/territories.cpp) intrude into the generated void, with one joined pair. Growth and mineral transport remain open. |
| KA-12 | Flowstone, draped mineral sheets and curtains | Planned | — | — | — | — | — | — | — | — | — | — |
| KA-13 | Underground terraces and rimstone dams | Planned | — | — | — | — | — | — | — | — | — | — |
| KA-14 | Subterranean arch, rock septum | Trial | Site | Yes | — | Red | Beds | World | World | Dry | — | [Web between galleries](../../tests/passage.cpp). Adjustable cut and separate lower route. |
| KA-15 | Losing stream and spring openings | Planned | — | — | — | — | — | — | — | — | — | — |

### Dry landscapes

[Design proposals](Geographical_Formations.md#dry-landscapes)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| DR-01 | Sand sheet, sand sea or erg | Trial | Site | Yes | — | East | Sheet | World | World | — | — | [Amber Sands](../../benchmarks/results/Regional_CPU.md) has finite sand cover over granite. Thickness is fixed. |
| DR-02 | Crescent or barchan dune | Trial | Family | Yes | 2 | Red | Beds | Both | Both | — | — | [Curved asymmetric dunes](#geography-laboratory), repeated with different spans. No migration. |
| DR-03 | Transverse dune ridges | Verified | Family | Yes | — | East | Sheet | World | World | — | — | Six [crests on a fixed line](../../tests/landscape.cpp) have steeper east faces. No sand transport. |
| DR-04 | Longitudinal or linear dunes | Planned | — | — | — | — | — | — | — | — | — | — |
| DR-05 | Parabolic dune and blowout | Planned | — | — | — | — | — | — | — | — | — | — |
| DR-06 | Star and reversing dunes | Planned | — | — | — | — | — | — | — | — | — | — |
| DR-07 | Interdune hollow, oasis-supporting depression | Planned | — | — | — | — | — | — | — | — | — | — |
| DR-08 | Yardang, wind-shaped rock ridge | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Asymmetric fins](#eastern-landscape) with short nose and tapering tail. No wind erosion. |
| DR-09 | Desert pavement, gravel plain, rocky desert | Planned | — | — | — | — | — | — | — | — | — | — |
| DR-10 | Pediment and mountain front | Planned | — | — | — | — | — | — | — | — | — | — |
| DR-11 | Playa, dry lake bed, salt flat | Planned | — | — | — | — | — | — | — | — | — | — |
| DR-12 | Badlands | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Ochre Bluffs](#eastern-landscape), incised relief and isolated remnants. Continuous marker beds remain open. |
| DR-13 | Coppice dune or nebkha | Planned | — | — | — | — | — | — | — | — | — | — |

### Plains

[Design proposals](Geographical_Formations.md#plains)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| PL-01 | Broad flat plain | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Great Bend](../../src/territories.cpp) has a gently graded sediment sheet beyond the channel banks. |
| PL-02 | Rolling plain, undulating grassland | Trial | Family | Yes | 3 | East | Mixed | Both | Both | — | — | [Meadow](#geography-laboratory) and [Rolling Downs](#eastern-landscape) with gentle height variation. |
| PL-03 | Low hill, residual hill, isolated ridge | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Low knolls](#eastern-landscape) without a folded lens. |
| PL-04 | Bedrock window, isolated rocky outcrop | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Local granite windows](#eastern-landscape) on tors. Simplified cover depth. |
| PL-05 | Low escarpment, terrace edge | Planned | — | — | — | — | — | — | — | — | — | — |
| PL-06 | Loess-like mantle and eroded slopes | Planned | — | — | — | — | — | — | — | — | — | — |
| PL-07 | Seasonal hollow, shallow dry basin, prairie pothole | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Shallow rimmed hollows](#eastern-landscape). Individual closure has no guarantee. |
| PL-08 | River corridor through open country | Related | — | — | — | — | — | — | — | — | — | [Dry Fork](#eastern-landscape) supplies a valley and terraces. Backwater links remain open. |

### Ice and cold ground

[Design proposals](Geographical_Formations.md#ice-and-cold-ground)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| IC-01 | U-shaped glacial trough, glacial valley | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Ice Gate](../../src/territories.cpp) cuts a wide floor with rounded shoulders through rugged relief. |
| IC-02 | Cirque, arête, horn | Verified | Family | Yes | 5 | — | Beds | Lab | Lab | — | — | [Winding arête](../../tests/geography.cpp) from intersecting planes. No cirque or ice simulation. |
| IC-03 | Hanging valley | Planned | — | — | — | — | — | — | — | — | — | — |
| IC-04 | Rounded rock, roche moutonnée and striations | Planned | — | — | — | — | — | — | — | — | — | — |
| IC-05 | Terminal, lateral and recessional moraines | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Gravel ridges](../../src/territories.cpp) follow both former margins and form a broken terminal arc. No ice simulation. |
| IC-06 | Drumlin field | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Kettle Vale](../../benchmarks/results/Regional_CPU.md) has twelve aligned hill contributions with tapering tails. |
| IC-07 | Esker and outwash plain | Trial | Site | Yes | — | East | Sheet | World | World | — | — | [Gravel crest](../../benchmarks/results/Regional_CPU.md) gives way to a flatter gravel and sand apron. |
| IC-08 | Kettle depression, kettle field | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | Two [isolated floors](../../tests/landscape.cpp) below 114 m in the outwash probe. Formation history is prescribed. |
| IC-09 | Glacial erratic and boulder deposit | Planned | — | — | — | — | — | — | — | — | — | — |
| IC-10 | Rock glacier and alpine talus | Planned | — | — | — | — | — | — | — | — | — | — |
| IC-11 | Patterned ground, frozen-ground polygons | Planned | — | — | — | — | — | — | — | — | — | — |
| IC-12 | Pingo | Planned | — | — | — | — | — | — | — | — | — | — |
| IC-13 | Thermokarst depression | Planned | — | — | — | — | — | — | — | — | — | — |
| IC-14 | Snowfield, ice-covered basin, ice cap | Planned | — | — | — | — | — | — | — | — | — | — |
| IC-15 | Valley glacier, ice cliff, crevasse | Planned | — | — | — | — | — | — | — | — | — | — |
| IC-16 | Glacier cave and ice-bearing rock cave | Planned | — | — | — | — | — | — | — | — | — | — |

### Volcanic terrain

[Design proposals](Geographical_Formations.md#volcanic-terrain)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| VO-01 | Shield volcano | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-02 | Stratovolcano, composite cone | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-03 | Cinder cone and volcanic crater | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-04 | Caldera, crater lake basin | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-05 | Maar, tuff ring | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-06 | Lava dome | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-07 | Lava plateau, flow field, solidified lobes | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-08 | Lava channel, lava tube, collapse pit | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-09 | Volcanic neck, plug, dyke or dike | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-10 | Broken lava, pressure ridge, tumulus | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-11 | Ash bed and buried relief | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-12 | Geothermal depression, mineral terraces | Planned | — | — | — | — | — | — | — | — | — | — |
| VO-13 | Volcanic island | Planned | — | — | — | — | — | — | — | — | — | — |

### Coasts

[Design proposals](Geographical_Formations.md#coasts)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| CO-01 | Coastline, rocky shore, coastal escarpment | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-02 | Sea cliff, wave-cut platform, coastal terrace | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-03 | Sea cave, sea arch, stack and stump | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-04 | Headland, cape, bay, cove or gulf | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-05 | Peninsula, isthmus, strait, channel | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-06 | Fjord, ria or drowned river valley | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-07 | Beach, berm and coastal dune | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-08 | Spit, sandbar, tombolo | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-09 | Barrier island and lagoon | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-10 | Estuary, tidal flat, mudflat | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-11 | Delta, distributary network | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-12 | Island, archipelago | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-13 | Continental shelf, slope, submarine canyon | Planned | — | — | — | — | — | — | — | — | — | — |
| CO-14 | Fringing reef, barrier reef, atoll | Planned | — | — | — | — | — | — | — | — | — | — |

### Wet lowlands

[Design proposals](Geographical_Formations.md#wet-lowlands)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| WL-01 | Freshwater marsh basin | Verified | Site | Yes | — | East | Sheet | World | World | Dry | — | [Projected bounds](../../tests/landscape.cpp) confirm a broad clay shelf between 88 and 88.25 m. No water or reeds. |
| WL-02 | Salt marsh, tidal creek and mudflat | Planned | — | — | — | — | — | — | — | — | — | — |
| WL-03 | Swamp, backswamp, low forested wetland | Planned | — | — | — | — | — | — | — | — | — | — |
| WL-04 | Floodplain wetland, oxbow and backwater | Planned | — | — | — | — | — | — | — | — | — | — |
| WL-05 | Peatland, bog, raised peat surface | Planned | — | — | — | — | — | — | — | — | — | — |
| WL-06 | Fen, patterned fen | Planned | — | — | — | — | — | — | — | — | — | — |
| WL-07 | Seasonal pool, vernal pool, shallow depression | Related | — | — | — | — | — | — | — | — | — | [High Tarns](#eastern-landscape) provides a small pool without seasonal recharge or a wetland substrate. |
| WL-08 | Natural hummock, wetland island, soft bank | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Disconnected rises](../../tests/landscape.cpp) above 89 m in Reed Hollow. Dry mineral shapes only. |
| WL-09 | Deltaic wetland plain and sediment lobes | Planned | — | — | — | — | — | — | — | — | — | — |

## Maintenance

Keep the design ID and name synchronized with the [catalogue](Geographical_Formations.md). Add evidence for the exact variant and test a counterexample before claiming verification. Run the [formation check](../../scripts/check_formations.ps1) after editing. The default validates IDs, names, evidence fields, regional references and counts. Use `-UpdateSummary` to refresh the table after reviewing changed rows, then run the [documentation checks](../../scripts/check_docs.ps1) to validate destinations. A successful audit establishes the structure of the register. Tests supply the physical evidence.
