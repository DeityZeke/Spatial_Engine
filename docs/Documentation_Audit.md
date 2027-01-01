# Documentation audit

28 December 2026 · Reviewed the tracked tree at `d036351` before the C2 and I1 additions. This is a record of findings and edits. For current work use the [progress tracker](Progress_Tracker.md) and [integration plan](todo/Consolidation_and_Integration_Plan.md). The subsequent [C2](../benchmarks/results/Activation.md) and [I1](../benchmarks/results/Geology.md) reports are outside the baseline count. The [documentation map](../README.md#3-documentation-map) routes future changes to their owners.

The review covers **95 documents**. These comprise 75 Markdown files, 15 HTML pages and five text logs. The sixth `.txt` file is the [CMake build manifest](../CMakeLists.txt). Cross-checks used related evidence, the build and launch targets, selected save and control paths and the preservation inventory. This was a static audit. It did not reproduce historical timings, validate every numeric sample or recheck external sources.

## Findings and resolutions

| Question | Resolution |
|---|---|
| Does a newer decision conflict with the master? | No direct reversal of a v0.3 guarantee found. [§25.1](Spatial_Engine_Design_v0.3.md#251-major-design-decisions-still-open) leaves choices open. [ADR-001, 026 and 027](Architecture_Decisions.md) narrow host, hardware and authority. ADR-028 now points to the current art guide while final game choices stay open. Master and acceptance IDs preserved. |
| What is actually available? | The old overview still described domains and ownership as future work. Replaced its chronology with links to [capability progress](Progress_Tracker.md), [what to preserve](Capability_Inventory.md) and [acceptance evidence](Implementation_Status.md). A verified headless operation, a playable lab and a check in one persistent world are separate claims. |
| Which world and clock? | The cabin remains a [game goal](Reference_Game_Design.md#playable-world-goal). [I1](todo/Consolidation_and_Integration_Plan.md) starts a 4 km × 4 km reference site. Other extents test scaling. The [provisional calendar](Reference_Game_Design.md#calendar-and-mechanical-timekeeping) maps days to 144 or 60 physical minutes. The [pendulum](../benchmarks/results/Calendar_Pendulum.md) still measures physical seconds. |
| Does geometry set simulation fidelity? | The minimum grid increment is 1/1024 m. [Four game pitches](../examples/voxel_scale/README.md) remain candidates. An asset's pitch, the [addressing experiment](research/Hexadecimal_Spatial_Addressing.md) and an environmental field's resolution are independent. The rendering roadmap now dates the R7b baseline and defers priorities to integration evidence. |
| When may work stop? | [Physical activity](todo/Consolidation_and_Integration_Plan.md#activity-and-observation) follows dependencies. The [AoI proposal](todo/Chunk_x_Chunk_AoI_Profile.md) distributes observations. Two external companion files are missing locally and recalled UltraSim figures remain unverified. C1 assumes a known withdrawal. It provides a control for dependency discovery. |
| Which simulation owns state? | The [physics review](Physics_and_Spatial_Services.md) now distinguishes bounded M3e cuts from general moving contact. Preserve the analytical controls, use shared placements and change history in integrated trials. [Specialized machinery](../benchmarks/results/Waterwheel.md), [signed channels](../benchmarks/results/Channel.md) and [guided obstruction](../benchmarks/results/Drift_Log.md) have different ledgers and limits. A general coupled solve remains open. |
| Are atmospheric results interchangeable? | The [Air Lab](../games/clearing/README.md#air-lab) exposes bounded comparisons. Earlier open-fire charts vary the burner, layout, representation and observation cost. Keep their historical baselines separate from current client defaults and [scheduled work](research/Simulation_Fidelity.md). |
| How do I reproduce a lab? | One [launcher catalogue](../games/README.md) replaces repeated lists. The [shared guide](../games/clearing/README.md) owns controls. Check [slot selection](../client/application/windows.cpp) before switching trials. For example, Impact trials share a per-client slot and the [writer](../game/laboratories/impact_lab.cpp) selects IMP4 for paired inclines and IMP5 for moving material. Neither gives a common save format for the world. |

## Register

No baseline file was moved, deleted or archived. Current instructions supersede old priorities in place. Dated performance reports, chart data, failed comparisons, source provenance and the master stay intact. The [tracker legend](Progress_Tracker.md) distinguishes readiness, independent verification and shared-world use. Its rows summarize evidence without changing formal acceptance IDs.

Paths start at the repository root except where a section names the directory. Each link includes the title or a descriptive label. **Keep** retains the document in its stated scope. **Update** identifies the owner for a correction or new evidence in this milestone. **Merge** redirects repeated material to the named owner. Any conflict, overlap or missing scope found is in the review column. Text logs use descriptive labels. Dates and recommendations in historical evidence apply to the original run.

### Entry points, operating guides and memory

| Document | Class | Responsibility | Review | Disposition |
|---|---|---|---|---|
| [README.md](../README.md) · Spatial Engine | Guide | Build, launch, find documents | Old future list contradicted working domain services. Repeated control tables. | Merge into games guide and tracker |
| [AGENTS.md](../AGENTS.md) · Working on Spatial Engine | Guide | Development and review rules | Current. Defines maturity for a stated operation. World use has its own column. | Keep |
| [THIRD_PARTY.md](../THIRD_PARTY.md) · Third-party attribution register | Register | Provenance, tools and reuse | Current scope distinguishes adapted code from comparison material. Recheck rights before each reuse. | Keep |
| [engine/README.md](../engine/README.md) · Source code | Guide | Module APIs, support and limits | Scope per solver matters, particularly sphere support versus moving assemblies. | Update |
| [tests/README.md](../tests/README.md) · Acceptance tests | Guide | Test commands and oracles | Map targets to supported guarantees. Preserve historical save readers and control trials. | Update |
| [benchmarks/README.md](../benchmarks/README.md) · Benchmark workloads | Guide | Reproducible workload selection | Target names checked against build. Commands belong here, measurements in results. | Update |
| [PROJECT_MEMORY/README.md](../PROJECT_MEMORY/README.md) · Spatial Engine handoff | Guide | Resumable development context | A dated handoff can lag results. Put active priorities in the plan. | Update |
| [PROJECT_MEMORY/Emergent_Play.md](../PROJECT_MEMORY/Emergent_Play.md) · Discoveries during play | Evidence | Player discoveries | Anecdotal smoke signalling and heat experiments. No formal acceptance claim. | Keep |

### Design, decisions and status in `docs/`

| Document | Class | Responsibility | Review | Disposition |
|---|---|---|---|---|
| [Spatial_Engine_Design_v0.3.md](Spatial_Engine_Design_v0.3.md) · Spatial Engine | Canonical | Intended architecture and guarantees | Master v0.3. Repository decisions narrow open choices. Trial results live elsewhere. | Keep unchanged |
| [Foundational_Principles.md](Foundational_Principles.md) · Foundational Principles | Contract | Architectural invariants | Current design constraints. Avoid copying engine guarantees into each lab. | Keep |
| [Spatial_Addressing_and_Query_Contracts.md](Spatial_Addressing_and_Query_Contracts.md) · Spatial Addressing and Query Contracts | Contract | Bounds, frames and query guarantees | Current. Signed ownership survives compact encodings. No compulsory key layout. | Keep |
| [Spatial_Information_and_Representation.md](Spatial_Information_and_Representation.md) · Spatial Information and Representation | Contract | Property support and preservation | Current. Requires explicit transition guarantees. No single spatial tree selected. | Keep |
| [Interaction_and_Simulation_Contracts.md](Interaction_and_Simulation_Contracts.md) · Interaction and Simulation Contracts | Contract | Interaction, time and publication | Current. Distinguishes physical time, calendar mapping, cadence and observation. | Keep |
| [Environmental_and_Resource_Systems.md](Environmental_and_Resource_Systems.md) · Environmental and Resource Systems | Contract | Shared environmental exchanges | Covers broader goals than fire, weather and basin trials. Whole water cycle remains open. | Keep |
| [Industrial_Transport_and_Networks.md](Industrial_Transport_and_Networks.md) · Industrial Transport and Networks | Contract | Industrial paths and network obligations | Design target. A single filled line leaves routing and factory congestion open. | Keep |
| [Reference_Game_Design.md](Reference_Game_Design.md) · Reference Game Design | Contract | Sandbox goals and clock profiles | Cabin play scenarios could be mistaken for the integration sequence. | Update |
| [Physics_and_Spatial_Services.md](Physics_and_Spatial_Services.md) · Physics and spatial services | Guide | Mechanics and spatial ownership | A blanket gap on moving stock obscured the M3e placement trial. | Update |
| [Architecture_Decisions.md](Architecture_Decisions.md) · Architecture Decisions | Decision | Decision queue and rationale | Partial selections coexist with open choices. Game visual guidance was missing from ADR-028. | Update |
| [decisions/README.md](decisions/README.md) · Individual architecture decision records | Guide | How to record a selection | Current. Complements the central decision queue. | Keep |
| [decisions/Initial_Project_Direction.md](decisions/Initial_Project_Direction.md) · Initial project direction | Decision | Owner selections for the repository | Current platform, renderer and authority goals. Refines ADR-001, 026 and 027. | Keep |
| [decisions/Foundation_Experiment.md](decisions/Foundation_Experiment.md) · Foundation experiment | Decision | Initial grid and readback choices | Historical. A synchronous inspection path is no longer the sole renderer reference. | Update |
| [Verification_and_Benchmarking.md](Verification_and_Benchmarking.md) · Verification and Benchmarking | Contract | Acceptance IDs and workload design | Criteria and evidence overlap by ID. Outcomes belong to Implementation Status. | Update |
| [Implementation_Status.md](Implementation_Status.md) · Implementation status | Register | Acceptance evidence and limits | All 64 IDs retained. One operation can be verified while its family stays partial. | Update |
| [Capability_Inventory.md](Capability_Inventory.md) · Capability preservation inventory | Register | Stable preservation IDs | Original 146 behaviours establish the baseline. Pending integration needs separate evidence. | Update |

### Research and roadmaps in `docs/`

| Document | Class | Responsibility | Review | Disposition |
|---|---|---|---|---|
| [research/README.md](research/README.md) · Research questions | Guide | Hypotheses and related trials | Earlier list read as wholly speculative and stopped at W3 for fluids. | Update |
| [research/Comparative_Research_Register.md](research/Comparative_Research_Register.md) · Comparative research register | Register | Comparison sources and outcomes | Bounded studies. Upstream claims need matched measurements here. | Update |
| [research/SpatialLab.md](research/SpatialLab.md) · SpatialLab comparison guide | Research | Read-only sibling experiment index | Points to relevant fixtures and limitations. No build dependency or independent reproduction implied. | Keep |
| [research/Lithium.md](research/Lithium.md) · Lithium Voxel Engine | Research | Lithium review | External methods and limits. Requires per-file provenance if reused. | Keep |
| [research/GPU_Rendering.md](research/GPU_Rendering.md) · GPU rendering and grid encoding | Research | GPU paths and position packing | Scoped grid and asset results. Inclusive boundaries constrain offsets. Production choices open. | Keep |
| [research/Hexadecimal_Spatial_Addressing.md](research/Hexadecimal_Spatial_Addressing.md) · Hexadecimal spatial addressing | Research | Prefix and local coordinate candidates | The original proposal and subsequent measurements differ in scope. No global encoding adopted. | Keep |
| [research/Microvoxel_Field_Lab_v0.13.html](research/Microvoxel_Field_Lab_v0.13.html) · Microvoxel • Field Lab | Research | Owner-supplied WebGL comparison | v0.13 archive matches the comparison script pin. Browser batching and MVX experiments only. | Keep unchanged |
| [research/Voxel_Assets_and_Damage.md](research/Voxel_Assets_and_Damage.md) · Voxel assets, surfaces and local damage | Research | Surfaces, editing and refinement | Stove examples narrow the candidate space. Production pitch and format remain undecided. | Update |
| [research/Simulation_Fidelity.md](research/Simulation_Fidelity.md) · Simulation fidelity and spatial ownership | Research | Fidelity and scheduling candidates | R11j proposals predate the C1 control. Avoid implying a world setting already exists. | Update |
| [research/Water_and_Fluids.md](research/Water_and_Fluids.md) · Water and shared fluid experiments | Research | Water transitions and controls | Earlier W6b and wheel goals partly demonstrated. Branching and free displacement remain open. | Update |
| [research/Mechanical_Networks.md](research/Mechanical_Networks.md) · M4a · Connected supported transmissions | Research | Machine contact networks | Fixture evidence for supported transmissions. Free assemblies remain separate. | Keep |
| [todo/Consolidation_and_Integration_Plan.md](todo/Consolidation_and_Integration_Plan.md) · Consolidation and reference world | Roadmap | Shared-world sequence and comparisons | Owns the 4 km site, integration gates and optimization rounds. Separate completed trials from plans. | Update |
| [todo/Chunk_x_Chunk_AoI_Profile.md](todo/Chunk_x_Chunk_AoI_Profile.md) · Chunk × Chunk AoI | Research | Versioned observation and delivery | Two cited companion files absent. Physical activation has a different owner. | Update |
| [todo/Mechanical_Physics_and_Engineering.md](todo/Mechanical_Physics_and_Engineering.md) · Mechanical Physics and Engineering | Roadmap | Mechanical history and fixtures | Old instruction to defer all mechanics contradicted working labs. Duplicate optimization sequence. | Merge priorities into integration plan |
| [todo/Renderer_Development_and_Optimization_Plan.md](todo/Renderer_Development_and_Optimization_Plan.md) · Renderer development and optimization plan | Roadmap | Renderer options and controls | Old R8 scheduling advice and suggested file location obsolete. REN labels preserved. | Update |

### Examples and clients

| Document | Class | Responsibility | Review | Disposition |
|---|---|---|---|---|
| [examples/README.md](../examples/README.md) · Integration examples | Guide | Fixtures and visual references | Ventilation, drainage and line transport still listed only as future examples. | Update |
| [examples/VOXEL_ART_DIRECTION.md](../examples/VOXEL_ART_DIRECTION.md) · A Simple Little World — Voxel Art Direction & Asset Authoring Standard | Guide | Game art and asset workflow | Suggested a nonexistent docs path. Existing AGENTS instructions already point here. | Merge instructions into AGENTS |
| [examples/voxel_scale/README.md](../examples/voxel_scale/README.md) · Workshop yard · voxel scale study | Guide | Controlled geometry comparison | Four pitches use a common scene. Does not select the game scale. | Keep |
| [examples/voxel_scale/index.html](../examples/voxel_scale/index.html) · Workshop yard | Evidence | Side-by-side scale viewer | Static study images. No runtime performance evidence. | Keep |
| [games/README.md](../games/README.md) · Reference games | Guide | Client scope and launchers | Repeated launch lists consolidated here. Link to shared guide for controls. | Update |
| [games/clearing/README.md](../games/clearing/README.md) · Woodland clearing | Guide | Controls and save scope | Mode and client determine the slot. Trial changes can replace state. Add terrain controls. | Update |
| [games/microvoxel/README.md](../games/microvoxel/README.md) · Microvoxel game | Guide | Editable grid client | Shared controls duplicated. Distinguish local cuts from general destruction. | Merge into games guide |
| [games/traditional_3d/README.md](../games/traditional_3d/README.md) · Traditional 3D game | Guide | Mesh client | Shared controls duplicated. Asset inspection can also use voxel input. | Merge into games guide |

## Historical evidence in `benchmarks/results/`

**Keep all original measurements and limitations.** Extend the results index for new runs. Follow-ups below identify comparisons that qualify or extend a claim. The old run remains evidence within its own conditions.

### Run logs and interactive charts

| Document | Recorded comparison | Limit or follow-up |
|---|---|---|
| [2026-12-22-checkpoint-grid.txt](../benchmarks/results/2026-12-22-checkpoint-grid.txt) | Checkpoint and grid | Initial persistence and GPU encoding. Three local runs, uncontrolled background load. |
| [2026-12-22-fragments.txt](../benchmarks/results/2026-12-22-fragments.txt) | Fragments | Localized split cost from the 83d2d8a working tree. Later moving cuts have different ownership. |
| [2026-12-22-populations.txt](../benchmarks/results/2026-12-22-populations.txt) | Populations | Represented workloads. Renderer captures at 1024 × 576 predate the current launch default. |
| [2026-12-23-publication.txt](../benchmarks/results/2026-12-23-publication.txt) | Publication | Immutable snapshots versus cdb17ac. Counts reflect the instrumented allocator. |
| [2026-12-23-transactions.txt](../benchmarks/results/2026-12-23-transactions.txt) | Transactions | Ledger phase breakdown. Isolate ordinary allocations from overall memory. |
| [2026-12-24-fires.html](../benchmarks/results/2026-12-24-fires.html) · How fire spacing changes the air | Spacing and overlap | Twenty seconds in still air. Use R8n for additional burner types. |
| [2026-12-25-fire-scale-timing.html](../benchmarks/results/2026-12-25-fire-scale-timing.html) · Where the fire simulation slows down | Tick tails | R10t predicted evolution in three layouts. Pressure reuse studied later. |
| [2026-12-25-r10m-history.html](../benchmarks/results/2026-12-25-r10m-history.html) · Where the fires have been | History growth | Distant fires at fixed, alternating and twenty sites. Baseline for R10n. |
| [2026-12-25-r10n-history.html](../benchmarks/results/2026-12-25-r10n-history.html) · The cost of visiting twenty sites | Regional execution | Cached addresses versus scans. Chamber fixtures add work beyond open fires. |
| [2026-12-25-r10o-history.html](../benchmarks/results/2026-12-25-r10o-history.html) · How much of the atmosphere gets rewritten? | Selective writes | Whole inventory versus selective publication and gas columns. Layout is an experiment. |
| [2026-12-25-r10p-history.html](../benchmarks/results/2026-12-25-r10p-history.html) · The cost of moving air across twenty sites | Transfer preparation | Neighbour lookup and oxygen fraction reuse. Excludes later renewal policy. |
| [2026-12-25-r10q-history.html](../benchmarks/results/2026-12-25-r10q-history.html) · How often does cooling air need an update? | Cadence | Calm region reuse versus 20 Hz. Distinguish savings from renewal bursts. |
| [2026-12-25-r10r-renewal.html](../benchmarks/results/2026-12-25-r10r-renewal.html) · When cooling regions renew | Renewal | Simultaneous versus staggered cooldown. R10s isolates routing overhead. |
| [2026-12-25-r10s-routing.html](../benchmarks/results/2026-12-25-r10s-routing.html) · The cost of a new address | Routing | Single-address churn. Read beside R10t for deferred physical changes. |
| [2026-12-25-r10t-evolution.html](../benchmarks/results/2026-12-25-r10t-evolution.html) · Cooling between updates | Deferred cooling | Separates changing readings from storage writes. Full audit affects cost. |
| [2026-12-25-r10u-pressure.html](../benchmarks/results/2026-12-25-r10u-pressure.html) · When can 144 fires share pressure? | Pressure reuse | Identical work across six layouts. Distinct from sharing connected regions. |
| [2026-12-25-r10v-connected.html](../benchmarks/results/2026-12-25-r10v-connected.html) · Solving pressure across the clearing | Connected pressure | Matched ticks across solvers. One instrumented run per case. |
| [2026-12-25-r8n.html](../benchmarks/results/2026-12-25-r8n.html) · Open fires and atmospheric recovery | Scaling and recovery | Historical and mass-based burners have different energy budgets. |

### Results index and reports

| Document | Recorded comparison | Limit or follow-up |
|---|---|---|
| [README.md](../benchmarks/results/README.md) · Experimental results | Result index and history | Conditions vary across entries. Current support belongs in acceptance and progress registers. |
| [Activity.md](../benchmarks/results/Activity.md) · C1 · Area of Simulation control | Known-event advancement | A prearranged withdrawal skips polling. Control for C2. |
| [Basin_Channel.md](../benchmarks/results/Basin_Channel.md) · W6d · A finite pool at the end of a moving channel | Terminal pool | Less computation also attenuates the return wave. Preserve both outcomes. |
| [Basin_Spill.md](../benchmarks/results/Basin_Spill.md) · W2b settled and spreading water | Compact handoff | W1/W2 qualification and expansion. Limited to tested shorelines. |
| [Buoyancy.md](../benchmarks/results/Buoyancy.md) · W6c · Guided flotation and displacement | Buoyant assembly | Guide carries moments. W6e obstruction tests a different coupling. |
| [Calendar_Pendulum.md](../benchmarks/results/Calendar_Pendulum.md) · Calendar profiles and the first M4c pendulum control | Clock calibration | Unpowered period versus calendar rate. Escapement still open. |
| [Channel.md](../benchmarks/results/Channel.md) · W6b · Dynamic open channels and backwater | Current reversal | One contained reach. Use W6d for finite downstream storage. |
| [Disc_Traction.md](../benchmarks/results/Disc_Traction.md) · M2b friction-driven disc traction | Grip and spin | Guided planar contact. M3d extends the comparison to spheres. |
| [Drift_Log.md](../benchmarks/results/Drift_Log.md) · W6e · A guided log in a moving channel | Screen blockage | A guided beam changes discharge. Moving-water displacement remains open. |
| [Finite_Contact.md](../benchmarks/results/Finite_Contact.md) · M3c · Finite oriented contact | Finite witnesses | Bounded normal response. M3d adds tangential impulses. |
| [Finite_Spill.md](../benchmarks/results/Finite_Spill.md) · W2 finite spill and re-settlement | Flight and settlement | Four-neighbour redistribution. W2b covers return to compact storage. |
| [Governor.md](../benchmarks/results/Governor.md) · W5f · A centrifugal governor on a loaded waterwheel | Load regulation | Governed wheel. Compare with W5e to separate control and transit delay. |
| [Guided_Lever.md](../benchmarks/results/Guided_Lever.md) · M2c guided lever and counterweights | Leverage | Guided counterweights. W3 adds changing water loads. |
| [Impact.md](../benchmarks/results/Impact.md) · M3b · Simultaneous impacts and first M3s support measurements | Impulse groups | Lattice impact and global stack solve. M3s measures local wake. |
| [Local_Support.md](../benchmarks/results/Local_Support.md) · M3s · Local support, wake propagation and settling error | Settling | Selective versus global activation. Packed sphere trials only. |
| [Mechanical_Scale.md](../benchmarks/results/Mechanical_Scale.md) · M1s mechanical populations | Population cost | Late rotating assemblies cost more. Retain as control for M1t. |
| [Mill_Matched.md](../benchmarks/results/Mill_Matched.md) · M1v windmill interactions from identical poses | Sleeve insertion | Matched-pose comparison avoids divergent histories. No universal solver choice. |
| [Mill_Phase.md](../benchmarks/results/Mill_Phase.md) · M1u windmill transmission by shaft angle | Phase advancement | Alternative trajectories affect engagement. Compare M1v at matched poses. |
| [Mill_Retention.md](../benchmarks/results/Mill_Retention.md) · M1t · Windmill before and after retention | Contact retention | Reusing peg geometry saves work. Distinct from forecasting whole motion. |
| [Moving_Material.md](../benchmarks/results/Moving_Material.md) · M3e · Moving material, cuts and support | Assembly cuts | Upright prisms. No arbitrary fracture or independent second material owner. |
| [Natural_Water.md](../benchmarks/results/Natural_Water.md) · W6a · Terrain, streams and waterfalls | Terrain flow | Finite terrace model lacks persistent current. W6b carries momentum. |
| [Rigid_Body.md](../benchmarks/results/Rigid_Body.md) · M3a · Free rigid bodies and a first M3b sphere sweep | Initial rigid controls | First sphere sweep rejects cases subsequently addressed in M3b. |
| [Rolling.md](../benchmarks/results/Rolling.md) · M3d · Sliding and rolling on finite supports | Friction | Fixed supports and uniform spheres. Moving material studied separately. |
| [Settled_Basin.md](../benchmarks/results/Settled_Basin.md) · W1 settled water in an irregular basin | Static capacity | One open basin. Spill and reactivation reported under W2 and W2b. |
| [Sluice.md](../benchmarks/results/Sluice.md) · W5a pressure-loaded sluice | Pressure balance | Finite gate and counterweight. W5b adds the geared drive. |
| [Spatial_Discovery.md](../benchmarks/results/Spatial_Discovery.md) · Shared spatial discovery for moving spheres | Discovery | Shared bounds searches agree for the tested sphere sweeps. No universal broad phase selected. |
| [Water_Line.md](../benchmarks/results/Water_Line.md) · W3 primed pipe and water counterweight | Primed line | Filled path changes lever balance. No general hydraulic graph. |
| [Waterwheel.md](../benchmarks/results/Waterwheel.md) · W5c waterwheel and W5d gate feedback | Loaded wheel | Finite feed and gate feedback. W5e introduces travel time. |
| [Wheel_Channel.md](../benchmarks/results/Wheel_Channel.md) · W5e · Water in transit and delayed gate feedback | Delayed feedback | Water already en route can still drive the wheel. Separate from W6b channel currents. |
| [Winch.md](../benchmarks/results/Winch.md) · W5b geared sluice winch | Drive ratios | A new ratio changes lift and stall. Compare W5a for passive pressure response. |

## Supporting artifacts

At the baseline the 289 CSV files under `benchmarks/results/` each had a nonempty first line. They supply raw evidence alongside 103 PNG illustrations and captures across the repository. The MVX model, [stove reference sheet](../examples/cast_iron_stove_reference.png) and [scale study](../examples/voxel_scale/index.html) remain with their examples. The 24 local page and data references in the 13 benchmark charts resolve. All 12 images named by the scale viewer's three views and four pitches are present. The embedded WebGL archive is separate. See the [attribution register](../THIRD_PARTY.md).

The [Windows build](../Build.ps1), [root launcher](../Play.cmd), 34 launchers per client and build manifest were checked as operational references. The [new catalogue](../games/README.md) includes Terrain as an additional paired launch. All 35 launchers per client were checked for catalogue coverage and scenario wiring. The [Field Lab comparison](../benchmarks/Compare-FieldLab.ps1), [study converter](../examples/voxel_scale/Convert-Study.ps1), [resize check](../tests/Resize.ps1), [asset check](../benchmarks/asset_check.cmake), [renderer check](../benchmarks/renderer_check.cmake) and [checkpoint check](../tests/checkpoint.cmake) are executable procedures. Keep commands and scope in their respective guides.

Use [check_docs.ps1](../scripts/check_docs.ps1) for local Markdown references, acceptance IDs and register consistency. A link check cannot establish whether a claim still holds. Update the owning guide and evidence when a supported operation changes.
