# Microvoxel game

[Waterwheel Lab](WaterwheelLab.cmd) · [Run under load or link the wheel back to the gate](../clearing/README.md#waterwheel-lab)

[Sluice Lab](SluiceLab.cmd) · [Test gate pressure](../clearing/README.md#sluice-lab) and [drive the geared winch](../clearing/README.md#geared-winch)

[Lever Lab](LeverLab.cmd) · [Test guided loads and a water counterweight](../clearing/README.md#lever-lab)

[Pipe Lab](PipeLab.cmd) · [Follow water through a reversible pipe](../clearing/README.md#pipe-lab)

[Spill Lab](SpillLab.cmd) · [Catch a tankful and redirect it with gates](../clearing/README.md#spill-lab)

[Traction Lab](TractionLab.cmd) · [Compare grip, spin and sliding on two tracks](../clearing/README.md#traction-lab)

[Block Lab](BlockLab.cmd) · [Drop, push, pin and compare materials](../clearing/README.md#block-lab)

[Mill Lab](MillLab.cmd) · [Roll an upright grindstone around a basin](../clearing/README.md#mill-lab)

[Yaw Lab](YawLab.cmd) · [Try a free head and a tail vane](../clearing/README.md#yaw-lab)

[Sail Lab](SailLab.cmd) · [Try wind, shelter and a stone wheel](../clearing/README.md#sail-lab)

[Cross Lab](CrossLab.cmd) · [Try perpendicular shafts and end contact](../clearing/README.md#cross-lab)

[Peg Lab](PegLab.cmd) · [Try wooden transmissions with no assigned ratio](../clearing/README.md#peg-lab)

[Train Lab](TrainLab.cmd) · [Investigate three coupled shafts and a reversible jam](../clearing/README.md#train-lab)

[Contact Lab](ContactLab.cmd) · [Test a missing tooth, a stall and reversal](../clearing/README.md#contact-lab)

[Gear Lab](GearLab.cmd) · [Compare reduction, equal gearing and overdrive](../clearing/README.md#gear-lab)

[Mechanical Lab](MechanicalLab.cmd) · [Spin, coast, brake and compare flywheels](../clearing/README.md#mechanical-lab)

[Air Lab](AirLab.cmd) · [Breach a sealed enclosure and compare three atmospheres](../clearing/README.md#air-lab) · [Adjust a shutter](../clearing/README.md#adjustable-openings) · [Build with five materials](../clearing/README.md#construction-materials)

[Removable wall](Wall.cmd) · [Trial controls](../clearing/README.md#removable-wall)

[Night village](NightVillage.cmd) · [Modular cabin](ModularCabin.cmd) · [Modular village](ModularVillage.cmd) · [Controls and rendering comparison](../clearing/README.md#modular-cabin-and-village)

[Open the asset study](Assets.cmd) · [Views and controls](../clearing/README.md#asset-inspection)

[Play the grid clearing](Play.cmd) · [Controls and limits](../clearing/README.md)

This consumer uses compact grid-aligned solids for the cabin and props with an experimental 7.8125 mm placement pitch. The long-term goal is a destructible sandbox with trillions of logically addressable cells at the [minimum grid scale](../../docs/Spatial_Addressing_and_Query_Contracts.md#2-aligned-grid-ownership). The playable scene has no destruction system yet.

After reviewing the [workshop yard](../../examples/voxel_scale/index.html), the owner favours nominal **8 mm** for a visible voxel look and **4 mm** for a smoother finish. Compare selective slants, crisp creases and finer local detail if the cost is justified. The owner has left the resolution open. See [voxel asset research](../../docs/research/Voxel_Assets_and_Damage.md) for the candidate approaches.

Follow the [visual direction](../../docs/Reference_Game_Design.md#pixelated-detail-and-natural-silhouettes) for fine pixel detail, organic shapes and deliberate edge treatment. Compare the silhouette from a distance and the material up close. The ridge trial's arch, stone courses and ivy are early studies.

The [playable world](../../docs/Reference_Game_Design.md#playable-world-goal) should eventually let players build shelter, manage fire and change the landscape. Chopping a tree could expose fresh wood progressively, separate the crown and change shelter downwind.

The [shared opening](../../docs/Verification_and_Benchmarking.md#shared-opening-fixture) and [clearing checks](../../tests/README.md#cabin-ventilation-check) exercise a one-cell change, partial openings and mixed blockers. A later edit test should cut an opening in a compact wall, fit a movable shutter, restore the cut and measure remaining storage and query work.

Later, detach a piece, intercept it in flight, collect part of the deposit and revisit after a save. Check that material moves once and local edits persist. Report the [actual work and populations](../../docs/Verification_and_Benchmarking.md#population-accounting) behind the scene. No performance target has been demonstrated.
