# Shared world laboratories

F10 now offers **Watermill** and **Next watermill**. These visit [persistent world installations](../../docs/Shared_Riverlands.md#watermills). The original delayed waterwheel, rack, counterweighted gate and governor fixtures retain their stable IDs, private supplies and independent controls. Resetting a fixture cannot restore a mill tank.

The [ordinary workshop](../../docs/Shared_Riverlands.md#river-workshop) is a persistent site outside the station table. Its saw, fire, apertures and tap use world-owned claims. No F10 action can reset them. [Trial purposes](../../docs/C3_Migration.md#shared-stations) distinguish intentionally controlled domains from instruments awaiting physical installation and internal diagnostics.

The [catalogue](../../docs/C3_Migration.md#shared-stations) lists every shared station by section, address, capability and controls. Its family tables give the scope and original evidence for each capability. The stable identity is the numeric `Trial` in [stations.hpp](stations.hpp) or [replay_ids.inl](replay_ids.inl). Each address has one owner per world. Both [embedded and dedicated hosting](../../docs/Shared_Riverlands.md) use the same definitions and [authority](../../server/application/shared_world.cpp). The separate local comparisons and technical checks in the menu have their own inputs and persistence rules.

## Visit and measure

From Riverlands, press F10, select a section and choose a station. Visiting places the observer at the centre of the named metre square, five metres above the current support height. Moving more than 12 m away ends the visit. Flying back inside the sphere rediscovers it, even without the browser. Hosts can disable both ways in. The [survey stand](../../client/renderer/shaders/instrument.glsl) is a depth-tested instrument placed four metres ahead of the default view. On the wheel series it shows two 1,500 kg stores and the rotor angle. Other stands show the first three signed channels compressed with atan. Use the numeric panel for units and measurements. The status lamp uses amber for held, green for running and red for a fault. Terrain and leaves can occlude the stand. Fly closer or turn to see it. Use **1** to return to Riverlands. Press **H** to toggle the readouts.

- **Space** arms or holds this experiment. A station starts held. The displayed seconds count accepted world intervals at this station. Some probes only change when you give them an input. Follow the keys shown in the menu and at the station.
- **P** pauses or resumes the world. While paused, **N** advances one world interval including all armed stations. A station can be armed while the world is paused.
- **Backspace** discards this station's entire owner, private stock, outstanding work and contacts. Its next reading shows the declared initial state. The server invalidates outstanding commands for that visit, including at other seats. The operation leaves other stations, the world clock and ordinary inventories intact.
- **F5** saves the world. **F9** restores the world and returns observers to Riverlands. Revisit a station to inspect the restored state.

Only the host or a connection explicitly granted administration may operate or reset a station, pause the world or use its save controls. Other admitted players can observe. The dedicated server's `--no-labs` denies all station visits and controls, including administrative ones. Previously armed owners still advance. The transport is for trusted sessions.

Try **Hydraulic machinery → Delayed waterwheel**. Arm it, return to Riverlands, then revisit. Check both stores and the water in flight against the initial 1,500 kg. Apply the brake with **F** or change the gate with **V**. The wheel's angular velocity and work come from the hydraulic and shaft owners.

## Boundaries and time

The address locates an inspection point for a controlled physical domain. Each model has its own local frame and declared conditions in its constructor. The 12 m radius is the access limit. Internal dimensions can be much larger. The solver uses its own initial water, gravity, contact law, wind, enclosure or thermal boundary. The surrounding terrain never implies a vacuum. These domains have no material path into ordinary Riverlands. Even a station that includes water and a wheel exchanges mass and work only within its declared boundary.

The [station adapters](stations.cpp) instantiate the original physical owners. For instance, a cabin uses the enclosure builder's measured openings, a finite stove and layered room air. The three air models advance once per three 60 Hz intervals. An unstarted station retains at most its initial measurement after inspection. A changed station retains its owner until reset or world replacement. The server schedules only armed owners. Leaving, hiding the HUD and omitting frame publication never suspend them. Completed bounded trials stop and can be reset. An advance failure holds the last accepted state and requires a reset.

The [client instruments](../../client/ui/station_view.hpp) show measured numbers and schematic projections. Some use raw channels with unused values zero. These fixtures have no free-standing 3D bodies in the terrain and cannot collide with the visiting player. The presentation is a bounded diagnostic for the listed capabilities. The family tables distinguish this evidence from ordinary gameplay and broader qualification.

## Station transactions

The server advances one armed owner at a time. The normal path stages a native tick in storage for the active model, validates its readings and completion, then moves the result into place without throwing. Between 20 Hz appointments, the air and heat stations advance only the applicable clocks. These are independent local domains. Refusing one interval holds that station and allows the other owners to proceed.

Bounded experiments keep the numerical solver and its scheduled work live. Their rollback point is the accepted tick and event count. A refusal discards any appended event and quarantines the working solver. Inspection and saving use the previous accepted readings and history. The next operation that needs the solver rebuilds it from that history. A failed rebuild leaves the same recovery point available.

The [cost report](../../benchmarks/results/c3g/labs/README.md) compares both paths against the retained C3 control and standalone numerical owners. The remaining costs include deep copies on due native ticks and time proportional to the reconstructed simulation on recovery. These trade-offs are specific to isolated stations. Shared installations with exchanging participants need their own commit boundary.

## Save and delivery

Protocol 4 adds a four-byte stable station ID to each observer frame, zero away from a station. A visit adds its accepted step count, running and failure flags, and eight finite readings. The client derives labels and diagrams locally from that single frame. No station solver runs on the observer.

An untouched world uses SRV1 version 1. Changed stations select version 2 and a sparse table with blueprint version 1. The server checks IDs, duplicate entries, flags and record bounds before replacing the generation. Each owner uses a native checkpoint or an [RPL1 input history](replay_station.cpp) of at most 512 accepted controls and a per-recipe time bound. RPL1 restores events at the original interval and in order. Its solver stays live between ticks because copying an air field can invalidate work appointments. A refused update restores the previous history. Saves allow 1 MiB per owner and 64 MiB for the entire envelope. Long histories can add reload time. The loader accepts the prior station-free version.

## Author a compatible fixture

1. Define game content in typed SI values. For example, [suspensions.hpp](../content/suspensions.hpp) defines two kits using timber at 600 kg/m³ and iron at 7,870 kg/m³. The recipe computes the mass of the rod and bob from dimensions and selected stock. It passes geometry and masses to the existing pendulum owner.
2. Allocate a unique stable ID and an unused address in [stations.hpp](stations.hpp). Group by section. Supply a name, applicable evidence IDs, displayed controls and the exact allowed keys. Keep movement and common commands free. A change to persisted physical meaning requires a new ID or an explicit migration.
3. In [stations.cpp](stations.cpp), bind the recipe to an existing model, define any extra input, sample finite values with stated units and validate the physical definition on restore. For a bounded replay, see [replay_stations.inl](replay_stations.inl) and [replay_station.cpp](replay_station.cpp). Declare the horizon and ensure the full owner can be reconstructed from its inputs. The menu and server dispatch use the same table.
4. Add an independent check, run the station tests, inspect the readout and refresh the [migration register](../../scripts/c3_register.ps1). Compare the result through both direct and network delivery.

In **Material trials**, use **K** on each held station. The same +0.2 N m s impulse gives different angular velocities. The short timber kit uses a 0.7 m, 0.168 kg rod and 0.6 kg bob. The iron bob weighs 1.9675 kg on a 1.4 m, 0.42 kg timber rod. Both use a point bob and uniform rod with inertia `(bobKg + rodKg / 3) * length²`. The kits also select different bearing drag. Their shared solver, authority and network path are unchanged.

## Materials, shelter, water and fire

These [local owners](living_sites.cpp) use the [bounded replay contract](Replay_stations.md). Their interval limit is 60 seconds except for Wet window and Gravity feed at 180 seconds. All rooms use measured grid geometry and the existing game boundary builders. Atmospheric tracer quantities are model units. Only the fuel-charge experiment below uses calibrated mass units for soot.

| Trial | Control and observable result | Physical scope |
|---|---|---|
| 160 | Hot seam starts with a corner cut after heating. B splits it. Use X twice to rejoin the pieces. | 4,096 kg of prepared stock and 15 kJ of initial excess heat, aligned subdivisions |
| 161 | Move four boards between the cabin and fence. Compare the mass on either side and the new flow through the gap. | Prepared sockets and prescribed exterior wind |
| 162 | Press V four times to saw, split, take and load one timber quarter. Press F and arm the trial. Compare wood remaining, consumption and ash. | Three sections, 375 g quarters, no starter fuel. The run ends before the whole charge can burn. |
| 163 | Warm the panel, then use X to move it onto the outdoor rack. Compare inner and outer face temperatures with the room and exterior powers. | One modular wall in a village cabin with prescribed starting air layers |
| 164 | Compare one or eight moving heat sources. B switches from selective work to the full sweep. F queues a pulse on a cold plate. | Eight separate plates of 256 stores each, uniform links to a bath |
| 165 | Heat a stone for two seconds, place copper on top with V, then cap it with X. Observe the new contact power, reduced exposed area and change in radiation. | Finite fuel, axis-aligned stacks, sampled radiative exchange. Remove the cap before moving the copper again. |
| 166 | Watch film on cold glass feed drops and cups. Slide the collector while drops are falling, or open the window. | An initially saturated 20 °C room and 12 °C pane with a 250 g pan. One wet surface and two receiving slots. |
| 167 | Leave the valve open. B blocks delivery without closing the valve. Compare missed, collected and overflowing mass. | Vented 4 kg tank, prepared throat and finite upright cup |
| 168 | Close the flue, wait six seconds, then reverse the wind. Watch the signed flows reverse and some tracer return. | Wind-driven door, window, inlet and flue in one pressure zone. Side flow includes the window and inlet. |
| 169 | Press V while held to compare the same measured air layers at 1.55 and 0.85 m. Open the window and run to ventilate. | Prescribed upper tracer charge and two well-mixed layers. Only the probe height changes. |
| 170 | V opens a gap in the screen. Run for eight seconds and compare tracer in the porch and uphill cabin. | Original prepared valley source, uphill receiver and linked pressure bands. X moves the receiver. |
| 171 | Compare shared and exhaustive inlet searches under the same burn. | Twenty cabins, four initial cooking fires, shared weather. The readout groups indoor tracer. |
| 172 | Compare two 5 g charges at 1 and 2 g/s. Observe different interim mass losses, then equal depletion. | Dedicated combustion field at 20 Hz with prescribed air, radiation, solid and soot shares |
| 173 | X cuts or restores the rim. B opens or restores a second route. V transfers water to or from the south pool. | 6,000 kg initially in the north and 8,000 kg in reserve. Local capacity can block replacement. The reported balance also includes channel and transit water. |
| 174 | Compare the fixed bucket with the movable yard cup. X changes canopy geometry. V moves the cup indoors. | Prescribed vertical rain and measured overhead obstructions |

The reference controls below complement these sites. In particular, the twin-pool reload check starts with water already falling. The regional observer test separately checks a paused, previously unobserved water field during save and return.

## Reference controls

The [six additional comparisons](controls.hpp) use the same commands, display and RPL1 path. The bounds below describe these specific checks.

| Trial | Check | Bound |
|---|---|---|
| 130 | RIG-04 applies one contact law to a gravity drop onto a plane and a separate free-flight ball collision. | 30 s, independent contacts |
| 131 | WATER-17 and WATER-19 unload both sides of a transfer with water in flight. J or K chooses which reloads first. Check the full checkpoint and 14,000 kg balance. | 30 s, two regions |
| 132 | DRIVE-11 and RUN-08 start eight analytical shafts per burst while a flume advances. Braking retires stopped shafts from the sampled set. | 30 s, 64 independent assemblies |
| 133 | RUN-07 measures smoke and occupied records with four 1 kg sources at 4.5 kg/h each in each open domain. | 2 s, 1 m, 6 m and 384 m spacing |
| 134 | RUN-11 compares two in-process publication readers using eight successive flume depth rows. One may miss six frames before resynchronizing. | 10 s, historical publisher, no socket transport inside the probe |
| 135 | RUN-06 and SP-04 update one or sixteen placements while a reader may hold the old revision. | 30 s, 128 or 1,024 placements. Logical index bytes can overlap across revisions and exclude allocator costs. |

## Survey, geometry and sound

The [geology and landform guide](Land_sites.md) covers ten editable surveys. The [air and mill guide](Air_drive_sites.md) covers six air experiments and two drive comparisons. Each uses its own initial conditions and the same world command and save path. The [browser guide](../../client/ui/station_guide.hpp) suggests one observation per station. Bounded experiments display their limit in station seconds. Native checkpoint experiments have no replay budget.

The eight [geometry and stock stations](geometry_stations.inl) have a 60-second budget. Use the keys while held to compare mixed ray hits, probe the cast iron asset, remove and restore a rim, edit one of 100 stove instances, adjust a cabin opening or cut a pier. The heated panel pair advances while armed. Move the hot panel between rooms and check both energy readings. At **Oak and shavings** press X for a scoop and Y to pack 375 g. Compare retained, loose and packed mass. R cannot return the stock until Y unpacks it. The authoritative [geometry owners](geometry_sites.cpp) hold these edits in memory. The first oak preparation can delay command handling. [Geometry tests](../../tests/geometry_sites.cpp) cover probes, material balances, refusal and restoration.

Under **Sound**, arm the station with Space. Keep the window in focus and use F7 for local mute. The host changes a shared measuring position or physical input. Each client uses the published readings to [drive its mixer](../../client/audio/station_sound.hpp). A visiting observer's own camera is independent of the measurement position.

| Station | Limit | Observation |
|---|---:|---|
| Listen to the hearth | 60 s | V turns the listener. X moves outside. Compare fire gain, stereo direction and wind. |
| Pan on hot iron | 180 s | A finite fire heats the iron to at least 160 °C during preparation. Press V to add cold water and follow the sizzle and boiling readings. |
| Tap and receiver | 60 s | Move the cup with X or insert a board with B. Compare flow, retained water and the impact surface. |

The [audio test](../../tests/station_sound.cpp) checks the sensor and generated stereo samples without requiring an audio device. The physical world holds no playback cursor or audio samples.

## Repeat the checks

Run `ctest --test-dir build-unified -R "^(shared_stations|shared_session|replay_station|geometry_sites|land_sites|air_drive_sites|station_sound)$" --output-on-failure` after building the corresponding test targets. Adjust the build directory as needed.

[Shared station tests](../../tests/shared_stations.cpp) exercise every address, cold input, advance, save, restore, continued advance with different observation counts and reset. Some keys require an earlier change before they can be accepted. Additional cases cover the controls above, material inertia and mismatched saves, an unobserved wheel against the original fixture, a guest refusal, disabled access, stale commands, malformed world replacement and loopback restoration. [Replay tests](../../tests/replay_station.cpp) isolate bounded input recipes. These checks establish specific state and delivery properties. They leave long-duration load, cross-platform numerical reproducibility and arbitrary combinations open.
