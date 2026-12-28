# Microvoxel game

[Play the grid clearing](Play.cmd) · [Terrain](Terrain.cmd) · [All launchers for both games](../README.md) · [Controls and limits](../clearing/README.md)

Open [Impact Lab](ImpactLab.cmd) and press **0** for [moving material](../clearing/README.md#moving-material). Try [Natural Water Lab](NaturalWaterLab.cmd) with **9** for [drifting timber](../clearing/README.md#drifting-timber) or [Air Lab](AirLab.cmd) for [ventilation and smoke](../clearing/README.md#air-lab).

This consumer uses compact grid-aligned solids for the cabin and props with an experimental 7.8125 mm placement pitch. The long-term goal is a destructible sandbox with trillions of logically addressable cells at the [minimum grid scale](../../docs/Spatial_Addressing_and_Query_Contracts.md#2-aligned-grid-ownership). The [stove yard](../clearing/README.md#stove-yard) supports local edits to a shared asset. The [beam trial](../clearing/README.md#moving-material) preserves material and motion through a cut. General structural failure remains open.

After reviewing the [workshop yard](../../examples/voxel_scale/index.html), the owner favours nominal **8 mm** for a visible voxel look and **4 mm** for a smoother finish. Compare selective slants, crisp creases and finer local detail if the cost is justified. The owner has left the resolution open. See [voxel asset research](../../docs/research/Voxel_Assets_and_Damage.md) for the candidate approaches.

Follow the [visual direction](../../docs/Reference_Game_Design.md#pixelated-detail-and-natural-silhouettes) for fine pixel detail, organic shapes and deliberate edge treatment. Compare the silhouette from a distance and the material up close. The ridge trial's arch, stone courses and ivy are early studies.

The [playable world](../../docs/Reference_Game_Design.md#playable-world-goal) should eventually let players build shelter, manage fire and change the landscape. Chopping a tree could expose fresh wood progressively, separate the crown and change shelter downwind.

The [shared opening](../../docs/Verification_and_Benchmarking.md#shared-opening-fixture) and [clearing checks](../../tests/README.md#cabin-ventilation-check) exercise a one-cell change, partial openings and mixed blockers. A later edit test should cut an opening in a compact wall, fit a movable shutter, restore the cut and measure remaining storage and query work.

Later, detach a piece, intercept it in flight, collect part of the deposit and revisit after a save. Check that material moves once and local edits persist. Report the [actual work and populations](../../docs/Verification_and_Benchmarking.md#population-accounting) behind the scene. The full-world capacity target remains unverified.
