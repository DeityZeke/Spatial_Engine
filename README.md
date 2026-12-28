# Spatial Engine

**Adaptive spatial information, simulation engine & emergent game world**  
**Design baseline:** [Spatial_Engine_Design_v0.3.md](docs/Spatial_Engine_Design_v0.3.md) (canonical master, preserved unchanged)  
**Documentation package:** companion revision 0.2, aligned with master v0.3

**Status** — C++20 spatial foundation with [independent domains](src/README.md#independent-domains), [optional environmental simulation](src/README.md#environmental-module) and two playable Windows previews. Try the [removable canopy](games/clearing/README.md#change-the-overhang) or open the separate [voxel scale study](examples/voxel_scale/index.html). The master describes longer-term goals.

[Capability inventory](docs/Capability_Inventory.md) · [Consolidation and reference world](docs/todo/Consolidation_and_Integration_Plan.md) · [Comparative research](docs/research/Comparative_Research_Register.md)

## Build and play

Open [Natural Water Lab](games/clearing/README.md#natural-water-lab) in [Microvoxel](games/microvoxel/NaturalWaterLab.cmd) or [Traditional 3D](games/traditional_3d/NaturalWaterLab.cmd). Press **9, F** to follow [timber in the current](games/clearing/README.md#drifting-timber). Wait four seconds and press **X** to release it. **8** opens the [finite basin](games/clearing/README.md#finite-basin). Press **7, F** to see a raft displace water. Add three plates with **B**, then remove one with **X** to [refloat it](benchmarks/results/Buoyancy.md). Press **6, D, F** to close a gate on an incoming surge. Watch the arrows at 19 m [change direction](benchmarks/results/Channel.md). In the valley, **4, D** dams the stream and **B** opens a bypass. **3, L** changes the landing under the waterfall. [Measurements](benchmarks/results/Natural_Water.md).

Open [Impact Lab](games/clearing/README.md#impact-lab) in [Microvoxel](games/microvoxel/ImpactLab.cmd) or [Traditional 3D](games/traditional_3d/ImpactLab.cmd). Press **0, P** and then **B** to [split a spinning beam](games/clearing/README.md#moving-material). Press **P** to continue. Try **9, P** to race a rolling ball against a slider. Press **K** three times and run again to [reverse the result with topspin](benchmarks/results/Rolling.md). Press **8, J** to catch the first landing, then **K, J** to try another release on [finite ramps](benchmarks/results/Finite_Contact.md). Try **7, X, .** to pull a plate and see [which bodies wake](benchmarks/results/Local_Support.md). Press **5, J, P** to compare touching and separated rows. Then try **6, X, P** to release a pyramid under gravity. **K, P** repeats the release with a small sideways tap. [Measurements and limits](benchmarks/results/Impact.md).

Try the water counterweight in [Lever Lab](games/clearing/README.md#lever-lab) in [Microvoxel](games/microvoxel/LeverLab.cmd) or [Traditional 3D](games/traditional_3d/LeverLab.cmd). Press **0**, **P**, then **Space**. Opening the valve tips the beam as water shifts to the lower side. Use **D** to drive it back and **X** to let go.

Open [Pipe Lab](games/clearing/README.md#pipe-lab) in [Microvoxel](games/microvoxel/PipeLab.cmd) or [Traditional 3D](games/traditional_3d/PipeLab.cmd). Try **2**, **P**, then **A** to reverse a warm pulse in the line. Try **5**, **B** to recover the isolated pipe's contents.

Try [Spill Lab](games/clearing/README.md#spill-lab) in [Microvoxel](games/microvoxel/SpillLab.cmd) or [Traditional 3D](games/traditional_3d/SpillLab.cmd). Press **4**, **P** to catch 48 L behind two gates. Wait for **Settled**, open the left gate with **A**, then lower the divider with **B**. Watch the two pools share the original water.

Open [Traction Lab](games/clearing/README.md#traction-lab) in [Microvoxel](games/microvoxel/TractionLab.cmd) or [Traditional 3D](games/traditional_3d/TractionLab.cmd). Press **3**, **P** for backspin. Both stones start moving right. One reverses while the other is still sliding right.

Try [Block Lab](games/clearing/README.md#block-lab) in [Microvoxel](games/microvoxel/BlockLab.cmd) or [Traditional 3D](games/traditional_3d/BlockLab.cmd). Press **5**, **P**, then **G** to drop the loaded shelf's contents. Try **6**, **P** for wind and momentum transfer.

New headless results cover [mechanical populations](benchmarks/results/Mechanical_Scale.md), [resting stacks](benchmarks/results/README.md#block-motion-and-rest) and [irregular water basins](benchmarks/results/Settled_Basin.md).

Open **Governor Lab** in [Microvoxel](games/microvoxel/GovernorLab.cmd) or [Traditional 3D](games/traditional_3d/GovernorLab.cmd). Press **P**, then **L** after three seconds. Watch the spinning weights throttle the supply. [Controls](games/clearing/README.md#governor-lab) · [Results](benchmarks/results/Governor.md) · [3D rigid bodies](benchmarks/results/Rigid_Body.md) · [Connected shafts](docs/research/Mechanical_Networks.md) · [Calendar and pendulum](benchmarks/results/Calendar_Pendulum.md).

Open [Waterwheel Lab](games/clearing/README.md#waterwheel-lab) in [Microvoxel](games/microvoxel/WaterwheelLab.cmd) or [Traditional 3D](games/traditional_3d/WaterwheelLab.cmd). Press **P**, then **Space** to close the gate. Watch the [water in transit](benchmarks/results/Wheel_Channel.md) keep driving the wheel. **C** changes the delay and restarts the trial. Try **3, P, F** for a stalled wheel and **6, P** or **7, P** for a wheel that controls its own water supply. [Water and work](benchmarks/results/Waterwheel.md) · [Shared mill profiles](benchmarks/results/Mill_Matched.md#m1w-shared-relationship-profiles).

Try the [geared winch](games/clearing/README.md#geared-winch) in Sluice Lab. Compare **7, P** and **8, P** for the same crank torque with different gears. **9, P** demonstrates how a small water leak releases a stalled drive. [Results](benchmarks/results/Winch.md) · [Windmill contact and switching tests](benchmarks/results/Mill_Matched.md).

Open [Sluice Lab](games/clearing/README.md#sluice-lab) in [Microvoxel](games/microvoxel/SluiceLab.cmd) or [Traditional 3D](games/traditional_3d/SluiceLab.cmd). Compare **2, P** with **3, P**. A small gap changes the pressure on the gate guides and eventually lets the same weight raise the blade. [Water and work measurements](benchmarks/results/Sluice.md).

[Windmill transmission experiment](benchmarks/results/Mill_Phase.md) compares a faster rim calculation and motion between peg contacts over three minutes. The new policies are headless trials. The playable mill keeps its existing controls.

Open [Mill Lab](games/clearing/README.md#mill-lab) in [Microvoxel](games/microvoxel/MillLab.cmd) or [Traditional 3D](games/traditional_3d/MillLab.cmd). **P** starts the mill. **F** compares [retained peg geometry](benchmarks/results/Mill_Retention.md) with detailed contact. Press **V** once for the right-angle peg drive and again for the upright stone rolling around the basin. Try **3**, then **P** to send work through the steering motion alone.

Open [Yaw Lab](games/clearing/README.md#yaw-lab) in [Microvoxel](games/microvoxel/YawLab.cmd) or [Traditional 3D](games/traditional_3d/YawLab.cmd). Press **P** to watch a tail vane steer a spinning rotor. Try **5**, then **P** to see what the rotor does on its own.

Open [Sail Lab](games/clearing/README.md#sail-lab) in [Microvoxel](games/microvoxel/SailLab.cmd) or [Traditional 3D](games/traditional_3d/SailLab.cmd). Press **P** to drive a stone wheel with wind, then **F** twice to shelter the sails and **R** to put the screen downwind.

Open [Cross Lab](games/clearing/README.md#cross-lab) in [Microvoxel](games/microvoxel/CrossLab.cmd) or [Traditional 3D](games/traditional_3d/CrossLab.cmd). Drive a vertical shaft from a horizontal one. Compare dowels that miss, push at the tips, or jam.

Open [Peg Lab](games/clearing/README.md#peg-lab) in [Microvoxel](games/microvoxel/PegLab.cmd) or [Traditional 3D](games/traditional_3d/PegLab.cmd). Test seven wooden wheel layouts. The shapes determine whether the shafts drive, miss or jam.

Open [Train Lab](games/clearing/README.md#train-lab) in [Microvoxel](games/microvoxel/TrainLab.cmd) or [Traditional 3D](games/traditional_3d/TrainLab.cmd). Load the output, change the middle wheel, or jam the train with two missing teeth.

Open [Contact Lab](games/clearing/README.md#contact-lab) in [Microvoxel](games/microvoxel/ContactLab.cmd) or [Traditional 3D](games/traditional_3d/ContactLab.cmd). Cut teeth, change shaft spacing and watch a loaded pair coast, catch or jam. Press **I** to compare [adaptive contact](benchmarks/results/README.md#adaptive-gear-contact) with the default geometric solve.

Open [Gear Lab](games/clearing/README.md#gear-lab) in [Microvoxel](games/microvoxel/GearLab.cmd) or [Traditional 3D](games/traditional_3d/GearLab.cmd). Press **P** to start. **G** slides the brass wheel off the mesh. **L** adds load to its shaft. Press **V** to see the separation from the side. See the [art guide](examples/VOXEL_ART_DIRECTION.md) for the shape and palette reference.

Try the [Mechanical Lab](games/clearing/README.md#mechanical-lab) in [Microvoxel](games/microvoxel/MechanicalLab.cmd) or [Traditional 3D](games/traditional_3d/MechanicalLab.cmd). Press **P** to spin up the iron wheel. Press **R** while it turns and watch the drive absorb energy before accelerating in reverse. **X** brakes to rest. Fit another wheel with **1–4**, release the brake with **X** and reconnect the drive with **Space**.

Open [Microvoxel Air Lab](games/microvoxel/AirLab.cmd) or [Traditional 3D Air Lab](games/traditional_3d/AirLab.cmd). Hold **Shift** for about 12 seconds, press **Space** to lift the highlighted panel, then **E** to look closely. Press **8** for a [sliding intake](games/clearing/README.md#adjustable-openings). **[** closes it, **]** opens it and **X** flips the gap. **Q** switches among the [three simultaneous runs](games/clearing/README.md#air-lab). Pause with **P**, then press **F6** for [cold setup](games/clearing/README.md#construction-materials). **F7** cycles the [airflow schedule](games/clearing/README.md#compare-airflow-schedules) during cold setup. **Y** cycles the whole stock and **N** changes one panel. Compare the two face temperatures and core as you carry it. To see stored heat sustain an updraft, heat the sealed box, turn the fire off with **F**, open the shaft with **6** and watch the [thermal readouts](games/clearing/README.md#air-lab).

Try [Wood Fire](games/clearing/README.md#wood-fire) in [Microvoxel](games/microvoxel/WoodFire.cmd) or [Traditional 3D](games/traditional_3d/WoodFire.cmd). Press **M** to swap dry and damp wood, **R** to change the feed limit and **Tab** to inspect heat, soot and oxygen. Use the [interactive report](benchmarks/results/2026-12-25-r8n.html) to compare spacing and explore the [scale and cooldown results](benchmarks/results/README.md#wood-fire-and-atmospheric-scale). The [regional storage and activity experiments](benchmarks/results/README.md#atmospheric-patch-storage-and-activity) also compare repeated and fresh fire sites. The [headless cabin comparison](benchmarks/results/README.md#adaptive-cabin-boundaries) measures how one wall breach can admit fresh air below and exhaust smoke above.

Explore the [open fire heat maps](benchmarks/results/2026-12-24-fires.html) and [scaling measurements](benchmarks/results/README.md#open-fire-scaling) for 10 to 144 fires on one field.

Try the [adaptive atmosphere experiment](games/clearing/README.md#draft) in [Microvoxel](games/microvoxel/Draft.cmd) or [Traditional 3D](games/traditional_3d/Draft.cmd). Press **3** to enclose the fire, **6** to build a vented shaft and **7** to cap it. Use **Tab** to inspect heat, smoke and oxygen. Switch off the open fire with **F** and hold **Shift** to watch the [air field simplify during cooldown](benchmarks/results/README.md#atmospheric-propagation-and-cooldown).

Try the [removable wall](games/clearing/README.md#removable-wall) in [Microvoxel](games/microvoxel/Wall.cmd) or [Traditional 3D](games/traditional_3d/Wall.cmd). Press **Space** to move the panel, then **P** to watch smoke escape. **K** shows where the same panel went. To try [structural heat exchange](games/clearing/README.md#structural-heat-exchange), start time first and hold **Shift** to warm the inner face before moving it.

Walk the [night village](games/clearing/README.md#night-village) in [Microvoxel](games/microvoxel/NightVillage.cmd) or [Traditional 3D](games/traditional_3d/NightVillage.cmd). **F6** compares regional visibility at four scales. **F11** compares lighting methods. The [regional field and light tests](tests/README.md#regional-fields-and-visibility) also run without a display.

Explore the [modular village](games/clearing/README.md#modular-cabin-and-village) in [Microvoxel](games/microvoxel/ModularVillage.cmd) or [Traditional 3D](games/traditional_3d/ModularVillage.cmd). Press **F1** to see all twenty houses and **F6** to compare rendering paths. For a single cabin by the stream, launch [Microvoxel ModularCabin](games/microvoxel/ModularCabin.cmd) or [Traditional 3D ModularCabin](games/traditional_3d/ModularCabin.cmd).

Open the [100-stove yard](games/clearing/README.md#stove-yard) in [Microvoxel](games/microvoxel/Yard.cmd) or [Traditional 3D](games/traditional_3d/Yard.cmd). Press **X** to cut the stove in front of you, **9** to leave, **Home** to return and **B** to compare the damage across rendering paths. Each game remembers its edits.

Inspect the [cast iron stove and castle wall](games/clearing/README.md#asset-inspection) in [Microvoxel](games/microvoxel/Assets.cmd) or [Traditional 3D](games/traditional_3d/Assets.cmd). Press **5** for the stove trim, **C** to reveal shaped cells, **3** for all 360 shape and rotation combinations, or **7** for rounded edges. Press **B** to compare six rendering paths without moving the camera.

Both games now try [direct Vulkan presentation](games/clearing/README.md#live-profiler) at 1920 × 1080. **F3** shows GPU and synchronization times, **F4** exports a trace and **F12** captures a frame. See [renderer checks](tests/README.md#renderer-foundation) for the comparison path and castle-wall benchmark.

Walk through the [twenty-house village](games/clearing/README.md#walk-the-village) in [Microvoxel](games/microvoxel/Village.cmd) or [Traditional 3D](games/traditional_3d/Village.cmd). Start a second cooking experiment next door and check the first one when you return. Press **F3** for live profiling.

Open the [cast-iron range](games/clearing/README.md#cast-iron-range) in [Microvoxel](games/microvoxel/Range.cmd) or [Traditional 3D](games/traditional_3d/Range.cmd). Drag the brass slider to change the draft. Click a plate to move the skillet. Press **W** in the range view to [boil water](games/clearing/README.md#boil-water). Press **Tab** to [collect runoff or rain](games/clearing/README.md#collect-and-reuse-water), **Q** to switch vessels and **E** to pour into the skillet. Press **T** to [operate the gravity-fed tank](games/clearing/README.md#gravity-fed-tank), **5** to place a vessel and **]** to open the valve. Both games now use [calibrated oxygen consumption](tests/README.md#calibrated-combustion).

Try the [Forge](games/clearing/README.md#forge) in [Microvoxel](games/microvoxel/Forge.cmd) or [Traditional 3D](games/traditional_3d/Forge.cmd). The fire is out but the iron still glows. Press **3 → 2**, then **P**, to melt the wax using stored heat. Hold **X** to speed up time.

Launch [Microvoxel Afterheat.cmd](games/microvoxel/Afterheat.cmd) or [Traditional 3D Afterheat.cmd](games/traditional_3d/Afterheat.cmd). A hot stone sits above copper with the fire out. Press **Y** while paused to see [why the plate warms or cools](games/clearing/README.md#afterheat).

Try [radiant shielding](games/clearing/README.md#shield-the-copper) in either clearing. Press **M**, light the fire with **F**, then move a stone **1 → 4**. Watch the stone intercept heat across a gap. Move it back with **4 → 1**.

Try the [copper experiment](games/clearing/README.md#compare-copper-cooling) with [Microvoxel](games/microvoxel/Copper.cmd) or [Traditional 3D](games/traditional_3d/Copper.cmd). It starts paused. Press **1 → 2** to cover the plate with a slightly cooler stone. Watch the warming rate change. **Tab** switches between exposed-area cooling and the previous fixed coefficient.

Visit the [wood bench](games/clearing/README.md#cut-and-carry-wood) to the left of the path in either game. Press **E** to saw, split and pick up wood. Carry it to the cabin, use **E** at the fireplace and light it with **F**.

Press **M** in either clearing to [stack the hearth](games/clearing/README.md#stack-the-hearth). Press **1 → 2**, then **3 → 2**, and **F**. Watch the copper keep warming after the fire goes out. **U** adds 75 g of wood, enough for another minute at full power. Press **F** to relight.

Press **Q** in either clearing to [build with the cabin boards](games/clearing/README.md#build-with-the-cabin-boards). **E** moves the selected board onto the fence. Watch the gap and airflow change. **F3** opens the [live profiler](games/clearing/README.md#live-profiler) and **F4** exports recent samples.

The [immutable publication tests](tests/README.md#immutable-publication) cover small geometry edits, moving objects and readers retaining old snapshots. The thermal lab uses the shared placement updates in both games.

Press **J** in either woodland clearing to open the [thermal lab](games/clearing/README.md#thermal-lab). Press **X** to [cut off the heated corner](games/clearing/README.md#cut-and-return-a-hot-piece), **C** to cool the piece independently or **D** to [divide a detached piece](games/clearing/README.md#divide-and-rebuild). Use **Tab** to select a piece. **X** returns the selection.

Press **J** then **A** for the [heat array](games/clearing/README.md#heat-array). Click to add heat, change the active population and compare selective advancement with a full sweep. The [population measurements](tests/README.md#represented-and-active-populations) cover larger headless workloads separately.

Use **F5** to save and **F9** to reload after restarting. Each game has separate slots for the boards, hearth and [thermal lab](games/clearing/README.md#save-and-resume). In **M**, the cabin save includes fuel, smoke, weather and stored heat. The board slot saves just the layout. Player state and the ridge remain transient.

Both games render at **1920 × 1080** and fit the window to smaller desktops. On Windows x64 with a Vulkan-capable driver, double-click [Play.cmd](Play.cmd) for the grid cabin or [games/traditional_3d/Play.cmd](games/traditional_3d/Play.cmd) for the triangle cabin. Walk forward with W and press E at the door. Press K to compare pressure, heat, oxygen and smoke exchange between a screened porch and an uphill cabin in the [ridge trial](games/clearing/README.md#two-cabins-on-the-ridge). In that trial use M and Y to [move and turn the upper cabin](games/clearing/README.md#move-the-uphill-cabin). Press `]` to remove one board, `[` to replace it and C to [repaint the screen](games/clearing/README.md#edit-the-screen). See [the clearing guide and controls](games/clearing/README.md).

![Woodland clearing](games/clearing/clearing.png)

From the repository root, rebuild after source edits with the following commands. The launchers build automatically when the executable or shader is missing.

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\Build.ps1 -Tours
.\build\microvoxel.exe
.\build\traditional_3d.exe
```

[Build.ps1](Build.ps1) fetches pinned LLVM-MinGW, Ninja, CMake, Vulkan headers and glslang archives on first use, verifies SHA-256 and caches tools under `%LOCALAPPDATA%\SpatialEngine\tools`. Requires curl.exe and tar.exe. No global SDK installation. It runs the headless tests. The optional `-Tours` flag runs both Vulkan playthroughs and writes PPM captures under `build/`. For a portable CPU-only build, use a C++20 compiler and CMake 3.20 or newer.

```sh
cmake -S . -B build-cpu -DSPATIAL_PREVIEW=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-cpu --config Release
ctest --test-dir build-cpu -C Release --output-on-failure
```

> Realistic consequences, not necessarily realistic causes. Represent only what must be represented, and advance it at the cheapest fidelity that preserves the required information, interactions and consequences.

## 1. Project objective

We are building a custom spatial information and simulation engine from scratch in **C++20**, with C where useful. [Project direction](docs/decisions/Initial_Project_Direction.md) sets Windows first, Linux portability from the start, a custom Vulkan renderer and eventual server-authoritative multiplayer. Independent spatial domains, adaptive properties and evidence-aware queries form the foundation. Optional topology, resources, transport and simulation services let environmental, industrial, optical, acoustic and fictional systems interact.

Two [reference games](games/README.md) will use the same engine as consumers, test beds and showcases for a persistent reactive sandbox.

- [Microvoxel](games/microvoxel/README.md) targets editable worlds with trillions of addressable cells at `2^-10 m = 0.9765625 mm`. Compact regions can describe many cells. Resident and active capacity must be measured separately.
- [Traditional 3D](games/traditional_3d/README.md) uses conventional meshes, terrain and standard game assets directly. Mixed scenes should also work, including a moving mesh object interacting with editable voxel terrain.

Both games own their gameplay and presentation. The spatial library should also work headlessly and in other hosts. See [development guidance](AGENTS.md) for project scope and open choices.

The [playable world goal](docs/Reference_Game_Design.md#playable-world-goal) starts with shelter, fire, smoke, ventilation, trees and rain. Local interactions should scale into regional consequences, from a dam drying out farmland to a storm flooding a cave.

## 2. Repository structure

```text
Spatial_Engine/
├── README.md
├── THIRD_PARTY.md                   # provenance and notices
├── AGENTS.md                        # development guidance
├── CMakeLists.txt                   # C++20 build targets
├── Build.ps1                        # Windows build, tests and optional tours
├── Play.cmd                         # launch either preview
├── PROJECT_MEMORY/                  # handoff notes
├── docs/
│   ├── Spatial_Engine_Design_v0.3.md  # unchanged canonical master
│   ├── Foundational_Principles.md
│   ├── Spatial_Information_and_Representation.md
│   ├── Spatial_Addressing_and_Query_Contracts.md
│   ├── Interaction_and_Simulation_Contracts.md
│   ├── Environmental_and_Resource_Systems.md
│   ├── Industrial_Transport_and_Networks.md
│   ├── Reference_Game_Design.md
│   ├── Verification_and_Benchmarking.md
│   ├── Implementation_Status.md
│   ├── Architecture_Decisions.md
│   ├── research/                    # hypotheses and sources
│   └── decisions/                   # decision records
├── games/
│   ├── clearing/                    # shared integration scene and controls
│   ├── microvoxel/
│   └── traditional_3d/
├── src/                             # foundation, environmental module and preview
├── tests/                           # headless correctness checks
├── benchmarks/                      # future workloads and results
│   └── results/
└── examples/
    └── voxel_scale/                  # offline visual comparison
```

## 3. Documentation map

See [third-party attribution](THIRD_PARTY.md) for implementation provenance and [external inspiration](docs/research/README.md#external-inspiration) for optional references.

| Document | Its primary responsibility | Read when |
|---|---|---|
| [Master design](docs/Spatial_Engine_Design_v0.3.md) | Overall architecture, canonical principles, scope, module catalog and roadmap | Starting or resolving a cross-document question |
| [Foundational Principles](docs/Foundational_Principles.md) | Permanent objectives, capability profiles, correctness precedence and dependency boundaries | Reviewing any proposed design |
| [Spatial Information and Representation](docs/Spatial_Information_and_Representation.md) | Providers, independent properties, composition, equivalence, adaptation, lifetime and persistence obligations | Building storage or geometry providers |
| [Spatial Addressing and Query Contracts](docs/Spatial_Addressing_and_Query_Contracts.md) | Mathematical addresses, frames, conversion, traversal, evidence, aggregation and observation support | Building spatial queries or integration adapters |
| [Physics and spatial services](docs/Physics_and_Spatial_Services.md) | Which experiments use shared geometry, what the solvers own and where to connect world edits | Advancing mechanical labs, contact discovery and dormancy |
| [Interaction and Simulation Contracts](docs/Interaction_and_Simulation_Contracts.md) | Time, typed topology, communication, atomic changes, scheduling, reproducibility and observation independence | Connecting independent systems |
| [Environmental and Resource Systems](docs/Environmental_and_Resource_Systems.md) | Materials, resource continuity/reserves, thermal, fluids, air, weather, ecology, combustion, light and sound | Implementing physical modules |
| [Water and shared fluids](docs/research/Water_and_Fluids.md) | W0 research, settled basins and staged liquid experiments | Planning conservative liquid transport and hydraulic loads |
| [Industrial Transport and Networks](docs/Industrial_Transport_and_Networks.md) | Occupied pathways, logistics, routing, power, manufacturing and fictional conduits | Building factories and transport |
| [Reference Game Design](docs/Reference_Game_Design.md) | Intended player experiences, construction, survival, ecological agency, optional magic and demo scenarios | Designing application/game features |
| [Verification and Benchmarking](docs/Verification_and_Benchmarking.md) | Acceptance catalog (64 scenarios), IDs, fixtures, benchmarks, evidence protocol and delivery gates | Before writing or evaluating code |
| [Implementation status](docs/Implementation_Status.md) | Evidence, maturity and remaining work for all 64 scenarios | Update with implementation changes |
| [Architecture Decisions](docs/Architecture_Decisions.md) | Agreed direction, open choices, risks, ADR lifecycle and record template | Selecting or revisiting an implementation mechanism |
| [SpatialLab comparison guide](docs/research/SpatialLab.md) | Read-only companion experiments, evidence and source locations | Before designing a related comparison |
| [Research questions](docs/research/README.md) | Candidate techniques, counterexamples and external inspiration | Designing a comparison |
| [Project memory](PROJECT_MEMORY/README.md) | Current handoff and optional reference notes | Resuming work |

The documents elaborate one independent design. Read the master for canonical intent; use the companion responsible for a specific question. The master is retained in its original versioned filename rather than duplicated under `Spatial_Engine_Design.md`. Companion revisions are independent of the master version. If a companion contradicts the master, treat the master as controlling and resolve the discrepancy deliberately. New algorithms, examples, interface shapes and workflow suggestions are proposals, not accepted implementation choices.

## 4. Where new information belongs

- Stable, cross-cutting objectives or obligations: master and foundational principles, updated deliberately together.
- Detailed storage, query, or interaction contract: the corresponding primary companion; other documents reference it rather than establish competing rules.
- Module-specific physical or industrial semantics: the environmental or industrial companion.
- Game rules, scenarios, presentation and optional mechanics: reference game design.
- Test definitions and acceptance thresholds: verification plan and executable cases in `tests/`.
- Experimental data, timings, hardware and reproduction instructions: individual result artifacts in `benchmarks/results/`.
- Technology selections, rejected alternatives and implementation rationale: decision records linked from `docs/Architecture_Decisions.md`.
- Actual implementation status: code, tests and project tracking; do not mistake the conceptual spec for a progress report.

Some overlap is deliberate: the master remains a consolidated reference, and companion documents reproduce its relevant requirements or test tables when they need a stable local checklist. Avoid adding independent redefinitions. Any accepted change to a master-level guarantee must be reflected in the master and applicable companions, with a decision record explaining it.

## 5. Recommended start

Start with the smallest spatial-only experiment: checked dyadic coordinates, independent frames, exact uniform and explicit geometry providers, negative boundaries, evidence-aware queries, independent property storage and a credible brute-force reference. Use the master roadmap phases 0–1 and the acceptance IDs in the verification companion. Establish observation independence, coherent publication and required preservation before complex physics. Then add transactional resources and a small occupied-pipe/tank test; thermal/air/fire and industry follow as bounded vertical slices.

The [initial tests](tests/README.md) cover selected cases from the shared wall scenario. Further work includes independent moving domains, property refinement, transactional ownership and measured scaling. The [standalone visual study](examples/voxel_scale/README.md) has its own reproduction instructions. This repository requires no other project.
