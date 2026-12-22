# Microvoxel game

Planned consumer of Spatial Engine. The goal is a destructible sandbox with trillions of logically addressable cells at the [minimum grid scale](../../docs/Spatial_Addressing_and_Query_Contracts.md#2-aligned-grid-ownership).

Review the [workshop yard](../../examples/voxel_scale/index.html) at nominal 2, 4, 8 and 16 mm before selecting a game resolution. All four sizes are coarser than the engine minimum. The owner has reserved this choice. The [playable world](../../docs/Reference_Game_Design.md#playable-world-goal) should eventually let players build shelter, manage fire and change the landscape.

Start engine integration with the [shared opening](../../docs/Verification_and_Benchmarking.md#shared-opening-fixture). Cut an opening in a compact wall, fit a movable shutter and inspect a one-cell change. Restore the cut and measure remaining storage and query work. Then try a mesh shutter in the same opening.

Later, detach a piece, intercept it in flight, collect part of the deposit and revisit after a save. Check that material moves once and local edits persist. Report the [actual work and populations](../../docs/Verification_and_Benchmarking.md#population-accounting) behind the scene. No performance target has been demonstrated.
