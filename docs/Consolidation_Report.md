# C3 implementation and qualification

31 December 2026 · Spatial Engine **0.1.0:0** · [A Simple Little World](Application_Lifecycle.md) · [Measurements](../benchmarks/results/c3/README.md) · [Register](C3_Migration.md)

## A. Outcome

**Partial.** One game now opens to a menu, enters a private or shared Riverlands and reaches the historical comparisons without launching another game executable. The server offers 137 shared instrumented sites. The browser describes an observation to try, physical reach, the controls and any replay limit. Direct and TCP participants use the same challenge, response, save and observation rules. The C3 application is usable on Windows. The full common-world acceptance gate remains open.

All 232 P2e capabilities have a candidate graphical route. A route can be an isolated check or a comparison with its own clock. A station often covers only one experiment from a broader capability. There is no general transfer of matter between these controlled domains and the ordinary world. No promoted permanent baseline, remote push or master-specification change accompanies this work.

## B. Snapshot and recovery

The local read-only folder is `snapshots/experimental_12_31_26` under the checkout root. Clean main and origin/main were `0308be55123851307b8fa9cd5844f524575ade0f`. The annotated local tag is `pre-c3-post-p2e`. Changes live on `c3/consolidation`.

The 249,918,371-byte project ZIP preserves 2,678 tracked members checked against the Git tree. The evidence and trials archives contain 9,558 and 15,481 additional files respectively. Their combined payload with the ZIP is about 56.46 GB. Generated binaries, caches, repeated captures, credentials, Git internals and external saves are excluded. The tag cannot recover ignored evidence. Keep the local archives when moving machines. See the [manifest, limitations and recovery commands](Pre_C3.md) and [full hash check](../benchmarks/results/c3/verify.txt). Restore the ZIP in an empty directory or create a detached worktree at the tag. Never build inside the snapshot. A separate verified recovery ZIP retains 71 additional files from former output folders. Its digest is in the recovery guide.

## C. Active project structure

```text
Spatial_Engine/
  apps/                 game_main.cpp, server_main.cpp
  engine/               spatial, geometry, materials, lighting, persistence, runtime
    simulation/         air, heat, water, mechanics, motion
  game/                 content, generation, terrain, vegetation, gameplay,
                        laboratories, presentation, runtime
  server/application/   shared authority and command-line host
  network/              transport, session, replication
  client/               application, session, ui, input, audio, diagnostics,
                        presentation, laboratories, renderer/{vulkan,shaders}
  examples/             reusable controls, art and reference recipes
  games/                user guides, comparison profiles and historic captures
  tests/                numerical, lifecycle, recovery and multiplayer checks
  benchmarks/results/   runs, paired controls and conclusions
  tools/                build-time forest preparation
  scripts/  cmake/      automation and build rules
  docs/  PROJECT_MEMORY/
  Build.ps1  Play.cmd  Server.cmd  CMakeLists.txt
```

The earlier flat src and shared clearing implementation now have responsibility-specific homes. Two entry points for grid and mesh and 82 per-profile cmd files gave way to [one game](../apps/game_main.cpp), [one dedicated executable](../apps/server_main.cpp) and two root launchers. [Grid](../games/microvoxel/README.md) and [mesh](../games/traditional_3d/README.md) commands preserve shortcuts as arguments. The two launchers select build-unified exclusively. The local runtime contains only the game, server, shaders and data. Run Build.ps1 to recreate CMake outputs, development tools and the test programs.

The [target graph](../CMakeLists.txt) builds engine services without the client. Riverlands generation and coupled terrain link the numerical libraries. The game uses selected example fixtures. The session links game rules, scheduling, transport and replication. The headless executable needs no window or renderer. The client links the session, game presentation and Vulkan. The [include check](../tests/boundaries.cmake) enforces the main directions. Some transport decoding and session composition still share a library. The Windows host remains large and some technical controls compile selected benchmark or test sources with their CLI entry disabled.

## D. Engine architecture

[Spatial services](../engine/README.md) retain signed coordinates, provider-specific geometry, domain boundaries, queries, change history, checkpoints and independent numerical modules. SX1 keeps implicit terrain positions and validates material-word reuse against its provider and revision. Geometry does not decide material properties. A stock or water operation must debit and credit its actual owners. A field projection, shader, foliage page, observer or cached contact cannot authorize an edit. Separate geometry, combustion, thermal, basin, hydraulic, rigid and supported-shaft solvers keep their own demonstrated bounds.

The [owner clock](Shared_Riverlands.md#runtime-contract) owes 60 Hz simulation opportunities independently of rendering. Regular publication runs at 20 Hz by default. Admission and command receipts can require earlier publication. A pump can leave debt after four missed opportunities. Pausing holds physical advancement and permits controlled stepping. Station activation belongs to the owner. Fixed intervals, model-specific cadence and bounded trial horizons remain distinct from visual residency. No global time acceleration or general multirate solver was introduced.

## E. Game, content and authoring

Riverlands seed 3701 supplies the ordinary hillside, oak, overlook and river. Excavation and replacement, shaking, cutting and timber recovery, water release and recovery, wind, save and reload retain their existing limits. The [local survey](../games/clearing/README.md#terrain) exposes the broader historical landscape tools separately.

The [content guide](../game/README.md) describes the actual workflow. The short timber and long iron [suspensions](../game/content/suspensions.hpp) change rod dimensions, mass, stock, drag and response to an equal angular impulse through compiled definitions. They use the same mechanics, authority, scheduling, wire and renderer. Their stock is local to each experiment. Existing external MVX assets remain separate from extracted surfaces and analytic geometry. Native Windows Release builds prepare a validated species library. An absent or invalid pack takes the original generator path. The game has no new scripting language or universal asset system.

## F. Hosting and publication

The [host](../server/application/shared_world.cpp) owns each world. Single Player connects by in-process channels. A listen host adds the [listener](../network/session/session_net.cpp) and a dedicated process uses the same host. Both clients install immutable structural images and selected water, foliage and nearby observers. Authorization, reach, identities, generation and the current physical state are checked on the authority. A rejected request cannot appoint a different owner.

- Terrain and parcel data can be retained across timber-only updates. Receivers verify identical encoded site data. Log poses and harvesting still participate in a shared structural record. The checked generic delta remains in use.
- Water advances without a subscriber. The regional path can publish the remote total while deferring full detail. Arrival refreshes even paused detail. Acknowledged water reuse remains bounded to one record, 64 KiB and 120 publication serials per peer.
- Once an observed generation of loose foliage settles, the publisher can reuse complete pages. Only new groups and affected page tails need regrouping. Support changes invalidate that assumption. No fully settled interval means the old full pass remains possible. Removed keys retire immediately. Generation changes install fresh state.
- Wire 4 rejects mismatched peers. The shared save reader accepts SRV1 envelope v1 and v2. The latter includes active experimental owners. Validation of a replacement precedes visible generation change. No migration of arbitrary private inventories is inferred. See the [reader audit](C3_Controls.md).
- TCP is limited to trusted loopback. There is no identity authentication, encryption, Internet deployment or durable player account. First-client administration on Server.cmd is a convenience for local development. A bare server defaults to no remote administration.

[Dedicated](../benchmarks/results/c3/new-dedicated.txt) and [listen](../benchmarks/results/c3/new-listen.txt) runs used two real graphical clients, one disconnect and a new connection. The [dedicated repeat](../benchmarks/results/c3/final-dedicated.txt) and [listen repeat](../benchmarks/results/c3/final-listen.txt) passed with the full set of stations compiled in. Both observed edits, the oak, water, a shared reload and a station. The guest could restore a parcel and recover water but could not pause. The dedicated authority continued after departure.

## G. Renderer

The Vulkan terrain pipeline keeps exact retained scene colour where the complete display state matches. Overlays can change independently. The admitted terrain pages, fallback coverage, geological edits, vegetation, light and local markers still use the established paths. Station stands reuse one free survey indicator slot and depth-test against the scene. Their state derives from committed samples. The HUD has exact readouts when vegetation obstructs the stand. The earlier [motion controls](../benchmarks/results/P2_Motion.md) remain useful. The [P2e tree filters](../benchmarks/results/P2_GPU_Visibility.md) remain opt-in. Removing candidate tests alone did not establish lower complete frame cost. Coarse coverage, dense moving foliage, shadow work and moving frame tails remain open.

## H. Application

| Title | Direct connection |
|---|---|
| ![Title](../benchmarks/results/c3/ui/title.png) | ![Connect](../benchmarks/results/c3/ui/connect.png) |
| **Client settings** | **Session menu** |
| ![Settings](../benchmarks/results/c3/ui/settings.png) | ![Pause](../benchmarks/results/c3/ui/pause.png) |
| **Riverlands** | **World Laboratory** |
| ![Riverlands](../benchmarks/results/c3/gallery/riverlands.png) | ![Browser](../benchmarks/results/c3/ui/browser.png) |

The menu starts without a world or Vulkan device. Single Player constructs the host, loads game state and prepares presentation. Escape suspends a running private world through a command. An already paused world stays paused. Multiplayer menus do not suspend the host. Returning to the title discards unsaved world changes. [Settings, recovery, support limits and shutdown](Application_Lifecycle.md) include display pacing, hints, input sensitivity, the overlay and cancel points. Loading and some controls still perform synchronous work.

## I. Catalogue and screenshots

The [complete shared catalogue](C3_Migration.md#shared-stations) lists section, stable Trial ID, metre coordinates, capability IDs and controls for every site. All 137 use the same three hosting options. Access can be disabled. The [station guide](../game/laboratories/README.md) and [bounded recipes](../game/laboratories/Replay_stations.md) give the initial conditions, horizon, limits and checks. The [local catalogue](C3_Migration.md#local-comparisons) preserves independent scenarios by flag. Each family links its original and current sources, tests and unresolved combination. Examples from the actual Windows sessions follow.

| Family | Capture and interpretation |
|---|---|
| Space, geometry and material | [Signed address](../benchmarks/results/c3/gallery/station-Signed-address.png) · [Stove surfaces](../benchmarks/results/c3/gallery/station-Stove-surface-patches.png) · [Oak and shavings](../benchmarks/results/c3/gallery/station-Oak-and-shavings.png) · [Granite core](../benchmarks/results/c3/gallery/station-Granite-core.png) |
| Land and geology | [Riverlands survey](../benchmarks/results/c3/gallery/local-Riverlands-survey.png) · [Excavation order](../benchmarks/results/c3/gallery/station-Crossing-excavations.png) · [Cross-boundary tunnel](../benchmarks/results/c3/gallery/station-Cross-boundary-tunnel.png) · [Dry Fork junction](../benchmarks/results/c3/gallery/station-Dry-Fork-junction.png) |
| Rigid bodies | [Granular release](../benchmarks/results/c3/gallery/station-Granular-release.png) · [Ball pyramid](../benchmarks/results/c3/gallery/station-Ball-pyramid.png) · [Local impact control](../benchmarks/results/c3/gallery/local-Impact-and-fracture.png) |
| Water | [Valley and falls](../benchmarks/results/c3/gallery/station-Valley-and-falls.png) · [Gravity feed](../benchmarks/results/c3/gallery/station-Gravity-feed.png) |
| Atmosphere | [Wind and barrier](../benchmarks/results/c3/gallery/station-Wind-and-barrier.png) · [Three air models](../benchmarks/results/c3/gallery/station-Three-air-models.png) |
| Heat and combustion | [Localized heat](../benchmarks/results/c3/gallery/station-Localized-heat.png) · [Finite forge](../benchmarks/results/c3/gallery/station-Finite-forge.png) |
| Machines | [Peg crossings](../benchmarks/results/c3/gallery/station-Retained-peg-crossings.png) · [Sails and grindstone](../benchmarks/results/c3/gallery/station-Sails-and-grindstone.png) |
| Hydraulic machinery | [Delayed wheel](../benchmarks/results/c3/gallery/station-Delayed-waterwheel.png) · [Water in flight](../benchmarks/results/c3/pair/wheel.png) |
| Vegetation | [Soil and regrowth](../benchmarks/results/c3/gallery/station-Soil-and-regrowth.png) · [Shared felling](../benchmarks/results/c3/pair/fall.png) |
| Construction and shelter | [Heated panel exchange](../benchmarks/results/c3/gallery/station-Heated-panel-exchange.png) · [Panel aperture](../benchmarks/results/c3/gallery/station-Panel-aperture.png) · [Local cabin](../benchmarks/results/c3/gallery/local-Woodland-clearing.png) |
| Time and activity | [Cadence and events](../benchmarks/results/c3/gallery/station-Cadence-and-events.png) |
| Rendering and sound | [Water impact](../benchmarks/results/c3/gallery/station-Tap-and-receiver.png) · [Hearth](../benchmarks/results/c3/gallery/station-Listen-to-the-hearth.png) · [Hot pan](../benchmarks/results/c3/gallery/station-Pan-on-hot-iron.png) · [Night village](../benchmarks/results/c3/gallery/local-Night-lighting.png) · [Cast-iron range](../benchmarks/results/c3/gallery/local-Cast-iron-range.png) · [Coverage check](../benchmarks/results/c3/ui/coverage.png). A screenshot does not verify audible output. |
| Publication | [Placement publication](../benchmarks/results/c3/gallery/station-Placement-publication.png) · [Guest sees dig](../benchmarks/results/c3/pair/dug.png) |
| Combined systems | [Wind-driven mill](../benchmarks/results/c3/gallery/station-Wind-driven-mill.png) · [Restored active wheel](../benchmarks/results/c3/pair/restored.png) |

## J. Migration accounting

The [visual tracker](Capability_Progress.md) and [full register](C3_Migration.md) keep all **232** historical IDs in 16 families. New session infrastructure and extra fixture variants do not inflate the count. At P2e, 36 were Ready and 196 Trial. All 232 had scoped independent checks. The 63 Live, 169 Replay and 214 combined checks retain their original bounded meanings.

| Dimension | Accounting |
|---|---|
| Historical disposition | 172 Adopt, 36 Merge, 24 Reference. The historical tag preserves earlier alternatives and negative results. |
| Current authority | 186 rows have a shared trial, 13 a P1 session path, three further session paths, nine an observer path, eight a technical control and 13 a local view. |
| Ordinary Riverlands evidence | 25 rows with a bounded path, comprising ten Sessions, six Shared subset, seven Display and two Opt-in. 207 open. |
| Access | 137 shared stations, 42 local comparison scenes, eight isolated technical checks. Zero missing candidate routes. |
| Whole-capability production qualification | All 232 still open in that stricter column. Several operations per ID can remain unverified together. |

[Additional controls](C3_Controls.md) account for 227 historical files outside direct inventory links, including tests, examples and benchmark drivers. Narrowly equivalent implementations and comparisons retain separate evidence. The 13 local views cover VIEW-02 through VIEW-10, VIEW-13, VIEW-14, VIEW-16 and VIEW-17. Those comparison scenes demonstrate rendering techniques outside the shared world. The eight controls exercise technical mechanisms separately. Shared stations may have incomplete operation or scale coverage. For example, the peg station moves the whole support and the original test still covers individual peg edits. Do not use the complete route count as a sign-off.

## K. Performance

See [paired measurements, tails, startup, publication, memory and raw files](../benchmarks/results/c3/README.md). The second pair's moving GPU p50 was 9.04 to 9.01 ms and moving frame p95 was 12.60 to 12.44 ms. The first pair was slower after consolidation. The first-frame startup interval fell from 2.70 to 1.29 s on the second pair. The fixed route matched 1,308 frame hashes, 24 photos and both checkpoints. No sustained moving speedup or guaranteed frame rate is claimed. The regional, timber, observer, settled-page and paired-client runs measure different work. Isolated timing of long simultaneous mixed play, recovery latency and saturated lab mixes remains outstanding.

## L. Verification and recovery scope

- [Test results](../benchmarks/results/c3/verification.txt) list the three final suites. The pre-C3 Windows Release control passed 229 tests. The clean unified Release build passed 233. The expanded suite with historical saves, geometry, geology, air and drive experiments and audio passed **238/238**. With preview and clearing disabled the CPU suite passed **119/119**, including controls that exercise game-specific fixtures independently of the application. The preview-free dedicated target built and completed 72,000 manual ticks. The import table contained no Vulkan or UI library. All 114 targets ending in _bench compiled. This does not imply that every timing study was rerun.
- Debug built the game and dedicated server. Ten focused tests passed for source boundaries, structural images, shared sessions, historical saves, stations, replay, air and drive, land, geometry and audio. Linux, POSIX execution, a full Debug suite and sanitizer runs are unverified.
- [Automated desktop play](../benchmarks/results/c3/ui/README.md) used actual windows, input and F12 captures. The grid run visited all 137 shared locations, all 42 comparisons and eight diagnostics. The traditional profile passed a smaller smoke. Resize and image replay checked both profiles. Review of the screenshots and readings identified stands hidden behind vegetation. The affected visits were repeated after relocation. No owner playtest or human audio assessment is implied.
- Headless checks exercised 392 station controls, 20 after establishing required preconditions. They test material-dependent inertia, finite supplies, stale and unauthorized operations, disabled access, corrupted replacement, independent controls, hidden advancement, re-entry, concurrent loopback, reconnect and reset. The [sound checks](../tests/station_sound.cpp) also synthesize stereo PCM from fire, wind, water impact, sizzle and boiling measurements. Short runs cannot certify every interleaving or float implementation.
- Four original QA envelopes from P1, P1i, P1k and P2 contain SRVB records. The [automated test](../tests/shared_history.cpp) loads copies, requires exact v1 re-save bytes and advances 120 steps. In the graphical dedicated run, a visitor observed 8.052 kg in flight and later saw a rotating wheel after save, reset and reload. [The same dedicated v2 file in private play](../benchmarks/results/c3/pair/resumed.png) was saved to a disposable slot and [resumed for 120 steps by the standalone server](../benchmarks/results/c3/portability.txt). Legacy HOT and other survey versions retain their readers and tests. Exhaustive conversion or fresh loading of every historical version remains unverified.
- The [snapshot](Pre_C3.md) passed full SHA-256 validation. Neither normal builds nor product tests open it. The source-history audit uses Git, separately from product tests.

## M. Documentation

The [documentation map](../README.md#3-documentation-map) routes master, specialist contracts, evidence and decisions. [Architecture decisions](Architecture_Decisions.md), [implementation status](Implementation_Status.md), [progress](Progress_Tracker.md), [working instructions](../AGENTS.md), [authoring](../game/README.md), [laboratories](../game/laboratories/README.md), [roadmap](todo/Consolidation_and_Integration_Plan.md) and [memory](../PROJECT_MEMORY/README.md) now point to the active product. Older research, benchmark records and per-profile control guides remain historical evidence. Link and register audits do not establish a fresh line-by-line factual review of every archived report.

## N. Operating guide

1. Build from the root on Windows with `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File Build.ps1`. This uses pinned tools and runs CTest. Pass `-BuildDir build-debug -Configuration Debug` for a separate Debug tree.
2. Run [Play.cmd](../Play.cmd) or `build-unified\A_Simple_Little_World.exe`. Rebuild explicitly after source changes.
3. Choose **Single Player**. WASD moves, E and Q change height, drag to aim, 1–4 visit landmarks. F5 saves and F9 loads. For a prior private slot use `Play.cmd --resume`.
4. Run [Server.cmd](../Server.cmd) for trusted first-connection administration. For no remote administration run `build-unified\Spatial_Server.exe`. Use a unique --save path for each writer and --resume to load it.
5. In a second window select Multiplayer, Connect and port 37641 on localhost. Direct equivalent is `Play.cmd --connect 37641`.
6. For a listen session select Multiplayer and Host a game or `Play.cmd --host 37641`. Do not share that port with a dedicated server.
7. Open Settings to change pacing, sensitivity and overlay preferences. Escape steps back. [Lifecycle and failure behaviour](Application_Lifecycle.md) describe the supported options.
8. Press F10 in Riverlands, search HYD03 and choose the delayed waterwheel. Local comparisons and diagnostic checks have separate entries.
9. Space runs or holds the selected model. V changes this gate. Backspace resets this fixture. P pauses the world for authorized operators and N steps it. Use 1 to leave. F3 opens the profiler and F12 captures.
10. In a configured developer shell run `ctest --test-dir build-unified --output-on-failure`. For desktop tests run [Menu.ps1](../tests/Menu.ps1) with -AllStations -AllComparisons -AllChecks -FailureChecks, then [Multiplayer.ps1](../tests/Multiplayer.ps1) with and without -Listen. Pass -ResumeFrom and a test SRV1 file for cross-host recovery.
11. Follow the [reproduction commands](../benchmarks/results/c3/README.md#reproduction) for isolated server benchmarks and separate render verification and timing passes.
12. Use a [compiled suspension or an authored model](../game/README.md#content-and-policy). Keep physical dimensions and ownership explicit. Compare derived quantities and refusal behaviour against a control.
13. Follow the [fixture recipe](../game/README.md#add-a-shared-station). Use a new stable ID, declare the boundaries, add a test and menu controls, play both hosting routes and regenerate the registers.

## O. Work before promotion

**Correctness and coverage.** The test runs above leave no recorded failing case in their final configuration. Missing ordinary interactions, incomplete shared authority, unqualified save versions and expensive synchronous reconstruction block a broader claim. Site instruments are display geometry. Their machines have bounded local frames, fixed conditions and no general material connection or collision with ordinary terrain. Bounded recipe replay limits command count and elapsed time. Shared interaction with every historical object and atmosphere remains unfinished.

**Next playable work.** Extend one controlled excavation into a shared Riverlands edit with visible terrain, material recovery and transport. Compare its original local test and repeat with another player. Repeat for construction and material exchanges. Retain the controls until functional equivalence is demonstrated. Continue extended mixed-session profiling, saturation and server stalls before promoting. The owner still chooses working scale after four-way comparisons. Keep speculative universal indexes, new scripting, public hosting, broad weather and ecology simulation and wider optimization campaigns deferred.
