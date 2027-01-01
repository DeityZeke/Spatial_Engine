# Formation coverage in Terrain and Geography

WQ7 · [Design catalogue](Geographical_Formations.md) · [Regional choices](Regional_Associations.md#regional-trials) · [Western territories](../../benchmarks/results/Territories_CPU.md) · [Eastern districts](../../benchmarks/results/Regional_CPU.md) · [Wild terrain](../../benchmarks/results/WQ7_Landforms.md) · [Capability inventory](../Capability_Inventory.md#terrain-and-geology)

Use this page to find **which variant exists, where to try it and what has been checked**. The design catalogue owns all names and proposals. Each ID below includes the whole proposal by reference. The status applies only to the variant described here. The [64 acceptance criteria](../Implementation_Status.md) and engine capability inventory retain their own evidence and maturity.

## Read the totals

Count each ID once per column. The same form may occur in several places, and one generator may supply several forms. For example, the five Geography families contribute multiple IDs because the fin can have a saddle and the mesa specimen includes towers and ledges. The corner inspector builds test assemblies and adds no landform IDs.

<!-- formation totals -->
| Family | IDs | Trial or verified | Family recipe | Headless | Geography | Terrain | Edits | Verified | Active water | Active air |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| MT | 14 | 14 | 14 | 14 | 2 | 11 | 11 | 1 | 0 | 0 |
| RK | 15 | 15 | 12 | 15 | 3 | 10 | 10 | 3 | 0 | 0 |
| FL | 15 | 15 | 13 | 15 | 0 | 15 | 14 | 7 | 4 | 1 |
| KA | 15 | 15 | 14 | 15 | 0 | 11 | 11 | 5 | 0 | 4 |
| DR | 13 | 13 | 12 | 13 | 1 | 12 | 12 | 2 | 0 | 0 |
| PL | 8 | 8 | 8 | 8 | 1 | 7 | 7 | 0 | 0 | 0 |
| IC | 16 | 16 | 15 | 16 | 1 | 7 | 8 | 2 | 0 | 0 |
| VO | 13 | 13 | 13 | 13 | 0 | 8 | 8 | 2 | 0 | 0 |
| CO | 14 | 14 | 14 | 14 | 0 | 14 | 14 | 5 | 0 | 0 |
| WL | 9 | 9 | 8 | 9 | 0 | 7 | 7 | 3 | 0 | 0 |
| Total | 132 | 132 | 123 | 132 | 8 | 102 | 102 | 30 | 4 | 5 |

**102 trials and 30 scoped verifications** have a shape to inspect. Local editing applies to 101 IDs in Terrain and 1 more in Geography alone. The register also lists 0 related controls missing a key property and 0 proposals.

**81 catalogue IDs** describe variants on the eastern sheet. Of those, 70 have evidence only here. Look for CO-01, CO-02, CO-03, CO-04, CO-05, CO-06, CO-07, CO-08, CO-09, CO-10, CO-11, CO-12, CO-13, CO-14, DR-01, DR-03, DR-04, DR-05, DR-06, DR-07, DR-08, DR-09, DR-10, DR-11, DR-12, FL-03, FL-07, FL-09, FL-10, FL-12, FL-14, FL-15, IC-03, IC-04, IC-06, IC-07, IC-08, KA-08, KA-10, MT-01, MT-02, MT-03, MT-04, MT-06, MT-07, MT-08, MT-10, PL-03, PL-04, PL-05, PL-07, PL-08, RK-03, RK-08, RK-10, VO-03, VO-04, VO-05, VO-06, VO-07, VO-08, VO-09, VO-10, WL-01, WL-02, WL-03, WL-04, WL-07, WL-08, WL-09.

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
- **Lab** gives the **Geography.cmd** number. **Terrain** gives the persistent survey owner. **Base** uses original GEO1, **West** its western extension, **Gorge** the shaped causeway, **Red** the joined district and **East** the eastern landscape. **Solid** records the corresponding material representation. **Cells** are GEO1 volumes, **Beds** are Strata solids, **Sheet** is the eastern surface over its substrate and **Mixed** indicates more than one representation across specimens. **Profile** is a [sampled column of separate deposits](../../benchmarks/results/Sections.md). It carries no world placement or edit claim.
- **Edit** and **Save** report a supported local operation and saved edit scope in Geography (**Lab**), Terrain (**World**) or **Both**. **Stock** denotes a saved water balance on a protected bed. Edit credit means that the tool applies to that kind of terrain. It gives no permission to edit every flank, cave roof or surface. See the tests for the individual occurrences exercised.
- **Boundary** records a dedicated environmental geometry probe. **Dry** tests geometry alone. **Water** or **Air** requires evidence for the corresponding consumer. **Active** records actual liquid inventory or air movement at a named occurrence. A measured geometric depression in Kettle Vale earns no hydraulic credit from High Tarns.

## Implementation evidence

### Western survey

WQ4 uses [procedural, excavatable columns](../../game/generation/territories.cpp) on the western side. The [territory controls](../../tests/territories.cpp) check the earlier moving reach, page order, edits, save recovery and a walkable floor through a new limestone gallery. [Measurements](../../benchmarks/results/Territories_CPU.md) compare three seeds. Open the Terrain map with **Backtick**. Press **1** for a glacial trough, **2** for tilted ridges, **3** and **4** for the alluvial plain and **5** through **9** for the carbonate outcrop, passage and skylight. The western plain has dry relief only. FL-08 earns hydraulic credit separately at Dry Fork in the east.

### Eastern landscape

The [wild recipe](../../examples/landforms.cpp) pairs six new districts with the earlier mountain shape. Start in Willow Reach and use **Apostrophe** to tour a meander, a hanging valley, limestone pavement, a volcanic field, sandstone slots and fans, a playa and an expanded sand sheet. [Tests and measurements](../../benchmarks/results/WQ7_Landforms.md) cover the accepted station surface on three seeds. All new districts use the existing cover and grading rules. Their channels, pools and volcanic vents describe relief alone. [Crown Massif water](../../benchmarks/results/Crown_Water.md) uses a separate bounded catchment.

On seeds 1, 4 and 6 the last four stops instead follow an [exposed former coast](../../benchmarks/results/WQ7_Landforms.md#exposed-coast). The 92 m contour is a comparison level for the shelf, inlet, three distributary mouths and sheltered flats. These forms carry no marine inventory. Active air marks in the western gallery refer to a [headless ventilation test](../../benchmarks/results/Gallery_Air.md) on the accepted survey geometry.

In fresh WQ3 worlds the [regional profiles](../../benchmarks/results/Regional_CPU.md) add drumlins and kettles around a winding esker, low hummocks over a shallow clay bowl and transverse dunes below sandstone bluffs. Ordinary grading applies throughout their interiors. Use **Page Up** and press **,** once for Amber Sands, again for Reed Hollow and a third time for Kettle Vale. Earlier saves keep their original terrain. Only a [bounded reach](../../tests/dry_fork.cpp) of the wash carries the new flowing water. That reach has its own controls and a protected grading margin.

[LandscapePlan](../../examples/landscape.hpp) drives [station generation](../../examples/landscape.cpp). The eight original placement kinds feed the surrounding profiles. Peaks and spurs reinforce a wandering mountain spine. Gullies cut across rock and soil. Mesas and fins rise out of dissected terrain. Knolls, hollows and tors interrupt rolling ground. The gravel wash, benches and broad slopes are continuous controls across tile edges. [Tile checks](../../tests/landscape.cpp) and [population measurements](../../benchmarks/results/Landscape_CPU.md) compare these results with direct generation. Count placements separately from accepted relief. An overlapping, flattened or blended input need not yield a unique hill.

The [Terrain tools](../../game/terrain/uplands.cpp) lower eligible interior stations by 250 mm per stroke. The saved history records the sequence of stations to replay. The outer edge and lake area stay protected. Only the prescribed divide operation can change the bed between the two main pools. The [survey replay test](../../tests/range_replay.cpp) combines a dry cut at the shared tile corner X 1216 m, Z 1536 m with the wet divide and compares loaded geometry and water with the saved state. These limits apply to fresh surveys with the eastern landscape. [Earlier survey saves](../../game/terrain/terrain.cpp) retain their original owners.

[Lake beds](../../examples/lake_beds.hpp) contribute two larger curved hollows and one smaller, isolated depression. [Lake ownership](../../examples/lakes.hpp), [checks](../../tests/lakes.cpp) and [measurements](../../benchmarks/results/Lakes_CPU.md) cover one group. The dry hollows elsewhere do not inherit these measurements. See [hydraulic topology](../Spatial_Engine_Design_v0.3.md#82-typed-topological-relationships) for the distinction between shape and connection.

### Earlier survey

- **Base** · [GEO1](../../game/generation/geology.cpp) generates the river corridor, scarp, rock units, two-level passages, independent fracture and enclosed room. [Generation and flood tests](../../tests/geology.cpp) and [cave movement](../../tests/terrain_view.cpp) cover specific controls. The [windy gully](../../benchmarks/results/Terrain_Air.md), [natural pools](../../benchmarks/results/Twin_Pools.md) and [cascade](../../benchmarks/results/Ridge.md) use separate survey locations.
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
| MT-07 | Mountain escarpment, steep face | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A stepped sandstone mountain front. Joint width and cap retreat vary along the strike. |
| MT-08 | Plateau, high plain | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · The gently tilted top of the table between incisions. No measured walking route. |
| MT-09 | Mesa, butte | Trial | Family | Yes | 4 | Red, East | Mixed | Both | Both | — | — | [Terraced mesas](#earlier-survey) and [stepped remnants](#eastern-landscape). Buried bed correlation remains open. |
| MT-10 | Inselberg, residual mountain | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · An isolated, resistant granite mass above a gravel pediment. Buried contacts remain open. |
| MT-11 | Dome mountain | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/uplift_beds.cpp) · Eroded elliptical arch of beds, exposed granite core. |
| MT-12 | Folded mountains, cuesta, hogback | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Folded Hills](../../game/generation/territories.cpp) uses dipping resistant faces and long backs, with a shared perturbation of the subsurface bands. |
| MT-13 | Fault-block mountains, horst and graben | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/uplift_beds.cpp) · Four linked marker displacements and a partly filled low block. |
| MT-14 | Elevated basin, intermontane basin | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/uplift_beds.cpp) · High sediment floor and low saddle between raised blocks. |

### Exposed rock

[Design proposals](Geographical_Formations.md#exposed-rock)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| RK-01 | Cliff, bluff, crag, rock face | Trial | Family | Yes | — | Red, East | Mixed | World | World | — | — | [Cliff shoulders](#earlier-survey) and stepped eastern rock faces. Local cuts in Red and grades in East. |
| RK-02 | Fault scarp | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/uplift_beds.cpp) · Shale offsets follow the surface scarps. |
| RK-03 | Jointed cliff, exposed fractures, fissures and crevices | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Two intersecting sets of open cuts in the sandstone table. Compare the earlier [mesa notches](../../benchmarks/results/Fit.md). No closed fractures. |
| RK-04 | Fins, slabs, projecting spines | Verified | Family | Yes | 1 | East | Mixed | Both | Both | — | — | [Analytic cap and volume](../../tests/ridge.cpp) for the straight fin. East has elongated ribs. |
| RK-05 | Columnar jointing, polygonal columns | Trial | Site | Yes | — | Gorge | Beds | World | World | — | — | [Angular pillars](#earlier-survey) with joined bases. Internal joint opening remains untested. |
| RK-06 | Pinnacle, needle, spire, stone pillar, rock tower | Verified | Family | Yes | 4 | Red | Beds | Both | Both | — | — | [Two-plane tower intersection](../../tests/geography.cpp) at the skirt. [Red outcrop](../../benchmarks/results/Tower.md) reuses the profile. |
| RK-07 | Ledges, natural stair-like strata | Trial | Family | Yes | 4 | Gorge, Red, East | Mixed | Both | Both | — | — | [Setback ledges](#earlier-survey) on the apron and mesa. The East steps model relief alone. |
| RK-08 | Tor, rounded granite dome, weathered rock mass | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Rounded tor](#eastern-landscape) with granite exposed at stronger rises. No joint geometry. |
| RK-09 | Balanced rock, pedestal rock, mushroom rock | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/hollow_beds.cpp) · Narrow continuous support under a broad cap. |
| RK-10 | Hoodoo | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A line of residuals with variable caps, split stems and stepped aprons. Caps stay attached. |
| RK-11 | Natural arch or window | Verified | Site | Yes | — | Gorge, Red | Beds | World | World | — | — | [Separate routes above and below the arch](../../tests/terrain_view.cpp). |
| RK-12 | Stream-cut natural bridge | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/hollow_beds.cpp) · Shortened channel under a resistant neck. |
| RK-13 | Overhang, rock shelter, alcove | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/hollow_beds.cpp) · Blind eastern alcove next to an open bridge. |
| RK-14 | Detached boulder, buried block, boulder field | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/hollow_beds.cpp) · Irregular buried blocks replace host soil. |
| RK-15 | Talus slope, scree field | Trial | Site | Yes | — | Red | Beds | World | World | — | — | [Sloping talus relief](#earlier-survey). Solid apron without individual loose blocks. |

### Drainage

[Design proposals](Geographical_Formations.md#drainage)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| FL-01 | Broad valley, narrow valley, V-shaped valley | Trial | Family | Yes | — | Base, East | Mixed | World | World | — | — | [Declining valley axis](../../game/generation/geology.cpp) and [Dry Fork](#eastern-landscape). GEO1 metre cuts and local East grades. |
| FL-02 | Canyon, gorge, barranca | Trial | Site | Yes | — | Gorge, Red | Beds | World | World | — | — | [Dry gorge](#earlier-survey) and winding lower canyon. No automatic current. |
| FL-03 | Slot canyon | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · The central slot has gravel below paired shoulders over 26 m higher, 12 m to either side, on 33 consecutive sections. No undercut. |
| FL-04 | Ravine, gully, tributary notch | Verified | Family | Yes | — | Base, East | Mixed | World | World | Air | Air | [GEO1 gully](../../tests/terrain_air.cpp) only for airflow and roof edits. East adds dry gullies. |
| FL-05 | Intermittent channel, dry wash, wadi, dry riverbed | Verified | Family | Yes | — | Red, East | Mixed | World | World | Water | Water | [Gravel bed](../../tests/landscape.cpp) falls over 311 rows. One [128 m segment](../../tests/dry_fork.cpp) carries finite liquid. Red has a [dry hollow](../../benchmarks/results/Seam.md). |
| FL-06 | River valley, meander belt and stream channel | Trial | Family | Yes | — | Base, West | Cells | World | World | — | — | [Curved incised corridor](../../tests/geology.cpp), tested for a downstream drop only. [Great Bend](../../game/generation/territories.cpp) adds a dry incision on a low plain. |
| FL-07 | Alluvial fan, merged fans or bajada | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Three sediment wedges below the slots. Widening lobes have diverging grooves and finer toes. Deposit thickness is fixed. |
| FL-08 | Floodplain and natural levees | Verified | Family | Yes | — | East, West | Mixed | World | World | Water | Water | [Dry Fork](../../tests/delta.cpp) checks the crossing over a raised bank and receipt on a floodplain. [Great Bend](../../game/generation/territories.cpp) has separate dry levees. |
| FL-09 | River terrace, gravel terrace | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Dry Fork benches](#eastern-landscape). Gravel cover, no graded fill history. |
| FL-10 | Point bar, gravel bar, braided reach | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A lens of gravel rises inside the meandering dry bed. Hydraulic reconnection remains open. |
| FL-11 | Oxbow depression, abandoned channel, chute cutoff | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Old Channel](../../game/generation/territories.cpp) forms a curved clay depression beside the younger incision. [Four transects](../../tests/territories.cpp) check an open neck and a drop greater than two metres. Hydraulic isolation remains untested. |
| FL-12 | Waterfall escarpment and plunge pool | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · A drop from a hanging sill to a scoured depression closed at 121 m. The [earlier cascade](../../benchmarks/results/Ridge.md) retains its separate flows. |
| FL-13 | Watershed divide, drainage saddle, linked basins | Verified | Family | Yes | — | Base, East | Mixed | World | World | Water | Water | [GEO1 divide](../../tests/twin_pools.cpp) and [High Tarns](../../tests/lakes.cpp). [Reed Hollow](../../tests/watershed.cpp) discovers multiple depressions and passes on one bounded sheet. [Crown Massif](../../tests/crown_water.cpp) includes a natural spill and an editable pass across independent sheets. |
| FL-14 | Closed basin | Verified | Site | Yes | — | East | Sheet | — | Stock | Water | Water | [Third pond](../../tests/lakes.cpp), isolated within the supported stages. No subterranean drains in this owner. |
| FL-15 | Crevasse splay | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A sand lobe spreads through a break in the natural levee. No sediment transfer or buried floodplain inventory. |

### Underground and karst

[Design proposals](Geographical_Formations.md#underground-and-karst)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| KA-01 | Cave mouth, collapsed entrance | Verified | Family | Yes | — | Base, Gorge, Red, West | Mixed | World | World | Air | Air | [Cave entry under the scarp](../../tests/terrain_view.cpp) and [two new entrances](../../tests/territories.cpp). Two headless [gallery ports](../../benchmarks/results/Gallery_Air.md) exchange air. |
| KA-02 | Fracture cave, narrow passage | Trial | Family | Yes | — | Base | Cells | World | World | — | — | [Subsurface fracture](../../game/generation/geology.cpp) beneath the upper network. |
| KA-03 | Dissolution cave, cave network | Verified | Family | Yes | — | Base, West | Cells | World | World | Air | Air | [Two connected levels](../../tests/geology.cpp) and [gallery path](../../tests/territories.cpp). No dissolution process. The [ventilation trial](../../tests/gallery_air.cpp) follows one connected western component. |
| KA-04 | Chamber, underground hall, side room | Verified | Family | Yes | — | Base, Gorge, West | Mixed | World | World | Air | Air | [Connected and sealed chambers](../../tests/geology.cpp) distinguished with an independent flood. [Skylight Hall](../../tests/territories.cpp) has a roof, a traversable floor and a blind side passage. [Tracer transport](../../tests/gallery_air.cpp) isolates and reopens the blind branch in a headless control. |
| KA-05 | Underground canyon, channel and basin | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/hollow_beds.cpp) · Incised lower channel with upper benches and a sampled spill level. |
| KA-06 | Shaft, vertical chimney, skylight | Verified | Family | Yes | — | Base, Gorge, Red, West | Mixed | World | World | Air | Air | [GEO1 shaft reachability](../../tests/geology.cpp), [shaped skylights](#earlier-survey) and [open and roofed portions of a new chamber](../../tests/territories.cpp). [Shaft flow](../../tests/gallery_air.cpp) reverses with the wind and vanishes when sealed in the headless trial. |
| KA-07 | Sinkhole, doline, natural well | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Doline field](../../game/generation/territories.cpp) uses irregular clay-floored basins on limestone. A dip alone supplies no evidence of a connection. |
| KA-08 | Coalescing depressions, large enclosed karst plain | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · Overlapping elongated hollows with a closed clay-floored depression in the carbonate belt at 127 m. No underground drains. |
| KA-09 | Tower karst, cones, karst pinnacles and stone forest | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Cone Karst](../../benchmarks/results/Watershed.md) varies spacing, fluting, height and flank breadth. Stone forests remain open. |
| KA-10 | Limestone pavement, clints and grikes | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Limestone blocks between intersecting joint cuts. Some gravel-filled grikes. No through caverns. |
| KA-11 | Cave columns, stalactites, stalagmites | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Opposing limestone tips](../../game/generation/territories.cpp) intrude into the generated void, with one joined pair. Growth and mineral transport remain open. |
| KA-12 | Flowstone, draped mineral sheets and curtains | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/hollow_beds.cpp) · Separately tunable calcite drape. |
| KA-13 | Underground terraces and rimstone dams | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/hollow_beds.cpp) · Three sampled lips and basin capacities. |
| KA-14 | Subterranean arch, rock septum | Trial | Site | Yes | — | Red | Beds | World | World | Dry | — | [Web between galleries](../../tests/passage.cpp). Adjustable cut and separate lower route. |
| KA-15 | Losing stream and spring openings | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/hollow_beds.cpp) · Surface mouths connected by a dry subsurface passage. |

### Dry landscapes

[Design proposals](Geographical_Formations.md#dry-landscapes)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| DR-01 | Sand sheet, sand sea or erg | Trial | Site | Yes | — | East | Sheet | World | World | — | — | [Amber Sands](../../benchmarks/results/Regional_CPU.md) has finite sand cover over granite. Thickness is fixed. |
| DR-02 | Crescent or barchan dune | Trial | Family | Yes | 2 | Red | Beds | Both | Both | — | — | [Curved asymmetric dunes](#geography-laboratory), repeated with different spans. No migration. |
| DR-03 | Transverse dune ridges | Verified | Family | Yes | — | East | Sheet | World | World | — | — | Six [crests on a fixed line](../../tests/landscape.cpp) have steeper east faces. No sand transport. |
| DR-04 | Longitudinal or linear dunes | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A set of low, approximately parallel sand ridges aligned with transport across the sheet. |
| DR-05 | Parabolic dune and blowout | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A deflation hollow near the sand margin. Two arms trail the advancing nose. |
| DR-06 | Star and reversing dunes | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Unequal radial arms meet at a common star crest. No reversing transport. |
| DR-07 | Interdune hollow, oasis-supporting depression | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A silty pocket between two long crests. No spring or groundwater. |
| DR-08 | Yardang, wind-shaped rock ridge | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Asymmetric fins](#eastern-landscape) with short nose and tapering tail. No wind erosion. |
| DR-09 | Desert pavement, gravel plain, rocky desert | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A low gravel plain around the dry lake bed and open windows between sand ridges. |
| DR-10 | Pediment and mountain front | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A low-gradient apron below the table front, interrupted by fans. Buried contacts remain open. |
| DR-11 | Playa, dry lake bed, salt flat | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · The fine flat at the centre of a closed dry basin. The 74 m contour encloses at least 700 stations in one component. No salt deposit. |
| DR-12 | Badlands | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Ochre Bluffs](#eastern-landscape), incised relief and isolated remnants. Continuous marker beds remain open. |
| DR-13 | Coppice dune or nebkha | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/soft_beds.cpp) · Asymmetric sand wedge around a prescribed stem. |

### Plains

[Design proposals](Geographical_Formations.md#plains)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| PL-01 | Broad flat plain | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Great Bend](../../game/generation/territories.cpp) has a gently graded sediment sheet beyond the channel banks. |
| PL-02 | Rolling plain, undulating grassland | Trial | Family | Yes | 3 | East | Mixed | Both | Both | — | — | [Meadow](#geography-laboratory) and [Rolling Downs](#eastern-landscape) with gentle height variation. |
| PL-03 | Low hill, residual hill, isolated ridge | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Low knolls](#eastern-landscape) without a folded lens. |
| PL-04 | Bedrock window, isolated rocky outcrop | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Local granite windows](#eastern-landscape) on tors. Simplified cover depth. |
| PL-05 | Low escarpment, terrace edge | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A low riser follows the outer edge of the channel plain and tapers into rolling ground. |
| PL-06 | Loess-like mantle and eroded slopes | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/soft_beds.cpp) · Variable silt mantle incised to the older shale. |
| PL-07 | Seasonal hollow, shallow dry basin, prairie pothole | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Shallow rimmed hollows](#eastern-landscape). Individual closure has no guarantee. |
| PL-08 | River corridor through open country | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · An inset dry meander winds through a broad meadow. Raised banks separate lower, fine-filled hollows. No active flow. |

### Ice and cold ground

[Design proposals](Geographical_Formations.md#ice-and-cold-ground)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| IC-01 | U-shaped glacial trough, glacial valley | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Ice Gate](../../game/generation/territories.cpp) cuts a wide floor with rounded shoulders through rugged relief. |
| IC-02 | Cirque, arête, horn | Verified | Family | Yes | 5 | — | Beds | Lab | Lab | — | — | [Winding arête](../../tests/geography.cpp) from intersecting planes. No cirque or ice simulation. |
| IC-03 | Hanging valley | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A shallower eastern tributary meets the glacial trough above a steep step. |
| IC-04 | Rounded rock, roche moutonnée and striations | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · One rounded outcrop with a smooth upstream flank, shorter lee and shallow grooves parallel to the valley. |
| IC-05 | Terminal, lateral and recessional moraines | Trial | Family | Yes | — | West | Cells | World | World | — | — | [Gravel ridges](../../game/generation/territories.cpp) follow both former margins and form a broken terminal arc. No ice simulation. |
| IC-06 | Drumlin field | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Kettle Vale](../../benchmarks/results/Regional_CPU.md) has twelve aligned hill contributions with tapering tails. |
| IC-07 | Esker and outwash plain | Trial | Site | Yes | — | East | Sheet | World | World | — | — | [Gravel crest](../../benchmarks/results/Regional_CPU.md) gives way to a flatter gravel and sand apron. |
| IC-08 | Kettle depression, kettle field | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | Two [isolated floors](../../tests/landscape.cpp) below 114 m in the outwash probe. Formation history is prescribed. |
| IC-09 | Glacial erratic and boulder deposit | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/frozen_beds.cpp) · Granite erratics in contrasting sediment. |
| IC-10 | Rock glacier and alpine talus | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/frozen_beds.cpp) · Ribbed talus tongue extends past an ice lens. |
| IC-11 | Patterned ground, frozen-ground polygons | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/frozen_beds.cpp) · Polygon troughs with local ice wedges. |
| IC-12 | Pingo | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/frozen_beds.cpp) · Variable cap over a buried ice core. |
| IC-13 | Thermokarst depression | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/frozen_beds.cpp) · Scalloped hollow with subsided sediment. |
| IC-14 | Snowfield, ice-covered basin, ice cap | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/frozen_beds.cpp) · Separate snow, ice and underlying bed. |
| IC-15 | Valley glacier, ice cliff, crevasse | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/frozen_beds.cpp) · Valley tongue with a steep front and blind crevasses. |
| IC-16 | Glacier cave and ice-bearing rock cave | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/frozen_beds.cpp) · Basal passage between rock and ice. |

### Volcanic terrain

[Design proposals](Geographical_Formations.md#volcanic-terrain)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| VO-01 | Shield volcano | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/uplift_beds.cpp) · Overlapping lava sheets on two broad shields. |
| VO-02 | Stratovolcano, composite cone | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/uplift_beds.cpp) · Incised composite cone with distinct lava and ash layers. |
| VO-03 | Cinder cone and volcanic crater | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · An eccentric crater inside a granular flank cone. Closed at 215 m on three seeds. |
| VO-04 | Caldera, crater lake basin | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · A lowered block within a dissected rim. The largest dry depression below 199 m encloses at least 500 stations. No lake water. |
| VO-05 | Maar, tuff ring | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A low ejecta ring around a hollow cut into the volcanic flank. Gravel and clay proxies. |
| VO-06 | Lava dome | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A blocky dome and talus skirt inside the collapsed rim. No extrusive material model. |
| VO-07 | Lava plateau, flow field, solidified lobes | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Two offset solid lobes extend down the breached flank. Granite proxies, no buried flow boundaries. |
| VO-08 | Lava channel, lava tube, collapse pit | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A lowered channel between raised flow banks. No tube, roof or fluid. |
| VO-09 | Volcanic neck, plug, dyke or dike | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A narrow granite plug and dyke ridge exposed on one flank. No subsurface intrusion contact. |
| VO-10 | Broken lava, pressure ridge, tumulus | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Curved pressure ridges on the exposed lobes. No loose blocks. |
| VO-11 | Ash bed and buried relief | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/uplift_beds.cpp) · Ash mantle exposes the older flank at a ravine. |
| VO-12 | Geothermal depression, mineral terraces | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/uplift_beds.cpp) · Five separate calcite sills on a vent apron. |
| VO-13 | Volcanic island | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/uplift_beds.cpp) · Two vents separated by raising the reference sea level. |

### Coasts

[Design proposals](Geographical_Formations.md#coasts)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| CO-01 | Coastline, rocky shore, coastal escarpment | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · At the 92 m reference contour, the exposed shelf connects to X 1999 through both accepted triangles and legacy metre columns. No sea water. |
| CO-02 | Sea cliff, wave-cut platform, coastal terrace | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A lower bench and upper terrace at the base of a stepped bluff. No undercut. |
| CO-03 | Sea cave, sea arch, stack and stump | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Detached high stack and low stump profiles on the offshore ridge. No cave or arch. |
| CO-04 | Headland, cape, bay, cove or gulf | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Projecting sandstone points alternate with a sheltered inlet along the inherited cliff line. |
| CO-05 | Peninsula, isthmus, strait, channel | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A low rock neck joins a projecting sandstone point to the headland. No strait qualification. |
| CO-06 | Fjord, ria or drowned river valley | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A widening ria-shaped incision with a shorter side branch, exposed at the present dry stage. |
| CO-07 | Beach, berm and coastal dune | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A gently sloping sand wedge and a low berm along the sheltered margin. |
| CO-08 | Spit, sandbar, tombolo | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A narrowing sand ridge curves around the former bay. A lower gap separates it from the barrier. |
| CO-09 | Barrier island and lagoon | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · A detached sandy rise above 92 m in the barrier window. The lagoon point behind it reaches the exterior below that contour. |
| CO-10 | Estuary, tidal flat, mudflat | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Fine flat with branching low channels behind the sandy barrier. No tides. |
| CO-11 | Delta, distributary network | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · At X 1500 m the three distributary openings connect to the outer shelf below 92 m. No active discharge. |
| CO-12 | Island, archipelago | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · An isolated high component of at least 50 stations in the offshore stack belt at the reference contour. |
| CO-13 | Continental shelf, slope, submarine canyon | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A broad, gently sloping shelf steepens seaward. An incised ravine crosses the break. |
| CO-14 | Fringing reef, barrier reef, atoll | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · Limestone rim with a low pass. One rim point rises above 92 m and the interior connects to the outer shelf below that elevation. No biological growth model. |

### Wet lowlands

[Design proposals](Geographical_Formations.md#wet-lowlands)

| ID | Catalogue form | State | Recipe | Headless | Lab | Terrain | Solid | Edit | Save | Boundary | Active | Scope and evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| WL-01 | Freshwater marsh basin | Verified | Site | Yes | — | East | Sheet | World | World | Dry | — | [Projected bounds](../../tests/landscape.cpp) confirm a broad clay shelf between 88 and 88.25 m. No water or reeds. |
| WL-02 | Salt marsh, tidal creek and mudflat | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A low mudflat and branching channels behind the sediment ridge. No assigned salinity. |
| WL-03 | Swamp, backswamp, low forested wetland | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A fine-floored depression behind the raised bank, interrupted by higher land and a splay. No stored water. |
| WL-04 | Floodplain wetland, oxbow and backwater | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · A fine-floored abandoned bend with unequal end plugs. No stage or flow evidence. |
| WL-05 | Peatland, bog, raised peat surface | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/soft_beds.cpp) · Peat convex above a concave mineral floor. |
| WL-06 | Fen, patterned fen | Trial | Family | Yes | — | — | Profile | — | — | — | — | [Section](../../tests/soft_beds.cpp) · Transverse organic ridges with a mineral seep descriptor. |
| WL-07 | Seasonal pool, vernal pool, shallow depression | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Triangle checks](../../tests/landforms.cpp) · Shallow meadow depressions with clay floors. An enclosed component at 87.5 m on three seeds. Seasonal recharge remains open. |
| WL-08 | Natural hummock, wetland island, soft bank | Verified | Family | Yes | — | East | Sheet | World | World | Dry | — | [Disconnected rises](../../tests/landscape.cpp) above 89 m in Reed Hollow. Dry mineral shapes only. |
| WL-09 | Deltaic wetland plain and sediment lobes | Trial | Family | Yes | — | East | Sheet | World | World | — | — | [Wild recipe](../../benchmarks/results/WQ7_Landforms.md) · Infilled ground and banks between the three mouths. Sand and clay patches represent exposed surfaces only. |

## Maintenance

Keep the design ID and name synchronized with the [catalogue](Geographical_Formations.md). Add evidence for the exact variant and test a counterexample before claiming verification. Run the [formation check](../../scripts/check_formations.ps1) after editing. The default validates IDs, names, evidence fields, regional references and counts. Use `-UpdateSummary` to refresh the table after reviewing changed rows, then run the [documentation checks](../../scripts/check_docs.ps1) to validate destinations. A successful audit establishes the structure of the register. Tests supply the physical evidence.
