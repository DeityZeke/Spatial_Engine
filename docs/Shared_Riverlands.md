# Shared Riverlands

[A Simple Little World](Application_Lifecycle.md) has one authority for up to 16 players, including an in-process host. Build the game and server together. Wire protocol 4 requires matching peers. Shared save versions 1 and 2 have separate checks.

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

An SRV1 envelope carries a format version, frozen recipe, seed, physical step and existing terrain checkpoint with its own validation. Ordinary Terrain saves and old layouts retain their original loader and paths. Unmodified laboratory collections use the old v1 envelope. Active stations require v2 and the [versioned station readers](../game/laboratories/README.md). Older executables cannot read v2. Use the same file with the server's --save and --resume options or a copy in the private world slot. Never rename an independent survey or cabin save into that slot. A bad station prevents publication of the entire replacement. The dedicated --no-labs flag denies access, including for administrators, while restored owners continue running. The session repositions observers on successful reload. It discards old motion, preserves connection identity and command ordering, and rejects actions still addressed to the retired generation. It never stores a network session, client cache or socket in the checkpoint.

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
| Loose leaves | A 64 m horizontal tile owns each group by its current position. An observer receives the home tile and eight neighbours, covering the 42 m draw range. |
| Nearby cameras | An independent 32 m tile and neighbours. A camera can leave the peer list while still receiving the same water. |

Tile ownership uses floor on both sides of zero. Water uses the tile containing its site centre and the same one-tile halo as loose leaves. These boundaries control delivery only. A discarded field in a presentation copy gives no evidence of absence in the simulation. Only the authority saves and advances physical state.

A TCP observation lists every included record in key order and names the previously applied serial within the same generation. A retained record can use unchanged bytes, a [checked byte delta](../network/replication/record_delta.hpp) or a full replacement. The encoder shares the current serialized record across peers and chooses the patch against each peer's own confirmed copy. The receiver checks the structure, site, cloud identities, positions and duplicates before exposing the new view. An omitted key retires immediately from presentation, even if the world is paused. Reload and reconnect clear every baseline. A malformed update ends that connection.

TCP protocol 4 retains two protocol 3 shortcuts after the exact prior acknowledgement.

- A zero camera count repeats the last complete nearby roster. The sender compares each ID, visit and pose. The receiver checks that the roster includes the current self at its reported pose and fits the population. Changes send the complete list.
- Each endpoint may keep one serialized water record per peer, up to 64 KiB of payload, for up to 120 publication serials since the last included view. Extra command publications count too. Re-entry always supplies a checked patch or replacement. The receiver reconstructs water against the current geology before displaying it. Dropped leaf pages still require full replacement.

The water allowance bounds eligible payload, excluding allocation overhead. While waiting for acknowledgement a connection can still hold its last transfer until the timeout. Neither shortcut affects which physics run.

## Boundaries and evidence

[P2 presentation](../benchmarks/results/P2_Riverlands.md) applies to embedded, listen and external TCP clients. An unchanged scene may reuse client GPU colour while the host advances and the HUD updates. A received edit or player marker change forces a fresh scene when its display data changes. No new server cache, protocol change or additional gameplay switch is required.

Riverlands uses seed 3701. Independent survey edits and private comparison inventories stay separate from controlled [station domains](../game/laboratories/README.md). The server retains an immutable site record across pose-only and timber updates in the same generation and geology revision. Network readers reuse the installed site only after matching its encoded bytes. A generation replacement clears that reuse. Structural encoding and per-peer comparisons still include a global record. After a fully settled interval the authority keeps the group count at the front of each immutable page. New releases regroup only the appended suffix, rebuilding an affected tile or removing a vacated tail. The next changed support stamp invalidates the prefix. Reload starts a fresh directory. Until all leaves have settled at least once, every group remains eligible for regrouping. In regional mode unobserved water changes update summaries while detail waits for a nearby reader. Arrival forces capture even if the solver has since stopped. Resting field clocks can lag the owner until the next relevant change. There is no multi-revision baseline history, mixed-version content negotiation, full client prediction or Internet service. Client motion is sampled at the publication rate. The scheduler leaves numerical stepping inside existing owners. Changing its rates does not independently accelerate tightly coupled physical solvers.

See [P1k multiplayer and return traffic](../benchmarks/results/P1k_Burst.md), [reader stalls and idle cost](../benchmarks/results/P1k_Soak.md), [falling timber](../benchmarks/results/P1k_Timber.md), [regional play and timing](../benchmarks/results/P1i_Sessions.md), [traffic and re-entry](../benchmarks/results/P1i_Wire.md), [startup memory](../benchmarks/results/P1i_Memory.md), the [original play report](../benchmarks/results/P1_Sessions.md), [scheduler comparisons](../benchmarks/results/P1_Scheduler.md), [transport trials](../benchmarks/results/P1_Transport.md) and [observer controls](../benchmarks/results/P1_Observers.md).
