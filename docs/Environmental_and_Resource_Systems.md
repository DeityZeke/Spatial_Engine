# Environmental and Resource Systems

**Companion specification:** revision 0.2 · aligned with master v0.3

**Status:** proposed design; not an implemented or validated specification.  
**Scope:** Physical and environmental module responsibilities, resource conservation, fluids, light and spatial sound.

**Authority:** [Spatial Engine master v0.3](Spatial_Engine_Design_v0.3.md) remains the overarching design reference. This document elaborates its applicable contracts; it does not supersede them. Any new implementation choices, example limits, interface shapes or algorithms here are proposals unless recorded through [Architecture Decisions](Architecture_Decisions.md).

**Master coverage:** [Master §9.1](Spatial_Engine_Design_v0.3.md#91-distinct-concepts), [Master §9.2](Spatial_Engine_Design_v0.3.md#92-containers-and-occupancy), [Master §10.1](Spatial_Engine_Design_v0.3.md#101-world-resource-ledger), [Master §10.2](Spatial_Engine_Design_v0.3.md#102-resource-lifecycle-and-reserve-policy), [Master §10.3](Spatial_Engine_Design_v0.3.md#103-audit-semantics), [Master §10.4](Spatial_Engine_Design_v0.3.md#104-redistribution-strategy), [Master §10.5](Spatial_Engine_Design_v0.3.md#105-availability-aware-reconciliation-and-correction-durability), [Master §15.1](Spatial_Engine_Design_v0.3.md#151-climate-atmosphere-and-wind), [Master §15.2](Spatial_Engine_Design_v0.3.md#152-thermal-and-material-exchange), [Master §15.3](Spatial_Engine_Design_v0.3.md#153-water-cycle-moisture-and-weather), [Master §15.4](Spatial_Engine_Design_v0.3.md#154-combustion-and-aerosols), [Master §15.5](Spatial_Engine_Design_v0.3.md#155-ecology-and-land-change), [Master §15.6](Spatial_Engine_Design_v0.3.md#156-shared-secondary-consumers), [Master §16.1](Spatial_Engine_Design_v0.3.md#161-settled-liquids-and-irregular-containers), [Master §16.2](Spatial_Engine_Design_v0.3.md#162-hydrostatic-pressure-and-flow), [Master §16.3](Spatial_Engine_Design_v0.3.md#163-pipes-contain-actual-resources), [Master §16.4](Spatial_Engine_Design_v0.3.md#164-rain-collection-runoff-and-surface-flow), [Master §16.5](Spatial_Engine_Design_v0.3.md#165-mixed-phase-spaces-pressurized-rooms-and-moonpools), [Master §16.6](Spatial_Engine_Design_v0.3.md#166-moving-and-destructible-containers), [Master §18.1](Spatial_Engine_Design_v0.3.md#181-light-as-simulation-data), [Master §18.2](Spatial_Engine_Design_v0.3.md#182-3d-spatial-sound).

## 1. Scope and module integration

This document defines the environmental behaviours and resource invariants required by the reference-world capability profile. It is not a mandatory physics stack for spatial-only hosts. The runtime and typed topology are defined in [Interaction and Simulation Contracts](Interaction_and_Simulation_Contracts.md); information support and adaptation are defined in [Spatial Information and Representation](Spatial_Information_and_Representation.md). Industrial path routing and manufacturing are detailed in [Industrial Transport and Networks](Industrial_Transport_and_Networks.md). The host controls visuals, audio, balance and fictional input sources.

### Module catalog

| Module | Publishes / owns | Cheap baseline | Optional interactions |
|---|---|---|---|
| Climate | Ambient temperature, seasonal/day cycles, background humidity | Procedural geography, elevation and time functions | Weather, vegetation, water bodies, light |
| Atmosphere / wind | Air velocity, gas inventory, pressure or pressure perturbation | Constant/procedural wind, drag and gusts | Buoyancy, pressure exchange, rooms, thermal, terrain |
| Thermal | Energy, medium-specific temperature | Source falloff, lumped exchange | Conduction, convection, radiation, phase changes, material storage |
| Moisture | Atmospheric vapour, surface wetness, soil moisture as configured | Local reservoirs and evaporation | Wind, humidity, heat, infiltration, transpiration |
| Weather / precipitation | Rain/snow rates, cloud influence | Regional procedural weather | Moisture transport, condensation, hydrology, sunlight attenuation |
| Hydrology / liquids | Water or other fluid mass, stage, depth, flow | Containers, level curves, directed runoff | Pressure networks, flooding, infiltration, erosion, phase changes |
| Combustion | Fuel consumption, heat, gases, light/emission events | Timed or fuel-driven fire | Oxygen, wetness, heat-driven spread, wind, aerosols |
| Aerosols / suspended matter | Smoke, dust, fog droplet or pollutant mass | Rise, diffusion, decay/deposition | Airflow, rain scavenging, optical attenuation, inhalation |
| Ecology | Vegetation cover, biomass, growth state | Suitability from climate/moisture | Soil, nutrients, light, water uptake, wind resistance, fire |
| Light | Incident light, visibility, optional spectral/directional data | Ambient + local sources | Geometry, smoke, clouds, materials, plants, solar panels |
| Acoustics | Source events, audibility, paths, frequency bands | Distance attenuation | Occlusion, portals, reflection, medium and structure transmission |
| Electrical / power | Voltage, current, power, energy storage | Supply-demand graph | Wind/water generation, wire heating, pumps, motors, solar |
| Logistics | Item occupancy, batches, arrivals | Graph/path transport | Filters, splitters, congestion, item properties, storage |
| Manufacturing | Process state, resource transformations | Timed recipes | Power, heat, fluids, waste, process conditions |
| Gravity / force provider | Gravity or effective acceleration field | Host constant gravity | Moving domains, artificial gravity, buoyancy, runoff |
| Gameplay/custom fields | Threat, scent, visibility, radiation, mana, etc. | Analytic or coarse fields | Any registered inputs, propagation and resource rules |

The catalog identifies candidate responsibilities, not permission for overlapping modules to own a resource twice. Choose one authority for each accounted inventory (e.g. atmospheric vapour); weather and moisture submit transactions or contributions to that owner. A climate baseline is not local authoritative thermal energy. A fallback must be explicitly identified, and an unavailable authoritative provider is not a disabled module or implicit empty space. The following baseline/richer models are proposals to validate, not claims of physical accuracy or finalized solvers.

## 2. Materials, substances and capacity

Materials describe boundary/physical behaviour (thermal capacity and conductivity, optical and acoustic transmission, permeability, drag, combustibility, absorption, strength where enabled). Substances describe phase, composition, density, viscosity, compressibility and transitions. Resources are tracked quantities or identities with accounting rules; not every resource occupies volume. Define a container by shape, ports, available capacity, permitted payloads and ownership. Containers can be authored, discovered from geometry, fixed, moving, rotated, nested or composed from non-uniform connected regions.

A container separately constrains physical and effective volume, mass, slots, pressure rating, energy storage and throughput. Gas uses the remaining free volume and may compress; liquids may mix or stratify under configured rules. An edit, spill, freeze or resize must retain or move displaced contents under coordinated commit rules. A barrier's wind, water, heat, light and acoustic properties are independent. A thin transparent pane must not disappear as an airflow boundary merely because the wind field is coarse.

### Resource authority and units

| Resource | Conservation target | Recovery or boundary policy |
|---|---|---|
| Water | Mass across phases | Atmosphere, soil, surface water, global reserve |
| Air / gases | Mass by species where modeled | Ambient atmosphere, gas reserve, explicit space venting |
| Thermal energy | Energy, not temperature | Surrounding matter, thermal reserve, radiative boundary export |
| Smoke / particulates | Mass or configured proxy | Air, deposits, transformations |
| Items | Count, type, identity where unique | Inventory, physical drop, explicit recovery storage |
| Electrical energy | Energy through work, storage and losses | Battery, useful work, waste heat, declared losses |
| Mana | Game-defined units | Ambient mana reserve if enabled |
| Pressure, temperature, light level, AI influence | Not independently conserved | Recompute from underlying state or source fields |

Use mass for water across phases, joules for tracked energy, and count/identity for items. Show liquid-water-equivalent volume to players where useful. Pressure and temperature are derived physical states; do not inject arbitrary pressure or temperature into a global reserve. Thermal energy can be redistributed through an explicitly configured heat reserve or environmental sink. Low-cost light/acoustic models may use non-conserved proxy fields. External inputs and permitted fictional creation/removal are explicit accounting events.

### Thermal field example

The [optional solid heat module](../src/README.md#independent-thermal-regions) accounts for energy relative to a fixed reference using explicit material volumes and constant heat capacities. Its prescribed bath records signed export. It has no finite inventory of its own. The movable hearth below uses the cabin layers as a finite medium. [Material transfer](../src/README.md#material-transfer) moves the corresponding energy with a cut. The source records a signed debit and the destination an equal credit. These cancel in the combined budget. Only heater input and bath exchange can change the combined energy in this experiment. Reattachment retires the separate owner and folds its current state and external exchanges into the original owner.

The [fixed-contact heat network](../src/README.md#selective-heat-network) tests selective advancement of equal-capacity stores. The host explicitly supplies all contacts. A store may sleep only after the inputs to its next step stop changing. Pulses always wake the destination, even if bath loss cancels the input exactly. The [plate experiment](../games/clearing/README.md#heat-array) runs separately from the adaptive material and room models.

### Detached material and particle parcels

The [movable hearth](../games/clearing/README.md#stack-the-hearth) uses a second, dynamic contact experiment. Each solid retains its own thermal inventory when it moves. A shared planar patch conducts according to both materials and thicknesses. Losing contact stops that exchange on the next step. Each pair transfers equal and opposite energy, independent of which piece the player picked. The [engine interface](../src/README.md#contact-between-material-owners) currently requires single uniform translated boxes.

#### Harvested timber

The [wood bench](../games/clearing/README.md#cut-and-carry-wood) starts with a squared 0.75 × 0.125 × 0.125 m log. Its dry density of 384 kg/m³, heat capacity of 1,500 J/(kg K), 12 °C starting temperature and 16.8 MJ/kg usable yield are scenario parameters. Total stock is 4.5 kg, 81 kJ sensible heat relative to 0 °C and 75.6 MJ chemical energy.

[Timber](../games/clearing/timber.cpp) reconstructs uniform material for each cut. Sawing separates one section or takes the last one intact. Three further cuts leave four quarters. Validate mass and stored heat through the engine's material transfer operations before publishing the new state. Fixed dimensions and uniform temperature allow compact ownership by cut index after the split. Bench, hand, grate and spent are mutually exclusive. The hand travels with the player and has no independent rigid body.

Burn loaded quarters by ascending index, then starter wood. Apply the accepted energy debit after successful atmospheric advancement. A single reaction spans piece boundaries and shares the oxygen limit. At this fixed yield, remaining mass is remaining chemical energy divided by yield. Of the consumed dry wood, 1% becomes ash and 99% is counted as wood-derived exhaust. The products carry the corresponding initial sensible heat out of the wood inventory. These bookkeeping quantities exclude atmospheric oxygen. Smoke remains a separate tracer. Wood temperature, moisture, ignition, gas chemistry and deposits are not solved individually. See the [balance and depletion tests](../tests/README.md#harvested-timber).

#### Hearth and room exchange

In the playable clearing, one 75 g starter portion supplies 1.26 MJ of usable energy. Each tick starts with lower-layer oxygen and the remaining wood. Limit the reaction to the available energy, including a fractional last step. Use the same intensity for oxygen demand, smoke and heat. The centre pad provides up to 6 kW of the 21 kW total. The movable pieces also absorb part of a 9 kW forward radiant share. The room receives the balance. Moving wood from the rack to the fire preserves the total available energy.

The [surface query](../src/README.md#physical-surface-exposure) removes the supporting ledge and all neighbouring contact patches from the six faces of each stone and plate. The movable solids still conduct across shared faces. The ledge has no evolving thermal state. The pad supplies its own share of the fire. The game rebuilds exposed rectangles after placement and restore, then clips them against the current layer boundary each step.

For each air layer, multiply exposed area there by a common coefficient and the difference between solid and air temperatures. The coefficient is 14 / 0.146484375 ≈ 95.57 W/(m² K), chosen to keep the earlier 14 W/K on one resting stone. It is a game calibration. A supported plate exposes 0.1171875 m² (11.2 W/K). Sandwiching it leaves 0.01953125 m² (about 1.87 W/K). The fixed comparison uses 14 W/K per piece and splits by occupied height, preserving the previous rule.

Use starting temperatures on both sides. Debit each piece and credit the layers with the same signed joules. Stage fuel, solids and rain until the atmosphere succeeds. The [balance check](../tests/README.md#surface-exposure-and-copper) sums fuel, solids, air and wall energy and cumulative net exterior loss including ventilation. Air can warm cooler metal. Covering it then reduces this incoming heat as well as introducing another conductive path. The current open hearth assumes local air beside every uncovered face. Airflow-dependent coefficients and isolated air pockets remain open.

### Direct heating across a gap

In the [hearth experiment](../games/clearing/README.md#shield-the-copper), the fire mouth represents a point radiating uniformly into the forward hemisphere. For each exposed patch, estimate the [visible solid angle](../src/README.md#physical-surface-exposure) using 8 × 8 samples and the other three physical boxes as opaque blockers. Cache this geometry on placement and restore. Thin rack arms have no thermal inventory, contact or occlusion. The ledge masks supported bottom faces. This local visibility model excludes timber, smoke and the wider room.

At full intensity, a piece absorbs 9,000 W times its summed steradians divided by 2π times its assumed absorption (stone 0.90, copper 0.65). Reject placements exceeding the combined radiant budget. Unintercepted and unabsorbed power goes into the room. The atmospheric source gets 21,000 W minus pad delivery and total absorbed watts. Scale all by the same accepted burn intensity, including the final partial step. The [material transaction](../games/clearing/hearth.cpp) adds pad and radiation once alongside signed contact and air exchange.

The shield can get hot, move and warm another piece through contact, air and secondary radiation. Multiple reflections remain open. The visible fire has its own rendering model. The selected coefficients and source shape support a [controlled gameplay comparison](../tests/README.md#radiant-heating) and have no physical calibration.

### Heat from stored energy

The [afterheat trial](../games/clearing/README.md#afterheat) uses the optional [reciprocal exchange](../src/README.md#reciprocal-radiant-exchange) between the four movable solids. Each visible pair transfers net watts `σ K (Ta⁴ − Tb⁴)`, where temperatures are in kelvin, σ is 5.670374419 × 10⁻⁸ W/(m²·K⁴), and K is the bounded mutual area in m² multiplied by both assumed infrared emissivities (0.90 stone, 0.65 copper). This is a single-pass diffuse approximation. It uses the same starting temperatures as contact and air exchange.

Only transfers between participating surfaces are modeled. Energy outside those paths stays with the emitting owner. There is no separate radiative sink for the surroundings. The ledge masks surfaces and the rack arms remain ideal supports. A shield can absorb power, retain it and later become a net source. Switching the flame off stops direct combustion heating while this process continues. Visible lighting stays independent.

#### Combustion and range draft

The open hearth, Forge and range use a common oxygen budget. [NIST Technical Note 2077](https://nvlpubs.nist.gov/nistpubs/TechnicalNotes/NIST.TN.2077.pdf#page=11) gives 13.1 MJ of heat release per kilogram of oxygen as an approximation for common combustibles. Use total chemical power before distributing heat to the air, pad and surfaces. With a fixed reference density of 1.308 kg/m³ for oxygen (ideal gas, 25 °C, 101325 Pa), the 21 kW fire consumes about 1.603 g/s or 1.226 equivalent L/s. Burning 75 g of starter wood over 60 seconds costs about 73.54 L of oxygen. Outside air is 20.9% oxygen. The historical test mode consumed 2,700 L for the same portion.

In the [closed-cabin replay](../tests/README.md#calibrated-combustion), the open hearth draws from room air, which the measured wall inlet replenishes. Closing the door and window leaves that route open. Closing the chimney on an open hearth can instead spill smoke into the room. The open hearth still has an authored lift term proportional to fire intensity.

The [range](../games/clearing/README.md#cast-iron-range) has an enclosed firebox. The sliding shutter exposes up to 0.0078125 m². Measure the slot and the chimney from the current geometry. The two openings carry the same flow, so add their quadratic pressure losses. With equal discharge coefficients the equivalent area is `A B / hypot(A,B)` or zero when either path is shut. Keep the cabin wall inlet, other openings, wind and room pressure in the solve.

The flue uses an estimated temperature rise of 45% of the centre plate's excess over outdoors, with a minimum rise of 25 K while ignition is enabled and zero otherwise. The stack density deficit is rise divided by absolute flue temperature. This approximation holds the pressure forcing fixed through the current step. Cap the oxygen rate at outward flue flow times the starting lower-layer oxygen fraction divided by an assumed excess-air factor of 1.8. Then limit by available wood. Only consumed oxygen is debited. The gas transport step accounts for the air that leaves. Blocking the inlet or flue stops through-flow. With fuel and ignition present the fire can resume as draft returns.

Three iron plates share their sides. The moving skillet base occupies one complete plate. Range joints add 0.00062 m² K/W of experimental contact resistance to the two half-thickness resistances. The ideal comparison keeps the original zero interface term. Air coupling uses 12 W/(m² K) on exposed range faces. Subtract the effective mutual radiation areas from 0.82 times exposed area and exchange the remaining budget against a single black enclosure at the lining temperature. The lining receives the signed energy exactly once. The visible flame and optional sound consume simulation output only.

The pressure model represents one sealed firebox path inside one cabin. Pilot lift, excess air, smoke yield, the oxygen response thresholds, the fixed 6 kW pad share at full power and the film coefficient are experimental. There is no separate hot gas inventory, flue thermal mass, backflow into the firebox or moisture chemistry. Earlier hearth kits retain their original film and radiation boundaries so historical trials stay comparable. Their high temperatures remain illustrative.

#### Open water on the range

**Author the cold object. Simulate the heat. Derive the appearance.** Prefer material distributions and physical interfaces when replacing the prototype asset. Its uniform bodies, authored pad power and visual trim remain approximations. A detailed asset should resolve local temperature before deriving emission, without a painted hot region.

The [range](../games/clearing/README.md#boil-water) starts with a separate 1 kg jug at 20 °C. Each pour transfers 0.25 kg into an open mixed [water pool](../src/README.md#open-water-inventory). Its surface rises by mass divided by 1,000 kg/m³ and the 0.28125 m square interior area. The pan and water exchange heat through that area at an experimental 1,800 W/(m² K). Limit sensible transfer to equilibrium and leave excess heat with the pan at dry-out. Existing bare-face air and radiation losses still approximate the whole pan, including the wet area.

Use 4,180 J/(kg K), a fixed 100 °C transition at nominal atmospheric pressure and 2,257,000 J/kg latent heat. Below boiling the dry-air trial requests 0.00012 exp(0.045 (T − 20)) (1 + √v) kg/(m² s), with T in °C and v the speed in m/s [sampled at the liquid](#listener-wind-estimate). Multiply by the unsaturated fraction at the liquid temperature, using the room vapour density and clamping the result to [0, 1]. Limit the transfer to available energy above the 0 °C reference. At boiling, surplus energy instead supplies latent heat. Both routes feed mass and its sensible and latent energy into the room. The pan’s export counters are cumulative transfers. Do not count them as an additional inventory.

The listener and pan query the same airflow estimate at separate positions. Camera motion and sound settings cannot alter the water balance. Bubbles follow boiling rate. The short drifting mist is a visual approximation of condensed droplets, separate from the invisible vapour export. The [trial](../tests/README.md#open-water) checks mass and energy through movement, extinction, restart and dry-out.

#### Humidity and cold surfaces

In the [range](../games/clearing/README.md#fog-the-window), one mixed vapour inventory shares the 75 m³ cabin with two thermal and smoke layers. Use the volume-weighted room temperature. The [moisture model](../src/water.cpp) divides mass density by saturation density to obtain relative humidity. It uses the [National Weather Service saturation pressure fit](https://preview.weather.gov/media/epz/wxcalc/rhTdFromWetBulb.pdf#page=1) and the [water vapour gas law](https://atlas.niu.edu/nwp/Basics.pdf#page=14). Treat the fit as an approximation around room conditions. Near boiling it only estimates the sub-boiling deficit. Use the fixed transition above for boiling.

The initial air is at 12 °C and 83% relative humidity. Exterior humidity is 83% in dry weather and 98% in rain, at the current outdoor temperature. Each step moves old vapour and its energy outward using the ventilation solve's exchanged volume and imports the corresponding exterior air moisture. The incoming pan transfer is available on the next step. The model retains the pan's reference heat capacity for vapour, with a two-second sensible relaxation toward room air.

The full pane has 2.13 m² of area and 16 kJ/K of dry heat capacity. It exchanges heat with room and outdoor air using experimental film coefficients of 4 and 35 W/(m² K). Compare room vapour pressure to the saturation pressure at the pane. The signed density difference times 0.012 m/s and exposed area determines the wetting or drying rate. Condensation transfers mass and energy to the pane, where the water contributes liquid heat capacity. This releases latent heat into the surface. Evaporation reverses the transfer and is limited by water and available energy. Retracted glass can dry to the exterior. Opening the sash never deletes stored moisture.

Keep moisture accounting separate from the dry thermal ledger. The [comparison](../tests/README.md#window-condensation) tracks pan liquid, jug, room vapour, glass film and signed exterior transfer. The droplets on the moving pane sample its average wetness. Local humidity gradients, freezing and combustion water remain open.

#### Runoff and containment

The [range experiment](../games/clearing/README.md#collect-and-reuse-water) retains 0.35 g/m² on the pane. Each step drains the excess toward the sill with a six-second exponential time constant. The previous travelling inventory releases water with a two-second time constant, divided evenly between two fixed outlets. The sill still serves the retracted pane. These are experimental timings and authored drainage paths. The shader samples discharge and liquid levels. Its individual drops have no mass of their own.

The [liquid query](../src/water.hpp) chooses among upright openings by position and rim height. The [host](../games/clearing/water_kit.cpp) separately tests an upward ray from each opening centre against physical geometry. Unobstructed area receives rain at the outdoor temperature and 1 mm/s. Partial shade is unresolved. Each pool exchanges sensible heat with local air at 5 W/(m² K) and evaporates according to its vapour density deficit at 0.001 m/s. Wet area shrinks below 0.25 kg/m². Indoor evaporation credits room vapour and outdoor exchange enters the signed boundary totals.

For the [coupled balance](../tests/README.md#liquid-containment), sum remaining jug, pan, air moisture, film, travelling liquid, both vessels, misses, spills and signed net exterior export. Subtract captured rain. Treat energy the same way, counting dry glass and wet film together, and include room, fuel, iron and thermal boundary losses. Pan emissions and pours are internal transfer histories. The yard stand imports from prescribed weather independently of the original rain bucket. Neither floor wetting nor a finite outdoor water cycle is modeled.

#### Reversible melting and visible heat

The [Forge](../games/clearing/README.md#forge) uses the same finite fuel, air, pad and radiation paths with thin iron and a contained wax sample. Infrared emissivities are 0.82 and 0.92 respectively. The [thermal service](../src/README.md#reversible-phase-state) stores energy. At 56 °C each kilogram of wax absorbs 180 kJ to become fully liquid and gives it back on freezing. During the transition a zero temperature rate can coexist with substantial heat flow. Moving a piece preserves its energy, mass and phase state. The [cycle test](../tests/README.md#forge) measures both directions with the fire out.

The game derives visible emission from material and temperature. Above a display cutoff of 480 °C the [hearth](../games/clearing/hearth.cpp) samples [Planck spectral radiance](https://nvlpubs.nist.gov/nistpubs/Legacy/SP/nbsspecialpublication250-1.pdf#page=10) at 650, 550 and 450 nm relative to red at 900 °C. Exposure compression, material response and the display transfer are artistic approximations. The three samples do not reproduce a calibrated human colour response. A dark stone can still transfer heat. The renderer shades nearby surfaces from each glowing piece and shows liquid fraction as an amber pool. Neither effect adds a heat source or a second radiative loss. Occlusion for lighting is approximate. Hiding the view leaves heat exchange running.

The coefficients are gameplay choices. The chamber lacks full radiative losses, so sustained heating can produce unrealistic temperatures. The wax occupies a fixed volume with an ideal container. Flow, vapour, ignition, tray heat capacity and iron phase changes remain open.

#### Moving material

When a wall fractures or a crop is harvested, coordinate the source edit and handoff to the moving owner under [interaction §5](Interaction_and_Simulation_Contracts.md#5-coordinated-world-transaction). A large fragment may retain local geometry in a moving domain or host rigid body. Smaller pieces may use lightweight transient records, individual particles, grouped parcels, analytical motion or an aggregate field. Avoid rewriting stationary geometry on every step or assigning a heavyweight domain to every grain. Keep moving material discoverable for its required interactions.

A proposed parcel for compatible dust, rain, snow, smoke or granular matter carries mass, composition, support, representative position, velocity distribution, thermal energy or a temperature with its capacity model, expected deposition region and uncertainty as needed. Split before an interaction that needs finer detail. Apply [preservation contracts](Spatial_Information_and_Representation.md#5-preservation-contracts-and-transition-procedure) to identities, arrangement and behaviour. Preserve a unique object explicitly if a distribution would lose it. Refinement must never invent a replacement identity. Cosmetic particles rendered from a parcel have no inventory.

On [scheduled arrival](Interaction_and_Simulation_Contracts.md#conditional-analytical-advancement), transfer accepted contents into a persistent deposit, inventory or [transport batch](Industrial_Transport_and_Networks.md#5-item-path-representation-and-adaptive-advancement). Retain any blocked remainder with an accountable owner. For example, if 12 kg detach and 9 kg settle while 3 kg remain airborne, collecting 4 kg from the deposit leaves 5 kg settled, 3 kg airborne and 4 kg in inventory. Audit each transition under §3, including applicable energy exchanges.

## 3. World Resource Ledger and reserve policy

Enabled accounting tracks each conservation key once. Aggregate incrementally by owner/domain; audit compatible active and unloaded inventories, in-transit contents, committed transfers, pending buffers and environmental reserves. Reservations are counted exactly once at their owner (or transferred into a buffer, not both). Derived density/pressure/cache views are not additional inventories.

```text
expected = initial + authorized imports/creation - authorized exports/destruction
accounted = sum(authoritative inventories, in-transit contents, reserves, pending buffers)
residual = expected - accounted
```

Transformations use appropriate conserved components. For an audited 100 L transfer of ordinary water, 15 L in pipes, 70 L in the destination, 10 L on the ground and 5 L evaporated are 100 L liquid-equivalent, not lost water. Real accounting uses mass. A correction that restores missing mass raises `accounted`, not `expected`.

### Three safeguards (reference-world policy)

| Condition | Required policy |
|---|---|
| Known contents cannot retain their precise representation | Recover locally first; coarsen or move to regional/global reserve. Atmosphere draws from reserve at a controlled rate and returns water to the ordinary cycle. |
| Environmental reserve full | Apply configured bleed-off. Prefer eligible closed-world environmental stores; if those are full, retain accounted pending overflow or defer. A permitted external export is logged and lowers the expected total once. |
| Reserve verified completely empty and confirmed unexplained deficit | Inject exactly the missing difference through a uniquely identified correction into reserve for natural redistribution, staging through an accounted buffer if capacity requires it. |

Uniform release weights physical eligible area or volume rather than allocated cell count; climate/capacity weighting is a richer option. Atmosphere uptake, condensation and precipitation are separate processes. With atmosphere disabled, use an explicit cheap provider or retain the reserve. Do not bypass the empty-reserve gate while it contains resources. Report persistent deficits even when repair is not allowed. Excess correction must remove the excess from eligible authoritative stores, not silently increase the expected total; quarantined inventory stays accounted until committed removal/correction.

### Audit and fault procedure

- Establish completeness or sufficient proof of the discrepancy at compatible revisions. Unloaded or unavailable summaries do not imply missing mass; verify that reserve balance is truly zero before injection.
- Compare raw local and global residuals with configured absolute/relative tolerances; record affected owners, audit revision, time, resource, severity and known cause.
- Commit corrections with durable unique operation IDs, so save/load and retries cannot repeat an injection. If a missing record returns, reconcile the resulting excess explicitly.
- Keep raw solver tests separate from repair tests. Disable automatic correction during conservation measurements; inject controlled deficits, overflow, duplicates and incomplete evidence in reserve tests.

Reserve redistribution restores global inventory, not the original distribution or local numerical correctness. A closed-world water policy includes every bleed-off store. An open-world policy can export mass or energy only as an authorized boundary operation. Exact caps, audit cadence, repair rate and severe-error handling remain open in [Architecture Decisions](Architecture_Decisions.md).

## 4. Climate, air, pressure and wind

The [village trial](../tests/README.md#village-scale) advances independent two-layer rooms, surfaces, fuel, water and window film. Sites use fixed translations. Every inlet can receive outdoor smoke from any source. Previous-step parcels compete across all rooms before new exhaust enters the shared exterior. Placement and inlet filtering may reject impossible candidates, preserving transfer order and each parcel's available mass. Outdoor air temperature, humidity, oxygen and prevailing wind remain prescribed boundaries. Wind obstruction for listener and pan estimates currently samples the local plot.

The cheapest baseline is procedural ambient temperature/humidity and prevailing wind based on location, season, day cycle, elevation and weather. Add locally resolved velocity and pressure differences when required. Relative buoyancy models hot, less-dense air rising and cooler, denser air descending; a room/portal network approximates exchange, and local fields resolve obstructed airflow where useful. No global compressible CFD solver is assumed.

| Model tier (proposal) | Provides | Needs |
|---|---|---|
| Ambient | Region/time/elevation functions, directional gusts | Geography, clock, host defaults |
| Coarse flow | Wind exposure, porous resistance, deflection | Terrain, boundary and vegetation properties |
| Enclosure | Gas quantity, free volume, pressure, exchange through ports | Connected volumes, temperature or configured gas model |
| Local solver | Buoyancy, circulation, obstruction, gradients | Prepared numerical support and conservative interface fluxes |

Windbreaks reduce local wind through directional porous canopy resistance; cutting trees removes that resistance and shade, without guaranteeing all wind becomes stronger. Wind influences convection and evaporation; wind chill is primarily a heat-loss/exposure effect, not an arbitrary decrease of air temperature. Coarse wind must respect protected calm regions and thin barriers within its declared service guarantees.

### Listener wind estimate

The [clearing](../games/clearing/clearing.cpp) samples a velocity vector at the active camera for the HUD and [stereo mix](../games/clearing/woodland_sound.hpp) and at the pan for surface evaporation and mist. Outdoors, five rays in an upwind fan sample shelter over 8 m. A clear ray passes the prevailing velocity. A hit at distance d metres passes a fraction 0.2 + 0.8 d/8. Average the five fractions. This approximates shelter from solid obstacles and omits porous foliage.

Inside the cabin, use the signed volume flows and aperture geometry from the same ventilation solve. Divide each inlet's flow among outlets in proportion to outgoing flow. Each pair contributes along the line between the two opening bands at their room heights. At the closest point on that segment, divide the assigned flow (m³/s) by the interpolated area plus a spreading allowance (m²). Reduce the contribution with squared distance from the path and sum the vectors. A single aligned 1 m² inlet carrying 2 m³/s gives 2 m/s at its centre. The [checks](../tests/README.md#range-sound) cover both cabin representations.

This is a read-only estimate for one room. It misses interior obstructions and eddies. It makes no conservation guarantee for the reconstructed velocities. Listener motion, sound filters and muting cannot change the ventilation solve, oxygen, smoke transport or combustion. A future resolved velocity field could supply the same sample.

## 5. Thermal exchange and material state

A thermal owner tracks energy and effective capacity where the selected model calls for conservation. For a simple fixed-phase lump with constant heat capacity `C`, a transferred energy `Q` changes temperature by `Q/C`. Candidate conduction model between two well-mixed bodies: `P = G*(T1-T2)`, where effective conductance `G` is in W/K; integrate over time and apply equal/opposite energy changes. Clamp or substep unstable explicit updates so passive exchange does not overshoot equilibrium. Material changes and phase transitions may alter capacity and require latent-energy handling in richer models.

Radiation uses direction, visibility, distance, absorption and reflection as appropriate. Convection transfers energy to/from flowing media and carries it with advected matter; insulated boundaries reduce exchange. Lumped room and wall states or analytical relaxation can be sufficient until gradients or vents require refinement. Heat from sunlight, a sword, a furnace or a fire enters as a source contribution; the thermal owner integrates it. Never sample instantaneous source power as the only record of a short pulse.

## 6. Moisture, weather, runoff and ecology

A water cycle consists of vapour, fog/cloud droplets where modeled, precipitation, soil and surface water, rivers/lakes, groundwater, vegetation, ice/snow, storage and reserve. Evaporation moves available water to the atmosphere based on exposed area, temperature, moisture deficit and flow; condensation reverses the transfer when conditions permit. Regional precipitation can use procedural or coarse stochastic dynamics constrained by supply where conservation is enabled. Snow accumulates, drifts, deposits and melts. All rates need units and interval semantics.

Surface runoff can use a directed terrain graph or shallow surface cells, with basins, spill thresholds, infiltration and drainage. River reaches can carry 1D discharge/storage; floodplains use surface or local 3D models. Do not allow overlapping catchments to produce duplicate water. An exposed collector with rain rate `R`, area `A`, duration `dt`, efficiency `eta` receives `V=R*A*dt*eta` in consistent units; 10 mm/h × 1 m² × 2 h at full capture yields 20 L. A roof blocks direct capture; a gutter redirects captured rain; overflow remains part of the world.

Ecology uses suitability from moisture, light, temperature, fertility and disturbance; more detail adds biomass, seeds, nutrient and water budgets, interception, transpiration, erosion and salinity. Vegetation supplies shade, porous drag, fuel and habitat. Dams/diversions can reduce downstream recharge and growth; irrigation can restore moisture and enable vegetation under suitable conditions. Do not hardcode desertification or greening solely from a river edit. Biomes can become classifications of evolving conditions, with host-configurable game timescales.

## 7. Combustion, aerosols and emergence

The combustion owner consumes eligible fuel or an explicit game-defined supply; it publishes heat, light and exhaust/smoke according to the chosen model. Independent minimum fire is a timed/fuel-driven source. With thermal exchange, oxygen, moisture and wind enabled, fuel ignition/spread and intensity respond to those inputs. The aerosol module can support smoke accumulation, rise, diffusion, deposition, dilution and advection. Rain scavenging, optical attenuation and inhalation are optional consumers. Generic conservative transport routines can be reused for smoke, dust, scent and vapour, with different source/sink and settling rules.

| Enabled subset | Desired outcome |
|---|---|
| Fire only | Ordinary game fire; optional cosmetic smoke; no required atmospheric simulation. |
| Fire + thermal | Material/room heating and cooling. |
| Fire + aerosol | Smoke accumulates under ceiling with a cheap buoyancy/vent model. |
| Fire + aerosol + wind/atmosphere | Smoke follows flow and pressure-driven ventilation. |
| Fire + moisture + materials + oxygen | Fuel wetness, composition and ventilation affect ignition and spread. |

Dust storm: dry liftable material + sufficient wind + particle transport. Firestorm: sustained intense combustion + fuel + coupled airflow and oxygen, not heat and wind alone. Fog: condensed droplets in suitable air; can supply water and attenuate light. Classify these phenomena from state rather than relying exclusively on scripted events. Feedback loops require bounded coupling and numerical stability, not unbounded amplification.

## 8. Fluids, irregular reservoirs and occupied pathways

For a connected settled basin under uniform gravity, derive volume `V(h)=integral A(z) dz` from cross-sectional free area; invert it at the current liquid volume. Store mass and density model, derive volume and surface elevation. A five-layer basin with 1 m layers of areas 20, 40, 80, 100 and 120 m² has 360 m³ total capacity. At 100 m³, the first two layers consume 60 m³, the next layer is half full, and the surface is 2.5 m high. A simple fill fraction is not a height fraction in an irregular tank. Clip the surface and occupancy to the connected interior; account for union volume and spill points. Disconnected basins do not equalize before a valid connection.

For settled uniform-density liquid, `P=P_surface+rho*g*depth`. With water near 1,000 kg/m³ and `g=9.81 m/s²`, 1 m depth adds about 9.81 kPa gauge pressure. For a primed filled path, a candidate head model is `H=z+P/(rho*g)` and `Q=K*sign(ΔH)*sqrt(abs(ΔH))`, with `K` calibrated in consistent units. Flow direction and backpressure follow both ends' heads; a submerged receiving outlet develops backpressure, but flow stops at equal heads (without other driving forces), not simply when water first reaches the inlet. Include resistance, capacity, viscosity, valves and pumps as selected. A closed/sealed receiver or unprimed/part-filled path may need a different model; do not apply the filled-pipe equation indiscriminately.

A pipe owns contents: 10 m length, 0.1 m internal diameter holds `pi*(0.05 m)^2*10 m ≈ 0.07854 m³ = 78.54 L`. Isolating it does not erase those contents; breaking it can spill the available liquid. Use occupied path segments, aggregate state or longitudinal composition intervals; transport time and identity of each resource remain subject to the contract. Flow and contents are separate: stable pressure does not stop movement of contaminants or heat. See [Industrial Transport and Networks](Industrial_Transport_and_Networks.md) for common port and congestion interfaces.

### Gravity-fed discharge

The [standalone calculation](../src/water.cpp) uses a constant section over one interval. Let `H` be the signed difference of hydraulic heads, `S` the decrease in that difference per cubic metre transferred and `E = sum(Cd × opening area)`. For two vented constant sections, `S = 1/A1 + 1/A2`. For discharge into air, only the upstream term applies. Speed divided by discharge coefficient is `sqrt(2g |H|)`. Thus `sqrt(|H|)` decreases at `S E sqrt(2g)/2` until equilibrium. Integrate the linear flow rate over the interval, stopping at equilibrium. Split one donor withdrawal in proportion to the effective areas of outlets at the same elevation. Released liquid carries its share of sensible energy.

The [playable tank](../games/clearing/README.md#gravity-fed-tank) has an authored, constant 0.009765625 m² interior cross section. Its floor is 0.9375 m high and the tap discharges at 1 m. The covered tank is vented and thermally insulated. Its 4 kg initial stock is part of the starting inventory. The balance adds changes from this stock to the existing [runoff balance](#runoff-and-containment). Filling from a cup mixes its actual mass and sensible heat. It cannot consume more than the remaining capacity.

The [host](../games/clearing/scene.cpp) measures the clear vertical valve channel from a sliding gate on geometry publication, then traces down from the opening to find the first solid. In both games this small fitting uses analytical boxes. The open area is at most 61.035 mm². The experimental discharge coefficient is 0.62 and gravity is 9.81 m/s². The [staged transfer](../games/clearing/water_kit.cpp) tests rim heights against the obstacle. A board intercepts released liquid and a full receiver spills. Neither causes backpressure in this free jet. The shader and listener sample flow and impact location.

Assume immediate delivery, uniform mixture and one vertical stream. The tap is an ideal short outlet. It has no separate conduit inventory, flight time, entrained air simulation, momentum transfer or mechanical energy recovery. Irregular cavities, submerged outlets, priming and pipe contents require additional work. See [hydraulic tests](../tests/README.md#hydraulic-head).

### Mixed-phase and moving containers

An air pocket over an opening underwater can remain partly dry because gas pressure balances external liquid pressure. A candidate lumped model uses `P*V=n*R*T` for an ideal gas with appropriate absolute pressure and temperature, plus external hydrostatic pressure. Incoming water reduces gas space; leaking air can allow flooding. Air supply, temperature and connected free volume alter equilibrium. Handle multiple connected gas/liquid spaces and capacity constraints; do not model air as an unlimited negative liquid quantity.

A barrel has a local domain. Its settled liquid surface follows effective gravity, not local Y; cache/invalidate capacity curves by orientation and gravity. Open containers spill when water reaches an outlet under the selected model. Sealed containers retain mass; richer models handle acceleration, sloshing, multiple phases and zero-gravity alternatives. A leak from a moving vehicle transfers to world space, with its support and interval recorded. Changing representation or destroying a tank must not drop contents.

## 9. Light and spatial sound

Light and sound have independent propagation, but share boundary queries, typed portals, material data and caching. Simulation observations are separate from rendered pixels and audio waveforms.

| Capability | Baseline | Richer options | Consumers |
|---|---|---|---|
| Light | Ambient and distance-based sources | Occlusion; transparent boundaries; portal/approximate indirect light; direction, spectral data and smoke/cloud/water attenuation | Plants, solar panels, exposure/thermal, AI and stealth |
| Acoustic | Spatial sources and distance attenuation | Wall transmission, occlusion, around-corner/portal paths, bands, reflections/reverb, medium and structural transmission, Doppler | AI hearing, wildlife, sensors, sonar and presentation |

An open door allows direct light and reflected illumination beyond direct line of sight, depending on the selected model. A closed opaque wall blocks direct light. Glass may transmit light while sealing air. Sound can pass through materials, diffract around obstacles and travel through air/water/structure; frequency-dependent attenuation may be important. Cache source events and propagation/path summaries rather than globally evolving individual acoustic pressure waves. Different domains use compatible transforms for source/listener/geometry. Optional presentation adapters translate observations into visuals or playback without authoritative changes.

## Emergent world scenarios

The [playable world](Reference_Game_Design.md#playable-world-goal) should respond to changes in shared state. A named event describes the result. Avoid a rule that directly clears smoke because a chimney was placed, greens land because a dam was removed or lights vegetation because a storm label changed. A player-built shaft, an accidental roof opening and a manufactured flue should all work through the same applicable boundaries. The following models are candidates for producing those behaviours.

### Shelter, draft and exposure

The playable [clearing](../games/clearing/README.md#smoke-at-eye-height) scans four wall panels for clear passages and measures a separate flue. Each signed opening band transports heat, smoke and oxygen according to its overlap with the two air layers. The [comparisons](../tests/README.md#layer-checks) cover part of S-19. [Wind trails](../games/clearing/README.md#wind-trails-and-returning-smoke) visualize inflow. Returning tracer comes from active [outdoor parcels](../src/README.md#analytical-parcels). All receiving rooms compete for the same available inventory before new exhaust enters the pool. The [two-cabin check](../tests/README.md#smoke-re-entry) runs headlessly. Dispersed tracer remains an accounting destination. The [engine module](../src/README.md#environmental-module) stages all participating rooms and parcel pools before publishing a step. The [ridge trial](../games/clearing/README.md#two-cabins-on-the-ridge) shares the participating buildings' obstacle indices across parcel movement, exterior concentration probes and tracer withdrawal. The [connected pressure model](../src/README.md#connected-air-volumes) links the window to the air behind the screen. Outdoor exchange uses the measured clear screen area. Temperature differences can produce opposing flows through the window even with zero net flow through the screen. Each band carries the donor layer's heat, oxygen and tracer. Direct room transfers and outdoor parcel withdrawals are accounted separately. The [moving cabin](../src/README.md#air-and-moving-frames) keeps attached air in its own domain. Outdoor clouds and pending emissions use a stationary world-aligned storage frame even when their accounting owner moves. The [removable canopy](../games/clearing/README.md#change-the-overhang) changes the deflection without a new motion rule.

The [oxygen experiment](../tests/README.md#oxygen-and-combustion) couples a sustained hearth to lower-layer oxygen at 60 Hz. The same pre-step oxygen fraction controls combustion, buoyancy forcing, energy release and smoke production. Layer transport accounts for oxygen consumed, imported and exported. The exterior acts as a fixed oxygen reservoir. The player samples smoke and oxygen independently without consuming either. Tree felling, explicit combustion gases, persistent injury and detailed three-dimensional circulation remain open.

Use connected air volumes, openings at known elevations, outdoor pressure from wind exposure and buoyancy from density differences. A warm rising column in a flue can draw replacement air through a lower inlet. A blocked flue, inadequate makeup air or adverse wind may reduce or reverse the draft. An open door and window on different pressure faces can produce through-flow. Two openings at equal pressure need not produce a sustained draft.

Advect smoke with the transported air. Preserve vertical stratification where head height, a ceiling layer or a high vent matters. Account for smoke entering, leaving and settling. Sample the character's breathing position over time for coughing, impaired visibility and choking under the game's exposure policy. Indoor status alone cannot establish exposure. A torch and a hearth both supply heat, smoke and ignition potential based on fuel, contact, ventilation and enabled modules. A portable source can leave heated or burning material behind.

### Local wind, sailing and fire

Apply directional shelter and porous drag from terrain, structures and tree canopies. Cutting a tree changes downstream exposure according to wind direction, gaps and remaining cover. Combine local wind, wetness, radiation, temperature and shelter for character heat exchange. Derive apparent wind at a sail from local air velocity minus sail velocity in a common frame. Resolve drive and side force using heading and trim, with hull drag and water current. Support gusts, calm lee zones and changes of tack.

Dry exposed fines can be lifted where wind forcing exceeds the material's resistance. Track airborne dust, transport, reduced visibility and deposition. Damp or vegetated ground can suppress a dust storm. Prolonged heat and strong winds can dry fuel and accelerate wildfire spread. Provide a plausible ignition path such as lightning, embers or accumulated heating that meets the selected material model. For apparently spontaneous outbreaks, allow a documented background ignition process conditioned on local susceptibility. Heat and wind alone do not guarantee fire. Reserve firestorm behaviour for sustained combustion with feedback between heat, buoyancy, inflow, oxygen and available fuel.

### Rain, catchments and recovery

In the [wall trial](../games/clearing/README.md#removable-wall), the bucket checks a single vertical ray from just above its handle against the published obstacle geometry. An overhead obstruction stops new rain input while preserving stored water. Modular rain streaks also test overhead geometry. The bucket retains its prescribed effective catch area and rainfall rate. Partial coverage, wind-driven interception and runoff from the panel remain open.

The same placement determines the west wall geometry scanned for openings. Room flow, thermal ventilation and smoke release use the existing pressure and two-layer model. Small variations at the visible smoke boundary and local light scattering are presentation effects. The [thermal boundary](#structural-heat-exchange) uses the same material placement.

Route precipitation through intercepted canopy and roof water, exposed buckets, infiltration, surface runoff and connected underground openings. Cave flooding depends on inflow relative to drainage and storage, including gas displacement where enabled. A dam can store water, overtop or leak. A diversion reroutes it. Downstream soil can dry as supply falls below losses. Removing a blockage can produce a surge, recharge soil and gradually restore vegetation where drainage, seeds and growing conditions permit. Preserve upstream storage, flow delay and downstream consequences even with no nearby player.

### Adaptive atmosphere

The separate [Draft experiment](../games/clearing/README.md#draft) advances a field even in open space. It keeps the established two-layer cabin as a control. No registration step creates rooms or attaches outlets to fires. An [application layout](../games/clearing/draft_site.cpp) supplies slab geometry. The [solver](../src/air_field.cpp) visits adjoining faces, connects the unobstructed ones, and couples the blocked ones to opposite sides of the corresponding material. Adding a roof interrupts transport. Removing one reopens those paths. Capping a stack stops sustained throughflow while existing gas can still redistribute.

**Model and units.** Each finite volume tracks an equivalent quantity of air in reference cubic metres, energy relative to 12 °C, and oxygen in the same reference units as air. Smoke is a separate passive tracer. The oxygen reading is oxygen quantity divided by air quantity. Outdoor supply has fraction 0.209. The second readout divides by 0.209 again to report a percentage of that baseline. No altitude effect is modeled. A fire draws on the local mixture through [planBurn](../src/environment.cpp), uses finite fuel and contributes heat and tracer. An operating source creates a deficit even with plentiful ventilation. As the deficit grows the cabin fuel model reduces combustion below 18% oxygen and reaches zero at 14.5%. Draft retains the ignition setting through starvation.

**Transport.** The reservoir supplies ambient air at the four sides and top. The floor is impermeable. The solver uses a density difference as a pressure proxy, with nominal density one and 1,200 J/K per reference m³. Signed flux combines a linear pressure response, imposed horizontal drift, and vertical buoyant drift `1.6 ΔT / (50 + |ΔT|)` from mean face temperature relative to ambient. Eight damped Jacobi iterations predict the end density. Transport then commits a single conservative transfer per face with upwind properties, limited donor outflow, symmetric mixing and additional heat diffusion. The air budget uses the resulting transfers. This is a dissipative approximation with no momentum history, compressible waves or calibrated pressure in pascals. The existing small orifice network solver remains available for its original workloads.

**Boundaries.** The atmosphere treats each supported timber box as a zero-displacement barrier at its middle plane. Its material owner retains actual thickness, heat capacity and conduction through three [thermal layers](#structural-heat-exchange). Each adjacent air patch exchanges heat with the corresponding outer layer using 8 W/(m² K) in series with half the layer resistance. Timbers use 600 kg/m³, 1,600 J/(kg K) and 0.15 W/(m K). A parked panel is insulated. Moving panels or a burner leaves the air in place. Orthogonal edge joins use ideal sheets. No swept displacement, panel-to-panel conduction, combustion of the stock, radiant exchange, gas permeability, airborne water or arbitrary mesh sealing is claimed.

**Implicit ambient provider.** The optional [sparse trial](../src/README.md#sparse-air-experiment) can answer background air queries without persistent records there. An excess-heat query counts only actual thermal departures. For example, in a 2 × 2 floor with a single thermally active corner, a summary covers just that corner. No other corner contributes to the count, energy, weighting or mean. This differs from asking for absolute air temperature throughout the floor. Unknown detail stays unavailable. Both passive queries leave the physical state unchanged.

**Weak disturbances.** The optional [multiscale field](../src/README.md#multiscale-air-experiment) combines near-ambient 1 m volumes into 2 m control volumes in open, still air. The larger cells participate in the same pressure solve, mixing and conservative face transfers. Inventory survives expansion, while fine gradients have to develop again. Moving a burner, adding a barrier or applying wind can restore finer support before transport. A weak nonzero disturbance continues to move. The [comparison](../benchmarks/results/README.md#multiscale-air) measures accumulated differences against the earlier solver.

**Consequences and cost.** Preserve the quantities and the interactions that matter to play. An enclosed fire should consume oxygen and lose power. Removing a panel should allow a draft, change combustion and carry visible smoke. After shutdown, stored heat can keep a plume moving. Use these observations alongside inventory checks and time per step to judge a cheaper approximation. [R8m](../benchmarks/results/README.md#boundary-heat-and-recovery) tests these effects separately from matching any one numerical solver.

**Finite wet fuel.** In [Wood Fire](../games/clearing/README.md#wood-fire), a 500 g bundle with added water fraction w holds 500 × (1 − w) g of reference fuel. Apply the same factor to gross feed before oxygen limiting. Charge the heat to warm extra water from 20 °C and vaporize it. Send 60% of the remaining heat to air. Track 30% radiant and 10% direct material shares separately along with the water driven off. These latter quantities await physical receivers. Soot and oxygen consumption follow burned reference mass. The reference material already has an empirical yield, so 0% means zero extra water. This approximation omits ignition delay, wet-fuel changes to soot yield and gradual drying before combustion.

**Matched atmosphere histories.** [Air Lab](../games/clearing/README.md#air-lab) advances two independent stocks and atmosphere ledgers for the same player interventions. Both start with identical charges. Combustion depends on each run's own oxygen. Only Control exchanges heat with the panel owners. Series receives an immutable geometric boundary. Each tick stages both results before publication. The paired save contains the common construction with its control heat, weather, cursor, held slot, both fuel accounts and both atmospheric histories. Rebuild the boundary projection before resuming. Observation never converts heat or transfers remaining fuel between histories.

**Construction and atmospheric transport.** In [R9a](../src/README.md#adaptive-cabin-boundaries) the geometry owner publishes the complete installed panel set. The atmosphere derives open areas, retains both sides of each covered interface during adaptation and applies the same area to pressure, buoyancy, wind, transport and mixing. Moving a panel exposes its previous location. The held panel has no effect there. Never assign the sign of flow from the purpose of an opening. A single gap can simultaneously admit air below and exhaust soot above.

The [headless comparison](../benchmarks/results/README.md#adaptive-cabin-boundaries) uses separate fuel stocks for alternative histories. Each solver owns its oxygen feedback and exhaust ledger. No experiment may charge the playable stock twice. The independent path currently insulates the panels. Its sealed fire temperature differs substantially from the playable control. Reconnect material receipts before claiming thermal equivalence.

**Pressure activity.** The [R8o experiment](../src/README.md#atmospheric-patch-storage-and-activity) lets quiet patches finish their pressure iteration early within a tick. Nearby corrections can wake them. All transport and combustion still advance every 50 ms. A small correction gives no permission to discard residual heat, suppress tracer motion, defer an arriving source or skip elapsed time.

**Air field selection.** The playable 6 m test uses AirField with panel contact, wind and transport. [R8n](../benchmarks/results/README.md#wood-fire-and-atmospheric-scale) separately tests IndependentAir with series mixing in open still air. A successful overlap measurement alone cannot establish acceptable cost, cooldown or ventilation in a large settlement.

**Heat leaving a field.** [BoundaryHeat](../src/README.md#boundary-heat-and-recovery) measures actual signed exchanges with the exterior reservoir. A pressure correction redistributes air and contributes to the heat carried by that air. Mixing also transfers heat when bulk flow vanishes. Compare their sum with the energy export ledger. [Draft](../games/clearing/README.md#draft) displays this at the outer test boundary. A transfer through a door inside the field is internal.

**Fuel accounting.** [R8l](../src/README.md#fuel-mass-and-thermal-refinement) uses the measured ratios from [NIST Test14_2woodCrib_r1, Table 2](https://www.nist.gov/el/fcd/multiple-item-transient-combustion-calorimetry/test142woodcribr1) as one experimental input. Each kg of net specimen mass loss corresponds to 16.80 MJ effective heat, 1.244 kg oxygen consumed and 2.10 g soot. This basis already includes the test conditions. Added water is incremental kg per kg of reference fuel. For instance 0.25 adds 20% of the combined mass. Avoid deducting any inherent moisture a second time. This large crib test cannot establish the yields of an enclosed fireplace.

The solver still uses its equivalent oxygen volume convention at 101325 Pa and 298.15 K. The existing 14.5% to 18% response remains a scenario approximation. [WaterPool](../src/water.hpp) supplies the cost to heat additional liquid to 100 °C and vaporize it. Route the remaining heat once, here 60% to gas, 30% to radiation and 10% to material by assumption. Only the gas share enters transport. The other shares and water vapour are receipts. Species chemistry, ash, deposition and humidity feedback remain open. Soot yield can vary independently. There is no inferred wetness or oxygen dependence for that yield yet.

The trial carries soot in g and samples g/m³. The existing 0.0006 front scale then means 0.6 mg/m³. For a uniform segment use exp(−κ × concentration × length), with κ = 8.7 m²/g as a [flaming soot approximation](https://nvlpubs.nist.gov/nistpubs/SpecialPublications/NIST.SP.1018e6.pdf#page=113). This gives about 0.52% loss over one metre at that front scale. A [fireplace particulate inventory](https://www.epa.gov/system/files/documents/2024-04/ap42_4thed_withsuppsa_f.pdf#page=179) measures a different mixture. Keep PM10, soot and the original arbitrary tracer distinct. The historical 21 kW burner, cabin and Draft smoke settings retain their original units.

**Carrier accuracy.** The [R8k plume experiment](../src/README.md#plume-accuracy-and-transfer-maps) uses oxygen departure per unit volume to request detail near an active front. Smoke still has its own refinement rule. Shared immutable geometry and transfer caches are derived state. They must not alter the participating inventories or decisions. The [calibration](../benchmarks/results/README.md#plume-accuracy-and-transfer-maps) applies to the reference burner. [R8l comparisons](../benchmarks/results/README.md#fuel-mass-and-thermal-refinement) show why a second, fixed reference matters when emissions change.

**Independent passive smoke.** [R8j](../src/README.md#independent-smoke-transport) lets smoke retain spatial detail after local air, heat and oxygen condense. Burn once, carry smoke by the measured air exchange, conserve transfers across unequal supports and publish both inventories at the same tick. This experiment treats smoke as a passive tracer. Changing its amount cannot alter the carrier. Contributions to heating, visibility, exposure and other consumers need separate validation. [History and accuracy results](../benchmarks/results/README.md#independent-smoke-transport) keep this path experimental.

**After the source moves.** [R8i](../src/README.md#atmospheric-history-and-local-graphs) retains untouched topology in the condensation trial and diagnoses why a given parent still needs children. The source moves with its fuel. Previously emitted heat and smoke continue to evolve at their own locations. Count residual gradients separately from source guards, structural holds and release thresholds. A temperature near ambient does not establish that smoke has dispersed. [Repeated relocations](../benchmarks/results/README.md#atmospheric-history-and-local-graphs) test that distinction.

**Condensation trial.** [R8h](../src/README.md#variation-driven-condensation) tests a separate heat-only owner and a coupled air owner on independent adaptive partitions. Uniform warm state can collapse even well above ambient. The air owner advances every support on each 50 ms tick, tracks departures from ambient and accounts for exchange through the open boundary. This changes the spatial approximation and requires [point and ledger checks](../benchmarks/results/README.md#variation-driven-condensation). Gas properties within that owner still share one partition.

**Local pressure trial.** [R8g](../src/README.md#local-pressure-scheduling) tests a calm-air approximation. A page can transfer traces or receive an incoming flux without solving its own pressure. Its pressure boundary uses ambient density while the stored gas still owns the received mass and heat. Sources wake immediately, weak disturbances receive staggered updates and wind restores full work. The approximation can slow weak propagation. Compare [sampled errors and integrated exchanges](../benchmarks/results/README.md#local-pressure-scheduling) before use at other scales.

**Regional storage trial.** [R8f](../src/README.md#independent-air-pages) independently replaces open-air regions while keeping numerical arrays contiguous within each region. Panel slots remain unsupported in this trial. Heat, density, oxygen and smoke share cell storage. Wind still prevents 2 m condensation across the patch. The ten-block pressure guard still expands residency around a disturbance. [Wide-field results](../benchmarks/results/README.md#independent-air-pages) show that changing storage leaves that reach intact. The headless comparison retains the packed reference and both playable Draft clients keep their existing dense adaptive fields.

**Scope.** The [two-level representation](../src/README.md#adaptive-air-field) is independent of the render geometry. Air quantity, heat and oxygen share flow supports. Predictive refinement follows one layer of reachable faces. Smoke can condense within a parent and clear blocks can share exact zeros within 4 m tiles. Panel edits replace affected faces. With no panel slots, [multiscale air](../src/README.md#local-air-topology) can reuse unrelated interfaces and pressure rows through changes in resolution. This changes the work of maintaining the graph. It preserves the physical pressure reach, refinement thresholds and transfer order. The solver scans all leaves in the bounded patch but skips pressure and transport work outside the possible reach of a calm step. [Cooldown and wake tests](../tests/README.md#atmospheric-propagation-and-cooldown) distinguish merging weak gradients from sleeping at exact equilibrium. There is no world-wide allocation, automatic selection of new patches, general multiscale scheduler or room aggregation. Save and load preserve the finite trial. The rendering samples the field into a display grid, clips reconstruction at panel boundaries, and adds visual noise. The section shows actual samples and signed rates. These observations do not feed transport.

### Structural heat exchange

In the [R7b wall trial](../games/clearing/README.md#structural-heat-exchange), each lot replaces a fraction `(219 / 128) / 22` of the original wall capacity and both shell conductances with one explicit panel. This estimates the panel's share from a 6 × 5 m plan and equal wall heights. The reduction stays in force when the panel is removed. The original lumped model was a surrogate, so replacing its share with measured stock volume and prescribed material properties changes the total effective capacity. Other trials keep their original shell.

The [panel model](../games/clearing/panel_heat.cpp) uses disjoint timber and masonry regions. Thick regions have 1/128 m thermal layers on both sides of a core. The [thermal solver](../src/thermal.hpp) conducts through contacting faces and excludes buried rectangles from exposure. The two broad sides exchange heat with air. For the two supported orientations a probe 4 cm beyond a patch identifies the air. The standing panel clips the room side at the floor and splits exposed area at the current air layer boundary. Both faces on the trestles exchange with the exterior.

For each area A and region depth d, conductance is `A / (d / (2 k) + 1 / h)` where k is material conductivity. Trial film coefficients in W/(m² K) are 5 indoors and `6 + 3 × speed` outdoors using the imposed wind magnitude in m/s. These are illustrative values. The film ignores local shelter, wetness, radiation, narrow edges, hardware and trestle contact. The displayed face temperatures are area averages of the adjacent material cells. The core and thin skins approximate through-thickness gradients.

Each shelter stages its next material owner and credits equal signed energy to the two room layers or a cumulative outdoor account. The outside temperature stays prescribed. Room energy already includes the room transfer. Count only the outdoor account alongside the material, room, residual shell, fuel, range, moisture and other losses in the [combined balance](../tests/README.md#structural-heat-exchange). HOT v12 stores both signed export totals and validates their sum against the material ledger. HOT v11 imports the previous panel heat, splits its regions and starts the new accounts at zero. The residual shell takes the saved wall temperature under the new capacity assumption. No earlier exchange history is inferred.

### Weather from local to regional scales

Relate moisture, temperature, pressure, wind, cloud water and precipitation across regional and local representations. Mist can persist with little falling rain. Vary precipitation flux continuously from sprinkling through rain to downpour. For severe thunderstorms, investigate moisture supply, instability, lift, convective updrafts, downdrafts, gust fronts, lightning and delayed thunder. Couple rainfall to runoff, gusts to local shelter and lightning to eligible ignition.

Distinguish a brief rotating column reaching the surface, hurricane-force local winds and a sustained regional hurricane circulation. Investigate shear, rotation, inflow and surface contact for tornadoes. For hurricanes, test an evolving low-pressure circulation fed by ocean heat and moisture, with moving rain bands and weakening when supply is lost. High wind speed alone cannot identify either system. A moving prescribed storm is useful as a forcing fixture for testing consequences. Demonstrating emergent formation additionally requires the relevant state to evolve and organize under changing inputs without a scripted event trigger. The required detail and numerical methods remain open.

## 10. Validation and integration sequence

First verify standalone lumped heat, gas and liquid calculations. Then integrate a constructed tank, primed occupied pipe and leak/overflow; add reserve tests separately from raw conservation. Build a small room with fire, material heat exchange and passive or driven ventilation. Test module subsets and unavailable providers, thin barriers, moving tank leaks, rain collection, pressure balance in a moonpool, light/sound door changes and regional irrigation/deforestation. The [verification catalog](Verification_and_Benchmarking.md) defines all scenarios and evidence requirements. Candidate solver tiers, material coefficients, ecology depth, time-step and performance limits remain open; no measurements or finalized physical constants database is claimed.
