# Working on Spatial Engine

Read the [documentation map](README.md#3-documentation-map) and the relevant sections of the [canonical master v0.3](docs/Spatial_Engine_Design_v0.3.md) and its companions. [Project memory](PROJECT_MEMORY/README.md) holds resumable notes. Check the current files before relying on a handoff.

## Development scope

- Use [the agreed project baseline](docs/decisions/Initial_Project_Direction.md). Start with C++20, using C where useful. Develop on Windows first and keep Linux portability from the outset. The custom renderer targets Vulkan first. Keep headless services independent and plan for eventual server authority.
- Start each change with the selected capabilities, owners, supported operations, failure cases and guarantees. Keep both [games](games/README.md) as clients. Keep standalone mathematics, spatial services, optional modules and host integration separable.
- Treat pseudocode as illustration. Choose libraries, data structures, memory layout, coordinate formats, concurrency, numerical methods and hardware acceleration by evidence. No prescribed tree, bricks, DAG, BVH, cuboid scheme, ECS, execution device, universal backend or solver. No existing engine or sibling project is required.
- Keep weather consequences driven by [shared state and interactions](docs/Environmental_and_Resource_Systems.md#emergent-world-scenarios). The owner will select the microvoxel game's working scale after comparing the four candidates. Preserve the finer engine capability.
- Test compact large worlds and demanding local activity separately. Include conventional geometry and mixed scenes when designing shared services. Avoid allocation or update loops proportional to all possible addresses.

## Development cycle

1. Pick a bounded service and applicable [acceptance IDs](docs/Verification_and_Benchmarking.md). Define an independent oracle, a credible simple baseline and the guarantees to compare.
2. Implement incrementally. Check correctness and failure handling, then profile the complete workload. Prefer the simplest candidate meeting the service and scaling goals. Challenge proposals when measurements warrant it.
3. Keep [hypotheses](docs/research/README.md), [run artifacts](benchmarks/results/README.md) and [decisions](docs/Architecture_Decisions.md) separate. Preserve IDs and history. Record untested assumptions and limitations.
4. Update the companion that owns a changed contract and link related documents to it. Flag conflicts with the master for deliberate revision. Never silently weaken its guarantees.
5. Open, play and visually inspect playable or visual changes before handing them back. Exercise shared scenarios in both games. Fix obvious issues and repeat the affected checks. Record meaningful progress, limitations and owner guidance in [project memory](PROJECT_MEMORY/README.md).

The optional sibling directory named `Spatial Engine` (space) is **read-only**. Do not run tools there that write files. Adapt useful snippets locally if appropriate, verify them here and keep builds, tests, assets and documentation independent of that checkout.
