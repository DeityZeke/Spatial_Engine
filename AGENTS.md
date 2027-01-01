# Working on Spatial Engine

Read the [documentation map](README.md#3-documentation-map) and the relevant sections of the [canonical master v0.3](docs/Spatial_Engine_Design_v0.3.md) and its companions. [Project memory](PROJECT_MEMORY/README.md) holds resumable notes. Check the current files before relying on a handoff.

## Active product and preservation

Follow the [game-first campaigns](docs/Spatial_Engine_Game_First_Roadmap.md) and [current focus](docs/todo/Consolidation_and_Integration_Plan.md). Keep [campaign assignments](docs/todo/Outstanding_Work.md) complete as the registers grow. Campaign 01 uses the graphical [maker](docs/Make_Voxel_Object.md) to produce real saved content. Preserve earlier controls and require owner review of usability and art before advancing the campaign.

- Keep `snapshots/experimental_12_31_26` immutable. Never edit, build, format, index, migrate, package or discover tests there. [Recovery and exclusions](docs/Pre_C3.md) cover the local tag and archive. Run `scripts/verify_snapshot.ps1` on this checkout at integration boundaries. Never require a snapshot to build, run or test the product.
- Spatial Engine started at `0.1.0:0` and is now `0.1.10:0` in [version.hpp](engine/version.hpp). Increment the counter after the colon for tweaks, patches and tuning. A feature advances the third component and resets that counter, for example `0.1.1:0`. Keep CMake's numeric version in sync. Save, wire, asset and recipe versions evolve independently.
- A Simple Little World is the single graphical game. Use Play.cmd and open World Laboratory with F10. Server.cmd runs its authority alone. Keep the grid and mesh modes in one client. For ordinary physical interactions use the common authority, actual material receipts and occupied geometry. Keep deliberate independent controls accessible. Keep earlier comparison scenes as controls while migrating ownership.
- Work vertically from an actual playable action. Check [migration coverage](docs/C3_Migration.md), reuse engine services, implement only missing relationships and return to the same action. Place compiled definitions under game, authority in server/application, protocol and replication in network, and UI and renderer in client. Give new stations stable IDs, bounded physical owners, explicit reset and save semantics, and tests for passive observation, return and failure. Keep the engine independent of game recipes. Follow the [content and fixture recipe](game/README.md) and [paired comparisons](benchmarks/results/c3/README.md). Check the working tree, then run `scripts/c3_register.ps1 -Update` before `scripts/check_docs.ps1 -UpdateMatrix` after revising paths or coverage.

- At [the workshop](docs/Shared_Riverlands.md#river-workshop), stock totals are gross credits. Subtract the live placements, inlet and handcart claims once. Check source lineage, geometry, support, capacity and competing actors before commit. Preserve installed state directly, including obligations. A station reset must never refill or erase world stock. Check reconnect to an already edited live world as well as a cold resume. Report installed paths separately from instrument trials and diagnostics.

- [Workshop pieces](game/gameplay/Authored_scene.md) use an explicit material catalogue. Keep definition bytes, material bindings and saved claims together. A duplicate in a private draft establishes initial supply only when starting a fresh test. Never seed stock on reconnect, reload or station reset. Exercise stale edits, loss of a carrier, delayed contact, rejoin and a second independent instance.

## Permanent authoring rule

Compare new crowns against the actual production oak, pine and birch at matched scale in [Studio](docs/Asset_Library.md). Reuse their branching, bark, light and prepared geometry where suitable. Preserve the G1d control. A botanical save must bind its component sources to its generator version. Test reload independently of later shelf edits. Preserve the existing urn and distinguish radial faceting from deliberate asymmetry.

Campaign 01 focuses on the [asset library and small Riverlands garden](docs/Asset_Library.md). Preserve the original prepared forest. For procedural work use the visible recipe controls, change seed, inspect connections, save, reopen and compare with the existing vegetation. Keep the generation version and independent planting IDs separate from transient draw indices. Compare actual changed frames and spatial scale before promoting a representation. A complete cottage interior is outside this review gate.

Keep the pixelated style while shaping continuous slopes and intentional facets. Resolution supplies detail, shape representation supplies smoothness and shaping establishes form. Use colour, material variation and light for richness. Reuse geometry and [appearance fields](docs/Material_Appearance.md) when materials recur. Keep base colour, physical material, pattern repeat, sample spacing, geometry pitch, face treatment and lighting independent. Compare the same camera with variation disabled and the previous path. Time changed frames and count retained resources. Keep composition drafts separate from live supply.

The author chooses facet count. Successive selective cuts can round a form and one-sided shaping is valid. Start flat. Sand selected surfaces for shading only, preserving physical geometry, mass, picking and hard edges elsewhere. Keep operations reusable for possible diegetic crafting. That future use needs its own authority, costs and material accounting. [G1b](benchmarks/results/g1b/README.md) documents the supported limits.

Use the visible controls for representative creation and usability tests. Start with a blank object or an authorized reference copy. Record intermediate views, save, reopen and inspect from multiple directions. A desktop driver may use standard window controls and input. Generating the finished file through an API cannot verify an editor workflow. Compare the result in the production renderer and record the exact physical participation. Keep the occupied object usable independently of any optional construction history. Preserve existing assets and version the [placement plan](game/gameplay/Authored_scene.md) together with its referenced definitions for saved worlds.

For fitted brushes check signed occupied volume, the empty bore, contact across sections and chunk seams, targeting and localization of changes. Use the same validation for Studio and initial placements. Record which fields are geometry, presentation, material bindings and play state. Keep the basic stamp and historical source controls available.

Codex and human contributors use the same validated authoring operations for new content. Use an existing [tool or batch operation](game/README.md#shared-authoring) whenever it can express another instance, layout, variation or test. Avoid hard-coding another installation for a content change. When an actual requirement is missing, identify its owner, reuse existing services, extend the smallest necessary operation, test it and expose it to the shared authoring path. Immediately create the requested content through that path. Open the graphical editor, play and inspect the result. Repetitive edits may use the validated CLI or API.

Keep authored definitions separate from accepted world state. Preview changes in a disposable world. Never duplicate a live installation's stock when duplicating a definition. For important slow, rare or difficult behaviours provide a permission-checked way to reproduce their inputs or intervention and exercise the actual owner. Keep alternative worktrees independent, with separate builds, saves and temporary captures. Review before integration. No unattended publication or merging.

## Development scope

- Use [the agreed project baseline](docs/decisions/Initial_Project_Direction.md). Start with C++20, using C where useful. Develop on Windows first and keep Linux portability from the outset. The custom renderer targets Vulkan first. Keep headless services independent of display and input.
- Start each change with the selected capabilities, owners, supported operations, failure cases and guarantees. Keep the [game](games/README.md) a client. Keep standalone mathematics, spatial services, optional modules and host integration separable.
- Treat pseudocode as illustration. Choose libraries, data structures, memory layout, coordinate formats, concurrency, numerical methods and hardware acceleration by evidence. No prescribed tree, bricks, DAG, BVH, cuboid scheme, ECS, execution device, universal backend or solver. No existing engine or sibling project is required.
- Keep weather consequences driven by [shared state and interactions](docs/Environmental_and_Resource_Systems.md#emergent-world-scenarios). The owner will select the game's working scale after comparing the four candidates. Preserve the finer engine capability.
- Test compact large worlds and demanding local activity separately. Include conventional geometry and mixed scenes when designing shared services. Avoid allocation or update loops proportional to all possible addresses.

## Development cycle

1. Pick a bounded service and applicable [acceptance IDs](docs/Verification_and_Benchmarking.md). Define an independent oracle, a credible simple baseline and the guarantees to compare.
2. Implement incrementally. Check correctness and failure handling, then profile the complete workload. Prefer the simplest candidate meeting the service and scaling goals. Challenge proposals when measurements warrant it.
3. Keep [hypotheses](docs/research/README.md), [run artifacts](benchmarks/results/README.md) and [decisions](docs/Architecture_Decisions.md) separate. Preserve IDs and history. Record untested assumptions and limitations.
4. Update the companion that owns a changed contract and the affected rows of the [implementation status register](docs/Implementation_Status.md). Link related documents to the evidence. Flag conflicts with the master for deliberate revision. Never silently weaken its guarantees.
5. Open, play and visually inspect playable or visual changes before handing them back. Exercise both geometry paths and embedded and networked authority as applicable. Fix obvious issues and repeat the affected checks. Record meaningful progress, limitations and owner guidance in [project memory](PROJECT_MEMORY/README.md).

## Engine integration for playable experiments

For mechanics, consult the [spatial integration review](docs/Physics_and_Spatial_Services.md). Preserve standalone numerical controls and compare them with engine-backed trials. Reuse engine frames, addressing, geometry providers, bounds queries and change history before adding spatial facilities. Keep impulses, material response and mechanical constraints with the solver. A contact group or sleeping cache is derived work and cannot become a second authority for occupancy, object identity or world revisions.

Identify engine mechanisms and application policy first. Prototype at the simplest suitable boundary and verify behaviour against a baseline. A temporary game implementation is fine if the handoff records its limits and intended extraction or replacement. Promote proven reusable mechanisms into optional engine modules, test them headlessly without a game or renderer, and have the game consume them. Keep scenario configuration, controls, art and gameplay consequences with the application. Test failures before publication across all coupled participants.

Report maturity per capability. **Explored** means an idea or experiment exists. **Demonstrated** means a playable scenario exercises it. **Integrated** means another application can call it through public engine interfaces. **Verified** means independent tests check the stated contracts within documented bounds. Running the same scenario in two modes establishes demonstration only. Record remaining approximations and evidence gaps.

## Game asset authoring

Read the [voxel art direction](examples/VOXEL_ART_DIRECTION.md) before creating or revising game models. Use the [stove](examples/Cast_iron_stove.mvx) and [reference sheet](examples/cast_iron_stove_reference.png) for silhouette, relief and purposeful negative space. Preserve the existing palette, deliberate hard edges and material identities. Use supported shapes and inspect the result from multiple angles. Distinguish authored cells, derived surfaces and analytical geometry in the handoff.

## External implementation reuse

Appropriately licensed algorithms, numerical routines, data structures, shaders, tests and subsystems may be translated into C or C++20, modified and optimized. Choose by technical fit, licensing compatibility, correctness, maintenance and measured full-workload cost. Attribution work alone is no reason to rewrite a suitable implementation. Preserve geometry independence, independent properties, observation independence, extreme spatial scalability and coordinated resource ownership.

Before adapting code, verify terms for the exact files and incorporated components. Preserve required copyright, attribution, license and NOTICE material, mark translations and modifications in affected files and update the [register](THIRD_PARTY.md) with upstream commit, repository and paths. Distinguish independent ideas, adapted code and dependencies. Independently test correctness, compatibility and performance. Keep external claims separate from local measurements.

The optional sibling directory named `Spatial Engine` (space) is **read-only**. Do not run tools there that write files. Consult the [SpatialLab comparison guide](docs/research/SpatialLab.md) for related experiments. When relevant, check the specific reports, fixtures and implementations read-only. Use the sibling for concepts and comparison cases only. Keep source, builds, tests, assets and documentation independent of that checkout.
