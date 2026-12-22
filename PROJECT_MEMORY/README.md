# Spatial Engine handoff

## 2026-12-22 · Documentation baseline

- Active checkout is `Spatial_Engine` (underscore). Start with [development guidance](../AGENTS.md) and the [documentation map](../README.md#3-documentation-map). Master v0.3 is canonical. Companion revision 0.2 incorporates the owner's guidance. This file is a handoff, with no independent design authority.
- The owner wants a ground-up C and/or C++ engine serving [two games](../games/README.md) and mixed scenes. The minimum grid target is binary. Trillion-scale logical occupancy says nothing by itself about resident data or active work.
- Documentation only so far. No engine, game executables, benchmark runs or accepted implementation decisions. All 38 F and 26 S scenarios and ADR-001 through ADR-028 remain in their original order.
- Suggested next work once implementation starts is a small headless oracle for signed boundaries and the [opening fixture](../docs/Verification_and_Benchmarking.md#shared-opening-fixture), alongside a compact solid with a one-cell cut. Record the initial toolchain, supported range, target machine and service budgets with [the relevant decisions](../docs/Architecture_Decisions.md). No renderer or storage backend has been selected.

## Optional read-only reference

The owner permits reading the sibling checkout `Spatial Engine` (space) and adapting snippets here. Keep it read-only and independent. No part of this repository requires it. Its C# experiments and timings do not qualify the C/C++ engine.

The following files are optional reading within that checkout.

- `docs/Architecture-Review.1D.3B.1.md` and `docs/evidence/architecture.1d.3b.1/Panels-Project.txt` describe retained observations and thin geometry. A moving jamb can change the exact answer while coarse coverage stays constant. This motivates the shared opening test.
- `docs/Architecture-Review.1D.3B.4C.md` and `docs/evidence/architecture.1d.3b.4c/summary.csv` compare summary publication and lookup workloads. Measure both cheap single reads and repeated rays after an edit. Separate changes to local content from changes to regional presence. Preserve instability flags.
- `docs/PERFORMANCE.md` indexes other experiments. Check scope, costs of retained history, cold starts and burst timings before designing a local comparison. Recreate useful controls independently.
