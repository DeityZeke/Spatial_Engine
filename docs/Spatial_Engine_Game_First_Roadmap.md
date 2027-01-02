# Spatial Engine — Game-First Master Development Roadmap

> **Campaign 01 working note · G1i 0.1.14:0.** [Household and textile review](../benchmarks/results/g1i/README.md) covers the new tools and catalogue scaling. Keep the established G1a–G1c shaping and appearance work, experimental G1d–G1g flora and initial G1h geological library. Defer further rock work to actual terrain. G1j can organize construction components and library reuse. Owner review of the assets and authoring workflow precedes Campaign 02 player, camera and traversal.

> **Campaign 01 working note · G1h 0.1.13:0.** [Review native stones, field tools and the scale studies](../benchmarks/results/g1h/README.md). Preserve the regional forest and pause botanical work. Proposed next steps are G1i furniture, tools, household goods and textiles, then G1j construction components and library organization. Revisit tools whenever the assets expose a need. Review the representative library and authoring workflow with the owner before Campaign 02 player, camera and traversal.

> **Campaign 01 working note · G1g 0.1.12:0.** [Compare the prepared crowns](../benchmarks/results/g1g/README.md) with the direct cells and production from the same cameras. Review secondary wood, gaps, close-ups, controls and the serving dish. Keep the regional forest and wait for owner approval before Campaign 02.

> **Campaign 01 working note · G1f 0.1.11:0.** [Review](../benchmarks/results/g1f/README.md) the bare branch, attached foliage and ordinary shelf in the [existing sample](Asset_Library.md#attached-grove). Preserve production vegetation. Await owner approval before Campaign 02.

> **Campaign 01 working note · G1e 0.1.10:0.** [Review](../benchmarks/results/g1e/README.md) the sculpted and analytical controls against the original trees in the [workshop](Asset_Library.md). The production forest stays in place. Full interior furnishing and plant mechanics remain outside this review. Preserve the entry control. The owner decides when to move on. The original proposal follows.

**A Simple Little World**  
*What will you make of it?*

Revision 1.0 — proposed for owner approval · 1 January 2027  
Suggested repository location: `docs/todo/Game_First_Master_Roadmap.md`

**Purpose:** establish the order in which we build the actual game using the substantial Spatial Engine implementation that already exists. This document governs development sequencing, scope, dependencies, cumulative integration and acceptance. It is not a replacement for the canonical engine design, material contracts, capability inventory or numerical verification catalog. It is not authorization to implement every campaign in one Codex session.

## 0. Read this first — current focus and the entire journey

We have spent an extensive experimental phase developing spatial representation, geometry, material ownership, environmental systems, mechanics, scheduling, persistence, networking and rendering. We have also begun consolidating those mechanisms into one application. Many important physical behaviors exist as independent verified trials, but are not yet connected to ordinary gameplay.

We are not starting over. We are changing the order and discipline with which the remaining work is completed.

| Campaign | Player-facing outcome | Current starting position |
|---|---|---|
| 00 — Transition and preservation | A stable, recoverable development baseline and accounted-for unfinished work | C3i results not yet reviewed |
| 01 — Art, assets and authoring | A coherent collection of convincing objects that can be created and placed with our tools | Working maker, limited curves and authoring library |
| 02 — Player, camera and traversal | A character who can reliably inhabit and explore the world | Survey camera and limited grounded movement; Windward reference exists |
| 03 — Terrain, geology and world creation | Distinct, explorable worlds with real geological materials | Extensive Riverlands and geology work; fixed regional assumptions |
| 04 — Wind and environmental foundation | A world with spatially meaningful wind and shelter | Existing local air, wind and workload trials |
| 05 — Vegetation and natural resources | Believable biomes populated by actual plants, rocks and deposits | Existing vegetation, harvesting, prepared geometry; modular botanical proposal |
| 06 — Liquids, clouds and weather | Finite water, flowing rivers, rain, moving clouds and localized storms | Extensive hydraulic trials; partial world integration; regional cycle open |
| 07 — Physical interaction, gravity and destruction | Hit, cut, detach, fell, move and subdivide material | Extensive moving-material and impact trials; partial tree motion |
| 08 — Mechanics and engineering | Water, wind and player forces operate actual machinery | Many transmission and hydraulic owners; bounded working mills |
| 09 — Fire, heat and material transformation | Real fuel, smoke, hot materials, phase changes and functioning hearths/forges | Extensive thermal/air/combustion research; working workshop |
| 10 — Diegetic gameplay and survival | Explore, gather, carry, build, craft, cook and work materials | Early interactions; no mature coherent progression |
| 11 — Expansion and product qualification | An increasingly complete, scalable, enjoyable sandbox | Future development |

**Next primary campaign after transition: 01 — Art, assets and authoring.**

Default ordering: vegetation before liquids, mechanics before the full thermal campaign. Both are deliberate sequencing choices, not declarations that their numerical prerequisites have no overlap. A bounded dependency can be implemented early where needed. The owner may change the order explicitly, recording the consequences and unfinished items.

Do not treat the numbered campaigns as version numbers or invent a new release numbering convention. Use the existing feature/tuning scheme. Historical milestones remain evidence identifiers, not the primary way to navigate the project.

## 1. Baseline and preservation

### 1.1 Repositories and evidence

- Active C++20/Vulkan project: [DeityZeke/Spatial_Engine](https://github.com/DeityZeke/Spatial_Engine), branch `c3/consolidation`.
- Last inspected remote checkpoint: `08c2bca55bb3a64da097f49e3935771d3ab16385`, version `0.1.4:0` (C3h-II). C3i was subsequently commissioned, but its result is not assumed here.
- Pre-C3 reference: `0308be55123851307b8fa9cd5844f524575ade0f`; frozen snapshot `snapshots/experimental_12_31_26`.
- Historical C# project: [DeityZeke/Spatial-Engine](https://github.com/DeityZeke/Spatial-Engine), **hyphen**, not underscore. Windward is its Godot/.NET game at `games/Spatial.PlayableWorld/`. The inspected historical revision is `781dfc08c578c3c2ff0fc5ab9178723bd967d332`.
- Historical implementations, tests, saves, assets and negative research results remain useful read-only controls. Do not make the active runtime depend on the frozen archive.

At the C3h-II checkpoint, the current repository recorded 232 historical behavior IDs in 16 families, 137 shared stations covering subsets of 186 IDs, 42 historical local comparison routes, eight technical controls, 42 IDs with bounded ordinary-world routes, and no complete historical qualification entries in the strict C3 column. The reported full Release suite passed 246/246; seven selected Debug tests passed. These are documented, scoped results, not independently rerun tests or a percentage of game completion. The separate 64 architectural criteria are another acceptance dimension. Recalculate these from the actual C3i checkout at transition.

The previous unified application, headless authority, packet-free single-player, listen host, trusted-loopback dedicated multiplayer, causal scheduler, material ledger, workshop, mills, native shape library and shared placed assets are valuable foundations. Preserve their existing behavior unless a deliberate, verified migration replaces it.

### 1.2 Campaign 00 — transition, not another research campaign

1. Allow C3i to reach a coherent checkpoint; record exact revision, build/test status, unresolved failures, working tree and snapshot/recovery status. Do not silently promote incomplete C3 or merge/push without owner approval.
2. Use the current `Capability_Inventory.md`, `Capability_Progress.md`, `C3_Migration.md`, `Implementation_Status.md`, master design, research register, existing plans, benchmark index, project memory and available historical sources to reconcile outstanding work.
3. Assign every existing historical capability ID to a primary campaign or permanent controlled/reference/diagnostic disposition. A capability may have multiple later consumer obligations. Assign the 64 architectural criteria similarly. Do not invent ID-level assignments from a name alone; read its scope and evidence.
4. Capture C3i's unfinished integration work in the same register. Do not declare it resolved simply because it now belongs to another campaign. Keep the strict qualification column distinct from phase acceptance.
5. Record the current player-facing path and explicit limitations of each important mechanism. Retain original comparisons until the relevant production successor is verified.
6. Freeze the scope of campaign 01 and begin it after owner approval. Avoid an indefinite documentation-only detour: perform deeper source archaeology within each owning campaign.

**Exit gate:** the game builds and launches at a known checkpoint, recoverability is preserved, every existing inventory row has a durable destination or justified disposition, and the owner can see exactly what is active and what is next. If a complete reconciliation cannot be performed, explicitly list unresolved sources and assign a review owner and trigger. This is not a claim that C3 has passed its original acceptance.

## 2. Development rules that apply to all campaigns

### 2.1 One main campaign, cumulative results

Only one primary player-facing campaign is active. Small enabling changes to earlier or later mechanisms are legitimate, but they must have a concrete current consumer and return immediately to the campaign outcome. New ideas are recorded, not automatically implemented. No new campaign starts until the owner accepts the current campaign's scoped exit gate or explicitly authorizes a documented exception.

A completed campaign is not an immutable subsystem. Its accepted scope must continue working. Later campaigns must deliberately return to it when their new capabilities intersect. For example, vegetation adds shelter and drag to the wind interface; liquids add surface forcing and moisture exchange; mechanics adds useful work from both; fire adds buoyancy, oxygen and smoke transport. These are named obligations, not optional future cleanup.

### 2.2 Engine, tools, content and actual game

Build reusable mechanisms once; create variants using supported definitions and authoring operations. Content may be compiled C++, typed data, procedural recipes, editor-generated definitions, binary assets or external configuration. There is no mandatory JSON or universal scripting framework. Distinguish immutable definition, authored placement, persistent mutable state, physical ownership and derived views.

When a tool cannot author legitimate requested content, implement the smallest reusable missing operation, expose it, and finish the content using the improved tool. Codex must actually use the graphical tool for user-facing authoring acceptance. Programmatic/CLI operations are valuable for repeated tasks and independent checks but must not substitute for GUI usability tests. Both should share validation. Create a second distinct content instance without another solver or site-specific implementation as a recurring reuse test.

Use the normal application for demonstrations. Keep independent numerical tests and useful controlled experiments; do not build new standalone ordinary game applications. F10/World Laboratory and developer/admin tools should expose actual production mechanisms or clearly labeled controlled experiments. Rare, slow or difficult cases require authorized reproducible initial conditions. Ordinary play must not bypass material accounting.

### 2.3 Permanent technical invariants

- One authoritative source, multiple appropriate computational views. The world is information addressed through a grid, not a requirement to allocate a universal grid.
- Spatial addressing, geometry, material identity, storage, simulation resolution, activity, cadence, residency, Area of Interest, publication, visibility and presentation resolution remain separate.
- Store only what cannot be derived; derive what is required; retain what is economical to reuse; recalculate only relevant changes. Don't poll what can notify, schedule what has no obligation, or parallelize what is cheaper directly.
- Material, mass, energy, momentum, identity and outstanding obligations must survive supported representation transitions. Explicit boundaries, sources, sinks, approximations and numerical errors are documented. Numerical dissipation is not automatically physical heat or damage.
- Passive observation does not alter accepted physical evolution. Unavailable detail is not empty space. Coarse rendering does not redefine collision, occupancy or material.
- Preserve packet-free embedded play and common authority with listen and dedicated hosting. Version content/save/protocol changes deliberately. Reject invalid transactions and restore failures without partial publication.
- Reuse CausalSchedule and existing retained/prepared information. Advance appropriate active physical state, not every definition, instance or visual element each tick. Advanced scheduling, streaming and optimization are introduced through measured needs, not as speculative frameworks.

### 2.4 Cumulative acceptance procedure (mandatory at every milestone)

For each work item, record the player outcome, existing mechanism and evidence, precise gap, applicable prior campaign obligations, minimal change, verification and remaining limits. Each milestone must include:

1. **New behavior:** ordinary graphical gameplay or a suitable controlled/diagnostic route, as defined by the requirement.
2. **Backward integration:** explicitly exercise every earlier campaign affected by the change. Improve the earlier mechanism rather than creating a private replacement. If no change is required, retain a regression check and state why.
3. **Correctness:** independent expected results for physical rules, geometry, ownership, persistence and failure paths where applicable. Include prior comparison controls.
4. **Usability:** actual graphical use; owner visual/playability approval for aesthetic and interaction gates. Scripted input does not certify human experience.
5. **Runtime:** embedded, listen and dedicated checks where applicable, departure/return, save/reload, invalid/stale commands and concurrent interactions. Use actual client paths; distinguish protocol clients, bots and graphical clients.
6. **Performance:** matched representative workloads; P50/P95/P99 and relevant maximum, memory and allocations, physical debt, preparation, publication, CPU/GPU and complete frame times. Do not add overlapping timings or confuse retained-image reuse with changed-scene rendering speed.
7. **Record:** update affected capability rows, acceptance criteria, research disposition, outstanding work and current focus. Record exact evidence and revision. No invented success or completion percentages.

Each campaign has a bounded exit gate. Additional desired fidelity is recorded with a named later consumer and trigger. A gate does not imply that all research in the domain is complete.

## 3. Campaign 01 — Art direction, assets and authoring

**Outcome:** we can reliably create attractive objects that belong to A Simple Little World, place them in a coherent scene and reuse them. This is the first actual development focus, not merely building a larger editor UI.

### 01.1 — Visual reference and standards

Retain the current environmental atmosphere, color palette, sculpted cast-iron stove and successful art examples. Use the artistic principle: **detail from resolution; smoothness from shapes; richness from color and light; economy from information reuse.** The target is pixelated, but not inherently blocky: intentionally sharp edges, bevels, faceting, rounded surfaces, purposeful slopes, thin features and restrained material variation.

Establish a reference scene (a small furnished cottage or cabin, a garden, rocky woodland edge, paths, stairs and an outdoor work area). Include a scale chart, neutral turntable lighting and outdoor day/dusk comparisons. Preserve original stool, mug, flower, stove and archived assets for before/after comparisons. Owner approval of actual rendered results governs the aesthetic target, not an automated screenshot count.

### 01.2 — Improve the maker through real content creation

Audit current native shapes, MVX readers/writers, geometry queries, editor and game renderer. Preserve seven-format mesh import, orientation, left shape library, bottom material palette, dimensions, camera correction, previews, undo/redo and shaped-MVX round trips. Inspect C3i's actual results before duplicating any work.

- Shape-aware continuous forms: solid and hollow cylinders, coherent ramps (1:1, 1:2, 1:3, 1:4 as useful presets), multi-cell bevels/fillets, tapered and curved profiles, thin leaves and petals. Distinguish circular brush footprints from actual fitted boundaries.
- Compare existing templates, parameterized cuts and compact larger shapes with local refinement. Use the simplest appropriate representation. Do not require explicit fine subdivisions everywhere or create hundreds of independent shape implementations. Native vs composed shapes and approximations must be documented.
- Preserve true cavities, occupied volume, material identity, collision and targeting. Validate seams, intentional gaps, overlaps and geometry fidelity. Selective shading normals can enhance curves but cannot correct wrong occupancy.
- Support practical editing: select, move, rotate, sample, duplicate, mirror or batch/fill where actual content needs them. Prioritize GUI workflow, not shortcut proliferation. Retain material-specific, deterministic appearance with overrides and stable object-local patterns.
- Maintain approximately 4 mm (1/256 m) visual thickness as a useful art guideline for leaves, cloth, paper and thin features; permit finer/tapered edges. This is neither a minimum engine resolution nor a promise of equal physical mass. Keep editing increment, asset pitch, occupied geometry, effective material and simulation resolution distinct.
- Improve shape-aware import through actual examples where needed. Source mesh directions, boundaries and openings can guide fitting; retain full-cell import as a control. More advanced fitting and mixed-resolution encoding may remain research if the accepted asset standard is achieved without them.
- Preserve existing MVX semantic data, pivots, palettes, orientations and original reference assets. Verify save/reopen and runtime rendering.

### 01.3 — Build the first cohesive model library

Suggested starter set, adjusted to owner visual approval rather than rigid quotas:

| Category | Content and requirements |
|---|---|
| Furniture | Table, chair, stool, bed, bench, shelf, chest; joinery, intentional hard edges, bevels, rounded parts, fabric folds |
| Household | Mug, cup, bowl, jug, plate, pot, bucket, bottle; actual openings and cavities, curved profiles and wall thickness |
| Tools | Axe, sword, hammer, shovel, pickaxe, saw, knife or trowel; distinct silhouettes, grip and head geometry; future contact/attachment frames |
| Construction | Beams, boards, posts, panels, steps, stair elements, roof parts, doors, windows; local dimensions and reusable connections |
| Rocks | Angular, weathered, rounded, fractured and moss-covered variants, later bound to geology rather than only color |
| Trees | Oak, pine, birch and optional willow or other species; trunk, root, limb, twig and foliage shape vocabulary |
| Flowers | Several recognizable blooms, stems, stalks, leaves, petals, buds and seed heads |
| Ground vegetation | Grass blades, tufts, sedges, weeds, reeds and low plants; narrow, tapered and curved geometry |
| Material samples | Wood, stone, clay, ceramic, iron, brass, glass, soil, cloth, paper and foliage appearance; physical binding status explicit |

Author models with real GUI operations, improve tools on demand, save as reusable native definitions, place in Studio or the appropriate world authoring path, inspect in the actual renderer. An imported finished model may be part of the library but cannot substitute for testing creation. Preserve a complete usable object independently of optional nested blueprint/editing history. Reuse immutable geometry across independently placed instances; preserve C3i's mutable-state work if present. If material recovery is incomplete, assign it to 07 rather than implementing general fracture here.

### 01.4 — Botanical geometry preparation

Use the Modular Shared Botanical Geometry proposal. Create a small shape vocabulary and at least a few complete reusable specimen arrangements. Branches, stems, leaves and petals have local geometry and useful attachment locations. Multiple transformed references may form a plant; a patch can group independent plants without fusing physical ownership. Leave wind, species distribution and active deformation for campaigns 04, 05 and 07. Measure shared/prepared geometry costs; do not assume many tiny instances outperform prepared whole specimens.

### Backward/forward obligations and exit

Preserve all existing C3 authoring, runtime placement, geometry/volume, persistence, workshop/mill controls. Establish content identity, provenance and appropriate material bindings; refine geological material IDs in 03, plant recipes in 05, impact/attachment behavior in 07, tool operation in 10. Create the next campaign's stairs, slopes and cabin interior as usable assets.

**Exit gate:** owner accepts a coherent scene and representative asset collection, Codex and owner can create/revise/place representative curved, thin, angular and hollow objects through functional tools, assets save/reopen/render correctly, reuse is demonstrated without another per-object implementation, and remaining tool/fitting gaps have specific registered destinations. Do not postpone the player indefinitely while adding assets or polishing every possible shape.

## 4. Campaign 02 — Player, camera and traversal

**Outcome:** the player inhabits the world as a controllable character, not a flying survey camera with an optional grounded mode.

### 02.1 — Recover Windward's successful behavior

Inspect the old repository's [`Motor.cs`](https://github.com/DeityZeke/Spatial-Engine/blob/781dfc08c578c3c2ff0fc5ab9178723bd967d332/games/Spatial.PlayableWorld/Motor.cs), [`Orbit.cs`](https://github.com/DeityZeke/Spatial-Engine/blob/781dfc08c578c3c2ff0fc5ab9178723bd967d332/games/Spatial.PlayableWorld/Orbit.cs), [`StairTrial.cs`](https://github.com/DeityZeke/Spatial-Engine/blob/781dfc08c578c3c2ff0fc5ab9178723bd967d332/games/Spatial.PlayableWorld/StairTrial.cs), game README and related action/build code. Windward uses a capsule, camera-relative motion, acceleration/braking, floor snap, slope limits, grounded step clearance, buffered jumps/coyote time, crouch clearance, interpolated poses, a swept camera arm and obstacle-aware recovery. It has a stair test covering several gaits, both directions and transitions. Adapt the behavior, not Godot's implementation dependency or its particular numerical tuning. No need to port C# code wholesale.

### 02.2 — Controller and camera

- Third person by default; orbit, continuous zoom into first person and out to a useful distant view. Adjustable sensitivity, preferred drag direction, optional recentering and comfortable pitch. Preserve movement direction during automatic camera rotation.
- Real player identity, body dimensions, position, velocity, facing, interaction reach and authority. Use a kinematic controller initially if appropriate, with explicit gravity, grounded/airborne states and consistent physical units. It must not be a camera teleported onto a height field.
- Walk/run/sprint, crouch with head clearance, jump, fall, land, slope traversal, step climbing, collision against terrain and authored geometry. Use actual swept occupancy/contact queries and support; no invisible meter-cell steps under shaped slopes.
- Camera collision and recovery in cabins, doorways, caves and crawlspaces; presentation interpolation, responsive input and clear aiming. First-person aiming and third-person targeting must resolve the same physical interaction rules. Avoid making exact view or render timing change authoritative movement.
- Basic visible player model, locomotion and tool-holding/interaction animation placeholders with a clear future refinement plan. Retain admin fly mode separately. Add key remapping/settings where useful.

### 02.3 — Permanent traversal and usability course

Use the campaign 01 assets to build flat paths, gradients, steep non-walkable surfaces, stairs of several step heights, small obstacles, rails, narrow doors, slopes transitioning to steps, low ceilings, drop-offs and a cave entrance. Test walking in both directions, jump apex/landing, falling, collision near corners, ground stability, crouch/stand refusal, frame cadence changes, zoom collision and multiplayer reconciliation. Record input-to-motion and frame pacing rather than relying on FPS alone.

### Revisits

01: improve player scale, stair/door/bed/furniture dimensions, targeting, camera-compatible geometry and relevant editor placement tools. Preserve visual quality from actual walking height. 03 must retest all traversal on generated terrain; 06 adds wading/swimming and wet surfaces within supported scope; 07 revisits shared gravity, falling objects, impacts and moving support; 10 adds actual held tools, inventory and contextual use. Do not postpone basic gravity until 07 or require the full rigid-body system here.

**Exit gate:** owner can comfortably walk, run, jump, fall, climb stairs and slopes and switch camera distance in the reference scene and Riverlands. Numerical trajectory/support checks and actual graphical route evidence pass under supported hosting modes. Admin flight remains separate.

## 5. Campaign 03 — Terrain, geology and world creation

**Outcome:** the player can create and explore meaningfully different sized, seeded worlds with coherent natural formations, real material deposits, caves and compatible scalable presentation. This completes and refines our existing terrain work rather than discarding it.

### 03.1 — World definition and creation

Separate geographical extent, feature scale, seed, vertical bounds and recipe version. Expose actual supported settings in a world-creation screen and shared validated authoring interface. Preserve Riverlands as a reproducible 4 × 4 km control. Never silently stretch an existing world or invalidate its historical saves. A small world need not have miniature trees; a large world need not be an enlarged copy of Riverlands.

Audit the fixed 4,000 m application extent, 4 m/1001² atlas, ±2,000 m shader limits, fixed forest tile directories, regional loops, geometry, hydrology, authored locations, network recipe checks and save format. General geology accepts even widths 1,000–64,000 m at the inspected checkpoint, but the regional path is restricted to its reference extent/seed. Remove inappropriate fixed assumptions by responsibility, not search-and-replace.

### 03.2 — World generation and geography

Reuse WQ/GEO terrain work and the 132-formation catalogue. Establish supported recipes for natural regional terrain, island/coastal terrain, mountainous regions, lowland/watershed terrain and a flat creative/testing world. Expand only after each recipe is traversable and useful. Use deterministic, order-independent seeded regional planning, coherent large features and smaller irregular transitions.

- Mountain systems, ridges, slopes, valleys, plateaus, basins, depressions, cliffs, overhangs, escarpments, natural arches, karst, caves, cave mouths, shafts, shorelines, sedimentary layers, fault/fracture relationships and resource seams. Use the prior formation inventory to distinguish existing examples from missing families, not to require every catalogue item in every world.
- Coherent drainage potential, watershed connectivity, natural lake basins, river beds and floodplains; actual moving water is refined in 06. Record which terrain is initially dry, supplied or wet under supported generation rules.
- Biome/habitat/environmental inputs: elevation, slope, substrate, moisture potential, temperature bands and exposure. These guide later vegetation, wind and weather; no need for complete ecosystem simulation yet.
- Editable actual occupied geometry, correct partial volumes, cave connectivity, thin barriers, support and local shape continuity. Preserve prior excavation/strata-space evidence. Author/test cave passages with the actual controller rather than only from flight.

### 03.3 — Geological material library: real substance, not painted terrain

At `08c2bca`, `game/generation/geology.hpp` defines `Rock::{air,soil,sand,gravel,clay,shale,limestone,sandstone,granite,coal,copper,unknown}`. `geology.cpp` contains illustrative density, specific heat and conductivity values, inventory calculations and extraction ownership. Clay and sand therefore already exist as material categories. This is useful but limited; do not assume the catalogue or its property bindings cover all desired gameplay.

Expand the shared material model so geology, loose deposits, ore, crafted material and visual appearance use compatible stable identities. Avoid equating a rock color, biome label, ore content and material type. Do not require every property to be populated with invented precision. Use explicit supported ranges/approximations and missing-data status; document units and source/assumptions when assigning physical values.

| Material family | Candidate starter catalogue | Generation and future use |
|---|---|---|
| Soils and surface sediments | Topsoil, loam, silt, sand, gravel, clay, peat/organic soil, mud as an appropriate wet state or mixture | Surface mantles, river and lake deposits, beaches, marshes, farming and pottery |
| Sedimentary rock | Sandstone, shale, limestone, dolostone, chalk, conglomerate, optional gypsum/evaporite | Layers, cliffs, karst, building stone, lime and plaster |
| Igneous rock | Granite, basalt, andesite, rhyolite, gabbro, obsidian, pumice/tuff where appropriate | Intrusions, flows, volcanic regions, tool stone, contrasting rock forms |
| Metamorphic rock | Slate, schist, gneiss, marble, quartzite | Folded/metamorphic regions, building and decorative stone |
| Mineral resources | Quartz, calcite, salt/halite, sulfur, appropriate clay minerals, selected gems later | Veins, host relationships, glassmaking and chemistry where supported |
| Fuels and ores | Coal, iron-bearing ore, copper ore, tin ore, selected zinc/lead/silver/gold ores or native occurrences as desired | Deposits, veins, host rock, later smelting, alloys and trade |

This is a proposed content catalogue, not a geological claim that all materials occur everywhere or a requirement to write one solver per substance. Prioritize a few representative materials from each relevant family, including the owner's clay, sand, basalt and obsidian. Use coherent host-rock and depositional relationships. Some deposits are mixtures or contain a resource grade; do not treat copper ore as pure copper or basalt as a single mineral. Distinguish solid rock, granular stock, cohesive wet sediment, organic material and later temperature/phase transformations. Where a representation lacks granular or rheological behavior, record it for 06/07/09 rather than faking it.

**Material definition contract:** stable ID and version; appearance independent of physical identity; composition/grade where needed; density or bulk density with porosity/moisture interpretation; appropriate hardness/fracture/cohesion/friction data for future 07; thermal properties/phase relationships for 09; permeability/absorption and fluid interfaces for 06. Only require the fields relevant to demonstrated mechanisms, but preserve extensibility and explicit unsupported states. A color override must not change mass. A generated deposit must have authoritative occupied volume and recoverable identity even before inventory UI exists. Define material admixture and stock transition rules before claiming mixtures. No silent loss or creation on excavation, restoration or generator-version migration.

**Tests:** query mapped samples and layers at known coordinates; compare volumes and mass of representative full/partial cuts; retain receipt identity; inspect cross sections/caves; validate missing/invalid IDs; save/reopen; compare generator order and seeds. Add a geological/material survey and creative testing tool, not full mining progression or backpack yet.

### 03.4 — World size, seeds and scalable presentation (WS1/R9 foundation)

Test actual playable worlds at 1, 2, 4, 8, 20, 32 and 64 km square (progressively bounded by measured resources). Several distinct seeds per supported size; rectangular extents and vertical range probes; 128 km and beyond as controlled stretch experiments, not promised capacity. Include the same local workload across extents and multiple geographical cases. Record rejected combinations and cause. No fake success by relabeling Riverlands.

At a 4 m pitch the naive 8-byte/sample flat atlas grows from ~8.02 MB at 4 km to ~200.08 MB at 20 km and ~2.05 GB at 64 km, before other memory. Avoid allocating enormous flat arrays solely to prove quadratic growth. Measure regional planning, local discovery, cold/warm startup, generation, publication, memory, walking/flight/teleports, edits, saves, reloads and server cost. Retain economical regional summaries and local detail. Investigate existing Far View, realistic terrain generator, PlanetSmith and RealmDive visual references (not verified internals), clipmaps or compatible retained hierarchies, coarse fallback, predictive preparation and local invalidation. Do not assume one particular renderer or hierarchy wins. Maintain logical world versus represented/resident detail distinction.

### Revisits and exit

01: create terrain/rock/material appearance samples and authoring/inspection tools; make geological identities usable in the maker without coupling its palette to physical substance. 02: test slope, stair, cave and collision cases across seeds, world edges and coordinate scales. 04 uses actual geometry for exposure; 05 consumes geology and habitats; 06 returns to drainage, caves, permeability, shoreline and moisture; 07 returns to excavation, granular support, fracture and material recovery; 09 returns to ore/rock phase and processing; 10 exposes collection and backpacks.

**Exit gate:** at least the small, reference and substantial 20 km target have actual playable-world evidence, or an owner-approved explicit limitation with a concrete follow-up and safe tested maximum; multiple seeds and distinct supported recipes function; caves and terrain edits remain coherent; expanded geological material identities and representative deposits are queryable and persistent; local work and memory scaling have been measured. All supported configurations must be honest. Future extreme-distance optimization can remain explicitly scoped if ordinary exploration is viable.

## 6. Campaign 04 — Wind and environmental foundation

**Outcome:** wind is a shared spatial/environmental service that can be queried, observed, altered by appropriate geometry and reused by every subsequent consumer.

Reuse historical wind, dry gully, shelter, air field, gallery, causal scheduling and atmospheric transport experiments. Establish regional wind direction/speed, spatial variation, gusts and a simple local exposure/shelter mechanism. Initial wind may be prescribed and need not solve complete fluid dynamics. Distinguish imposed boundary conditions, authoritative velocity/pressure or exposure, and visual flutter. Define units, direction convention, height and scale, elapsed time, validity and change notifications. Support calm conditions, reversible wind and controlled test presets. Use actual terrain/building geometry for obstructions and openings where supported.

Include an environment clock foundation (day/night and configurable calendar/time scale; preserve physical elapsed time) and basic temperature/humidity boundary information required by 06. Advanced calendar and mechanical timekeeping are revisited in 08–10. Avoid treating a visual weather preset as complete physical conditions. Provide a probe, wind visualization, authorized presets and a permanent exposed/sheltered course using 01–03 content.

**Revisits:** 01 adds wind indicators and foliage preview; 02 tests player camera/movement presentation under wind without arbitrary drift; 03 supplies terrain, valleys, cave mouths and actual obstruction. 05 must add porous vegetation shelter, 06 surface forcing and cloud advection, 07 drag/motion, 08 windmill torque, 09 ventilation and smoke. Preserve these as explicit consumer checks. Do not rebuild a private wind field for each.

**Exit gate:** known wind can vary across world locations, produce measurable shelter and reversal behavior, retain state across time/save, work with no observers and support future consumers through an explicit validated interface. Scope is bounded initial environmental service, not complete meteorology or turbulence.

## 7. Campaign 05 — Vegetation and natural-resource seeding

**Outcome:** the world is naturally populated by recognizable, varied, physically identifiable trees, flowers, grass, weeds and geological surface resources.

### 05.1 — Modular botanical generation

Use the shared assets from 01. Retain tree trunk/roots, primary and secondary branches, twigs, leaf stalks and leaves/needles as a deterministic hierarchy of local geometry and stable attachments. Vary height, thickness, taper, curvature, spacing, orientation, growth form, crown density, leaves and scale according to species. Avoid uniformly random branching and overly dense blocky crowns. Start with broadleaf and conifer; add other species as content using the same mechanisms.

Herbaceous plants may contain one stem, several genuinely shared stems, basal rosettes, runners, leaves, flowers, buds, petals and seed heads. Distinguish unrelated plants in a patch from a connected plant/colony. A bulb is not automatically a flower head. Use thin shaped geometry; derive finer leaf details when economical. Preserve physical substance, effective mass and applicable attachment properties independently of artistic thickness.

### 05.2 — Placement and resources

Use 03's biome/habitat relationships, soil, elevation, drainage potential, slope, rock type and 04's exposure. Author spatially coherent patches with irregular spacing and mixtures: forest stands, prairie, marsh, sparse drylands, riparian plants, alpine/tundra or coastal cover as supported. Place rocks/boulders and surface mineral resources from the actual geology when appropriate, with explicit ownership of generated objects. Do not double-count a rock as both terrain and a loose object. Deposit distribution is deterministic, versioned and not tied to visibility. Basic growth-stage and succession metadata are useful; actual full biological growth/spreading belongs to a later scoped ecology campaign unless necessary for the current playable result.

### 05.3 — Wind and rendering integration

Use 04's shared wind for coherent sway, gust response, flexible branch/leaf presentation, vegetation resistance and bounded windbreak feedback. Separate presentation-only flutter from authoritative force/contact/damage. Test exposed and sheltered stands, wind reversal, mixed patches and retained visibility. Establish shared geometry, instance batches, prepared twig/branch clusters and coarse tree/canopy silhouettes as measured beneficial. Compare the existing prepared whole-tree library; do not flatten every plant into thousands of runtime instances by default. Preserve stable IDs, sparse changes, repeatable seeds, and existing WQ9–11 harvesting/foliage evidence.

### Revisits and exit

01: finish reusable leaves/petals/stems, species/patch tools and visual quality; 02: test vegetation collision/clearance and player view; 03: improve habitat and geological distributions, scalable world preparation; 04: refine porous vegetation wind effects. 06 returns to shorelines and soil moisture; 07 returns to structural attachment, exact cuts, felling and persistent debris; 08 returns to air/water resistance; 09 returns to combustion/moisture; 10 uses actual resource collection and later planting/growth.

**Exit gate:** owner explores several seeded habitats with coherent plant and rock distribution, modular reusable species/patch recipes, persistent stable identities, visible wind response and measured supported shelter, appropriate near/far presentation and acceptable costs. Do not require full tree fracture or ecology before moving to liquids; preserve those named obligations.

## 8. Campaign 06 — Liquids, clouds and localized weather

**Outcome:** an environmentally coherent water cycle and reusable liquid transport capability operating in ordinary worlds. Complete the agreed water scope before broadening into general rigid-body physics. The fluid itself must already respect its own mass, gravity, weight, hydraulic head, momentum and applicable energy accounting; dynamic-solid coupling is refined in 07/08.

### 06.1 — Reuse and integrate liquid owners

Audit WATER/HYD inventory, finite reservoirs, basins, pipes, falling reaches, delayed wheel transit, terrain pools, ridge/backwater, Dry Fork, Crown spill, wet chamber, cap water, connected catchment and W6d/W6e controls. Existing alternatives have different momentum assumptions; select by actual supported workload and preserve the controls. Avoid a new unrelated water simulator.

- Full and partially filled cells/regions, real liquid volume and density, finite inventory, gravity-driven transfer, accumulation, equilibrium, flow, pressure/head, discharge, falling streams with in-flight quantities, overflow, runoff, boundary export and reversal.
- Coherent terrain and container geometry, edited barriers, actual apertures, thin walls, caves, shafts, spillways, connected basins, multiple active reaches/catchments, displacement within supported geometry, shoreline changes and receiving capacity. Independent regional retirement/restoration with obligations retained or explicitly waiting if authority is unresolved.
- Creative liquid tools: place a finite full block/volume; add/remove a defined amount; create a source with explicit finite reserve, prescribed rate or authorized unlimited external supply; create drains with explicit sink accounting. A full cell is not an infinite source. Never replenish unnoticed because the camera returns. Natural springs/rain and ocean boundaries have explicitly modeled supply/boundary conditions.
- General compatible vessel collection/transfer/return through the material ledger; basic controlled transfers are necessary now, full backpack/UI later. Preserve mill receiver and workshop cistern transfers.
- Fluid definitions: density, viscosity or supported effective resistance law, temperature dependence where relevant, surface/phase properties only where supported. Demonstrate water and a slower/higher-viscosity honey-like liquid using the same supported transport mechanism, plus lava and dense mana as explicit parameterized comparison materials. Honey may be temperature dependent; lava needs thermal/solidification work in 09; fictional mana requires authored properties and rules. Do not conflate viscosity with density or substitute a new solver for each name. Document non-Newtonian, compressibility, multiphase and intermixing limitations. Provide independent mass/flow controls at matched head and geometry.

### 06.2 — Wind, weather and hydrological cycle

Reopen deferred I3b: sample wind above the same moving reach; verify wet obstruction, shelter, shore changes, observer independence and restart. Then compare calm, opposing and following wind; account for supported force/impulse, work, dissipation and export before wave refinement. Use 04's environmental information. Avoid a purely decorative wave field where it is claimed to affect physical objects; presentation-only ripples can remain explicit.

- Use a bounded temperature/moisture model for evaporation and condensation initially; later integrate more complete thermal exchange in 09. Track liquid, vapor, cloud condensate and precipitation reservoirs/fluxes without counting water twice. Account for supplied energy or explicit boundary assumptions. Atmospheric moisture is not an independent inexhaustible water source.
- Clouds form, combine or disperse, travel with wind, vary density, produce shadows and supported localized precipitation. Fine cloud rendering derives from coarse authoritative information. A visible wisp need not be a fine numerical cell. Weather can differ between valleys. Include localized rain/storm movement and clear areas, predictable authorized controls, save/load and observer independence. Do not claim full atmospheric circulation, lightning or convection research from a cloud image.
- Precipitation lands on actual world geometry and enters compatible water/soil owners, accumulates, drains or evaporates. Integrate soil permeability/absorption and wetness within a deliberately supported scope; use material identity from 03. Preserve explicit groundwater/reserve limitations rather than inventing a complete aquifer model.
- Surface water rendering: actual levels, flowing/falling water, depth and absorption, shore transitions, foam/ripples where appropriate, underwater presentation. Integrate distant water and cloud coverage with terrain streaming; measure changed scenes. Add rain/wind/water audio observations through existing sound mechanisms where useful.

### 06.3 — Permanent water and weather test worlds

Creative source above a slope; two basins with removable divider; channel to waterfall and receiving pool; porous soil versus rock; confined and vented containers; multiple separated active reaches; cloud drifting across two valleys with rainfall in one and clear sky in the other; a known evaporation/condensation/precipitation ledger; viscosity comparison under matched geometry. Include real gameplay controls and independent numerical expectations. Extend controller for walking/wading/swimming or an explicit safe deep-water policy; owner selects scope and verify it, no invisible teleport as permanent water behavior.

### Revisits and exit

01: liquid assets, containers and creative source tools, wet surface appearance and cloud mood; 02: water traversal, camera and movement; 03: drainage, geology, caves, shoreline and soil; 04: shared wind and moisture; 05: wet habitat and vegetation exposure without full ecology. 07/08 must return to water mass, displacement, impact, buoyancy, dynamic-solid forces and mechanical work. 09 returns to energy-conserving phase change, lava cooling and thermal evaporation; 10 returns to carrying, irrigation and survival use.

**Exit gate:** actual local-world finite liquids flow, fall, settle and exchange material through supported boundaries; distinct liquid definitions behave differently under the same compatible mechanism; measurable regional/local wind and water cycle produce localized weather and conserved or explicitly bounded fluxes; two or more catchments operate and restore; prior terrain/vegetation/controller routes remain usable. More advanced fluid research remains assigned, not open-ended scope.

## 9. Campaign 07 — Physical interaction, gravity, damage and destruction

**Outcome:** the player can strike and reshape actual material, fell trees and subdivide recovered objects; motion arises from actual gravity, mass, support and contacts within qualified limits. This campaign converts the world's material-bearing content into an interactive world, not a new generalized physics research engine.

### 07.1 — Shared gravity and active physical owners

Audit M3/M3e, rigid-body and support controls, moving local frames, compound mass, impact, C1/C2 activity, WQ10/WQ11 timber, existing support queries and C3i's instance modifications. Reuse the actual mechanisms before replacing them. Define gravity consistently with physical units and the player controller; a kinematic character is legitimate if its movement and collision respect the shared gravitational rules. No requirement for the player to be a freely tumbling rigid body.

- Static support and gravity stress/load; activation when support fails or material detaches; actual geometry, mass, center of mass and inertia; suitable linear/angular motion and contacts; friction, restitution and stable settling within supported scope.
- Connect actual world terrain, authored objects and moving assemblies through the existing discovery mechanisms. Ensure collision normals, bounds, material occupancy and rendered transforms agree. Handle support changes, wake-on-change, sleeping and unobserved evolution. Introduce 3D contact/motion incrementally; historical planar motion remains a control, not a claimed complete implementation.
- Recover independently mutable shared object definitions. A local edit to one instance must not modify its siblings. Use sparse differences/local copy-on-write/other appropriate economical representations; verify geometry and material balances. Preserve immutable content and meaningful instance identity through movement, cuts and detachments.

### 07.2 — Tools, impacts and localized damage

Use the axe, sword and hammer/tool geometry authored in 01. Establish basic equipped-tool interaction and visible swings with explicit player reach and authoritative contact. Determine actual hit position, normal, relative velocity, effective mass, relevant tool shape/cutting edge, target material and supported damage response. A sword is not an unrelated special-case damage system. Introduce the appropriate material-dependent mechanism once; retain gameplay policies separately. Use bounded experimental tool motion where necessary without inventing a combat/progression system now.

Apply a localized physical cut/removal, persist accepted geometric changes, account for removed stock, and prevent double recovery. Establish robust authoring/admin tests for a cut without needing a mature inventory. Distinguish a visual mark, removed material, a crack and actual structural separation. When an exact requested arbitrary cut cannot be expressed in the supported shape/subdivision model, reject or approximate explicitly within tolerance; do not claim unrestricted arbitrary fracture from a scripted split.

### 07.3 — Trees as a real structural assembly

Return to the modular plant structure from 05. Implement appropriate branch attachment frames, load-bearing cross-sections, stiffness and failure. Begin with reduced beam/support models and existing mechanics, not full wood-fibre elasticity. Let cutting reduce the supporting cross-section and trigger failure according to supported load/geometry/material conditions, not a fixed hit counter. Account for gravity and applied wind where supported.

- Fell a standing tree with actual cut location and material removal. Preserve stump, trunk and branch lineage; crown hits ground; major limbs contribute to support, bending/breaking and mass distribution; tree rotates/rolls/settles where the 3D solver supports it. Removal of supporting material can wake a settled tree.
- Simplified fidelity may detach/aggregate branches and foliage into accounted debris or stock; never silently delete material merely because visuals vanish. Intermediate branch-contact fidelity is the proposed initial gameplay target; detailed deformation/fracture remains a later bounded extension if not affordable.
- Cut fallen timber at arbitrary supported locations and orientations into multiple meaningful pieces. Exercise partial cuts, non-axis-aligned cuts, split while moving, remaining support, detached subtree identities, energy/momentum inheritance, collision, persistent debris and recovery. Use actual geometry rather than a predefined log-length reward. Record unsupported cutting topology and solver limits.
- Repeat on a material-bearing furniture/rock or construction fixture. Do not build a tree-only implementation that cannot reuse general cutting, support and material operations.

### 07.4 — Physical return to terrain and wind

Extend representative rock, soil, clay, sand and other geological types with supported strength, friction, cohesion, granular or fracture behavior; differentiate actual material state from color. Excavation, removal and support changes must preserve geological identity and accepted quantities. Do not require a full geotechnical simulator. Reuse prior shaped terrain and recoverable parcel operations. Integrate wind drag on physically active plants/objects and contact with standing/fallen material. Initial fluid-solid contact can remain limited; explicitly assign fuller buoyancy, drag and water impact to 08.

### Revisits and exit

01: improve tool handles, cutting shapes, object mutation previews, material definitions and independently mutable assets. 02: shared gravity, player contact, grounded motion, falling and supported moving surfaces; verify camera/aim/swing agreement. 03: actual terrain support, material-specific cuts and persistent excavations. 04–05: wind force, attachment stress, plant structure, crown damage and debris. 06: real liquid mass and occupied geometry as compatible physical input; do not start general fluid-solid mechanics early unless necessary for this slice. 08 completes dynamic forces and machinery; 09 extends damage/transformation with heat; 10 adds ordinary carrying, harvesting and tools.

**Exit gate:** player can cut a tree at a real location, see supported structural failure and settlement, subdivide and recover actual material, edit one shared instance without affecting the other, and use the same operations on at least one non-tree fixture. Material/geometry, support, motion, observer independence and save/multiplayer checks pass. Every missing broader fracture case has a named disposition rather than being hidden by an animation.

## 10. Campaign 08 — Mechanics, forces and engineering

**Outcome:** actual physical objects and machinery interact with the environment and each other, converting forces and motion into useful work. Mechanics is the next default campaign after physical interaction; thermal can be reordered only by explicit owner decision.

### 08.1 — General supported mechanical relationships

Audit DRIVE/RIG/HYD families, M1/M2/M3/M4 trials, windmill, waterwheel, shafts, gears, racks, bearings, winches, grindstone, brakes, clutches, governors, traction, moving supports and finite contacts. Reuse existing numerical owners and their independent controls. Integrate mass/inertia, force, acceleration, momentum, torque, work, friction, rolling/sliding, constraints, supported impacts and drag. Establish useful pushing/pulling of a block by the player through an authorized physical action. Distinguish ideal constraints and reduced machine networks from general contact solving. Add missing relationships only when an actual machine requires them.

### 08.2 — Return to water and wind, explicitly

- Actual displaced volume and buoyancy, floating and sinking objects, water resistance, supported water/solid contact, flow and waterfall impulse, obstruction and dynamic coupling. Preserve water mass, work, energy and momentum within the chosen coupling model; equal/opposite exchange or an explicit external boundary is required where claimed. Use the previous W6e drift-log, guided flotation and moving-leak controls; distinguish reduced drag from fully resolved fluid coupling.
- Shared wind torque and drag on sails, vanes, blades, plants and objects. Windmills use 04's environmental field rather than a private prescribed wind masquerading as the world. Explicitly account for imposed boundaries and feedback scope.
- Preserve finite waterwheel source, transit and receiving reservoir. Connect the physical liquid owner to rotor and shaft; an actual load changes the supported response. Retain the current mills as controls and extend actual world water supply/receiving paths. Do not duplicate water in two numerical owners.

### 08.3 — Mechanical authoring and persistent assemblies

Use Studio and 01's shared geometry/attachments to author a water-powered and a wind-powered arrangement, plus a meaningful work load such as a winch, lift, grindstone or pump. Expose validated placement, constraints, configuration, connection and reset operations. Use physical alignment or explicit typed connections appropriate to the solver; visible sockets must not allow physically unsupported relationships. Create a second distinct arrangement without a new site-specific implementation. Reuse established eight-mill bound and overlapping interest behavior or improve it only where measured needed. No comprehensive industrial builder or vehicle system yet.

Integrate actual mechanical/calendar timekeeping where relevant, including the prior pendulum/clock mechanisms. Maintain distinction between physical time, presentation and configurable calendar progression. A clock should demonstrate the existing mechanism rather than just a UI counter when mechanical operation is claimed.

### Revisits and exit

01: mechanical components and assembly authoring; 02: pushing, moving support, tool handling and safe camera behavior; 03: support/foundations, channels and geological materials; 04: wind loads/feedback; 05: drag and falling-branch interactions; 06: buoyancy, resistance, physical waterfalls, pumps and water exchange; 07: collision, detachment, mass/inertia, constraints and failure. 09 adds material temperature, thermal expansion/phase and heated machinery only where supported; 10 turns machinery into useful workstations and gameplay.

**Exit gate:** player can push supported objects, compare float/sink and drag, operate working wind and water mechanisms connected to actual environmental inputs and a meaningful load, modify supported assemblies and save/restore them. Independent work, force, mass and fluid ledgers plus concurrent installations, observer and multiplayer checks pass. Historical transmission/hydraulic IDs have production routes or justified controlled scopes; remaining general machinery research is explicitly bounded.

## 11. Campaign 09 — Fire, heat, smoke and material transformation

**Outcome:** actual fuel and materials react to temperature, airflow and physical geometry, enabling fire, shelter, heating, melting, cooling and the future crafting disciplines.

### 09.1 — Thermal and atmospheric integration

Audit HEAT/FIRE/AIR/STEP families, R8/R8m and other atmosphere alternatives, thermal radiation, conduction, surface exposure, afterheat, open water, calibrated combustion, forge, condensation and shared-air controls. Reuse the working RiverHearth and existing thermal owners as starting evidence. Do not start from a new particle simulation of fire.

- Material temperature, heat capacity, conduction, radiation, convection and applicable exchange. Heat transfers through actual geometry and material, with documented numerical scope. Retain thermal state when moving, subdividing, returning or merging stock; reconcile the older heated-stock return/reaggregation backlog.
- Fuel, ignition, finite chemical energy, oxygen, combustion products, smoke and heat accounting. Explicitly track relevant external sources/losses. Geometry-dependent enclosure, vents, doors, windows, chimney and wind affect airflow/oxygen/heat through actual supported relationships. Do not confuse a visually closed room with an airtight one.
- Smoke and buoyant flow use appropriate regional/local atmosphere representations. Coarse transport, detailed active domains and visual wisps may differ; physical smoke and heat do not disappear because an observer leaves. Preserve R8m and other candidate comparators, including negative heat-conservation results, before selecting a default. Measure activity, allocations, retained state and restoration.

### 09.2 — Material phases, heat-dependent properties and appearance

Bind 03's real geological materials, 01's authored substances and 06's liquid definitions to appropriate thermal properties. Implement supported phase changes (melting, freezing/solidification, evaporation, condensation, latent heat, cooling), temperature-dependent viscosity/resistance for relevant liquids and material-dependent transformation. Water/ice/steam, lava-to-rock, selected metals and clay/ceramic provide representative examples. Lava is molten rock with composition-dependent behavior; don't treat it as colored water that solidifies arbitrarily. Wet clay drying and firing require explicit state changes and future recipes; do not imply pottery chemistry or metallurgy from a simple temperature threshold alone. Ore is not pure metal; later processing must account for yield, gangue and losses as modeled.

Derive thermal emission/lighting from appropriate state. Red, orange, yellow and white incandescence are distinct from blue oxide temper colors and blue flames. Use calibrated or clearly stylized appearance, preserve the actual temperature separately and never infer physical temperature from arbitrary color. Reuse selective shading, lighting and material appearance from 01; smoke, firelight and hot metal should fit the world atmosphere. Review spatial sound of fire/steam/metal and relevant prior acoustic controls.

### 09.3 — Return to the entire water cycle and shelter

Refine 06's bounded environmental temperature/moisture model through actual thermal and phase accounting. Rain, evaporating water, condensation on surfaces, wet materials, air humidity and clouds exchange relevant inventories; preserve latent heat and explicit atmospheric boundary fluxes. Connect wind and geometry from 04, vegetation moisture/fuel from 05 and mechanical transport from 08. Do not introduce comprehensive climate/ecology in this round. Verify a rain-to-water-to-vapor-to-condensate cycle under controlled conditions and useful localized weather continuity.

### 09.4 — Permanent heat and forge fixtures

Use a real hearth/stove and editable cabin enclosure; vary fuel and vent geometry, then observe heat, oxygen and smoke. Compare open and sheltered conditions in the same wind. Heat a finite piece of metal, measure temperature and work/energy, cool it and demonstrate a supported melt/solidification case. Test clay drying/firing or a bounded material-state control if supported. Preserve the C3 workshop water/pan and repeat fuel supply. No requirement for a complete smithing minigame yet; that belongs to 10.

### Revisits and exit

01: actual material appearance, hot surfaces, fire/smoke art and object/container authoring; 02: exposure and movement near fire/hot surfaces, interaction targeting; 03: geological material thermal/phase data and real fuel/ore identities; 04: shared wind, humidity and ventilation; 05: wood/fuel, moisture and relevant plant material; 06: heat-dependent liquid behavior, clouds and conserved phase changes; 07: hot subdivided/moving material and thermal damage where supported; 08: machinery/containers and relevant thermal interactions without unsupported claims. 10 consumes these capabilities for cooking, pottery, smelting, smithing and survival.

**Exit gate:** persistent real fire/heat/air relationships respond to geometry and wind, temperature and supported phases/material transformations are authoritative, actual water-cycle thermal accounting is refined, and a forge/hearth works in the ordinary game. Preserve numerical controls, report performance and unsupported fidelity, and demonstrate that material definitions rather than unrelated per-object code describe supported variations.

## 12. Campaign 10 — Diegetic gameplay, crafting and survival

**Outcome:** the player can meaningfully live in, use and change the world. Engine capabilities now support actual activities. Do not wait for every theoretical numerical mechanism before developing the first satisfying gameplay loop.

### 10.1 — Core interaction, inventory and progression foundation

Extend 02's controller, animation, targeting and reach with equip/unequip, hands, tool use, pickup/drop, storage, carrying, containers, backpack and appropriate capacity/mass/volume rules. All material-bearing transfers preserve actual lineage and state. An inventory item is not a second copy of its physical stock. Provide meaningful player feedback, tool selection, simple useful HUD, creative and ordinary modes and server-authorized administration. Decide initial survival parameters with the owner: thirst, food, warmth, rest or other needs only when they support a coherent loop. Keep health/combat/progression scope bounded; do not invent RPG systems just because a sword exists.

### 10.2 — Diegetic workstations and tools

| Activity | Reused capabilities | First meaningful gameplay result |
|---|---|---|
| Prospecting and mining | 03 geology, 07 material cutting/recovery | Discover a real deposit, extract its actual stock and carry it |
| Woodcutting | 05 botanical hierarchy, 07 tool impacts/felling | Fell, delimb and cut timber; preserve usable pieces |
| Woodworking and carving | 01 shape operations, 07 subdivision, 08 supports | Use saw/chisel/workbench to make a board, shaped part or furniture |
| Construction | 01 assets/blueprints, 03 terrain, 07 support, 08 attachments | Build a small cabin from actual collected material |
| Water supply | 06 water, 08 pumps/machines | Fill, carry, store and use accountable water |
| Fire making and cooking | 06 liquid/vessels, 09 combustion/heat | Prepare fuel, ignite hearth, heat water or cook supported food |
| Pottery | 03 clay, 01 shape operations, 09 moisture/firing | Collect clay, shape a vessel, dry/fire it and use its actual cavity |
| Smelting and smithing | 03 ore/grade, 07 impacts, 09 thermal/phase | Heat/process ore with accounted yield; shape suitable heated metal |
| Milling/engineering | 06 fluid, 08 power/transmission | Perform useful work on stock with a real connected load |
| Gardening/farming | 03 soil, 05 plants, 06 moisture, 09 temperature | First supported planting/growth/harvesting loop, bounded biological scope |
| Textiles/paper/leather | 01 thin geometry, shared stock/transformations | Candidate later diegetic loops once prerequisite material mechanisms exist |

Workstations should expose the same validated geometric and material operations as development tools, but invoke them through game rules, tools, permissions, material quantities, timing and supported constraints. A loom is an interface to produce an authored textile, not a separate geometry engine; a saw invokes an actual supported cut. A direct editing panel may coexist with diegetic tools as an optional server setting (creative/lab mode always clearly separated from ordinary material-constrained play). Preserve complete usable object data independently of optional nested blueprint history. Add recipes and authored content via supported tools/definitions, not one-off engine code for every item.

### 10.3 — First complete reference game loop

Start in a seed-created world. Walk to a suitable place; identify actual wood, stone and clay resources; collect and carry material; use tools and work surfaces; construct a simple shelter; obtain water; prepare fire/fuel; heat water or food; experience wind/rain and use the shelter; create or repair a useful object; leave and return to the same saved world. Add useful engineering where appropriate (a mill or pump). This is a vertical integration gate, not a requirement to complete every activity in the table before the first playthrough.

Develop actual player-facing affordances, onboarding and sensible inventory UI. Verify actual usability with the owner. Automated gameplay agents should increasingly attempt objectives through normal authority commands, handle rejections, move, collect, deliver, build and operate machinery. They supplement numerical tests and graphical scripts, not replace human enjoyment testing. Use admin controls to reproduce rare and slow conditions.

### Revisits and exit

Revisit **all 01–09**: improve art and authoring from actual recipes; refine controller and camera at workstations; use real terrain/materials; use actual wind and habitat; maintain water/heat/smoke and mechanical relationships; use material-preserving geometry and ownership. When a requested gameplay activity needs a genuinely missing reusable mechanism, implement the smallest extension and return to the activity. Record broader future desires rather than allowing crafting to restart an open-ended engine campaign.

**Exit gate:** owner can complete the reference survival/construction loop using actual common-world mechanisms, without developer-only hotkeys for ordinary actions. Representative activities have verified material continuity, persistence, multiplayer and usable interfaces. Gameplay is judged by actual play as well as tests. This is the first coherent playable game baseline, not a claim of final commercial content or complete ecology.

## 13. Campaign 11 — Expansion, scalability and product qualification

**Outcome:** expand a working game deliberately, rather than indefinitely accumulating unrelated subsystems.

Choose one bounded expansion at a time based on the owner-approved game vision and actual player needs. Candidate directions: broader biome/species content, ecology and growth, farming, industry and machinery, vehicles and moving domains, deeper mining/metallurgy, architecture and construction, exploration, resources and progression, optional magic and fictional materials, audio, UI/accessibility, multiplayer/security and deployment. These are future directions, not prerequisites for every earlier gate. Internet multiplayer requires actual authentication, permissions, encryption and deployment qualification; loopback success is not production security.

Run dedicated scalability/optimization campaigns against real combined gameplay workloads when justified, including the advanced causal scheduler, spatial information alternatives, retained illumination, multiscale presentation, hybrid renderer, GPU resources, SIMD/bitwise work and allocation/memory layout. Preserve negative results. Do not make speculative research the main game loop. Test actual content reuse with a distinct alternate world/package that requires no engine changes for supported features; only then consider automated content-job worktrees/validation/controlled integration. No unattended merges until owner authorizes a trustworthy workflow.

**Revisits:** every expansion names the earlier campaigns it touches and reruns their relevant gates; maintain the reference cabin/terrain/controller/wind/vegetation/water/physics/mechanics/thermal/gameplay scenes. Update the same capability evidence and backlog. Product qualification is a separate owner decision with explicit platform, security, performance and game-design criteria.

## 14. Cumulative integration map — the required return visits

Use this matrix at kickoff and closeout. These are the minimum explicit revisits, not a reason to expand every campaign into all others. If a relevant interaction is not yet supported, record a concrete owning campaign and reopening trigger.

| New campaign | Earlier work to re-exercise or improve | Required combined demonstration |
|---|---|---|
| 01 Art/assets | C3 shared geometry, MVX, material bindings, scene admission, renderer | Reusable scene with authentic authored objects |
| 02 Player | 01 scale, doors, stairs, furniture, authoring; existing authority/geometry | Walk through the actual furnished scene, with camera collision and stairs |
| 03 Terrain | 01 materials/rock assets/terrain tools; 02 traversal; current terrain/forest/render/save paths | Walk through a new seed, cave and shaped slope, inspect actual geological deposit |
| 04 Wind | 01 visual indicators; 02 camera/interaction; 03 actual topography/shelter | Compare exposed ridge and sheltered valley under the same wind |
| 05 Vegetation | 01 botanical shapes, 02 navigation, 03 habitat/geology, 04 wind | Walk through wind-responsive forest and sheltered meadow, with persistent specimens |
| 06 Liquids/weather | 01 containers/visuals, 02 water movement, 03 drainage/soil/caves, 04 wind, 05 habitat | Rain passes through a valley, water collects and flows into a real basin |
| 07 Gravity/destruction | 01 tool geometry, 02 gravity/aim, 03 material/support, 04 drag, 05 hierarchy, 06 water occupancy | Cut and fell a tree, recover pieces, edit a shared object and preserve its sibling |
| 08 Engineering | 01 component tools, 02 pushing/platforms, 03 foundations, 04 wind, 05 drag, 06 liquid mass, 07 forces/support | Real wind/water power drives a load; floating timber and moving objects respond |
| 09 Thermal | 01 material/light, 02 exposure, 03 geology, 04 air, 05 fuel/moisture, 06 phase cycle, 07 material history, 08 machinery | A real hearth/forge responds to vents, wind, water and finite fuel |
| 10 Gameplay | All prior systems and existing authority/renderer/tools | Gather actual stock, construct shelter, supply water, light fire and survive weather |
| 11 Expansion | All affected prior gates | New content or capability integrates into the game without regressing the established loop |

## 15. Outstanding work seed register — preserve what we previously postponed

This is an actionable starting crosswalk, not a completed audit of all historical rows. Campaign 00 must reconcile the actual current repository and map all 232 historical IDs and 64 acceptance IDs, including C3i's new results. Use existing stable IDs as evidence; the proposed backlog keys below are durable management labels, not new engine capabilities. Keep individual deferred questions rather than just vague subsystem names.

| Backlog key | Existing/deferred subject | Primary owner and reopen condition |
|---|---|---|
| B-GEO-01 | Shaped MVX, curve fitting, ramp profiles, mixed resolution, local refinement, intelligent conversion | 01; 07 verifies localized physical edits, later G1 research if fitting is not required for current assets |
| B-GEO-02 | G2/G3 sculpting, per-placement curved cuts, persistent shavings, expensive overlays/private image rebuilds | 01 for authoring, 07 for physical stock and independent damage; compare actual large objects |
| B-MAT-01 | Independent mutable authored instances, material binding, removal/recovery, live placement, pinned content | 00 records C3i result; 01 placement, 07 material lifecycle and sparse changes |
| B-MAT-02 | Heated stock fragmentation/reaggregation and energy-preserving return | 07 stock transitions, 09 thermal obligations; reopen with heated subdivided object |
| B-SP-01 | SX1 signed/address prefix, hierarchical occupancy, implicit positions, lazy evidence, ray/query caching and bit-parallel alternatives | Preserve selected signed coordinates; 03/07/11 reopen at measured discovery/refinement bottleneck |
| B-LAND-01 | Fixed Riverlands size/seed/atlas, rectangular worlds, regional recipes, independent terrain residency | 03; actual world size/seed matrix |
| B-LAND-02 | GEO2 regional seams, arbitrary/rotated/curved cuts, history retirement, cave and strata queries | 03 for terrain/geometry, 07 for actual cutting/support; measure long edit histories |
| B-LAND-03 | 132-formation catalogue, geological material/host expansion and mineral resources | 03 catalogue and representative coverage; 05 surface seeding, 10 extraction |
| B-RENDER-01 | P2 Far View-like retained multilevel terrain, unexpected close misses, predictive preparation, regional detail | 03 first playable scaling; 11 advanced render work if needed |
| B-RENDER-02 | P2e screen masks and sun-aligned masks reduced candidates without reliable total win; retained camera-independent illumination, shared shadow and hybrid traversal | Preserve rejected/opt-in controls; 01 mood/lighting, 03/05/06 relevant visual needs, 11 measured optimization |
| B-RENDER-03 | Distant vegetation silhouettes, repeated plant geometry, coarse canopy, GPU residency/allocations and frame consistency | 05 paired forest controls; 03 world scale and 11 stress qualification |
| B-WIND-01 | Regional wind feedback, dry gully, Skylight Hall and edited shelter; historical air coupling | 04 initial wind; 05 porous foliage, 06 wet obstruction, 08/09 physical consumers |
| B-WATER-01 | I2a–I2d / WQ1–7 spills, connected pools, backwater/reversal, multiple catchments, independent wet-owner retirement | 06; actual connected terrain and two simultaneous reaches; 08 moving body displacement |
| B-WATER-02 | Deferred I3b wind over moving water, impulse/work/dissipation before waves | 06 calm/opposing/following matched reach; 08 actual dynamic object/flow forces |
| B-WATER-03 | W6d dense versus reduced current/storage and tail reflection; W6e drift log, contact/opening and guided flotation | 06 hydraulic representation, 08 buoyancy and mechanical coupling; retain both controls |
| B-WATER-04 | Pipe/irregular tank inventory, finite reserves, tilted vessels, moonpool, reserve recovery/deficit, moving leak | 06 supported stationary liquid scope, 08 moving containers and coupling, 10 relevant gameplay; reconcile formal acceptance IDs |
| B-VEG-01 | WQ9–11 harvesting, caught trunks, grounded timber, persistent foliage, release after support changes; branch contacts and planar motion limitations | 05 hierarchy, 07 3D felling/branch support, 08 fluid/drag interactions |
| B-VEG-02 | Modular botanical shapes and species/patch authoring, narrow needles, crown porosity, stable attachment identity | 01 assets, 05 structural generation, 07 deformation; 11 growth/ecology |
| B-RIG-01 | M3e moving material, split during flight, compound mass, local frames, broader contacts and supports | 07 actual motion and subdivision, 08 general coupling; preserve independent comparisons |
| B-DRIVE-01 | M1/M2/M4 shafts, gears, tooth contacts, windmills, winches, grindstone, traction, mechanical time | 08 common-world machinery; 10 useful work |
| B-HEAT-01 | Enclosure/vent geometry, R8m adaptive mixing discrepancy, smoke/oxygen, heat exchange and restoration | 09 actual thermal/air owner; 04/06 environmental foundations |
| B-HEAT-02 | Melting, cooling, condensation, heated stock and material-specific transformation | 09; 10 processing, pottery and smithing |
| B-RUN-01 | P1 publication: global structural refresh for moving timber, unobserved water capture, foliage regrouping, cold reconnect, roster replacement, Chunk × Chunk AoI | Revisit 03/05/06/07 with real consumer workloads; 11 stress and capacity |
| B-RUN-02 | CausalSchedule advanced compiled dependencies, multirate coupling, persistent workers, phase staggering, cost-aware scheduling | All campaigns preserve deadlines/obligations; 11 dedicated measured research or earlier only on proven need |
| B-SAVE-01 | Historical save compatibility, content version pinning, independent regions, terrain reload reconstruction latency | 00 migration ledger; 01 assets, 03 world recipes, 06 regions, 07 mutable stock; 11 broad qualification |
| B-TOOLS-01 | Studio topology/instance bounds, graphical world placement, nested blueprints, actual authoring and authoring reuse | 01/03/08 by actual content need; 10 diegetic editors |
| B-TEST-01 | Original 137 stations, 42 local routes, eight technical controls; appropriate unified physical paths and diagnostic distinctions | 00 disposition map; each owning campaign integrates relevant existing behavior and preserves useful references |
| B-SOUND-01 | Spatial and material-dependent observation, human listening assessment | 02 steps/contact cues, 06 weather/water, 07 impacts, 08 machinery, 09 fire/air, 10 usability; advanced acoustics later |
| B-TIME-01 | Calendar, physical and mechanical time; independent clocks/acceleration | 04 environment clock, 08 mechanical time, 09/10 relevant consequences |
| B-GAME-01 | First-person/third-person controller, inventory, crafting, survival, construction, resources and diegetic interactions | 02 controller, 07 basic tool/material action, 10 full loop |
| B-QUAL-01 | Complete applicable regression, platform scope, live rendering comparisons, actual load, historical compatibility, qualification and promotion | Continuous; 00 establish checkpoint, each campaign closes owned criteria, 11 product decision |
| B-RESEARCH-01 | PlanetSmith, Far View, UltraSim, RunUO, SpatialLab, Lithium, Svet, Vercidium, Niagara, meshoptimizer, Minecraft/Luanti and other external leads | Keep provenance and experiment dispositions; reopen on named campaign need, no adoption merely from external performance claims |
| B-FUTURE-01 | Ecology, extensive industry, vehicles, fictional resources/magic, reserve/automation scenarios and Internet deployment | 11 or deliberately scoped expansion after 10; maintain explicit future/not implemented status |

For each row add finer tasks where necessary (e.g. split a historical partial result from a missing runtime adapter). The authoritative detailed IDs remain the existing inventory and acceptance catalog; do not create hundreds of duplicate rows describing the same behavior. Link to exact source, previous report, remaining limitation and planned consumer. Preserve failed or superseded alternatives without treating them as missing implementation requirements.

## 16. Cross-cutting engineering and performance discipline

### Runtime and lifecycle

The current project has the important shared authority and local/remote paths. Keep one production application, one headless server, one renderer foundation, common command semantics and independent numerical controls. Add actual runtime UI/settings/return-to-menu, error handling and content admission through the relevant campaigns. Do not reopen settled decisions without evidence. Maintain explicit trust/permission boundaries for creative, developer and ordinary operations.

### Performance budgets and test scenes

Retain nominal 60 Hz authority (16.67 ms interval) and routine 20 Hz publication as starting choices, not an instruction to advance all systems at those cadences. Maintain independent physical time and debt under overload. The long-term 1080p GPU goals on the existing reference hardware (RTX 4070 Ti SUPER) remain approximately 1–3 ms simple terrain, 3–5 ms open landscape, 4–7 ms ordinary forest, 5–8 ms typical combined natural world, 8–12 ms dense stress. These are engineering goals, not demonstrated guarantees. Define full frame, CPU, memory and responsiveness budgets for each actual scene, and measure before selecting a technique. Smaller resource budgets on other hardware require separate evidence.

Maintain a growing suite of reproducible, real-world scenes: art reference cabin; controller course; small/reference/20 km seed worlds; wind shelter course; mixed vegetation; liquid cycle and connected basins; tree felling and shared-instance damage; machinery; forge; complete gameplay loop. Use matched baselines, cold/warm measurements, continuously changing scenes, actual clients and observers; independent numerical controls remain separate. Measure scaling by active workload as well as logical extent and visible detail. Keep frame pacing, preparation latency, save/reload, network bytes and physical debt visible. Optimize based on measured complete costs. Schedule dedicated narrowly scoped optimization only when a workload justifies it; retain unsuccessful alternatives.

### Tools and evidence

At every campaign add the developer operations genuinely required to inspect, reproduce and verify the new behavior. GUI authoring tests create content, not just call APIs; human acceptance checks experience; numerical tests check rules with known answers; reusable bots exercise actual commands and combined workloads. Use isolated worktrees/subagents for bounded nonconflicting tasks and deliberate review. No autonomous content factories or merges without established content validation and owner authorization.

## 17. Project management and documentation — how not to lose work again

Use this roadmap as the single high-level navigation reference after approval. Keep the canonical master design as architecture authority, not a rolling task list. Maintain the following roles, consolidating current documents where appropriate rather than creating parallel conflicting systems:

| Document/record | Role |
|---|---|
| Project overview / README | Current checkpoint, what the player can do, active campaign, next gate, links |
| This master roadmap | Campaign sequence, player outcomes, dependencies, integration gates and explicit future scope |
| Outstanding work register | Durable open/deferred/blocked/rejected/superseded items, source and owner, next trigger |
| Capability inventory and progress matrix | Existing stable behavior IDs and evidence by scope; do not inflate with every new asset |
| Acceptance catalog and status | Existing 64 broader criteria, scope and outstanding verification |
| Current focus (short, one screen) | Single approved campaign and next bounded implementation slice |
| Research register / project memory | Candidate techniques, negative findings, historical decisions and evidence links |

Every open work item needs: stable ID; category (integration, implementation, qualification, research, optimization, future content); source/revision/evidence; what exists; remaining gap; owner campaign; dependencies; explicit completion or reopening trigger; status; latest tested revision. Use statuses `Not started`, `In progress`, `Implemented within scope`, `Verified within scope`, `Integrated and accepted`, `Deferred`, `Blocked`, `Rejected`, `Superseded`, `Not applicable`. A deferred item has a destination; a rejected item retains reason/evidence; a superseded item links its replacement. Neither a passed test nor a menu entry alone closes an entire item.

### Current-focus record template

```text
Checkpoint / branch / version:
Active campaign and bounded work item:
Player-facing outcome:
Historical capabilities and acceptance IDs affected:
Known existing mechanisms and controls:
Necessary earlier-system return visits:
Scope explicitly excluded:
Acceptance tests and owner playtest:
New discoveries entered into backlog:
Blocking limitations / decision needed:
Next work item (only after gate):
```

Codex's work prompts should reference this roadmap and select the next bounded slice, not repeat all future campaigns as current implementation requirements. A report must distinguish completed, partial and deferred work and give actual controls, tests, evidence, limitations and relevant costs. Before another implementation, review whether the slice is accepted or needs follow-through. A future idea should never vanish into chat history, but also should not automatically alter the current objective.

### Phase transition policy

- If a campaign meets its scoped gate, close that scope and move on. New fidelity remains separately recorded.
- If a blocker prevents the actual player-facing outcome, fix it or obtain an explicit owner-approved scope decision; do not hide it in a later milestone.
- When a later campaign depends on a completed one, run the named integration regression. If the older design needs extension, modify its shared contract and verify affected consumers, rather than building a parallel implementation.
- C3 qualification remains an explicit record until its original criteria are met or the owner deliberately revises them with traceable dispositions. No automatic permanent promotion. The new game-first order is not a waiver of unfinished historical work.

## 18. Repository references for implementation and audit

Pinned current repository: [08c2bca](https://github.com/DeityZeke/Spatial_Engine/tree/08c2bca55bb3a64da097f49e3935771d3ab16385). Use actual current revision when executing. The following documents and source paths anchor this proposal:

- [Capability Progress](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/Capability_Progress.md), [Progress Tracker](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/Progress_Tracker.md), [Implementation Status](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/Implementation_Status.md), [C3 Migration](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/C3_Migration.md), [Capability Inventory](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/Capability_Inventory.md).
- [Consolidation plan](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/todo/Consolidation_and_Integration_Plan.md), [Renderer plan](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/todo/Renderer_Development_and_Optimization_Plan.md), [Comparative research](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/research/Comparative_Research_Register.md), [Project memory](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/PROJECT_MEMORY/README.md), [Reference game design](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/Reference_Game_Design.md).
- [Geology type definitions](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/game/generation/geology.hpp), [geology inventory and generator](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/game/generation/geology.cpp), [Terrain Scales](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/Terrain_Scales.md), [Make Voxel Object](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/docs/Make_Voxel_Object.md), [Art Direction](https://github.com/DeityZeke/Spatial_Engine/blob/08c2bca/examples/VOXEL_ART_DIRECTION.md).
- Old [Windward game](https://github.com/DeityZeke/Spatial-Engine/tree/781dfc08c578c3c2ff0fc5ab9178723bd967d332/games/Spatial.PlayableWorld) and its movement, camera, stair and action/build evidence. Read-only reference. Use actual current C++ physical geometry and authority.
- Owner's Modular Shared Botanical Geometry proposal; keep in the research register if supplied. The RealmDive devlog and other comparative references are inspiration, not verified source algorithms.

This roadmap is grounded in selected current and historical source/documentation inspection and the owner-approved design discussion. It is not an exhaustive source audit or independently executed benchmark suite; Campaign 00 reconciles current C3i, all historical IDs and unresolved documents before implementation. Proposed catalogue content, supported world-size targets, campaign gates and ordering decisions remain subject to owner review. No repository files were modified by preparing this proposal.

## 19. The guiding direction

Build the tools and establish the visual language. Give the player a body and a camera. Create the world and the real materials that inhabit it. Make the environment move, breathe and respond. Make its materials and structures physically meaningful. Give the player the means to change it, work with it and live in it.

Every new capability must strengthen the world we already have. Reuse what works, complete what remains, and keep unfinished work visible. We are developing with an engine we have already built, not continually rebuilding a new engine for each feature.

**One Spatial Engine. One coherent game. One cumulative development roadmap.**
