# Bounded experiments in the shared laboratory

Use **F10** in Riverlands to visit a station. The [catalogue](../../docs/C3_Migration.md#shared-stations) gives every address, key and related capability. The [laboratory guide](README.md) explains access and saves. Each experiment here owns a local domain. Stock, weather and time in those domains cannot change ordinary terrain or another station. A readout is a server measurement. The client draws an instrument that can omit spatial detail.

The host can change inputs while a station is held. **Space** advances or holds its clock. For precise timing, pause the world with **P**, arm the station and use **N** for single intervals. A running station continues after a visitor leaves. It holds at its limit. **Backspace** discards that experiment and restores its initial conditions. A refused key may require another action first, a replenished store or a reset.

## Time and controls

Each accepted interval consumes one tick of the 60 Hz station clock, including a tick with no scheduled work. The table gives maximum elapsed **station seconds**. Initial commands on a held probe consume no ticks.

| Experiments | Limit | Measurements to try |
|---|---:|---|
| Tower and case clocks | 600 | Change the calendar profile with V. Two 120 Hz physical intervals per tick drive the escapements. F holds local physical and calendar time together while the station budget continues. |
| Pinned fabric | 18 | Wait for the net to settle, then use V to add 9.81 N at its centre. Compare sag, reactions at the four supports and losses. F changes drag. |
| Granular release | 30 | First read the reaction to eight 125 g balls. X removes the retaining wall. The run ends after 35 more ticks within the support region. |
| Pitching beam | 30 | J and K release the same wooden beam from level or tilted poses. Compare the changing displaced volume and finite channel inventory. The run ends after 300 ticks of motion. |
| Regional front | 42 | Each second advances one hour. V selects warm or cold forcing. R toggles eastward transport. Compare the sum of snow, ice, runoff, cloud, film, vapour and exported water. |
| Soil and regrowth | 120 | Each second advances one day. X clears the cover. V opens a finite irrigation reserve. Observe soil, losses, regrowth and changing drag. |
| Sleeping stock | 20 | Shift or remove a support and compare the number of sleeping, evaluated and solved owners. |
| Wet geology and Cave ventilation | 60 | Hollow drainage advances 30 local ticks per station tick. Other sites run at their native rate except Crown earthworks below. |
| Crown earthworks | 30 | Six local ticks per station tick give one hydraulic sweep while active. |
| Wet window and Gravity feed | 180 | Compare the pane, movable collector and water outlet. The other [cabin and material sites](README.md) allow 60 seconds. |
| Air transport and Air scheduling | 4 | Most models advance every third tick. Use discrete steps to inspect changes in pressure, transport or work selection. The controls below include an exception for variable cadence. |
| Four finite fires | 2 | V changes combustion. R cycles the wind. Compare smoke and storage at source spacings of 1, 6 and 384 m. |
| Catch up a water reader | 10 | Every eight frames, replay measured flume depth through two readers. V changes whether one reader misses the six middle frames. Its last depth must match the original flume. |
| Bounce and collision, Twin pool transfer, Machine population, Placement publication | 30 | Compare contact laws, the order of reloading two water regions, bursts of eight shaft starts or retention of an older placement tree. |
| Other bounded recipes | 60 | Tension only cord, Shaft network, Wind waves and Settling spill run over time. The remaining probes in these recipes respond to keys immediately. |

The weather region uses a 24 by 24 control surface from a Riverlands recipe with seed 3701. Its temperature and wind forcing are prescribed. Local stores, phase changes, advection and runoff are calculated each hour. This control omits later edits to ordinary terrain. Granular release preserves the survey fixture's local arithmetic origin at (−307.5, 68, 1231.5) m. Moving the same simultaneous contacts to zero changed rounded separations and could exceed the solver iteration limit. The current evidence applies to that frame and release interval.

## Survey and hydrology controls

The [terrain controls](terrain_controls.inl) use local survey recipes. Internal coordinates are metres at each fixture’s historical origin. No dynamic survey inventory is imported from the player’s location.

- **Limestone arch** and **High tailwater at the arch** run the same V-shaped sill with different initial heads. X removes stone and admits opposite signs of discharge. Restoring the lip can fail while its support is wet.
- **Excavated reach** starts from a 19,000 kg fill, ten settling ticks and the batched channel cut. Wait four seconds, then use B to raise a dam. Compare the level response with and without opening a bypass using X. V edits the sill. Separate displays show inventory in flight and inventory delivered.
- **Flooded chamber** starts with 5,000 kg to one side and 4,000 kg in reserve. X removes a rectangular volume and V removes a wedge. The open areas are 0.25 and 0.125 m². Use the same key again to restore the cut. Inspect the water displaced and stone recovered.
- **High tarns** lowers one divide 0.5 m with X. The isolated third pool should retain its inventory while the other two communicate. V adds water from a finite reserve.
- **Dry Fork junction** uses a sloped wash with a connected side branch. F and R release water from opposite ends, or stop an existing release. G changes the gate, V changes diversion and X excavates or replaces the bank.
- **Hollow drainage** and **Crown earthworks** calculate spill levels on the accepted terrain. F controls inflow. In the hollow, X applies or reverses the complete trench. On the summit, B places or retrieves the barrier. X cuts or restores the pass. Change back before choosing the other action. Crossings are cumulative volume and can exceed the initial supply.
- **Gully roof** uses X to remove or replace one metre of actual geology. Compare the signed vent flow before and after reversing the wind with R. In **Limestone gallery**, close the south and shaft shutters with B and T, release a finite tracer with F, then reopen an outlet. Check that gas leaving the domain and gas remaining account for the release.

## Spatial measurements

- **Signed address** checks a lower face and the half-cell immediately to its left. It shows the signed prefix, local offset and directed encoding on one axis. V selects 4, 8 or 12 low bits. R reflects across the origin. This small example leaves full-scale encoding cost and storage migration open.
- **Bounds discovery** starts with a 0.5 m wide probe among 32 fixed supports. Press K four times. At 1 m it touches both neighbours with zero volume overlap. V changes the pair search. A separate region index prunes fixed supports and checks the closed candidates.
- **Revision check** retains a ticket across distant edits with F. After 32 entries, one more edit expires the proof. C refreshes the ticket. X changes local support and invalidates it immediately.
- **Cargo handoff** uses nested continuous frames. Detach with X, turn and translate the deck with J or K, then reattach. Check the world position at the instant of attachment and the top-face hit. V changes the grid encoding stride for the far vertex.
- **Cut and transaction** removes 150 kg from a 600 kg block and places it clear of the original. A reader retains the previous material assembly. X cuts, C refreshes the reader and R rejoins the stock. B checks rejection of a budget overrun on intact stock or an overlapping placement after a cut. The saved bytes must remain identical across the failed operation.
- **Faceted gouge** rebuilds triangles from the same sampled field after X changes the cut or V changes the base shape. Volume and a vertical ray through the extracted surface form separate witnesses.

## Transport and scheduling

The [air controls](atmosphere_controls.inl) use the original owners. Each comparison has its own support and inputs. Heat or concentration gaps describe only the sampled property. Work counts describe completed operations and give no timing guarantee.

- Compare sparse and packed air with F, L and V. C reloads both native records during the run. In Adaptive patches inspect rows against the full budget. In Pressure evidence C explicitly discards reusable pressure.
- In Wind and barrier, X inserts a panel across a 0.75 m/s imposed stream. F repeats the solve. In Thermal projection, compare gas plus exported heat and reserve against 37,500 J.
- Exterior plume starts with one pending dose. F requests another of the eight finite doses. V activates transport. In Passive tracer a uniform 0.5 m source travels at 0.75 m/s. Reverse after half a second to return its centre. Movement resolution runs separate fine and metre-scale movement solves.
- Oxygen grouping and Incremental routes each run a second model with matching input. Check oxygen against fixed resolution or compare published writes and inventory gaps with a scan. Scheduled residuals also retains a reference run.
- Deferred movement permits 400 ms between movement updates with a 1 K drift guard. Wait nine ticks, switch on wind with V, then after three ticks use F to introduce a small burner. Look for deferred work settling, held projections and early thermal refreshes. R reverses the wind.
- Cadence and events advances three distinct models at 10, 12 and 20 Hz. At 30 ticks expect 5, 6 and 10 intervals. Change the burner one tick later. Each model first accounts for the pending interval under the old inputs. Delivery events compares indexed and event-based mixing with four finite doses.

## Replay contract and evidence

[ReplayStation](replay_station.cpp) writes an RPL1 record containing the trial ID, accepted elapsed ticks, an ordered list of at most 512 accepted (tick, key) pairs and a corruption check. The maximum size is 4,116 bytes. An excess command is refused. A restore instantiates the same recipe and advances between input events in order. A wrong ID, invalid command, backwards event, trailing data or a time beyond the declared stop invalidates the record. The server stages world replacement before publishing the restored generation.

A short record can require substantial computation to restore. The time caps bound the number of steps per owner. There is no general reload latency guarantee. These records depend on the recipe, numeric implementation, event order, cadence and limits. Changes to their meaning require a compatible reader, migration or a distinct ID. The corruption check offers no authentication.

[Replay tests](../../tests/replay_station.cpp) cover 49 models with cold samples, command rejection, branching, an unattended horizon and restore. Analytical checks include hydrostatic pressure, support loads, tracer displacement and spread, heat inventory, first discharge, stone receipts, watershed levels and event counts. The [reference controls](controls.hpp) and [living sites](living_sites.cpp) also use this record. The [full catalogue tests](../../tests/shared_stations.cpp) exercise the common station owner and delivery path. Compare the [original controls and remaining checks](../../docs/C3_Migration.md) before extending any claim to longer runs, other platforms or the ordinary world.
