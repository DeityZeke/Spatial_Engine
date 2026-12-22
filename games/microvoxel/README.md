# Microvoxel game

Planned consumer of Spatial Engine. The goal is a destructible sandbox with trillions of logically addressable cells at the [minimum grid scale](../../docs/Spatial_Addressing_and_Query_Contracts.md#2-aligned-grid-ownership).

Start with the [shared opening](../../docs/Verification_and_Benchmarking.md#shared-opening-fixture). Cut an opening in a compact wall, fit a movable shutter and inspect a one-cell change. Restore the cut and measure remaining storage and query work. Then try a mesh shutter in the same opening.

Later, detach a piece, intercept it in flight, collect part of the deposit and revisit after a save. Check that material moves once and local edits persist. Report the [actual work and populations](../../docs/Verification_and_Benchmarking.md#population-accounting) behind the scene. No performance target has been demonstrated.
