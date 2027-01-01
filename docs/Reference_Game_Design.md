# Reference Game Design

**Current product.** [A Simple Little World](Application_Lifecycle.md) uses one client and one authority. The two reference games in the original design now supply comparison profiles and preserve the scale decision. [Game and content ownership](../game/README.md) describes the implemented boundaries. This direction leaves the master’s guarantees unchanged.

**Companion specification:** revision 0.2 · aligned with master v0.3

**Status:** proposed design; not an implemented or validated specification.  
**Scope:** Proposed sandbox experience, gameplay pillars, progression candidates, environmental agency and optional fictional mechanics.

**Authority:** [Spatial Engine master v0.3](Spatial_Engine_Design_v0.3.md) remains the overarching design reference. This document elaborates its applicable contracts; it does not supersede them. Any new implementation choices, example limits, interface shapes or algorithms here are proposals unless recorded through [Architecture Decisions](Architecture_Decisions.md).

**Master coverage:** [Master §1.1](Spatial_Engine_Design_v0.3.md#11-target-host-games), [Master §1.2](Spatial_Engine_Design_v0.3.md#12-requirements-by-scope), [Master §19.1](Spatial_Engine_Design_v0.3.md#191-spatial-operations), [Master §19.2](Spatial_Engine_Design_v0.3.md#192-game-defined-causes-with-shared-consequences), [Master §19.3](Spatial_Engine_Design_v0.3.md#193-future-resource-dependent-magic), [Master §19.4](Spatial_Engine_Design_v0.3.md#194-source-discovery-and-persistent-effects), [Master §20.1](Spatial_Engine_Design_v0.3.md#201-world-concept), [Master §20.2](Spatial_Engine_Design_v0.3.md#202-gameplay-pillars), [Master §20.3](Spatial_Engine_Design_v0.3.md#203-example-play-scenarios), [Master §20.4](Spatial_Engine_Design_v0.3.md#204-player-feedback-and-accessibility), [Master §20.5](Spatial_Engine_Design_v0.3.md#205-world-scale-persistence), [Master §20.6](Spatial_Engine_Design_v0.3.md#206-persistent-world-generation-and-player-agency).

## 1. Vision and status

The reference game is an open-ended persistent sandbox in which players survive, build, engineer, explore and reshape a reactive world. It demonstrates the engine's capabilities, but its mechanics are optional for spatial-only hosts. Follow the [platform and multiplayer direction](decisions/Initial_Project_Direction.md). Title, camera, progression tree, combat model, final game extent and narrative remain open. The [reference integration plan](todo/Consolidation_and_Integration_Plan.md) targets a 4 km × 4 km terrain for comparisons. The current [beam and water trials](../games/clearing/README.md#drifting-timber) run in separate fixtures.

### Playable world goal

The [clearing](../games/clearing/README.md#try-the-cabin) tests part of this goal in a windswept cabin beside a stream. The [reference world](todo/Consolidation_and_Integration_Plan.md) starts with terrain and will need its own tests for these interactions. A player walks from exposed ground into shelter, places a torch, lights a fire and notices smoke collecting overhead. Opening a window and a door can create a draft. Building a chimney with a supply of fresh air can clear the breathing zone. Blocking it can make the room hazardous again. The player can experiment with the shape and height of openings, move fuel and extinguish or accidentally spread fire.

[Air Lab](../games/clearing/README.md#air-lab) lets a player try the same intervention in three simultaneous histories. The player may lift an ordinary panel, examine individual inward and outward transfers, and replace it. Use an opening's local directions for visualization. Net exchange alone hides counterflow. Switching views leaves each history intact. Older saves continue with their original pair.

In [Terrain](../games/clearing/README.md#terrain) the player can open a gully roof, stand beneath it, reverse the wind and return the original piece. The same save can retain a distant running cascade. The [separate limestone trial](../benchmarks/results/Rock_Site.md) lets the player change a spillway by removing a measured wedge of stock. The two experiments explore the consequences of a cut at different geometric resolutions.

[Sliding panels](../games/clearing/README.md#adjustable-openings) let players compare two openings with the same area at different heights. Moving a shutter changes material exposure and the remaining air passage together. Report both crossing directions when a single band has opposing streams. The presets only place panels. They do not select a flow or fire response.

[Cold setup](../games/clearing/README.md#construction-materials) lets players repeat a design with different materials. They can compare a stone enclosure and a metal-lined shaft or single out one panel over the intake. Preserve panel identity through live changes. Keep the bulk material properties separate from visual finish and from the resulting draft.

Extend the same place outdoors. Leave a bucket in the rain, fell trees and feel the wind change, sail through the lee of the forest and out into a gust. Follow a swollen stream into a flooded cave. Divert the river, revisit drying fields, then restore the flow and watch recovery. Build up to dust storms, wildfires, firestorms, severe thunderstorms, tornadoes and hurricanes through [environmental interactions](Environmental_and_Resource_Systems.md#emergent-world-scenarios). The player should be able to discover these effects through construction, weather and resource changes that the designer never scripted as a sequence.

The [voxel scale study](../examples/voxel_scale/README.md) compares the owner's four candidates for everyday objects. The game resolution remains undecided. The engine's minimum supported scale and each simulation's spatial and temporal resolution remain independent.

The experience should reward reasoning about connected systems rather than memorizing one-off interactions. A door affects air, heat, smoke, light and sound. A lake is a resource, not only an image. A player can change the environment with an irrigation network or a fictional spell, and those consequences persist. Believable effects and controllable difficulty take precedence over scientific exactness.

### Tactile discovery

The owner's Myst-inspired direction emphasizes physical controls, logical machinery and sensory feedback. Let a player form a hypothesis, manipulate a lever or damper, then see, hear or feel what changed. Control positions, stored heat and other physical consequences should persist. A player should be able to read the world with diagnostics hidden. Preserve opportunities for unintended uses such as [sending smoke signals](../PROJECT_MEMORY/Emergent_Play.md).

A future demonstration is cooking an egg on a cast-iron range. Load fuel, adjust the draft, watch the fire and listen for the pan to sizzle. Move the pan to a cooler part of the range or stop feeding the fire and discover how long the iron stays hot. Let smoke, ventilation, fuel, thermal contact and cooking history determine the outcome. The egg's irreversible change needs its own model. The [Forge](../games/clearing/README.md#forge) demonstrates reversible melting and visible heat. The [range](../games/clearing/README.md#boil-water) now boils measured water. Use the player's ears and eyes as observers. Simulate the environment, sample it at the listener and derive the sound. The pan samples airflow at its own surface even when the player walks away.

### Pixelated detail and natural silhouettes

**“Pixelated, not blocky — a three-dimensional texture.”** The owner's 128 × 128 texture analogy describes the visual density of a surface. It leaves the voxel pitch and storage layout open. A voxel-authored house should read as a handcrafted building at walking distance. A rounded industrial furnace can have a curved body, hard door seams and fine pixel-scale wear. A cut should expose the material inside. Compare these alongside sloped terrain and repeated props with independent damage.

At ordinary viewing distances, aim for a stylized 3D world with natural proportions. Close inspection, cutting and other edits should reveal fine voxel construction. This is a preference for the microvoxel game. The traditional game can share material and lighting studies while retaining its own assets. The engine stays geometry-independent.

- Judge a tree first by its taper, branching curves, irregular crown and gaps against the sky. Check bark and leaf clusters at arm’s length. Treat the clearing's stacked foliage as a temporary proxy.
- Use shaped boundaries for arches, sloping roofs, chamfers, rounded handles and worked stone. Keep a manufactured rim sharp while smoothing the curve around it. Give wood, stone and metal recognizable grain, colour variation and light response.
- Compare soft shadows, indirect light and atmospheric scattering in daylight, haze and firelight. Keep silhouettes readable through the weather.
- Start with nominal 8 and 4 mm comparisons in the [asset experiments](research/Voxel_Assets_and_Damage.md). Compare local refinement, shaped boundaries, surface normals and derived surfaces at matched views before paying for finer material storage everywhere. Retain the 2 and 16 mm controls.

Keep editable material and physical geometry independently addressable. Repeat the same cuts, collision, containment, inventory and atmospheric checks with presentation optimizations enabled and disabled. A change to a visible surface alone must leave authoritative results unchanged. Flag intentional physical edits separately.

### Two reference games

Use the [microvoxel](../games/microvoxel/README.md) and [traditional 3D](../games/traditional_3d/README.md) games as independent consumers, test beds and showcases for this sandbox design. Each can choose its own content, controls, presentation and capability subset. They share the spatial engine and comparable scenarios. A custom game runtime can integrate its own renderer, destruction, audio and physics through the [host boundary](Spatial_Engine_Design_v0.3.md#211-integration-boundary). Keep reusable services out of game-specific code and game rules out of the foundation.

**Proposed first shared scene.** Face a wall with a square opening and a sliding shutter. Start closed, open it, then close it again. A player aiming through the centre should hit the shutter, see a target behind the opening, then hit the shutter again. Aim just inside the jamb to check a narrower gap. Retain the original closed view while editing. Run the same script headlessly before adding presentation.

Build the wall from editable cells in one game and conventional assets with explicit query surfaces in the other. Then slide a mesh shutter across a voxel opening in the same world. Compare world-space hits, identity and revision under equivalent conditions using the [verification fixture](Verification_and_Benchmarking.md#shared-opening-fixture). Later, add a sealed pane and test air, light and sound separately where supported. The two games need no identical assets or rendering pipeline.

## 2. Gameplay pillars

| Pillar | Player experience |
|---|---|
| Reactive survival | Shelter, warmth, water, breathable air, exposure, light and smoke matter. |
| Construction and engineering | Build walls, barrels, reservoirs, dams, pipes, factories, vehicles and independently moving structures. |
| Industrial automation | Collect, route, store, transform and consume resources; design networks with bottlenecks and capacity. |
| Environmental agency | Deforest, restore, irrigate, flood, drain, divert or shelter land; observe long-term effects. |
| Elemental/magical interaction | Use items and spells as legitimate sources of environmental change, with optional environmental resource costs. |
| Discovery and systems mastery | Combine existing mechanics to invent solutions; inspect and learn the world's cause-and-effect rules. |

### Proposed player loop (not finalized progression)

Observe environmental conditions and find resources → create shelter/tools or select a source of change → build or operate a system → observe physical and logistical consequences → adapt, expand or restore the environment. Over time, settlement and industrial networks make distant resources relevant. The player should be able to accomplish objectives using several valid strategies rather than a mandatory recipe for every situation.

| Example objective | Several possible approaches |
|---|---|
| Keep warm | Insulation, shelter from wind, fire, warmed material, a heat-emitting item. |
| Supply water | Rain collector/gutter, stream diversion, reservoir and pump, optional water magic. |
| Remove indoor smoke | Roof vent, open door, chimney, powered fan, source reduction. |
| Automate production | Conveyors, buffers, splitters, power generation, fluid supplies and storage. |
| Recover dry land | Irrigation, soil retention, suitable plants and windbreaks; account for climate and time. |

These are scenario proposals, not a finalized quest system or guaranteed success from any one action.

## 3. World state and environmental agency

A procedural world may begin with regional climate, terrain, watersheds, vegetation suitability, resource budgets and coarse settlement facts. Unresolved detail can be generated consistently when needed; established changes persist. Faraway factories, reservoirs and ecology advance under declared causal obligations even if not rendered. Host rules define in-game time scaling, offline advancement, progression, difficulty and restoration speed. Revisit a place to see consequences, not regenerated pristine terrain.

Local feedback should be intelligible: a forest creates shade and wind resistance; its removal changes those conditions; moisture and plant growth respond over time. A downstream village can be affected by an upstream dam. Drought/desertification and restoration are conditional on climate, moisture, drainage, soil, salinity and vegetation. Do not make every ecosystem collapse from a single edit, or every desert instantly green from a bucket of water.

Closed-world water accounting with atmospheric recycling is the intended reference-world policy. Resource repair is a resilience feature, not a player-facing source of free water. See [Environmental and Resource Systems](Environmental_and_Resource_Systems.md) for the exact safeguards and [Interaction Contracts](Interaction_and_Simulation_Contracts.md) for persistence and causality.

### Calendar and mechanical timekeeping

The provisional default for the reference world is **Normal at 10×**. **Fast at 24×** is the second primary profile. Durations below assume uninterrupted real-time playback.

| Profile | Physical seconds per game minute | Physical time per game day | Minute hand revolution | Hour hand revolution |
|---|---:|---:|---:|---:|
| Normal 10× | 6 | 144 min | 6 min | 72 min |
| Fast 24× | 2.5 | 60 min | 2.5 min | 30 min |

Use the [calendar mapping](Interaction_and_Simulation_Contracts.md#calendar-mapping) for dates, sun position, seasons and explicitly designated ecological processes. Machinery, gravity, water transport, heat exchange and combustion continue to use physical seconds. Pausing, changing playback speed and choosing how often to run a solver are separate controls. The [headless reference](../benchmarks/results/Calendar_Pendulum.md) leaves the current clients' day and night controls intact.

The proposed [clock tower](todo/Mechanical_Physics_and_Engineering.md#7-emergent-play-the-working-clock-tower) should keep time through a pendulum, escapement and finite drive. A one-RPM reference shaft would need a 6:1 reduction for the Normal minute hand or 5:2 for Fast, followed by a 12:1 reduction for the hour hand. Changing the calendar leaves the physical clock running at its existing speed. Matching the new rate would require changing the gearing and resetting the hands. First test timing, interruption, restart and energy delivery on the bench. A compact grandfather clock can later test the same mechanism at smaller dimensions.

## 4. Core play scenarios and feedback

| Scenario | Player actions | Observable response | Main capabilities |
|---|---|---|---|
| Early shelter | Build cabin, light fire, open/close window, place rain collector | Heat, smoke, light and sound change; exposed collector fills; shelter reduces wind | Geometry, thermal, combustion, aerosols, air, hydrology, propagation |
| Hydraulic workshop | Construct irregular tank, connect occupied pipes, valve and lower reservoir | Correct water levels, head-driven transfer, retained pipe contents, leak/runoff | Capacity, pressure, transport, ledger |
| Factory/smeltery | Supply ore, water/lava, energy; split/merge items and manufacture | Visible throughput, buffers, waste heat/exhaust, backpressure | Logistics, manufacturing, electrical, environment |
| Mobile construction | Build vehicle with fuel/water tanks, cabin, machinery, then move and rotate | Independent local frames, liquid surface follows gravity, external wind, persistent leaked water | Domains, transport, moving containers, atmosphere |
| Underwater base | Construct air chamber and moonpool, operate pump/compressor, breach hull | Gas/liquid pressure balance, flooding/venting, changed audibility and light | Mixed phases, pressure, topology, propagation |
| Watershed engineering | Dam/divert stream, clear or plant trees, irrigate dry land | Flow, soil moisture, shade, local exposure and growth evolve | Weather, runoff, ecology, causal advancement |
| Elemental interaction | Carry warm sword, fire ice arrow, cast fire wall/water ball | Shared thermal, phase, combustion and moisture effects where permitted | Influences, transactions, magic rules |

A minimal game configuration can present ordinary campfires and pipes. Enabling richer modules should add genuine interactions without requiring special code for every pair. Teach players with visible fill surfaces, smoke movement, light leakage, sound muffling, wind/vegetation cues and clear machine/blockage states. Numeric meters and overlays are optional; offer interpretable pressure, capacity, flow and resource availability where helpful.

## 5. Construction and industrial gameplay

The [wall trial](../games/clearing/README.md#removable-wall) gives a single village component two uses. Reusing the west panel as a cover for the bucket leaves a walkable breach and exposes the cabin to crossflow. The same action can help one goal and hinder another. The trial uses fixed placements, explicit inspection viewpoints and an initially smoky room to make those tradeoffs easy to investigate.

Player-built geometry defines capacity and boundaries. Custom reservoirs may hold configured fluids such as water, honey or lava; connectors, valves and pumps form networks. Ordinary pipes physically contain fluid, conveyors move discrete items with spacing, and configurable tubes can carry permitted items/fluids. Splitters, mergers, storage, consumers and manufacturers use common routing and transfer constraints. Engines, windmills, waterwheels, solar generation and batteries provide candidate energy systems. Bare and insulated wires obey the selected circuit and connection policy.

Example: rainwater collected from a roof feeds a reservoir; wind power drives a pump to an elevated tank; a smeltery uses water and materials, warming the workshop; ventilation removes smoke. Loss of wind stops powered supply but does not delete water already in pipes. Freezing, fuel availability and output congestion are solvable problems rather than arbitrary scripted shutdowns.

Optional compact/shrink technology can change effective item occupancy while retaining identity and original properties. It may provide a fantasy or advanced technology progression; no setting or unlock mechanism is selected. Full transport semantics are in [Industrial Transport and Networks](Industrial_Transport_and_Networks.md).

## 6. Items and magic as sources of change

An item, projectile, spell, machine or natural source may publish a spatial influence with shape, location/frame, strength, falloff, orientation, duration, budget and relevant occlusion. Contributions already emitted remain in their owning world state. Natural and fictional sources use the same environmental systems; a spell need not be physically possible, but its declared consequences are consistent.

| Example | Game-defined rule | Environmental consequence |
|---|---|---|
| Fire sword | Emits heat while carried/equipped | Warms its bearer, heats surroundings and may affect ice or eligible fuel. |
| Ice arrow | Removes heat and requests freezing or configured conjuration | Ice occupies space, changes material/boundaries and can obstruct flow. |
| Firewall | Initial mana sustains source; later mana or environmental fuel required | Heat/light, updraft, smoke and possible spread through dry vegetation. |
| Water ball | Extract available liquid, fog or vapour; optional conjuration | Local water is debited, projectile has declared contents; moisture availability matters. |
| Rain spell | Transfer water from atmosphere/reserve or explicitly create it | Precipitation collects in reservoirs, wets soil and affects ignition. |
| Silence field | Change acoustic transmission/source rules | Changes audibility without requiring airflow or light changes. |

Resource-dependent magic is an optional future direction. A water mage in mist may gather more existing water than in a dry desert; repeated extraction depletes accessible moisture. The designer may permit only manipulation, use mana for conjuration, or choose a hybrid. Query available resources with evidence, reachability and filters; reserve them before consuming. An inaccessible region is not free water. Extraction may also exchange thermal energy in a richer model. Exact mana costs, maximum radius and spell progression are open.

A firewall on stone expires when its finite magical supply ends unless continuing energy or fuel is provided. Dry grass can ignite and persist after the source disappears; wet grass may resist. Magic-created quantities are authorized sources, not accidental deficits. Effects remain subject to module availability and game balance. The master does not require real-world chemical fidelity or automatic availability of every spell.

## 7. Player-facing controls, fairness and persistence

Offer simulation complexity and survival difficulty settings separately from rendering/audio quality. Module presets should explain what effects are active and what fallbacks apply. A heat overlay, tank meter or diagnostic recorder cannot change authoritative evolution by its passive use. A player action or automated controller is an explicit world input. Rendering may interpolate water surfaces and item positions without inventing quantities. Keep warnings and feedback understandable: insufficient fuel, blocked output, empty source, full tank, unsafe pressure under game rules, missing connection or unavailable information.

Established player modifications, unique items, stored resources, pending deliveries and ecological consequences survive save/load and absence of observation. Plan for server authority even when initially running locally. Game-day length, offline simulation, region activation, replication and cross-platform determinism need explicit design choices. A developer may deliberately accelerate ecology but must maintain the declared causal relationships.

## 8. Reference prototype milestones

The [village](../games/clearing/README.md#walk-the-village) now exercises twenty cabins in both games. Leave a pan heating, alter ventilation in a second house and return to compare their histories. Plot selection provides local controls. All twenty advance in a shared step regardless of player position, with independent indoor inventories and shared outdoor smoke. Each range now supports [movable vessels](../games/clearing/README.md#collect-and-reuse-water). Catch drips at one house and leave a vessel out in the rain at another. Refill a [gravity-fed tank](../games/clearing/README.md#gravity-fed-tank), adjust its valve and try intercepting the stream. It has no resident AI, economy or streaming.

1. **Cabin test:** build/edit a room, toggle atmosphere/thermal/aerosol modules, open vents and compare observable effects.
2. **Water test:** fill arbitrary reservoirs from rain, connect primed pipes, transfer and spill water; validate reserve policy.
3. **Industry test:** automate basic production with buffers and power, then block output and verify persistence.
4. **Mobile and underwater tests:** rotated barrel in vehicle; cross-domain leak; trapped-air moonpool.
5. **Regional test:** change water routing and vegetation, observe gradual response with bounded world advancement.
6. **Optional magic integration:** reuse sources/transactions for warm sword, freezing, firewall and water extraction.

This is a proposed demonstration order within the master roadmap. Use shared technical [acceptance scenarios](Verification_and_Benchmarking.md) and [environmental comparisons](Verification_and_Benchmarking.md#environmental-comparisons) to verify these experiences. Avoid extending gameplay scope before the underlying contracts pass. Art, setting, narrative, progression, rules and difficulty remain open.
