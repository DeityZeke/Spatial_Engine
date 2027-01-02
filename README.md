# Spatial Engine

**A Simple Little World**
*What will you make of it?*

[Launch the game](Play.cmd) · [Play and settings](docs/Application_Lifecycle.md) · [Hosting](docs/Shared_Riverlands.md) · [World Laboratory](docs/C3_Migration.md#shared-stations) · [C3 report](docs/Consolidation_Report.md)

[G1i household collection](docs/Asset_Library.md#household-studio) · [Illustrated review and measurements](benchmarks/results/g1i/README.md) · **Studio.cmd → Page Down → V → F6**. Press **U** to isolate, **Tab** to browse or **Space** to fly. **F6** returns.

[G1h stones and field tools](docs/Asset_Library.md#stone-studio) · [Gallery and measurements](benchmarks/results/g1h/README.md) · **Studio.cmd → Page Down → V → F5**. Press **1–6** for studies, **Tab** to frame the next piece or **Space** for free flight.

[G1g crown controls](docs/Asset_Library.md#crown-controls) · [Images and performance](benchmarks/results/g1g/README.md) · **Studio.cmd → Page Down → V → S → G**. The sample opens facing the trees. **Space** toggles [free flight](docs/Asset_Library.md#garden-camera), **Home** frames the selection and **F1** shows editing controls.

[G1f continuous branches](docs/Asset_Library.md#attached-grove) · [Illustrated review and measurements](benchmarks/results/g1f/README.md) · **Studio.cmd → Page Down → V → S**. Press **L** for the reference branch, **Y** for the native part and **F** for attached trees.

[G1e sculpted planting and pottery](docs/Asset_Library.md) · [Visual review and frame measurements](benchmarks/results/g1e/README.md) · Open **Studio.cmd → PgDn → V → P**. Press **C** for the stand, **M** to compare tree treatments and **U** to isolate the selection.

[G1d asset and plant library](docs/Asset_Library.md) · [Visual review and costs](benchmarks/results/g1d/README.md) · Open Studio.cmd and use **PgDn → V → G**. Press **C** for camera views, **Tab** to select and **+/−** for another seed.

[G1c porch, garden and lighting](benchmarks/results/g1c/README.md) · [Shape a vessel](docs/Make_Voxel_Object.md#profiles-and-material-detail) · Open Studio.cmd and press **PgDn → V**. Use **C** for the camera, **J** for the candle, **L** for dusk and **F2** for [detail](docs/Material_Appearance.md).

[Cut and finish an object](docs/Make_Voxel_Object.md#cut-and-finish) · [G1b comparisons and furnished deck](benchmarks/results/g1b/README.md) · Open Studio.cmd and use **PgDn → B → F6 → PgUp**.

[Build a modular object](docs/Make_Voxel_Object.md#modular-profiles) · [Reuse parts](docs/Component_Library.md) · [Compare the models in Studio](docs/Application_Lifecycle.md#object-studio) · [G1a results](benchmarks/results/g1a/README.md)

![Riverlands](benchmarks/results/c3/gallery/riverlands.png)

## Build and play

On Windows x64 with Vulkan, open **Play.cmd**. It builds missing files. To compile changed sources and run the complete default test suite, use the following from the repository root.

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Build.ps1
.\Play.cmd
```

The first build obtains the pinned tools. **Single Player** starts a private Riverlands world. Fly with WASD, E and Q. Drag to aim. Try X to dig and R to restore. Press 2 for the oak, 3 for water and 1 for the hillside. F5 saves, F9 reloads and Esc opens the session menu. The game starts fresh unless you select a load path. For a saved private world use `Play.cmd --resume`.

In a new world, **F1** visits a [working watermill](docs/Shared_Riverlands.md#watermills). **F2** cycles sites. Open the gate with **X**. Close it, wait for the race to empty and use **T** to collect 250 mL. **9** takes you to the cistern and **G** delivers the water.

Visit the [Riverlands workshop](docs/Shared_Riverlands.md#river-workshop) with **5**. Recover two parcels and fell the oak, build a supported beam, then saw it into fuel. Use **6** for the range and **9** for the tank and tap. The workshop is part of ordinary play.

In a new Riverlands world, press **PgUp** for the [workshop objects](docs/Shared_Riverlands.md#workshop-objects). Try **Delete** on one stool, **PgDn** to inspect its twin, **5** then **Home** to deposit the recovered material. Return with **PgUp** and press **End** to retract the support.

For development, [Studio.cmd](Studio.cmd) edits mill definitions in a disposable world. [MakeVoxelObject.cmd](MakeVoxelObject.cmd) starts a new object or [imports a mesh](docs/Make_Voxel_Object.md) for voxelization, editing and MVX export. OBJ works directly. FBX and Blender scenes use a local Blender installation. Use **PgDn** in the mill editor for [Object Studio](docs/Application_Lifecycle.md#development-tools).

Click **Visit size comparison** or press **0** to visit a 16 m × 16 m platform in the void. Press **9** to see the four smallest cubes together, **1–8** for individual close-ups, **Space** for the whole bench and **0** to return. See [Size comparison](docs/Shared_Riverlands.md#size-comparison). Press **O** on the platform to cycle through the [objects made in the editor](game/gameplay/Authored_scene.md). The game shows the targeted palette entry and its occupied volume. Use **F1** and **F2** in a new Riverlands game to reach the three [watermills](docs/Shared_Riverlands.md#watermills).

For trusted multiplayer on this computer, run [Server.cmd](Server.cmd) and choose **Multiplayer** then **Connect** in the game. Or choose **Host a game** in the first window. See [Shared Riverlands](docs/Shared_Riverlands.md) before giving anyone control.

Use **F10** for [shared stations](game/laboratories/README.md), [local comparison worlds](games/README.md) and diagnostics. The historical grid and mesh profiles share one client. The [pre-C3 recovery guide](docs/Pre_C3.md) explains the archive. Consolidation remains under qualification. A catalogue entry establishes an access path. Check the [migration register](docs/C3_Migration.md) for the exact scope.

## 1. Project objective

Build a headless spatial foundation and use it to make a world of interacting materials. The [project direction](docs/decisions/Initial_Project_Direction.md) sets C++20 with optional C, Windows first, Linux portability and Vulkan. [Development guidance](AGENTS.md) covers testing, asset work, reuse and the read-only sibling. [Engine version](engine/version.hpp) is **0.1.14:0** after **0.1.13:0**. A feature advances the third component and resets the tuning count. A minor fix, patch or tuning change increments the number after the colon.

## 2. Repository structure

| Area | Responsibility |
|---|---|
| [engine](engine/README.md) | Spatial services, material transactions, numerical owners, scheduling and persistence primitives |
| [game](game/README.md) | Riverlands rules, generation, content, vegetation, gameplay and laboratory definitions |
| [server](server/application/shared_world.hpp) and [network](network/session/session_net.hpp) | Authority, observation, validated transfer, protocol and host lifetime |
| [client](client/application/windows.cpp) and [apps](apps/game_main.cpp) | Menus, input, presentation, audio, Vulkan, game and dedicated entry points |
| [games](games/README.md) and [examples](examples/README.md) | Profile and local comparison guides, reusable fixtures and authored assets |
| [tests](tests/README.md), [benchmarks](benchmarks/README.md), [tools](tools/prepare_forest.cpp) and [scripts](scripts/check_docs.ps1) | Verification, measurements, content preparation and audits |

## 3. Documentation map

Use the [canonical master v0.3](docs/Spatial_Engine_Design_v0.3.md) for intended guarantees. Companions at revision 0.2 elaborate individual contracts. A repository decision may narrow a choice the master leaves open. Record any actual conflict explicitly before revising a guarantee.

| Question | Start here |
|---|---|
| Where does each behaviour run now? | [C3 register](docs/C3_Migration.md) · [Implementation report](docs/Consolidation_Report.md) |
| What exists, what is verified and what works in a common world? | [Progress tracker](docs/Progress_Tracker.md) |
| What comes next for the game? | [Campaigns](docs/Spatial_Engine_Game_First_Roadmap.md) · [Current focus](docs/todo/Consolidation_and_Integration_Plan.md) · [Outstanding work](docs/todo/Outstanding_Work.md) |
| What must survive consolidation? | [Capability inventory](docs/Capability_Inventory.md) |
| What do the formal checks require, and what passed? | [Verification and benchmarking](docs/Verification_and_Benchmarking.md) · [Evidence for 64 acceptance IDs](docs/Implementation_Status.md) |
| What comes next? | [Consolidation and integration plan](docs/todo/Consolidation_and_Integration_Plan.md) · [Mechanics](docs/todo/Mechanical_Physics_and_Engineering.md) · [Rendering](docs/todo/Renderer_Development_and_Optimization_Plan.md) · [Observer publication proposal](docs/todo/Chunk_x_Chunk_AoI_Profile.md) |
| What principles and choices apply? | [Foundational principles](docs/Foundational_Principles.md) · [Architecture decisions](docs/Architecture_Decisions.md) · [Repository records](docs/decisions/README.md) |
| Who owns spatial information and discovery? | [Representations](docs/Spatial_Information_and_Representation.md) · [Addressing and queries](docs/Spatial_Addressing_and_Query_Contracts.md) · [Physics and spatial services](docs/Physics_and_Spatial_Services.md) |
| How do modules interact? | [Time, publication and simulation](docs/Interaction_and_Simulation_Contracts.md) · [Environment and resources](docs/Environmental_and_Resource_Systems.md) · [Industrial transport and networks](docs/Industrial_Transport_and_Networks.md) |
| What should players experience? | [Reference game design](docs/Reference_Game_Design.md) · [Discoveries during play](PROJECT_MEMORY/Emergent_Play.md) |
| Which ideas and external comparisons are under study? | [Research index](docs/research/README.md) · [Comparative register](docs/research/Comparative_Research_Register.md) · [SpatialLab guide](docs/research/SpatialLab.md) · [Third-party attribution](THIRD_PARTY.md) |
| How do I resume or review the documentation? | [Project memory](PROJECT_MEMORY/README.md) · [Documentation audit](docs/Documentation_Audit.md) |

## 4. Where new information belongs

Put an obligation in its owning contract, a deliberate selection in the decision records, a hypothesis in research and a future sequence in the plan. Link experimental results with their original conditions. Update the relevant capability and acceptance entries when behaviour or evidence changes. Keep controls in the shared game guide, short handoffs in project memory and the overview in the tracker.

## 5. Recommended start

Run the same scenario in both comparison profiles, then find its [test](tests/README.md) and [measured scope](benchmarks/results/README.md). For a first engine change, follow a single placement through [domains and queries](engine/README.md#independent-domains), the [change history](engine/spatial/changes.cpp) and the [support tests](tests/local_support.cpp). Compare an edited case with the eager reference and query both the old and new snapshot.
