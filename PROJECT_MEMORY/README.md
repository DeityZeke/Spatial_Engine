# Spatial Engine handoff

## 2026-12-22 · Current direction

- The owner likes nominal 8 mm for visible voxels and 4 mm for smoother forms, with adaptive detail attractive if economical. The supplied farm imagery was described as 25 mm. No pitch chosen. [Asset research](../docs/research/Voxel_Assets_and_Damage.md) records optional edge treatments, surface export, additive shell and interior data, local promotion and chopping. These ideas are hypotheses, with [proposed comparisons](../docs/Verification_and_Benchmarking.md#voxel-asset-comparisons).

- The owner confirmed [C++20, optional C, Windows first, Linux portability, Vulkan and future server authority](../docs/decisions/Initial_Project_Direction.md). Use the local workstation for initial benchmarks and preserve the ability to scale down for lower-end hardware.
- [Playable world](../docs/Reference_Game_Design.md#playable-world-goal) and [environmental comparisons](../docs/Verification_and_Benchmarking.md#environmental-comparisons) describe the desired emergence. A useful first play scenario is changing shelter, ventilation and fire in a windy cabin with a rain bucket outside.
- The [voxel comparison](../examples/voxel_scale/README.md) is a standalone offline C++20 study. The owner will choose everyday voxel scale after comparing the candidates. No production engine, gameplay simulation, Vulkan renderer or performance benchmark yet.

## 2026-12-22 · Earlier documentation baseline

- Active checkout is `Spatial_Engine` (underscore). Start with [development guidance](../AGENTS.md) and the [documentation map](../README.md#3-documentation-map). Master v0.3 is canonical. Companion revision 0.2 incorporates the owner's guidance. This file is a handoff, with no independent design authority.
- The ground-up engine serves [two games](../games/README.md) and mixed scenes. The minimum grid target is binary. Trillion-scale logical occupancy says nothing by itself about resident data or active work.
- The documentation review preserved all 38 F and 26 S scenarios and ADR-001 through ADR-028 in their original order.
- Suggested first engine work is a small headless oracle for signed boundaries and the [opening fixture](../docs/Verification_and_Benchmarking.md#shared-opening-fixture), alongside a compact solid with a one-cell cut. Record the toolchain, supported range and service budgets with [the relevant decisions](../docs/Architecture_Decisions.md). No production storage backend has been selected.

## Optional read-only reference

The owner permits reading the sibling checkout `Spatial Engine` (space) and adapting snippets here. Keep it read-only and independent. No part of this repository requires it. Its C# experiments and timings do not qualify the C/C++ engine.

The following files are optional reading within that checkout.

- `docs/Architecture-Review.1D.3B.1.md` and `docs/evidence/architecture.1d.3b.1/Panels-Project.txt` describe retained observations and thin geometry. A moving jamb can change the exact answer while coarse coverage stays constant. This motivates the shared opening test.
- `docs/Architecture-Review.1D.3B.4C.md` and `docs/evidence/architecture.1d.3b.4c/summary.csv` compare summary publication and lookup workloads. Measure both cheap single reads and repeated rays after an edit. Separate changes to local content from changes to regional presence. Preserve instability flags.
- `docs/PERFORMANCE.md` indexes other experiments. Check scope, costs of retained history, cold starts and burst timings before designing a local comparison. Recreate useful controls independently.
