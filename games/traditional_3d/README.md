# Traditional 3D game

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

[Open the asset study](Assets.cmd) · [Views and controls](../clearing/README.md#asset-inspection). This separate view uses the same native voxel tracer as Microvoxel. The ordinary triangle cabin remains available below.

[Play the triangle clearing](Play.cmd) · [Controls and limits](../clearing/README.md)

The current cabin uses procedurally constructed triangle surfaces with a planar roof. The goal is a construction and survival sandbox using standard 3D assets, material assignments, mesh instances, colliders and terrain. Asset import remains open.

Start with the [shared opening](../../docs/Verification_and_Benchmarking.md#shared-opening-fixture). Place a wall asset and a separate moving shutter. Query the surfaces directly, then move a jamb without changing the visual level of detail. Keep the shutter reusable over voxel terrain.

The [clearing](../clearing/README.md#reading-the-draft) uses a sliding pane that transmits light and blocks air. Later, compare acoustic transmission and imported surfaces. Follow the [provider guarantees](../../docs/Spatial_Information_and_Representation.md#geometry-providers) for thin or open surfaces. No full-world voxelization is required.
