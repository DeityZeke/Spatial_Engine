# Geographical formations

[WQ6 Crown Massif](../../benchmarks/results/Regions.md) exercises MT-02 with variations of the same broad uplift and drainage profile. Catalogue entries describe targets. The coverage register records actual playable scope.

29 December 2026 · [Coverage by ID](Formation_Coverage.md) · [Regional associations](Regional_Associations.md) · [Research index](README.md) · [Implementation evidence](../Capability_Inventory.md#terrain-and-geology) · [Spatial contracts](../Spatial_Information_and_Representation.md)

**Looking for something to try?** [Formation coverage](Formation_Coverage.md#coverage-by-design-id) lists every proposal below, the shape implemented so far, its evidence and where to find it. On the [eastern landscape](../../benchmarks/results/Landscape.md), follow the dry wash across tile boundaries or lower the divide between the High Tarns to see how a small cut can connect two pools.

**Start with a relationship.** A valley floor runs under an arch. In section the visitor should find ground, an open passage, a roof and open sky, in that order. Follow the same line through two stacked passages and there must be two distinct traversable spaces. Both examples can have the same summit elevation. A surface elevation alone cannot distinguish them.

The [GEO2f lab](../../benchmarks/results/Joint.md) uses two complementary operations. At the foot of an MT-09 tower the higher of two surfaces preserves the broad skirt and rising wall. On an IC-02 arête the lower of two faces preserves a winding crest across a regional join. These are editable examples of shape, without a simulation of uplift or glaciation. A stepped shoulder inside a single face is still sampled.

[GEO2j](../../benchmarks/results/Wedge.md) carves above the shared 45° plane. A rectangular tool can take the lower half later. The accepted [native slope](../../engine/geometry/cell_shapes.hpp) and [profile 12](../../examples/shape_profiles.hpp) define the same boundary used in the cut. The [oak](../../examples/sculpt_oak.hpp) also uses local planes for shaped detail. Share the plane convention, support tests and material accounting expectations across providers. The oak's fitted surfaces, terrain beds and laboratory undo still have different owners. A future test can cut a beam and this outcrop with identical local tool coordinates and compare what each owner removes.

[GEO2i](../../benchmarks/results/Union.md) tests enlarging and offsetting the same excavation. The [three histories](../../benchmarks/results/Union_CPU.md) show how different one present-day shape can be from its operation count. Keep this rectangular control when comparing new tools.

[GEO2h](../../benchmarks/results/Chisel.md) uses overlapping corner profiles on the existing station grid in Red Basin. Preserve the rim and integrate each occupied bed of the selected cell. A [disposable local clip](../../benchmarks/results/Chisel_CPU.md) costs less than retaining 27 cells for a single pick. Compare repeated strokes and overlapping removals before generalizing beyond this outcrop.

[GEO2g](../../benchmarks/results/Tower.md) brings the tower intersection to one Red Basin outcrop and the corner family into Geography. Use a single opposite-high pair to test the diagonal, repeat it to expose seams and compare the resulting valley with an assembly of stacked rises. [Clipping experiments](../../benchmarks/results/Stack_Fit.md) cover the steep footprints missed by the earlier one-cell fit. Preserve the distinction between deriving cells from a surface and sampling a different curve.

The art direction allows planar faces, facets and sharp rock edges. Eliminate repeating teeth caused by the sampling grid. Keep sharp boundaries when smoothing the light across a flank. The [corner study](../../benchmarks/results/Profiles.md) relates concave and convex profiles to their linear corner arrangements. Neighbours must agree along the full edge. Curvature belongs to the composed surface. Corner fitting, material transitions and shading choices remain experiments.

## How to use this catalogue

Look up a form by its stable ID. Pick a parent landscape from [regional associations](Regional_Associations.md), choose compatible materials and vary the controls in the row. Check the resulting shape from the side, in section and after a cut. Compare material volumes, openings and spill levels before looking at shading.

The [USDA field book on soil and landscape description](https://www.nrcs.usda.gov/sites/default/files/2025-01/Field-Book-for-Describing-and-Sampling-Soils-v4.pdf#page=205) separates descriptive topography from groups associated with particular processes. The [USGS feature classes](https://www.usgs.gov/us-board-on-geographic-names/gnis-domestic-names-feature-classes) also illustrate how many local names can describe related forms. Here one ID names an authoring problem. Grouped terms can denote related variants, including different origins, rather than exact synonyms. Retain IDs when renaming a form. Give a new problem its own ID.

Each table begins with external observations and their sources. **Rows are original design proposals.** The suggested material, scale, placement, construction and edit probe are choices for a trial world. Scale describes the span worth testing, from **detail** (under 1 m), through **site** (1–100 m) and **reach** (100 m–10 km) to **region** (over 10 km). A single regional form may need detailed openings. These scales set neither geographical thresholds nor sampling pitches.

All rows have a conceptual geometry description. Sources consulted on 29 December 2026 document examples in each family. Individual variants may still need research. A catalogue ID confers no implementation status. For a concrete baseline see the [playable dry gorge](../../benchmarks/results/Gorge.md), its [authored layout](../../examples/strata_site.hpp) and the [separate checks of volume and openings](../../benchmarks/results/Strata_Queries.md). These exercise aspects of RK-05, RK-11 and KA-06. The [capability inventory](../Capability_Inventory.md), [acceptance register](../Implementation_Status.md) and [comparisons](Comparative_Research_Register.md) own the evidence for actual recipes, playability, persistence and verification. This document adds no climate, water, atmosphere, erosion, growth or structural simulation.

| Find a feature | Choose this family |
|---|---|
| Divide, saddle, plateau or outlier | [MT · Uplands](#uplands) |
| Fault, jointed cliff, arch or talus | [RK · Exposed rock](#exposed-rock) |
| Valley, terrace, fan, spill or meander | [FL · Drainage](#drainage) |
| Underground path, deposit or sink | [KA · Underground and karst](#underground-and-karst) |
| Dune, desert pavement or playa | [DR · Dry landscapes](#dry-landscapes) |
| Broad low relief, subtle deposits or seasonal hollows | [PL · Plains](#plains) |
| Alpine carving, frozen ground or ice | [IC · Ice and cold ground](#ice-and-cold-ground) |
| Volcanic edifice, cooled flow or spring deposit | [VO · Volcanic terrain](#volcanic-terrain) |
| Shore, island, shelf or estuary | [CO · Coasts](#coasts) |
| Marsh basin, peatland or wetland microrelief | [WL · Wet lowlands](#wet-lowlands) |

## Uplands

Rock deformation can fold or displace layers. A fault can juxtapose previously separated units. Erosion can cut an elevated platform into smaller remnants. See [NPS mountain building](https://www.nps.gov/subjects/geology/tectonic-landforms.htm), [Great Basin faults](https://www.nps.gov/grba/learn/nature/faults.htm), [plateaus and mesas](https://www.nps.gov/subjects/nnlandmarks/plateaus-and-mesas.htm) and [arid landforms](https://www.nps.gov/subjects/geology/arid-landforms.htm). A rounded granite exposure in [Yosemite](https://www.nps.gov/yose/learn/nature/geology-exhibits.htm) offers a useful contrast to an uplifted dome of layered rock.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| MT-01 | Mountain range · region | Link offset high spines along a structural trend. Set belt width, gaps and cross-valleys. | Rock units cross the skyline and continue beneath several peaks. |
| MT-02 | Massif · reach–region | Raise a coherent rock core bounded by valleys. Vary its breadth and the number of subsidiary summits. | Several high points can share one connected body. |
| MT-03 | Peak, summit, rocky apex · site–reach | Intersect inclined faces or round a crest locally. Reserve a true higher point amid nearby shoulders. | A summit may be broad. Test walking room as well as maximum elevation. |
| MT-04 | Ridgeline, mountain spur · reach | Branch ridges down a mountain flank. Taper height and thickness towards their toes. | Gullies on opposite sides remain distinct. |
| MT-05 | Saddle, pass, col · site–reach | Lower a ridge between two highs while retaining downhill gradients on both flanks. | Compare the lowest crossing with the route a player can actually walk. |
| MT-06 | Foothills, piedmont · reach | Decay relief away from a mountain front. Cross resistant outcrops with FL-07 fans. | A trench reaches buried bedrock at varying depths. |
| MT-07 | Mountain escarpment, steep face · reach | Truncate a tilted or horizontal stack. Vary edge retreat by bed resistance. | Follow a layer from the upland through the face to a bench. |
| MT-08 | Plateau, high plain · region | Place broad, gently graded upper surfaces above lower terrain. Add internal drainage before edge cliffs. | Preserve extensive walkable high ground between incisions. |
| MT-09 | Mesa, butte · reach | Isolate flat-topped remnants of a common plateau. Narrow the resistant upper bed from mesa to smaller butte. | Match cap heights and buried layer order across the intervening valley. |
| MT-10 | Inselberg, residual mountain · reach | Retain a resistant local mass above a stripped lowland or DR-10 pediment. Vary exposed flanks and foot debris. | Intersect the same resistant unit beneath the plain. |
| MT-11 | Dome mountain · reach | Arch beds around a centre and truncate their upper surface. Control uplift and ellipticity. | Radial sections expose nested layers. A bare granite dome can instead use RK-08. |
| MT-12 | Folded mountains, cuesta, hogback · reach–region | Bend resistant and weaker beds together. Strip the surface across them. Vary bed dip to change ridge asymmetry. | A dipping layer continues under a valley even when its outcrop vanishes. |
| MT-13 | Fault-block mountains, horst and graben · region | Displace linked blocks along faults. Tilt exposed shoulders and fill some low blocks with sediment. | A marker bed offsets at each break. RK-02 expresses a local scarp. |
| MT-14 | Elevated basin, intermontane basin · reach | Enclose a high floor among ridges, add a shallow deposit and specify a real outlet or closed rim. | Compare the lowest rim point with the enclosing divides. |

Glacial arêtes and horns use IC-02. Hanging valleys use IC-03. Small rock spines, ledges and loose slopes use the RK family.

## Exposed rock

A broken sandstone fin can retain a window. A stream can cut through a narrow neck between bends. These can yield similar silhouettes with different channel relationships. See [Arches geology](https://www.nps.gov/arch/learn/nature/geologicformations.htm), [Natural Bridges geology](https://www.nps.gov/nabr/learn/nature/geologicformations.htm) and [Bryce Canyon hoodoos](https://www.nps.gov/places/000/life-of-hoodoos-wayside.htm). Cooling creates fracture patterns in some volcanic deposits. [Columnar jointing](https://www.nps.gov/subjects/volcanoes/columnar-jointing.htm) and [Dartmoor granite tors](https://www.dartmoor.gov.uk/__data/assets/pdf_file/0024/164139/lab-geology.pdf#page=3) suggest different ways of arranging neighbouring blocks.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| RK-01 | Cliff, bluff, crag, rock face · site–reach | Cut a steep flank into a ridge, valley or coast. Vary convex shoulders, abrupt breaks and bed thickness. | Test both crest and foot. A steep wall need not have a cavity. |
| RK-02 | Fault scarp · site–reach | Offset the exposed profile and underlying marker units together along a fault. | A displaced marker distinguishes this case from an eroded bench. |
| RK-03 | Jointed cliff, exposed fractures, fissures and crevices · detail–site | Intersect one or more fracture sets with bedrock. Vary strike, spacing, aperture and fill. | A hairline contact can be sealed. Check whether a widened crack reaches another face. |
| RK-04 | Fins, slabs, projecting spines · site | Leave inclined ribs between connected cracks. Stagger heights and bevel the ends. | A narrow slot can terminate within uncut rock. |
| RK-05 | Columnar jointing, polygonal columns · site | Partition a cooled body into irregular prisms oriented with the local cooling direction. Offset broken column tips. | A joint between neighbouring pillars can be closed, partly filled or open. |
| RK-06 | Pinnacle, needle, spire, stone pillar, rock tower · site–reach | Extend a resistant rib above surrounding material. Vary taper, basal flare, cross-section and attachment. | Inspect the individual neck and the shared base of a group. |
| RK-07 | Ledges, natural stair-like strata · site | Set hard beds back by less than softer beds. Control step height, dip and lip projection. | Stepping and head clearance can differ on the same ledge. |
| RK-08 | Tor, rounded granite dome, weathered rock mass · site–reach | Round selected joint-bounded corners and preserve other sharp faces. Partly expose a connected core. | A rounded surface can conceal a sharp internal contact. |
| RK-09 | Balanced rock, pedestal rock, mushroom rock · site | Narrow a support beneath a broad head. Choose between continuous rock and a detached cap in contact. | Test contact area and material ownership before any future stability rule. |
| RK-10 | Hoodoo · site | Isolate an irregular column from a bedded fin. Vary cap resistance, neck thickness and ledges. | Trace local beds back to the parent cliff. A hoodoo need not have a detached cap. |
| RK-11 | Natural arch or window · site | Open a real void through a fin or spur. Control spring height, asymmetry and minimum crown thickness. | Check two entrances, roof thickness and the independent route overhead. |
| RK-12 | Stream-cut natural bridge · site–reach | Shorten a meander through a resistant neck and preserve an upper span. | Follow the channel through the span and locate the old bend. |
| RK-13 | Overhang, rock shelter, alcove · site | Recess a weaker bed beneath a projecting cap. Vary depth independently of height. | Test a blind recess beside a through arch. Only one has a second way out. |
| RK-14 | Detached boulder, buried block, boulder field · site–reach | Place irregular solids in a hollow or below a face. Keep the buried fraction and displace host fill. | Uncover the underside without crediting the displaced soil twice. |
| RK-15 | Talus slope, scree field · site–reach | Accumulate angular fragments in aprons beneath exposed faces. Vary apex positions, thickness and size mix. | Separate bulk debris from individually represented blocks and voids. |

## Drainage

A drainage basin relates slopes to a channel network. A meander belt may include point bars, natural levees, abandoned bends and splays. A fan occupies a different setting where a confined channel reaches open ground. See [NPS river systems](https://www.nps.gov/subjects/geology/fluvial-landforms.htm), [Lower Mississippi deposits](https://www.nps.gov/locations/lowermsdeltaregion/natresources.htm) and [dry-region depositional forms](https://www.nps.gov/subjects/geology/arid-landforms.htm). These dry tests use a chosen comparison elevation. They assign no water stock.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| FL-01 | Broad valley, narrow valley, V-shaped valley · reach–region | Sweep a variable cross-section along a declining axis. Connect tributary floors or leave a hanging lip explicitly. | Measure bed gradient and compare widths at different heights. IC-01 covers glacial troughs. |
| FL-02 | Canyon, gorge, barranca · reach | Cut a winding route through continuous beds. Vary wall relief and shelf spacing with rock type. | Follow marker layers on both sides. Check whether the bed has an unintended barrier. |
| FL-03 | Slot canyon · site–reach | Carve a deep, narrow path in jointed rock. Offset the lower path from the upper opening. | Measure the minimum aperture along the path, including undercuts. |
| FL-04 | Ravine, gully, tributary notch · site–reach | Branch shallow cuts into soil or soft rock, increasing depth towards a larger valley. | The cut head, bank and junction remain distinct at low relief. |
| FL-05 | Intermittent channel, dry wash, wadi, dry riverbed · reach | Carry a dry bed of gravel and sand through a valley or basin. Set discontinuous bars and low banks. | Find a continuous thalweg, the local low line along the bed, or record the interrupting sill. |
| FL-06 | River valley, meander belt and stream channel · reach–region | Fit a smaller curved bed inside a broader corridor. Vary bend radius independently of valley width. | A valley can be much wider than its present channel. |
| FL-07 | Alluvial fan, merged fans or bajada · reach | Spread a sediment wedge downslope from a canyon mouth. Join adjacent aprons and cut distributary grooves. | Deposits thin over buried rock. A fan apex stays tied to the mouth. |
| FL-08 | Floodplain and natural levees · reach | Build a low alluvial surface with raised strips close to channel banks. Leave lower backswamps beyond them. | A bank notch changes the lowest route to WL-03. |
| FL-09 | River terrace, gravel terrace · reach | Trace benches above the modern bed. Choose a cut bedrock bench with a gravel veneer or a thicker fill terrace. | Equal elevations can have different excavated materials. |
| FL-10 | Point bar, gravel bar, braided reach · site–reach | Put curved accretion surfaces on inner bends or multiple bars between branches. | Verify whether two channels reconnect around a raised bar. |
| FL-11 | Oxbow depression, abandoned channel, chute cutoff · reach | Retain the old bend beside a shorter path. Vary plug height and deposited fines at the two ends. | Distinguish a blind backwater, a disconnected hollow and an open bypass. |
| FL-12 | Waterfall escarpment and plunge pool · site | Interrupt the graded bed with a resistant lip above a scoured bowl. Optional undercut and debris skirt. | Measure drop, free space beneath the lip and the bowl outlet separately. |
| FL-13 | Watershed divide, drainage saddle, linked basins · region | Bound neighbouring catchments with actual crests. Label candidate outlet saddles and their downstream destinations. | Lower one sill. Check the new route on both sides of the divide. |
| FL-14 | Closed basin · reach–region | Enclose a low plain with higher margins and a low but unbreached saddle. | A local pit is insufficient evidence of closure. Review the whole rim and any underground exit. |
| FL-15 | Crevasse splay · site–reach | Add a sediment lobe beyond a levee breach. Let it cross older fine floodplain deposits. | Recover the buried floodplain and distinguish this feature from an ice crack. |

## Underground and karst

Surface depressions, joints and underground drainage can belong to one system. [NPS karst landscapes](https://www.nps.gov/subjects/caves/karst-landscapes.htm) and [solution caves](https://www.nps.gov/subjects/caves/solution-caves.htm) illustrate connected sinks and passages. The [JNCC limestone pavement account](https://sac.jncc.gov.uk/habitat/H8240/) describes the blocks and fissures of exposed limestone. [South China Karst](https://whc.unesco.org/en/list/1248) includes towers, cones and stone forests. [Cave mineral deposits](https://www.nps.gov/subjects/caves/speleothems.htm) occupy space inside earlier cavities. A [lava tube](https://www.nps.gov/subjects/volcanoes/basaltic-lava-flows.htm) has a different host and origin.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| KA-01 | Cave mouth, collapsed entrance · site | Intersect a passage with a hillside. Leave a ragged roof and optional limestone breakdown pile. | A visible patch of sky, a light path and a walkable exit require separate tests. |
| KA-02 | Fracture cave, narrow passage · site–reach | Widen a joint, vary aperture with depth and offset the walls. Retain constrictions. | Check whether the crack ends blindly, pinches shut or communicates with another void. |
| KA-03 | Dissolution cave, cave network · reach–region | Intersect winding openings along beds and cross-joints in soluble rock. Allow several levels. | An opening where passages cross in plan requires an actual intersection in space. |
| KA-04 | Chamber, underground hall, side room · site–reach | Enlarge the passage around an intersection. Vary floor steps, roof span and rubble. | Test a side chamber linked through a narrow throat against a sealed pocket. |
| KA-05 | Underground canyon, channel and basin · site–reach | Incise a lower winding bed inside an older, wider passage. Leave benches and sumps. | Check lower spill heights separately from headroom on the upper ledge. |
| KA-06 | Shaft, vertical chimney, skylight · site | Cut a widening, tapering or offset throat from a room towards the surface. A skylight reaches daylight. | Inspect a blind shaft, a thin cap and an open roof. Check both ends after edits. |
| KA-07 | Sinkhole, doline, natural well · site–reach | Depress a soluble surface or interrupt a roof with a steep shaft. Vary the debris plug. | A doline can end in fill. Check the bottom before inferring a cave connection. |
| KA-08 | Coalescing depressions, large enclosed karst plain · reach–region | Combine bowls or form an elongated low area with steep margins and a sediment floor. | Retain independent surface sills and underground drains. |
| KA-09 | Tower karst, cones, karst pinnacles and stone forest · site–region | Cut a common carbonate mass with corridors and hollows. Vary spacing, flank taper and isolated versus joined bases. | Test a tower attached below grade and an undercut at valley height. |
| KA-10 | Limestone pavement, clints and grikes · detail–reach | Leave coherent bedrock blocks called clints between widened fractures called grikes. Vary groove depth, angle and fill. | Measure the residual solid connection under each slot. |
| KA-11 | Cave columns, stalactites, stalagmites · detail–site | Grow paired tapered mineral volumes from ceiling and floor in the initial recipe. Join selected pairs into columns. | A gap between tips must survive a distant display merge. Count the mineral separately. |
| KA-12 | Flowstone, draped mineral sheets and curtains · detail–site | Follow an inclined wall with a mineral layer or leave folded edges projecting from a roof. | Vary thickness independently of the support. A cut can expose earlier rock. |
| KA-13 | Underground terraces and rimstone dams · detail–site | Place curved mineral lips across a sloping passage floor. Vary low notches along the crest. | Compute basin capacities at successive elevations without filling them. |
| KA-14 | Subterranean arch, rock septum · site | Preserve a web between adjacent openings and pierce only the lower part. | A through route under the span can coexist with an isolated room above. |
| KA-15 | Losing stream and spring openings · site–reach | Give a surface channel an entry into a connected conduit with a separate downslope outlet. | A matching height or rock type alone does not establish connectivity. Trace the free space. |

For loose block cavities use RK-14. For a blind rock shelter use RK-13. Marine openings use CO-03. Tube roofs with collapsed pits use VO-08.

## Dry landscapes

Sand supply, terrain and wind directions can produce very different dune forms. See [Great Sand Dunes examples](https://www.nps.gov/grsa/learn/nature/dune-types.htm) and [NPS wind-shaped terrain](https://www.nps.gov/subjects/geology/aeolian-landforms.htm). [USGS Western Desert observations](https://www.usgs.gov/publications/eolian-features-western-desert-egypt-and-some-applications-mars) include both dunes and yardangs. [NPS dry-region geology](https://www.nps.gov/subjects/geology/arid-landforms.htm) distinguishes bedrock pediments, gravel surfaces and evaporating basin floors. [Badlands National Park](https://www.nps.gov/articles/000/badl-geologic-formations.htm) provides a layered example of dissection. Use wind direction as an authoring input only.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| DR-01 | Sand sheet, sand sea or erg · reach–region | Lay a finite sand blanket over older terrain. Mark larger fields with coherent crest families and exposed corridors. | A dune toe can end on bedrock. A deep sheet may bury the substrate entirely. |
| DR-02 | Crescent or barchan dune · site–reach | Use a rounded windward ramp and steeper slip face. Extend two tapering horns downwind. | Preserve a distinct crest while varying the sand thickness smoothly at the foot. |
| DR-03 | Transverse dune ridges · reach | Repeat asymmetric ridges across the dominant transport direction. Vary spacing and branch selected crests. | Low passes between ridges connect some interdune basins. |
| DR-04 | Longitudinal or linear dunes · reach–region | Draw long, roughly parallel sand ridges along a corridor. Vary ridge curvature and crest offsets. | A section normal to the ridge spans two flanks and a trough. |
| DR-05 | Parabolic dune and blowout · site–reach | Scoop a hollow in a partly anchored sheet and extend an advancing nose between trailing arms. | Orient the arms opposite those of DR-02 for the same wind. |
| DR-06 | Star and reversing dunes · site–reach | Give a star several radiating ridges. For a reversing dune use a main crest with opposing faces. | Distinguish several converging spines from a two-sided ridge in plan. |
| DR-07 | Interdune hollow, oasis-supporting depression · site–reach | Place a lower sandy or silty pocket among higher crests, with an optional bedrock floor. | A hollow alone supplies no fresh water. Record its lowest outlet and underlying material. |
| DR-08 | Yardang, wind-shaped rock ridge · site–reach | Leave elongated resistant ribs in erodible material, with rounded noses and tapered tails. | Cuts expose continuous substrate rather than a mantle of sand. |
| DR-09 | Desert pavement, gravel plain, rocky desert · reach–region | Alternate a coarse pebble surface, deeper gravel spread and broad bare rock exposures. | A surface veneer and a thick gravel body yield different inventories. |
| DR-10 | Pediment and mountain front · reach | Extend a low-gradient rock apron from a steep escarpment. Overlap selected sections with FL-07 deposits. | The rock platform persists beneath the younger fan. |
| DR-11 | Playa, dry lake bed, salt flat · reach | Set a fine sediment floor inside FL-14. Add an optional thin evaporite crust with irregular margins. | A shallow excavation can pass from salt to mud. A dry basin need not contain salt. |
| DR-12 | Badlands · reach–region | Dissect repeated claystone, silt and harder beds with dense branching gullies. Preserve isolated remnants. | Sections through separate ridges recover consistent marker beds. |
| DR-13 | Coppice dune or nebkha · site | Place a small asymmetric mound of sand around a prescribed obstruction within a sheet. | Distinguish the sand footprint from the obstacle. Vegetation growth is deferred. |

Desert arches use RK-11, residual mountains MT-10, dry channels FL-05 and exposed sedimentary scarps MT-07. A cold inland basin and a sandy coast can both host DR-05 when the placement conditions fit.

## Plains

The [Great Plains Province](https://www.nps.gov/articles/greatplainsprovince.htm) includes broad sedimentary and alluvial surfaces, isolated rock, sand hills and uplands. [USDA terrain terms](https://www.nrcs.usda.gov/sites/default/files/2025-01/Field-Book-for-Describing-and-Sampling-Soils-v4.pdf#page=205) include components within apparently flat plains. The [NPS non-tidal wetland guide](https://www.nps.gov/subjects/wetlands/nontidal.htm) describes isolated prairie depressions. Long stretches of ordinary ground are useful tests of continuity and subtle relief.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| PL-01 | Broad flat plain · region | Grade a sediment sheet gently across the region. Keep much of it free of local relief features. | Check continuity across region edges and preserve the small overall fall. |
| PL-02 | Rolling plain, undulating grassland · reach–region | Vary wavelength and curvature of low swells. Include long shallow valleys and broad interfluves. | Elevation changes should carry through grassland, steppe and woodland labels. |
| PL-03 | Low hill, residual hill, isolated ridge · site–reach | Let a buried hard lens or low folded bed rise above softer deposits. | Follow the buried continuation beneath an adjacent field. |
| PL-04 | Bedrock window, isolated rocky outcrop · site | Thin the soil over a broad buried slab, exposing only scattered patches. | Dig between exposures to test whether they belong to the same rock body. |
| PL-05 | Low escarpment, terrace edge · reach | Step down a resistant unit or abandoned alluvial surface. Taper the step into a shallow ramp. | Keep the small break in grade and any gravel veneer distinct. |
| PL-06 | Loess-like mantle and eroded slopes · site–reach | Drape windblown silt over older relief. Vary thickness. Cut small, steep-sided gullies and ravines. | A cut through the mantle reveals the older slope. |
| PL-07 | Seasonal hollow, shallow dry basin, prairie pothole · site–reach | Give a low spot a small rim and a low saddle. Use IC-08 where buried ice explains its origin. | Check the sill against the unrounded floor. A small error can erase containment. |
| PL-08 | River corridor through open country · reach–region | Insert an FL-06 course below a wider flat plain. Leave long strips of natural terrace on one or both banks. | Inspect floodplain height and the links to low backwaters. |

## Ice and cold ground

[Glacier National Park](https://www.nps.gov/glac/learn/nature/glacial-geology.htm) illustrates cirques, hanging valleys, arêtes and horns. The [NPS glacial overview](https://www.nps.gov/subjects/geology/glacial-landforms.htm), [drumlins](https://www.nps.gov/articles/drumlins.htm), [outwash and eskers](https://www.nps.gov/articles/outwashplainsandeskers.htm), [kettles](https://www.nps.gov/articles/kettles.htm) and [rock glaciers](https://www.nps.gov/articles/rockglaciers.htm) distinguish carving from deposition and debris containing ice. [NSIDC glaciers](https://nsidc.org/learn/parts-cryosphere/glaciers) and [frozen ground](https://nsidc.org/learn/parts-cryosphere/frozen-ground-permafrost/science-frozen-ground) distinguish ice bodies from soil or rock that stays frozen. Separate the persistent rock, debris, snow and ice in any test.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| IC-01 | U-shaped glacial trough, glacial valley · reach | Sweep a broad floor between steep shoulders. Add smoothed bedrock steps, truncated spurs and basins. | A later V-shaped channel can incise the broad floor. |
| IC-02 | Cirque, arête, horn · reach | Carve high bowls with headwalls, leaving a narrow crest between adjacent bowls or a sharp peak among several. | Ridge continuity follows the surviving rock between cuts. |
| IC-03 | Hanging valley · reach | End a tributary trough above the deeper main valley. Leave a hanging lip and optional FL-12 bowl. | Preserve the vertical drop at the junction. CO-06 takes the trough to a coast. |
| IC-04 | Rounded rock, roche moutonnée and striations · detail–site | Align smoothed upstream flanks, rough lee breaks and shallow grooves with a common former ice path. | Specify which scratches displace material. Keep surface colour independent. |
| IC-05 | Terminal, lateral and recessional moraines · reach | Wrap ridges of mixed glacial debris around former margins or across a valley. Vary crest gaps. | Separate the debris ridge from the rock below and locate the lowest break. |
| IC-06 | Drumlin field · reach | Repeat streamlined hills on a lowland. Use a common axis, blunt heads and tapering tails for one variant. | Compare a till hill with an exposed rock core of the same silhouette. |
| IC-07 | Esker and outwash plain · reach | Place a sinuous sand and gravel ridge across older ground. Spread sorted deposits beyond the former front. | The esker crest can cross local uphill terrain. Avoid turning it into a surface stream. |
| IC-08 | Kettle depression, kettle field · site–reach | Interrupt an outwash or till surface with hollows of irregular depth and spacing. | Some rims meet, some merge, and some are breached by a channel. |
| IC-09 | Glacial erratic and boulder deposit · site–reach | Set isolated blocks of contrasting lithology in till or on exposed bedrock. | Cutting the block can yield a different rock from the underlying slab. |
| IC-10 | Rock glacier and alpine talus · reach | Extend a tongue of blocky debris below a talus apron. Specify ice content separately from the debris. | Trace the steep front and buried ice without simulating creep. |
| IC-11 | Patterned ground, frozen-ground polygons · detail–reach | Use connected troughs or raised rims in fine ground. Explicitly choose whether cracks contain ice. | A polygon on the surface alone cannot certify a subsurface ice wedge. [NSIDC polygons](https://nsidc.org/learn/cryosphere-glossary/macro-scale-polygons) |
| IC-12 | Pingo · site | Raise a sediment mound over a buried ice core. Vary cap thickness independently of mound radius. | A crest cut reaches sediment then ice. [NSIDC pingo](https://nsidc.org/learn/cryosphere-glossary/pingo) |
| IC-13 | Thermokarst depression · site–reach | Set a subsidence hollow or scalloped basin in formerly ice-rich ground. | Distinguish a low basin from an open cave or a kettle. [Arctic monitoring](https://www.nps.gov/im/arcn/permafrost.htm) |
| IC-14 | Snowfield, ice-covered basin, ice cap · site–region | Cover a hollow, shelf or high area with a separately bounded deposit. Distinguish a seasonal patch from a broad persistent ice body. | Measure both the top and the hidden ground height. |
| IC-15 | Valley glacier, ice cliff, crevasse · reach | Fit a thick ice tongue over a trough. Open tapered cracks in the ice and expose a steep front. | A crevasse can end above unbroken ice. |
| IC-16 | Glacier cave and ice-bearing rock cave · site–reach | Choose an opening through ice or ice deposits inside a rock chamber. Give the wall and fill distinct owners. | A cut reveals the difference even when the visible surfaces match. |

## Volcanic terrain

Shape and interior differ among a broad shield, a composite cone, a lava dome and a collapse basin. See [NPS volcano types](https://www.nps.gov/subjects/volcanoes/types-of-volcanoes.htm), [maars and tuff rings](https://www.nps.gov/articles/000/maars-and-tuff-rings.htm), [exposed conduits](https://www.nps.gov/articles/000/volcanic-necks-and-plugs.htm) and [basaltic flows](https://www.nps.gov/subjects/volcanoes/basaltic-lava-flows.htm). A solid flow can contain multiple lobes, pressure ridges and an empty tube. [Yellowstone terraces](https://www.nps.gov/yell/learn/nature/hydrothermal-features.htm) illustrate carbonate deposition at springs. All proposals here start with cold or inert geometry.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| VO-01 | Shield volcano · reach–region | Overlap many thin outward-sloping lava bodies, giving the whole edifice broad flanks. | A section through the flank reveals individual flow limits. |
| VO-02 | Stratovolcano, composite cone · reach–region | Stack steeper beds of lava and fragmented volcanic material around an axis. Cut radial ravines. | Incision reveals distinct beds and any buried earlier cone. |
| VO-03 | Cinder cone and volcanic crater · site–reach | Construct a granular cone around a vent. Depress its summit and optionally breach a flank. | Distinguish the crest saddle, crater bottom and lowest external route. |
| VO-04 | Caldera, crater lake basin · reach | Lower a broad central block within a rim. Add later domes or breaks. A lake is a separate future occupant. | Test actual rim closure and remaining storage around islands. |
| VO-05 | Maar, tuff ring · reach | Cut a broad opening below the prior ground and surround it with a low ejecta rim. | Compare the central floor with the old land surface and new deposits. |
| VO-06 | Lava dome · site–reach | Place a steep rounded to blocky mass above a vent, with talus at the base. | Distinguish a solid extruded mass from MT-11 warped strata. |
| VO-07 | Lava plateau, flow field, solidified lobes · reach–region | Cover older valleys with successive cooled sheets. Offset rounded fronts and leave some older ground exposed. | Follow contacts between flows and the former valley floor. |
| VO-08 | Lava channel, lava tube, collapse pit · site–reach | Run an inclined trough between banks. Join the banks overhead along some reaches and open local skylights. | A roof collapse can leave two tube ends connected around rubble. |
| VO-09 | Volcanic neck, plug, dyke or dike · site–reach | Insert a steep conduit and thinner cross-cutting sheets into the host. Strip surrounding rock selectively. | A marker layer ends at an intrusion. The conduit can continue below a visible spire. |
| VO-10 | Broken lava, pressure ridge, tumulus · detail–site | Vary the surface between broken blocks, broad buckles and low blisters over a coherent flow. | Separate a superficial crack from an opening into VO-08. Use RK-05 for columnar basalt. |
| VO-11 | Ash bed and buried relief · site–region | Set a fine deposit over an older surface. Thin it with distance and incise it locally. | A channel exposes earlier material without duplicating ash in the cut. |
| VO-12 | Geothermal depression, mineral terraces · site | Shape a vent basin or stepped travertine apron from mineral deposits. Give each lip an independent height. | Test the sequence of terrace outlets and the volume of deposited material. |
| VO-13 | Volcanic island · reach–region | Intersect the edifice and flank deposits with a reference marine elevation. Permit off-axis vents. | Connected ridge tops can become separate islands at a higher comparison level. |

## Coasts

A reference elevation helps identify terrain connected to the ocean. A low spot behind an unbroken barrier can lie below that level and still be isolated. Compare [NPS rocky coasts](https://www.nps.gov/articles/rocky-coast-landforms.htm), [sandy coasts](https://www.nps.gov/articles/sandy-coast-landforms.htm) and [coastal deposits](https://www.nps.gov/teachers/classrooms/sediment-deposition-at-sea.htm). NOAA describes [geological estuary types](https://oceanservice.noaa.gov/education/tutorial_estuaries/est04_geology.html), [lagoons](https://oceanservice.noaa.gov/facts/lagoon.html), [reef forms](https://oceanservice.noaa.gov/facts/threecorals.html) and [deeper margins](https://sanctuaries.noaa.gov/visit/ecosystems/deep-sea.html). These comparisons concern shape and connectivity at fixed elevations. They do not supply an ocean or tides.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| CO-01 | Coastline, rocky shore, coastal escarpment · reach–region | Trace the boundary of the exterior-connected sea at a reference level on a rock margin. Keep a vertical range for cliffs. | Test a low shelf behind a closed ridge separately from an open cove. |
| CO-02 | Sea cliff, wave-cut platform, coastal terrace · site–reach | Cut a toe notch and low bench into a bluff. Preserve one or more higher former benches. | The upper surface, projecting lip and platform can occur at one horizontal location. |
| CO-03 | Sea cave, sea arch, stack and stump · site | Cut a blind recess into a fractured headland. Try a through opening, detached column and low remnant as separate variants. | Verify path count, attachment to land and crest elevation for each. |
| CO-04 | Headland, cape, bay, cove or gulf · reach–region | Alternate projecting rock and recessed margins. Vary mouth width, depth inland and sheltered beach size. | A narrowed entrance changes access while the backshore can remain unchanged. |
| CO-05 | Peninsula, isthmus, strait, channel · reach–region | Vary the height and width of a neck between two higher areas. Maintain the surrounding seabed. | Determine land and sea crossings independently. Test a pierced isthmus. |
| CO-06 | Fjord, ria or drowned river valley · reach–region | Open an IC-01 trough with steep sides and a possible sill, or flood the branching end of FL-06 at the reference level. | Compare tributaries, hanging lips and the sill in longitudinal and cross sections. |
| CO-07 | Beach, berm and coastal dune · site–reach | Lay a sloping sand or shingle wedge on the shore. Add an upper berm and a landward DR-05 dune. | Trace deposit thickness over the former rock margin. |
| CO-08 | Spit, sandbar, tombolo · site–reach | Extend an attached ridge into a bay, place a submerged bar, or join an island to land with a sediment ridge. | Distinguish a path on land from a shallow submerged crest. |
| CO-09 | Barrier island and lagoon · reach | Place an elongate detached sand body parallel to shore. Retain low ground and narrow inlets behind it. | Locate channels linking the sheltered side with the exterior. |
| CO-10 | Estuary, tidal flat, mudflat · reach | Widen a low river mouth into a coastal basin. Lay down fine sloping margins and tidal creeks. | Compare exposed areas at two reference levels and test the ocean connection. |
| CO-11 | Delta, distributary network · reach–region | Advance overlapping sediment lobes into a receiving basin. Split a trunk into several outlets. | Test separate branch sills and remnants of older channels under the new deposits. |
| CO-12 | Island, archipelago · reach–region | Expose a chain of summits on coherent submarine ridges, volcanic flanks or other shared support. | Check the part below sea level as carefully as the land silhouette. |
| CO-13 | Continental shelf, slope, submarine canyon · region | Increase gradient at a shelf break. Cut a downslope ravine through the shelf edge. | Continue the seabed across the break and preserve the canyon mouth. |
| CO-14 | Fringing reef, barrier reef, atoll · reach | Place a carbonate fringe next to shore, farther away with a lagoon, or around an open centre. Vary gaps along the rim. | Test a lagoon pass and the inner slope. Biological origin remains descriptive. |

## Wet lowlands

The [EPA wetland classification](https://www.epa.gov/wetlands/classification-and-types-wetlands) distinguishes marshes with soft-stemmed plants from swamps with woody cover. Bogs receive water largely from precipitation. Fens also receive mineral inputs from surrounding terrain or groundwater. [NPS inland wetland settings](https://www.nps.gov/subjects/wetlands/nontidal.htm), [Lower Mississippi examples](https://www.nps.gov/locations/lowermsdeltaregion/natresources.htm) and [NOAA salt marshes](https://oceanservice.noaa.gov/facts/saltmarsh.html) show why drainage position matters. Geometry alone cannot identify ecology, salinity, water table or hydroperiod.

| ID | Form and span | Placement, composition and control | What a cut or route should reveal |
|---|---|---|---|
| WL-01 | Freshwater marsh basin · site–reach | Grade a shallow bowl into a broad margin. Add low mineral banks and a fine or organic surface layer. | A small level change can expose a large shelf. Measure its area. |
| WL-02 | Salt marsh, tidal creek and mudflat · site–reach | Put low benches behind a coastal barrier or along an estuary. Branch small creeks into them. | Check sea access along the bed at two levels. Keep salinity unassigned. |
| WL-03 | Swamp, backswamp, low forested wetland · reach | Form low terrain behind a levee, with raised natural banks, local islands and residual channels. | A levee breach can connect a separate depression to the river corridor. |
| WL-04 | Floodplain wetland, oxbow and backwater · site–reach | Reuse FL-11 with an abandoned bend, a fine floor and plugs of varying height. | Compare a one-ended backwater with a fully isolated oxbow. |
| WL-05 | Peatland, bog, raised peat surface · site–reach | Place a finite organic package in a poorly drained area. Allow a gently raised centre over a concave mineral floor. | A trench reveals both the peat profile and old basin. A rain-fed setting is an additional input. |
| WL-06 | Fen, patterned fen · site–reach | Put organic deposits at the foot of a slope or across a gentle seepage corridor. Add alternating low ridges and hollows. | Keep a separate descriptor for mineral-rich inflow potential. Test cross-slope continuity. |
| WL-07 | Seasonal pool, vernal pool, shallow depression · site | Nest a shallow basin in a plain or woodland. Set a narrow sill or a closed lip and explicit floor material. | Measure capacity below the exit. This alone cannot predict its wet season. |
| WL-08 | Natural hummock, wetland island, soft bank · detail–site | Raise local patches over a wide, gently graded bed. Keep smooth edges and small differences in height. | Check which crests remain connected above a chosen level. |
| WL-09 | Deltaic wetland plain and sediment lobes · reach | Fill low interdistributary spaces on CO-11 with older levees, fine deposits and inset channels. | A cross-cut distinguishes channel sand, bank sediment and basin fill. |

## From a record to a test

1. Name the desired relation and place it within a [regional sequence](Regional_Associations.md#worked-sequences). Draw one plan and two crossing sections. Annotate dimensions in metres and distinguish intentional gaps from seams.
2. Specify host units, cuts and deposits in order. Give each portion of rock or fill one owner. Where several geological histories could produce the silhouette, choose the desired internal evidence explicitly.
3. Query a route, a blocked alternative and the narrowest opening. Compare occupied volume with an independent solid or analytical section. For a basin, compare volume at several levels and locate the limiting saddle.
4. Change a crest, roof or bed close to a region boundary. Compare material removed with the change in solid volume. Reverse it, restart and approach from either side. A missing neighbour leaves connectivity unresolved.
5. Compare the coarse view, a near view, a material section and actual picks. Keep the [geometry evidence and local invalidation contract](../Spatial_Engine_Design_v0.3.md#84-geometry-evidence-and-localized-invalidation) visible when optimizing. Preserve prior edits across refinement.
6. Update the [coverage row](Formation_Coverage.md#maintenance) with the narrowest supported variant, the applicable owner and the independent probe. If it shares a generator with another ID, say what differs. Count placements and edits separately from the number of supported design entries.

**Example pair.** Construct two identical rock fins with adjacent bends. Bore a tunnel through one and a shelter ending just short of the far side in the other. The front elevations may look alike. An entrance-to-exit path, a section through the back wall and the material receipt for opening the shelter distinguish them. Repeat with a sealed fracture, then a small open crack. A light ray may pass when a walking volume cannot.
