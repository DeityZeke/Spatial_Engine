# Shared Riverlands

The P1 prototype lets both Windows games play in the same seeded landscape. One owner advances terrain edits, water, foliage and timber. Choose how to reach it at launch. Each session can have up to 16 participants including an in-process host.

## Play

Build with [Build.ps1](../Build.ps1) after updating. The shortcuts also build when the executables or shaders are missing.

| Goal | Microvoxel | Traditional 3D |
|---|---|---|
| Single player with a private server and no sockets | [Embedded](../games/microvoxel/Embedded.cmd) | [Embedded](../games/traditional_3d/Embedded.cmd) |
| Play and let other local clients join | [Host](../games/microvoxel/Host.cmd) | [Host](../games/traditional_3d/Host.cmd) |
| Join a running host or dedicated server | [Connect](../games/microvoxel/Connect.cmd) | [Connect](../games/traditional_3d/Connect.cmd) |

For a separate world process, start [Server.cmd](../Server.cmd), then start **Connect** from each game folder. The first connection gets host controls. A game running **Host** holds those controls itself. Use one listener per port. Only trusted processes on the same computer should connect. The listener uses TCP on 127.0.0.1, port 37641 by default. There is no authentication or encryption.

1. Both players start on the same hillside. Press **X** to dig a parcel and **R** in the other window to return it. The second player can see and change the first player's work. Both share the stock.
2. Press **4** in one window to watch the oak and **2** in the other to approach it. Press **L** for loose leaves and **C** four times to fell it. Wait for each response. Press **2** again after it settles to line up on a log section and **C** to recover it.
3. Press **3** in both windows. Press **F** to transfer 12,000 L from the reserve, then **X** while still aimed at the sill. Watch the outflow. **T** recovers the water. **1** returns to the hillside.

| Keys | Action |
|---|---|
| WASD, E / Q, Shift | Fly, rise / descend, accelerate |
| Mouse drag or arrows | Aim |
| H, F3, F4, F12 | Toggle help, toggle profiler, export while profiling, capture frame |
| P, N, B | Host pauses or resumes, advances one paused step or cycles foliage wind |
| F5, F9 | Host saves or replaces the shared world |
| Esc | Leave. Closing a listen host ends its world. A separate server keeps running until stopped. |

Nearby observers appear as floating cameras with a forward lens. Two players using the same bookmark can coincide. Move apart to see each other. The peer list covers the current 32 m horizontal tile and the eight adjacent tiles. The HUD shows total participants, local neighbours, world generation, physical step and the latest action result. The original [Terrain laboratory](../games/clearing/README.md#terrain) remains available independently with its full collection of research tools.

## Processes and persistence

Both game executables accept the same switches. The host command starts the shared session with a direct player and a loopback listener. The embedded command creates no listener. An explicit connect never starts a replacement world on failure.

```powershell
.\build\microvoxel.exe --embedded
.\build\traditional_3d.exe --host 38901
.\build\microvoxel.exe --connect 127.0.0.1:38901
```

To avoid opening a game window entirely, run the standalone server or use either game's **--server** entry point. These use the same server loop. Launch the client separately. The following commands describe alternative runs. Save with F5 before stopping with Ctrl+C. Use the resume command only after creating the file.

```powershell
.\build\spatial_server.exe --port 38902 --save build\demo.srv --allow-admin
.\build\microvoxel.exe --server --port 38902 --save build\demo.srv --resume
.\build\spatial_server.exe --ticks 72000
```

The bare executable grants no remote administration. **--allow-admin** delegates controls once per process, including in Server.cmd. Reconnecting starts a new session without the old privilege. **--seconds N** bounds listener lifetime, **--publish-hz N** sets the routine output rate from 1 to 60 Hz, and **--ticks N** runs exactly N manual owner opportunities offline. A paused save remains paused. Build only the dedicated target with a C++20 toolchain and CMake.

```powershell
cmake -S . -B build-cpu -DSPATIAL_PREVIEW=OFF -DSPATIAL_CLEARING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-cpu --config Release --target spatial_server
```

The game launchers use `%LOCALAPPDATA%\SpatialEngine\Saves\Terrain` or `%SPATIAL_SAVE_DIR%\Terrain`. Embedded and listen modes share the corresponding **shared-grid.srv** or **shared-mesh.srv** slot. Server.cmd uses **dedicated.srv**. The bare server uses **shared-riverlands.srv** in the working directory unless given **--save**. Use one writer per slot. A new run starts fresh unless explicitly resumed or loaded. Closing never overwrites a slot.

An SRV1 envelope carries the protocol, frozen recipe, seed, physical step and existing terrain checkpoint with its own validation. Ordinary Terrain saves and old layouts retain their original loader and paths. P1 does not import arbitrary laboratory states. The session repositions observers on successful reload. It discards old motion, preserves connection identity and command ordering, and rejects actions still addressed to the retired generation. It never stores a network session, client cache or socket in the checkpoint.

## Runtime contract

- The [authority](../games/clearing/shared_world.cpp) owns a single simulation, with stable session IDs. It accepts intentions and typed requests. It rechecks target, reach, stock, tree identity and phase on its own geometry. For terrain restoration, the most recent removed parcel must be within reach and clear of all observers. Admission order breaks same-step conflicts. A second attempt against changed stock can fail even for a different parcel.
- The [scheduler](../src/causal_schedule.hpp) uses steady elapsed nanoseconds. The mandatory 60 Hz owner step runs before a coincident presentation deadline. Command outcomes and joins wake an earlier publication. Routine 20 Hz frames may coalesce. Work past four missed physical opportunities per pump remains due. Ordinary rendering stalls never advance the owner or drop its steps. P stops environmental steps while allowing input. A successful generation replacement excludes reconstruction time from the restored clock. Loading is synchronous.
- Each step accepts up to four discrete commands per player. Channels bound pending commands and undelivered outcomes at 64 each. Latest motion replaces older intent and expires after 12 owner opportunities. A full submission lane returns failure. Outcome overflow closes the session. A malformed peer cannot inject an arbitrary pose, snapshot or path. Disconnecting can abandon queued requests. There is no durable per-player transaction history.
- [WorldImage](../games/clearing/world_image.cpp) captures one immutable changed state at publication time. Each [client](../games/clearing/shared_play.hpp) applies the same representation to a presentation terrain with its own caches. The direct path shares immutable references. The [wire path](../games/clearing/session_net.cpp) checks recipe, generation, sequence, length and addresses. The network reader uses the client's immutable stand and a private copy of the strata chart. Input and drawing never tick this world.
- TCP peers establish a matching protocol, recipe and seed before admission. The owner shares nearby player lists across observers in the same tile. Each client has separate outcomes and a private view. The listener reuses an encoded image across peers and omits the body after a matching applied revision. Only one frame is awaiting application at a time per peer. A stopped reader cannot pin a queue of every generation. Reconnection requests current state with a new player ID. The acknowledgement follows semantic installation, before GPU presentation.
- Handshake timeout is 5 s. An unconfirmed frame expires after 20 s. Incoming application messages at the server are capped at 128 bytes. Transport frames are capped at 8 MiB and a world body at 6 MiB. The trial also limits terrain edits to 8,192 outstanding parcels, tree cuts to 4,096 changed stems and loose foliage to 64,000 groups. Existing model limits can bind earlier.

## Boundaries and evidence

The shared trial uses Riverlands seed 3701. Eastern grades, shaped edits, the wider atlas tools, other laboratories and private inventories remain separate. Peer visibility is spatially filtered. Environmental changes still replace a global sparse image. There is no per-region baseline history, mixed-version content negotiation, full client prediction or Internet service. Client motion is sampled at the publication rate. The scheduler leaves numerical stepping inside existing owners. Changing its rates does not independently accelerate tightly coupled physical solvers.

See the [play and performance report](../benchmarks/results/P1_Sessions.md), [scheduler comparisons](../benchmarks/results/P1_Scheduler.md), [transport trials](../benchmarks/results/P1_Transport.md) and [observer controls](../benchmarks/results/P1_Observers.md).
