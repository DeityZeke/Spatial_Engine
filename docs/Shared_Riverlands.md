# Shared Riverlands

[A Simple Little World](Application_Lifecycle.md) has one authority for up to 16 players, including an in-process host. Build the game and server together. Wire protocol 9 requires matching peers and identical object content. Shared save versions 1 through 6 have separate checks.

## Play

| Goal | Action |
|---|---|
| Private world, no socket | [Play.cmd](../Play.cmd) then Single Player, or `Play.cmd --embedded` |
| Listen host | Multiplayer then Host a game, or `Play.cmd --host 37641` |
| Dedicated | [Server.cmd](../Server.cmd) or the bare server below |
| Additional player | Multiplayer then Connect, or `Play.cmd --connect 37641` |

The first connection to Server.cmd gets host controls. A listen host keeps those controls on its own seat. Use one listener per port. Only trusted processes on the same computer should connect. The listener uses TCP on 127.0.0.1, port 37641 by default. There is no authentication or encryption.

1. Both players start on the same hillside. Press **X** to dig a parcel and **R** in the other window to return it. The second player can see and change the first player's work. Both share the stock.
2. Press **4** in one window to watch the oak and **2** in the other to approach it. Press **L** for loose leaves and **C** four times to fell it. Wait for each response. Press **2** again after it settles to line up on a log section and **C** to recover it.
3. Press **3** in both windows. Press **F** to transfer 12,000 L from the reserve, then **X** while still aimed at the sill. Watch the outflow. For a shared-world test, leave one player here and press **1** in the other window to return to the hillside. The water total stays visible there. Send both players away, wait, and return with **3** to see how far the flow has spread. **T** recovers the water at the river.

| Keys | Action |
|---|---|
| WASD, E / Q, Shift | Fly, rise / descend, accelerate |
| Mouse drag or arrows | Aim |
| H, F3, F4, F12 | Toggle help, toggle profiler, export while profiling, capture frame |
| P, N, B | Host pauses or resumes, advances one paused step or cycles foliage wind |
| F5, F9 | Host saves or replaces the shared world |
| F10 | Open [World Laboratory](../game/laboratories/README.md). Guests can observe. Use 1 to leave a station. |
| Esc | Open the session menu. Only a private world suspends automatically. Closing a listen host ends its world. A separate server keeps running until stopped. |

Nearby observers appear as floating cameras with a forward lens. Two players using the same bookmark can coincide. Move apart to see each other. The peer list covers the current 32 m horizontal tile and the eight adjacent tiles. The HUD shows total participants, local neighbours, world generation, physical step and the latest action result. The original [Terrain laboratory](../games/clearing/README.md#terrain) remains available independently with its full collection of research tools.

## Camera movement

The server steps at 60 Hz and normally publishes 20 snapshots per second. Rendering at 60 fps used to repeat each position for roughly three draws. The [local camera](../client/session/eye_playback.hpp) now moves between confirmed positions using elapsed render time and server tick differences. The same path serves the comparison deck, Riverlands and shared stations. The view starts at walking height on the deck.

Playback starts four ticks behind the server timeline (about 67 ms). It can buffer up to six ticks of history (100 ms) and eases excess delay away at up to 3% extra speed under ordinary delivery. It stops at the newest sample if data runs out. A gap over six ticks, a long rendering pause, world replacement, travel or a change of close-up starts a fresh history. Mouse look stays local. Input changes go out on the next client step. Movement, targeting checks and interactions still use the server's position. Other players' markers still update at publication cadence.

[Timing tests](../tests/pacing.cpp) exercise 30, 60, 120 and 144 fps with irregular deliveries. Run [the Windows play test](../tests/SizeComparison.ps1) with `-Motion` to measure forward and reverse walking on the deck. It compares the latest confirmed and displayed positions on the same draws, excluding the first 200 ms of each direction. These counts describe camera movement before presentation. They cannot detect dropped frames at the monitor.

In the [0.1.2:2 walking trace](../benchmarks/results/size-comparison/walk.csv), embedded grid play changed the raw position in 34 of 99 steady intervals and the displayed position in all 99. The TCP mesh run changed the raw position in 33 of 98 intervals and the displayed position in all 98. Both used the 60 fps cap and default 20 Hz publication rate. Peak displayed speed along the forward axis was 2.472 m/s with a nominal walking speed of 2.4 m/s.

## Size comparison

Click **Visit size comparison** at the upper right or press **0**. Walk with **WASD**, hold **Shift** to move faster and drag to look around. The 16 m × 16 m deck has a one-metre grid and stops you at the edge. The eight fixed cubes share a front edge on the bench. Their side lengths are 1 mm, 8 mm, 16 mm, 1/16 m (62.5 mm), 0.1 m, 0.25 m, 0.5 m and 1 m.

- **Space** shows the [whole bench](../benchmarks/results/size-comparison/overview.png). Use **9** to compare the [four smallest cubes](../benchmarks/results/size-comparison/small.png) at the same scale.
- Press **O** repeatedly to inspect the wooden stool, hollow mug, flower, shaped stove and second stool on the east side. The label shows the targeted instance, palette entry and total occupied volume for that entry. Walk to leave a close-up. [The placement guide](../game/gameplay/Authored_scene.md) explains definition reuse and body checks.
- **1–8** or the matching buttons frame one cube at a time. Each close-up changes camera distance. Walking resumes at standing height.
- Click **Return to last position** or press **0** again. The server remembers each visitor's position and view for this trip. If the return point is occupied by terrain or workshop geometry, you return to the hillside. Replacing the world or disconnecting clears the trip.

The [game recipe](../game/gameplay/size_comparison.hpp) places the deck at x = 4096 m outside the terrain. The renderer subtracts the deck origin before converting positions to single precision. The display has no stock, harvesting or save data. The [session tests](../tests/shared_session.cpp) check dimensions, movement and travel. The [Windows play test](../tests/SizeComparison.ps1) exercises the controls and captures the views. Add `-Network -Traditional` for a dedicated server and mesh client.

## Workshop objects

In **Studio.cmd**, press **PgDn** to enter Object Studio. **B** cycles private layouts in this order — finishes, cuts, furniture, patio and the standard workshop. Use **F6** to play, **PgUp** to focus the first piece and **PgDn** to advance. **H** toggles the HUD. **F6** returns to editing. Each layout starts a fresh test, discarding private edits. On the patio press **End** to release the support, wait for settlement and press **PgUp** again. The table, stools and tableware move as one object. [See the comparisons](../benchmarks/results/g1b/README.md).

Start a **new** Riverlands world (seed 3701). Press **PgUp** or choose **F10 → Riverlands → Workshop objects**. **PgDn** cycles between the two stools, hollow mug and flower. The static display at **0** remains a separate control. The HUD shows the targeted cell, palette label, bound density, remaining mass, source and support. New worlds use the modular pieces. A resumed C3i world keeps its original objects. [Studio](Application_Lifecycle.md#object-studio) offers both generations side by side and a second arrangement with the arch and smaller forms.

| Input | Result |
| --- | --- |
| Delete | Remove occupied cells in the targeted aligned 8 × 8 × 8 region. A successful cut puts the exact material parcel in hand. One parcel can be outstanding across the installation. |
| 5 then Home | Visit the yard and deposit the parcel on the salvage rack. The rack tracks mass separately from uncut beams and fuel. |
| Insert | Aim at the source piece to reclaim a waiting parcel after a disconnect or reload. Another connected player's parcel stays with them. |
| End | Retract that piece's plinth. Keep the vertical path clear. The body falls under gravity to the deck and stops. A moving piece cannot be cut. |
| P then N | Host pause and single step. Watch the support and fall. F5 saves, F9 restores. Use PgUp or PgDn to return to an object after load. |

The server verifies visit, scene revision, sightline, cell, supported geometry and resource availability. An old request can fail after another player acts. Re-aim before retrying. Each piece accepts at most eight cuts and must retain bottom contact geometry. Removing cells does not simulate general breakage or a falling leg. [Placement and ownership](../game/gameplay/Authored_scene.md) · [Studio](Application_Lifecycle.md#development-tools) · [Measured results](../benchmarks/results/c3i/README.md).

## Watermills

The default seed has three installations. The editor accepts up to eight. Mills 401 and 403 are about 28 m apart. Both remain visible when their 80 m interest regions overlap. The nearest supplies controls, which check aim, distance, stable ID and version.

Start a fresh Riverlands game on the standard seed. Choose **Watermill** from F10 or press **F1**. **F2** cycles through the installed sites. The original delayed wheel and rack experiments remain available in F10 with their own controlled inputs.

| Control at the mill | What changes |
|---|---|
| X | Toggle the gate and watch the two tank levels, race, rotor and work reading. Head falls as water moves. |
| C | Apply or release the brake. |
| L | Connect or remove the independent resisting load when the rack is disengaged. |
| V | Couple or uncouple the gate rack. Engaging it unloads the independent load. A blocked engagement may fail. |
| T | Collect 250 mL. Close the gate and wait for the last race packet to arrive first. |
| P, F11, P | As host, pause, advance the whole world by 60 physical steps and resume. |

Use **9 G** to deliver the flask at the workshop cistern. **T Z** there puts the cup under the tap and starts flow. After filling, **Z T** closes the valve and takes the cup inside. **6 F** pours into the pan. Heat it with the ordinary workshop fuel sequence below. The receiver, flask and cistern have finite capacity. A failed delivery leaves the flask filled. Each mill owns one flask. Disconnect or save and reload leaves an outstanding flask on its source rack, where another visitor can claim it with **T** without another withdrawal.

[The mill definition](../game/gameplay/River_mill.md) sets geometry and initial conditions. The three initial tank pairs and the existing workshop supply are independent. Water in transit already belongs to the wheel system. Moving a flask between bookmarks is player transport with no simulated lifting cost. The renderer shows committed motion and a reduced channel model. The ordinary river reserve remains separate.

**Save compatibility.** SRV1 v5 and v6 check the static object plan before loading. Keep the plan and MVX files with the version used to save. Versions 4 through 6 preserve installation identities, configuration, native physical history, water obligations and replenished timber claims. Loading checks aggregate withdrawals against pending flasks and workshop receipts before replacing the world. Older saves retain their original installations. Start a new game to see mills in a world previously saved without them. Studio uses [separate authored drafts and test saves](Application_Lifecycle.md#development-tools).

## River workshop

Near the workshop, **F2** compares [MVX appearance modes](Material_Appearance.md) locally. To work with the independent porch composition, open Studio.cmd and use **PgDn → V**. [Room Studio](../game/gameplay/Authored_scene.md#room-studio) retains the landscape and workshop but draws a private draft over the placement area.

Start **Play.cmd** in a fresh private game, or follow the same route on a listen or dedicated host. The site is on the original seed 3701, at **(−210, 75.25, −275) m**. Bookmarks set your position and aim. Wait for a receipt after each key. The shared handcart can check out one receipt at a time. Another player can use unclaimed installed equipment.

| Step | Controls and result |
|---|---|
| Excavate and place | At **1**, press **X**, **Y**, **7**, **Y**. Repeat with **1 X Y 8 Y**. The two GEO1 parcels support a short beam. Y at an unloaded pier recovers its parcel. Y by its source returns the checkout. **R** at the cut restores only the latest unclaimed receipt. Remove the beam first. |
| Recover wood | **2**, optionally **L**, then **C** four times. **4** overlooks the fall. After the oak settles, **2 G** targets a section and checks out 0.01171875 m³. Free timber excludes committed and carried beams. **G** while carrying wood releases the reservation. |
| Build and dismantle | **5 V** spans both supports. Press **V** again in the yard to recover the beam. With a missing support or obstructed destination placement fails and the cart keeps its load. |
| Process and heat | At **5** press **J** five times to deliver, saw, split, take one quarter and load it. **6 I** lights the range. **K** changes the flue, **M** the sash and **O** the door. Watch power, oxygen, smoke, signed flow and plate temperature. Another pair of J presses loads another available quarter. |
| Move water | **9 T Z** places the cup under the tap and opens it. Watch mass rise, then **Z T** to close and return it. **6 F** transfers cup water into the range pan. **U** spends one separate 250 g dose. At the river F and T still operate the river reserve. |
| Test continuity | Use **3** to leave. Return with **6** after several seconds. The host can **P F5**, change an opening, **F9**, return with **6**, compare readings and resume with **P**. A guest can operate the equipment but cannot save, replace or pause the world. |

The [site owner](../game/gameplay/river_workshop.cpp) protects its pad from excavation. An old cut under the pad disables the site so the cut survives. To replenish, return to the settled oak and use **2 G**, then **5 J** to queue a spare. After the active beam is completely consumed, **J** admits the spare. Its tree receipt remains charged even after retirement. A checkout temporarily reserves source stock and returns on disconnect or world replacement. Installed material and active work persist. Physical time continues away from the site. See the [range contract and endurance limits](../game/gameplay/River_hearth.md).

## Processes and persistence

The host command starts the shared session with a direct player and a loopback listener. The embedded command creates no listener. An explicit connect never starts a replacement world on failure.

```powershell
.\build-unified\A_Simple_Little_World.exe --embedded
.\build-unified\A_Simple_Little_World.exe --host 38901
.\build-unified\A_Simple_Little_World.exe --connect 127.0.0.1:38901
```

To avoid opening a game window entirely, run the standalone server or use the game's **--server** entry point. These use the same server loop. Launch the client separately. The following commands describe alternative runs. Save with F5 before stopping with Ctrl+C. Use the resume command only after creating the file.

```powershell
.\build-unified\Spatial_Server.exe --port 38902 --save build-unified\demo.srv --allow-admin
.\build-unified\A_Simple_Little_World.exe --server --port 38902 --save build-unified\demo.srv --resume
.\build-unified\Spatial_Server.exe --ticks 72000
```

The bare executable grants no remote administration. **--allow-admin** delegates controls once per process, including in Server.cmd. Reconnecting starts a new session without the old privilege. **--seconds N** bounds listener lifetime, **--publish-hz N** sets the routine output rate from 1 to 60 Hz, and **--ticks N** runs exactly N manual owner opportunities offline. A paused save remains paused. Build only the dedicated target with a C++20 toolchain and CMake.

```powershell
cmake -S . -B build-cpu -DSPATIAL_PREVIEW=OFF -DSPATIAL_CLEARING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-cpu --config Release --target spatial_server
```

The game launchers use `%LOCALAPPDATA%\SpatialEngine\Saves\Terrain` or an override under `%ASLW_SAVE_DIR%\Terrain` or `%SPATIAL_SAVE_DIR%\Terrain` in that order. Embedded and listen modes share the corresponding **shared-grid.srv** or **shared-mesh.srv** slot. Server.cmd uses **dedicated.srv**. The bare server uses **shared-riverlands.srv** in the working directory unless given **--save**. Use one writer per slot. A new run starts fresh unless explicitly resumed or loaded. Closing never overwrites a slot.

An SRV1 envelope carries a format version, frozen recipe, seed, physical step and existing terrain checkpoint with its own validation. Ordinary Terrain saves and old layouts retain their original loader and paths. New Riverlands worlds use v6 with the material scene, the v5 comparison content check and v4 installation records. Existing worlds without this supply keep their earlier installation set. The historical v1 survey and v2 [trial table](../game/laboratories/README.md) can retain their old envelopes. The v3 workshop control remains available without initial mills. Versions before v5 have no object revision. An older executable cannot read these new records. [Compatibility and fixtures](C3_Controls.md#which-reader-owns-an-older-save). Use the same file with the server's --save and --resume options or a copy in the private world slot. Never rename an independent survey or cabin save into that slot. A bad station prevents publication of the entire replacement. The dedicated --no-labs flag denies access, including for administrators, while restored owners continue running. The session repositions observers on successful reload. It discards old motion, preserves connection identity and command ordering, and rejects actions still addressed to the retired generation. It never stores a network session, client cache or socket in the checkpoint.

## Runtime contract

- The [authority](../server/application/shared_world.cpp) owns a single simulation, with stable session IDs. It accepts intentions and typed requests. It rechecks target, reach, stock, tree identity and phase on its own geometry. For terrain restoration, the most recent removed parcel must be within reach and clear of all observers. Admission order breaks same-step conflicts. A second attempt against changed stock can fail even for a different parcel.
- The [scheduler](../engine/runtime/causal_schedule.hpp) uses steady elapsed nanoseconds. The mandatory 60 Hz owner step runs before a coincident presentation deadline. Command outcomes and joins wake an earlier publication. Routine 20 Hz frames may coalesce. Work past four missed physical opportunities per pump remains due. Ordinary rendering stalls never advance the owner or drop its steps. P stops environmental steps while allowing input. A successful generation replacement excludes reconstruction time from the restored clock. Loading is synchronous.
- Each step accepts up to four discrete commands per player. Channels bound pending commands and undelivered outcomes at 64 each. Latest motion replaces older intent and expires after 12 owner opportunities. A full submission lane returns failure. Outcome overflow closes that peer even with an outstanding frame. Each admission releases closed seats before checking capacity. A replacement receives a fresh ID and one of 16 reusable plot stations. A malformed peer cannot inject an arbitrary pose, snapshot or path. Disconnecting can abandon queued requests. There is no durable per-player transaction history.
- Both routes use the same [structural snapshot](../network/replication/world_image.cpp) and [local fields](../network/replication/local_fields.cpp). The embedded path hands out immutable references. Each client installs a presentation copy with its own caches. The [TCP path](../network/session/session_net.cpp) requires a matching protocol, recipe and seed. The network reader uses the client's immutable stand and a private copy of the strata chart.
- The authority groups nearby players by 32 m tile. Each observer has a private view and outcome queue. Exactly one frame may await application per TCP client. The acknowledgement follows installation, before GPU presentation. A stalled client keeps its last sent records while the mailbox can replace obsolete observations. Reconnection receives the current state with a new player ID.
- The transport can interrupt its socket wait when input, an acknowledgement or a new observation arrives. A private loopback datagram carries a wake signal. Commands and observations remain on TCP. The normal wait has a 50 ms timeout and falls back to short connected polling if the wake endpoint cannot be created.
- Handshake timeout is 5 s. An unconfirmed frame expires after 20 s. Incoming application messages at the server are capped at 128 bytes. Transport frames are capped at 8 MiB and a world body at 6 MiB. The trial also limits terrain edits to 8,192 outstanding parcels, tree cuts to 4,096 changed stems and loose foliage to 64,000 groups. Existing model limits can bind earlier.

## What follows a player

| Information | Publication rule |
|---|---|
| Earth, timber, log poses, crown stages, wind mode and pause | All players receive the same structural changes. A distant cut can change the skyline. |
| Water | The shared HUD reports litres transferred from supply everywhere. A nearby view receives the entire connected water body with its geological revision. |
| Workshop | A 96 m sphere selects the cabin reading, placed supports and fuel masks. Distant observers retain the revised stock summary. Wire overhead is zero bytes at an untouched distant site, eight when edited and 148 nearby. Committed parts derive from the same recipe. |
| Material scene | Wire 9 adds an eight-byte catalogue revision and a four-byte presence flag to state. Only a visible workshop with this installation sends the scene view. The view adds 36 header bytes, 76 bytes per placement and four bytes per removal. Each client already has the bound geometry. |
| Loose leaves | A 64 m horizontal tile owns each group by its current position. An observer receives the home tile and eight neighbours, covering the 42 m draw range. |
| Nearby cameras | An independent 32 m tile and neighbours. A camera can leave the peer list while still receiving the same water. |

Tile ownership uses floor on both sides of zero. Water uses the tile containing its site centre and the same one-tile halo as loose leaves. These boundaries control delivery only. A discarded field in a presentation copy gives no evidence of absence in the simulation. Only the authority saves and advances physical state.

A TCP observation lists every included record in key order and names the previously applied serial within the same generation. A retained record can use unchanged bytes, a [checked byte delta](../network/replication/record_delta.hpp) or a full replacement. The encoder shares the current serialized record across peers and chooses the patch against each peer's own confirmed copy. The receiver checks the structure, site, cloud identities, positions and duplicates before exposing the new view. An omitted key retires immediately from presentation, even if the world is paused. Reload and reconnect clear every baseline. A malformed update ends that connection.

TCP protocol 9 retains two protocol 3 shortcuts after the exact prior acknowledgement.

- A zero camera count repeats the last complete nearby roster. The sender compares each ID, visit and pose. The receiver checks that the roster includes the current self at its reported pose and fits the population. Changes send the complete list.
- Each endpoint may keep one serialized water record per peer, up to 64 KiB of payload, for up to 120 publication serials since the last included view. Extra command publications count too. Re-entry always supplies a checked patch or replacement. The receiver reconstructs water against the current geology before displaying it. Dropped leaf pages still require full replacement.

The water allowance bounds eligible payload, excluding allocation overhead. While waiting for acknowledgement a connection can still hold its last transfer until the timeout. Neither shortcut affects which physics run.

## Boundaries and evidence

[P2 presentation](../benchmarks/results/P2_Riverlands.md) applies to embedded, listen and external TCP clients. An unchanged scene may reuse client GPU colour while the host advances and the HUD updates. A received edit or player marker change forces a fresh scene when its display data changes. No new server cache, protocol change or additional gameplay switch is required.

Riverlands uses seed 3701. Independent survey edits and private comparison inventories stay separate from controlled [station domains](../game/laboratories/README.md). The server retains an immutable site record across pose-only and timber updates in the same generation and geology revision. Network readers reuse the installed site only after matching its encoded bytes. A generation replacement clears that reuse. Structural encoding and per-peer comparisons still include a global record. After a fully settled interval the authority keeps the group count at the front of each immutable page. New releases regroup only the appended suffix, rebuilding an affected tile or removing a vacated tail. The next changed support stamp invalidates the prefix. Reload starts a fresh directory. Until all leaves have settled at least once, every group remains eligible for regrouping. In regional mode unobserved water changes update summaries while detail waits for a nearby reader. Arrival forces capture even if the solver has since stopped. Resting field clocks can lag the owner until the next relevant change. There is no multi-revision baseline history, mixed-version content negotiation, full client prediction or Internet service. The [local camera](#camera-movement) interpolates between published positions. The scheduler leaves numerical stepping inside existing owners. Changing its rates does not independently accelerate tightly coupled physical solvers.

See [P1k multiplayer and return traffic](../benchmarks/results/P1k_Burst.md), [reader stalls and idle cost](../benchmarks/results/P1k_Soak.md), [falling timber](../benchmarks/results/P1k_Timber.md), [regional play and timing](../benchmarks/results/P1i_Sessions.md), [traffic and re-entry](../benchmarks/results/P1i_Wire.md), [startup memory](../benchmarks/results/P1i_Memory.md), the [original play report](../benchmarks/results/P1_Sessions.md), [scheduler comparisons](../benchmarks/results/P1_Scheduler.md), [transport trials](../benchmarks/results/P1_Transport.md) and [observer controls](../benchmarks/results/P1_Observers.md).
