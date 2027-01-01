# Spatial Engine

**Play together on one PC.** Open [Server.cmd](Server.cmd), then [Microvoxel Connect](games/microvoxel/Connect.cmd) and [Traditional 3D Connect](games/traditional_3d/Connect.cmd). For single player use **Embedded.cmd** in either game folder. See [shared Riverlands](docs/Shared_Riverlands.md) for controls, listen hosting and saves.

A custom C++20 engine for worlds that keep changing when no one is watching. The spatial library handles **where information lives, what it describes and which changes a query can rely on**. Optional services model materials, heat, air, water and motion. Two Windows clients exercise the same services with different geometry.

[Progress at a glance](docs/Progress_Tracker.md) · [Playable experiments](games/README.md) · [Current development](docs/todo/Consolidation_and_Integration_Plan.md) · [Documentation map](#3-documentation-map)

**Explore Riverlands.** New [Terrain](games/clearing/README.md#terrain) worlds start above the southern lake. Press **Backtick** to open the [4 × 4 km regional map](benchmarks/results/Riverlands.md), then click a location to fly there. **F9** restores your last survey with its original terrain.

**Fell a tree in Terrain.** Press **Ctrl + semicolon** to approach the oak, then tap **Ctrl + X** four times. Use **Ctrl + semicolon** again to watch it fall. Once it settles, alternate approach and cut to recover three sections. Save mid-fall with **F5** and resume with **F9**. Press **M** over open ground to inspect the sloped parcels. See the [field report](benchmarks/results/Felling.md).

**Shake a crown.** In Terrain, press **Ctrl + semicolon** and **Ctrl + L**. Use **Ctrl + B** to change the wind and **Ctrl + J** to find loose leaves. On seed 3701, try **Ctrl + K** and **Ctrl + Shift + K** to reach two pines that can catch each other. See the [steps and measurements](benchmarks/results/Physical_Vegetation.md).

**Walk through the [new habitats](benchmarks/results/Habitats.md).** Open the Terrain map with **Backtick** and choose **G** for prairie, **T** for cattails, **F** for the forest floor, **E** for wildflowers or **S** for steppe. In the world, **G** toggles following the ground.

**Walk the new eastern trails.** In [Terrain](games/clearing/README.md#terrain), press **'** for ten landmarks or **semicolon** for the tree stands. **Shift + ;** alternates [bark and leaf close-ups](benchmarks/results/Tree_Relief.md). Try **0** for the Crown spill or **Shift+0** to trace the draft in Skylight Hall. [Field notes and pictures](benchmarks/results/WQ7.md) · [Sculpted trees before and after voxelization](benchmarks/results/wq7/README.md)

**SX1 spatial research.** [Decisions and results](benchmarks/results/SX1.md) cover addressing, masks, shaped rays, journal validation and cave timing. Both Terrain clients now reuse clean material data for targeting and regenerate water edges from packed rows.

**Explore Crown Massif.** Open [Terrain](games/clearing/README.md#terrain), press **Backtick**, then **M** for the new mountains. The atlas now separates local habitats from major biomes. At **J**, follow water across the dotted regional boundaries on atlas layer 06. [WQ6 comparison](benchmarks/results/Regions.md)

**Find a new route for the spring.** Start [Terrain](games/clearing/README.md#terrain) and press **P J F**. Each **O** advances two minutes. Try twelve presses, then **K B F** and repeat. The same water now crosses a different pass. [Compare the maps, cuts and water measurements](benchmarks/results/Watershed.md).

**Explore the western ranges and divert a river.** In either [Terrain survey](games/clearing/README.md#terrain), press **Backtick** for the field atlas. **Tab** compares the regional plan with actual terrain coverage. **8** visits the limestone skylight. Return east with **Page Up** and press **Space** to try [Dry Fork’s new side channel and floodplain](benchmarks/results/World.md). [Three seeds](benchmarks/results/Territories_CPU.md) · [Bank experiments](benchmarks/results/Delta_CPU.md) · [Formation coverage](docs/research/Formation_Coverage.md)

**High Tarns.** Press **Page Up**, **Tab**. Lower the divide with **X** four times, then press **U** twice to raise the eastern lake and reverse the current. **R** returns soil one layer at a time. [Play and measurements](benchmarks/results/Landscape.md)

**Wet chamber.** Cut a wet wall and watch the flow reverse. Open either [Terrain survey](games/clearing/README.md#terrain), press **Page Down**, **F**, **X**, then **Y X** to widen the opening. Cut a second outlet with **O**, wait for the levels to settle, then press **R** to seal just that outlet. [Pictures and measurements](benchmarks/results/Wet.md) · [Terrain sizes](docs/Terrain_Scales.md)

**Water and air.** [Walk the cascade, open the gully roof and cut a limestone spillway](games/clearing/README.md#terrain) in either client. [I3a and I2d results](benchmarks/results/Terrain_Integration.md) include paired waterfall captures, wind reversal, localized lighting and the limits of the shaped experiment. [Frame pacing](benchmarks/results/Terrain_Pacing.md) separates application waits from presentation and GPU work.

**Earlier work.** [Excavate a three-pool cascade](benchmarks/results/Ridge.md), dam it and cut a diversion. See [both clients replay the same water history](benchmarks/results/Ridge_Replay.md). Carve the [oak](benchmarks/results/Sculpting_G3.md), [pack the shavings](benchmarks/results/Oak_Stock.md) and compare [memory costs](benchmarks/results/Oak_Allocation.md). Earlier controls include the [twin pools](benchmarks/results/Twin_Pools.md), [sculpted arch](benchmarks/results/Sculpting_G2.md), [shaped spillway](benchmarks/results/Cap_Water.md) and [cave and skyline lighting](benchmarks/results/Terrain_Light.md).

## Build and play

On Windows x64 with a Vulkan driver, use one of the launchers from your local checkout. The preview targets 1920 × 1080 and fits the window to smaller desktops.

| Try | Microvoxel | Traditional 3D |
|---|---|---|
| [Woodland clearing](games/clearing/README.md#try-the-cabin) · Walk with **W**, use **E** at the door and **F** at the fire. | [Play](games/microvoxel/Play.cmd) | [Play](games/traditional_3d/Play.cmd) |
| [Terrain](games/clearing/README.md#terrain) · **Z F Space** opens the cascade. **Tab** toggles the dam. **V** diverts. | [Terrain](games/microvoxel/Terrain.cmd) | [Terrain](games/traditional_3d/Terrain.cmd) |
| [Sculpted oak](benchmarks/results/Sculpting_G3.md) · **4** knot, **X** scoop, **V** cove, **Y** pack or unpack, **Z** return. | [Tree](games/microvoxel/Tree.cmd) | [Tree](games/traditional_3d/Tree.cmd) |
| [Masonry](benchmarks/results/Sculpting_G2.md) · **4 X** cuts a pier, **Z** restores it. | [Arch](games/microvoxel/Sculpt.cmd) | [Arch](games/traditional_3d/Sculpt.cmd) |
| [Drifting timber](games/clearing/README.md#drifting-timber) · Press **9, F**, wait for the beam to turn and press **X** to release it. | [Natural Water Lab](games/microvoxel/NaturalWaterLab.cmd) | [Natural Water Lab](games/traditional_3d/NaturalWaterLab.cmd) |
| [Moving material](games/clearing/README.md#moving-material) · Press **0, P**, then **B** to split the spinning beam and **P** to continue. | [Impact Lab](games/microvoxel/ImpactLab.cmd) | [Impact Lab](games/traditional_3d/ImpactLab.cmd) |

[All launchers](games/README.md) · [Controls, saves and limits](games/clearing/README.md) · [Live profiler](games/clearing/README.md#live-profiler) · [Offline voxel scale comparison](examples/voxel_scale/index.html)

![Woodland clearing](games/clearing/clearing.png)

[Play.cmd](Play.cmd) defaults to Microvoxel. It builds missing executables or required shaders. After changing source, rebuild explicitly from the repository root. [Build.ps1](Build.ps1) fetches pinned LLVM-MinGW, Ninja, CMake, Vulkan headers and glslang with `curl.exe` and `tar.exe`, checks archive hashes and caches the tools in `%LOCALAPPDATA%\SpatialEngine\tools`. It builds Release and runs CTest. Add `-Tours` for two Vulkan walkthroughs with PPM captures under `build/`.

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Build.ps1
.\build\microvoxel.exe
.\build\traditional_3d.exe
```

For a CPU build, use a C++20 compiler and CMake 3.20 or newer. These commands keep the clearing's headless tests. To exclude the game, change the directory throughout to `build-engine` and add `-DSPATIAL_CLEARING=OFF` on the first line.

```sh
cmake -S . -B build-cpu -DSPATIAL_PREVIEW=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-cpu --config Release
ctest --test-dir build-cpu -C Release --output-on-failure
```

See the [test guide](tests/README.md) for additional GPU comparisons and the [benchmark guide](benchmarks/README.md) for explicit workload targets. On Windows, check local documentation with `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\scripts\check_docs.ps1`.

## 1. Project objective

Build a spatial foundation that works headlessly and supports both games without depending on either. The [project direction](docs/decisions/Initial_Project_Direction.md) sets C++20 with optional C, Windows first with Linux portability, Vulkan as the primary graphics API and eventual server authority. [Development guidance](AGENTS.md) covers testing, asset work, reuse and the read-only sibling project.

- [Microvoxel](games/microvoxel/README.md) targets trillions of **logically addressable** cells with a minimum pitch of `2⁻¹⁰ m` (0.9765625 mm). Measure represented, resident and active populations independently. The working art pitch remains open.
- [Traditional 3D](games/traditional_3d/README.md) targets native meshes and ordinary game assets. An editable grid and a moving mesh should also work together.
- The [reference games](docs/Reference_Game_Design.md#two-reference-games) share the goal of a persistent sandbox. The [shelter and smoke experiments](games/clearing/README.md#reading-the-draft) illustrate how one physical change can affect several systems.

Choose the least expensive representation and update rate that preserve the required interactions and their consequences. Measure what players can observe alongside the [physical inventories and workload](docs/Verification_and_Benchmarking.md#population-accounting).

## 2. Repository structure

| Path | Contents |
|---|---|
| [src](src/README.md) and [CMakeLists.txt](CMakeLists.txt) | Spatial services, optional simulation libraries, preview and build targets |
| [games](games/README.md) | Two clients with shared scenarios and client-specific launchers |
| [examples](examples/README.md) | Reusable experiment fixtures, offline scale study and [voxel art guide](examples/VOXEL_ART_DIRECTION.md) |
| [tests](tests/README.md) and [benchmarks](benchmarks/README.md) | Executable checks, comparisons and [recorded results](benchmarks/results/README.md) |
| [docs](#3-documentation-map) and [project memory](PROJECT_MEMORY/README.md) | Design, decisions, evidence, plans and resumable notes |

## 3. Documentation map

Use the [canonical master v0.3](docs/Spatial_Engine_Design_v0.3.md) for intended guarantees. Companions at revision 0.2 elaborate individual contracts. A repository decision may narrow a choice the master leaves open. Record any actual conflict explicitly before revising a guarantee.

| Question | Start here |
|---|---|
| What exists, what is verified and what works in a common world? | [Progress tracker](docs/Progress_Tracker.md) |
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

Run a scenario in each client, then find its [test](tests/README.md) and [measured scope](benchmarks/results/README.md). For a first engine change, follow a single placement through [domains and queries](src/README.md#independent-domains), the [change history](src/changes.cpp) and the [support tests](tests/local_support.cpp). Compare an edited case with the eager reference and query both the old and new snapshot.
