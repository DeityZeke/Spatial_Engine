# A Simple Little World

*What will you make of it?*

![Main menu with the Riverlands illustration](../benchmarks/results/c3/ui/title.png)

Open [Play.cmd](../Play.cmd) on Windows. If the product or required shaders are missing, it runs [Build.ps1](../Build.ps1) first. After source changes, run the build explicitly. The default output is `build-unified`. The title screen does not start the simulation or initialize Vulkan.

Use the mouse, Up and Down, or Tab and Shift+Tab. Enter confirms. Escape steps back. Long lists support the mouse wheel, Page Up, Page Down, Home and End.

| Goal | How to play |
|---|---|
| Explore a fresh Riverlands | Choose **Single Player**. One in-process host advances the world without a listener. Drag to aim, fly with WASD, rise with E, descend with Q and accelerate with Shift. |
| Save or return | The host uses **F5** to replace its slot and **F9** to load it. **Esc** opens the [session menu](../benchmarks/results/c3/ui/pause.png). Main menu and Exit discard unsaved session state. |
| Play together | Start [Server.cmd](../Server.cmd) or choose **Multiplayer** then **Host a game**. Other windows choose **Multiplayer** then **Connect** on the same computer. |
| Inspect the world | Open **World Laboratory** from the session menu or press **F10**. **F3** shows the profiler. While profiling, **F4** requests CSV output. **F12** captures a PPM frame. |
| Change client preferences | In [Settings](../benchmarks/results/c3/ui/settings.png), select a value to cycle the frame limit, drag sensitivity, performance overlay or game hints. A display may still synchronize uncapped presentation. |

## Hosting and recovery

The [connection screen](../benchmarks/results/c3/ui/connect.png) accepts loopback only. Click Address to switch between `127.0.0.1` and `localhost`. Select Port and type digits to replace it. Enter selects Connect. An [invalid port](../benchmarks/results/c3/ui/invalid-port.png) stays on the form. A [failed connection](../benchmarks/results/c3/ui/failure.png) returns through an error page. The client never silently starts a substitute authority.

Only use trusted local processes. The TCP transport provides no authentication or encryption. The root server launcher delegates controls to the first connection. The bare server leaves remote administration disabled unless started with `--allow-admin`. A listen host keeps administration on the local seat. The server enforces station access and can reject it with `--no-labs`. See [Shared Riverlands](Shared_Riverlands.md) for the protocol and persistence contracts.

The private menu requests a suspension through the command queue. Closing the menu restores play if the simulation had been running. A manual pause stays in effect. Multiplayer menus keep consuming authoritative frames and never pause a dedicated or listen host. Leaving a listen session as host ends that world for everyone. A dedicated process survives client departure.

The default save root is `%LOCALAPPDATA%\SpatialEngine\Saves`. For isolated runs, `ASLW_SAVE_DIR` overrides `SPATIAL_SAVE_DIR`. Embedded and listen sessions use `Terrain\shared-grid.srv` or the historical mesh slot `Terrain\shared-mesh.srv`. Server.cmd uses `Terrain\dedicated.srv`. Give each writer its own slot. The client stores preferences in `%LOCALAPPDATA%\SpatialEngine\client.ini` or in `client.ini` under the override root. Preferences never enter the world checkpoint.

## Development tools

- [Studio.cmd](../Studio.cmd) or `Play.cmd --studio` opens the local mill editor. **Tab** selects a site. Use the arrows or the minus and plus controls to change a field. **Insert** duplicates with a new identity and **Delete** removes a site. Keep one to eight sites. The default plan contains three. Insert searches for a nearby supported location. A full plan needs a free slot before duplication. X and Z are whole metres and yaw uses quarter turns. Placement checks include terrain, existing cuts, nearby trees, spacing and drive configuration.
- **F7** saves the draft to `Studio/river-mills.aslw` under the save root. **F8** reloads it. **F6** enters play or returns to the editor. Every accepted preview starts a fresh test world. F5 and F9 during test play use `Studio/test.srv`. Returning to the draft discards unsaved test history. Neither file replaces the ordinary player save. [Mill authoring commands](../game/gameplay/River_mill.md#authoring-workflow) use the same checked definitions.
- [MakeVoxelObject.cmd](../MakeVoxelObject.cmd) opens the [mesh import and voxel editor](Make_Voxel_Object.md). Exported MVX assets are development files. Importing a mesh grants no live material stock. Use [place_object](../game/gameplay/Authored_scene.md) to validate and publish a plan in a development copy. Enter Riverlands, press **0** and use **O** for each object. This editor is separate from the mill preview.

In ordinary new games press **F1** for the first [watermill](Shared_Riverlands.md#watermills) or **F2** to cycle. F10 retains the controlled experiments.

### Object Studio

Press **V** in this editor to open [Room Studio](../game/gameplay/Authored_scene.md#room-studio). The porch example uses independent props. Return with **V** before starting a physical test. F7 and F8 here use a separate room file.

In **Studio.cmd**, press **PgDn** to enter Object Studio. **B** cycles private layouts in this order — finishes, cuts, furniture, patio and the standard workshop. Use **F6** to play, **PgUp** to focus the first piece and **PgDn** to advance. **H** toggles the HUD. **F6** returns to editing. Each layout starts a fresh test, discarding private edits. On the patio press **End** to release the support, wait for settlement and press **PgUp** again. The table, stools and tableware move as one object. [See the comparisons](../benchmarks/results/g1b/README.md).

Open Studio, then press **PgDn** from the mill editor. This enters a disposable copy of Riverlands. Use **Tab** to select a piece, **Insert** to duplicate into free space or **Delete** to remove a placement. Select Asset, X, Z or Yaw with up/down. Click the minus or plus controls or use left/right for a definition change, 5 cm shift or quarter turn. Edits are staged. **Enter** starts a fresh private world from the validated draft. Invalid drafts leave the prior test running. **F6** switches between editing and [play](Shared_Riverlands.md#workshop-objects). Switch back to editing before using **PgUp** for the mill editor.

**G** in Object Studio cycles through [paired comparisons](../game/content/objects/compare.plan), [shapes and arch](../game/content/objects/forms.plan), [previous workshop](../game/content/objects/c3i.plan) and [current workshop](../game/content/objects/workshop.plan). Each change starts a fresh private preview. Apply pending changes with Enter first and save any layout you need with F7 before switching. Press **F6**, **PgUp**, then **PgDn** in play. Each pair shows the modular model first. Press **H** for a clear view. **F6** returns to the editor.

**F7** saves the validated draft to `Studio/workshop.plan` under the save root. **F8** restores the draft, then **Enter** previews it. A draft contains placements only. Use F5 and F9 in play for physical checkpoints. To distribute a starting layout, package the reviewed draft as `objects/workshop.plan` with its exact [catalogue and assets](../game/gameplay/Authored_scene.md). Studio lists admitted definitions. Add an explicit slot binding for each used material when packaging new art. There is no runtime content download. Only the sole authorized player in local Studio can replace this test world.

## Ordinary workshop

Use **5–9** from ordinary play on all host types. [Shared Riverlands](Shared_Riverlands.md#river-workshop) lists the oak, supports, range and cistern sequence. It works with laboratories disabled. Installed stock survives F9 and a detached observer. A temporary carry reservation expires on departure from the server or world replacement. The application builds the distant horizon from pristine recipe data even when the first server frame already contains edits. Near terrain uses the received edits.

## World Laboratory

Open the [browser](../benchmarks/results/c3/ui/browser.png) and scroll through 25 categories with 137 shared stations. Pick a category, then an entry. You can also type part of a title or capability ID at the top level. Try [HYD03](../benchmarks/results/c3/ui/search.png) to find the waterwheel in both the shared and local trials. The filter ignores spaces and hyphens. Backspace erases a letter and Escape clears the filter. The details panel gives the controls, relevant capability identifiers and location or comparison scope. Each shared station includes [a measurement to try](../client/ui/station_guide.hpp), the 12 m interaction range and either its time limit or a native checkpoint label. Try [SND03](../benchmarks/results/c3/ui/sound-guide.png) to compare the bounded pan with its local control.

- **Riverlands** visits a shared work site. Keys 1 through 4 visit the hillside, oak, river and forest overlook. Keys 5 through 9 visit the workshop, range, two pier positions and cistern. Dig with X and restore with R. Near the oak, L shakes leaves and C cuts the tree. By the river, F transfers water from the reserve and T recovers it.
- **Shared stations** use the [typed definitions](../game/laboratories/stations.hpp). At **Hydraulic machinery** → **Delayed waterwheel**, the host presses Space to run and V to operate the gate. Compare the [two reservoirs, in-flight mass and wheel response](../benchmarks/results/c3/ui/wheel.png). Backspace resets only this fixture. Press 1 to leave. Active trials can keep advancing without a viewer. A stand in the landscape and a panel on the screen show measurements from the server. The stand has no physical mass or collisions. It does not model the machine itself.
- **Geometry and stock** compares shared geometry, surface edits and material inventories at eight stations. At **Oak and shavings**, press X for a scoop, then Y to pack 375 g of loose wood. Try a second X for a cove. Unpack with Y before using R to return the wood to this tree. The packet stays inside the fixture. The first visit prepares the full oak and can briefly delay the session.
- **Technical checks** run eight [bounded comparisons](../client/diagnostics/technical.hpp) with private inputs, including [CPU and Vulkan coverage](../benchmarks/results/c3/ui/coverage.png). Wait for the report before launching the next check. These independent controls cannot change the current world. Their results qualify only the stated samples.
- **Local comparisons** load 42 [historical scenes](../client/ui/comparison_routes.hpp) inside the same game process. Their state and save formats remain separate. Switching scenes discards transient comparison state. **Esc** then **Return to Riverlands** returns to the retained private world. Its running obligations continue while a comparison has the display. These scenes preserve their own controls and views, including for trials that also have shared stations.

The last two sections are available in private play and local comparisons. Direct launch arguments also work, including `--laboratory`, `--clearing`, `--terrain`, `--thermal-lab`, `--heat-array` and `--ridge`. Put `--traditional` first to exercise the alternate geometry provider. Use `--embedded` for a new private world, `--resume` to load its existing slot, `--host 37641` to listen or `--connect localhost:37641` to join.

## Limits and verification

Loading reports actual stages. Escape can cancel between stages and while waiting for the first server frame. A synchronous terrain build, Vulkan initialization or active diagnostic must finish before returning control. A comparison switch reconstructs presentation resources. Network failures can share an error message when the server closes before sending a baseline.

Run [Menu.ps1](../tests/Menu.ps1) on an interactive Windows desktop, separately from other desktop or timing tests. It creates a fresh folder beside the game for each run. The script sends Windows input, reads lifecycle and command markers, captures menu windows and requests game frames through F12. The script uses a socket bound without a listener to test connection failure. The full run adds a disposable corrupt save and a client copy without shaders.

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tests\Menu.ps1 -AllStations -AllComparisons -AllChecks -FailureChecks
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tests\Menu.ps1 -Traditional
```

The [desktop results](../benchmarks/results/c3/ui/README.md) cover command outcomes and screen production. The smoke test does not prove numerical equivalence, identify every visual defect or measure long-duration stability. Keep the independent physical checks and [two-player desktop test](../tests/Multiplayer.ps1).
