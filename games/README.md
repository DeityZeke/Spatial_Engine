# Reference games

[Natural Water Lab](clearing/README.md#natural-water-lab) · [Microvoxel](microvoxel/NaturalWaterLab.cmd) and [Traditional 3D](traditional_3d/NaturalWaterLab.cmd) · Dam a stream, open a bypass and move a waterfall landing during a fall. **6** switches to an open channel with a reflecting gate. **7** opens the [float tank](clearing/README.md#float-tank). **8** connects a warm basin to the channel. **9** releases [timber into the current](clearing/README.md#drifting-timber).

[Impact Lab](clearing/README.md#impact-lab) · [Microvoxel](microvoxel/ImpactLab.cmd) and [Traditional 3D](traditional_3d/ImpactLab.cmd) · Compare simultaneous and successive impacts, then release the rails of a supported pyramid or remove a support under one of three columns. In trial **8**, vary a ball’s release by one centimetre to find where it clears a ramp. In **9** compare slip, rolling and a spinning launch on matching slopes. **0** lets you [split a turning beam](clearing/README.md#moving-material).

[Governor Lab](clearing/README.md#governor-lab) · [Microvoxel](microvoxel/GovernorLab.cmd) and [Traditional 3D](traditional_3d/GovernorLab.cmd) · Load a continuously rotating waterwheel and watch a centrifugal governor move the gate.

[Waterwheel Lab](clearing/README.md#waterwheel-lab) · [Microvoxel](microvoxel/WaterwheelLab.cmd) and [Traditional 3D](traditional_3d/WaterwheelLab.cmd) · Compare coasting, stalling and feedback from a moving gate with selectable transit time.

[Sluice Lab](clearing/README.md#sluice-lab) · [Microvoxel](microvoxel/SluiceLab.cmd) and [Traditional 3D](traditional_3d/SluiceLab.cmd) · Lift a pressure-loaded gate, compare a tight seal with an initial gap and [drive the geared winch](clearing/README.md#geared-winch).

[Lever Lab](clearing/README.md#lever-lab) · [Microvoxel](microvoxel/LeverLab.cmd) and [Traditional 3D](traditional_3d/LeverLab.cmd) · Try a slotted beam with guided counterweights, then connect two moving vessels.

[Pipe Lab](clearing/README.md#pipe-lab) · [Microvoxel](microvoxel/PipeLab.cmd) and [Traditional 3D](traditional_3d/PipeLab.cmd) · Follow a warm pulse through the line, reverse it or isolate and break the pipe.

[Spill Lab](clearing/README.md#spill-lab) · [Microvoxel](microvoxel/SpillLab.cmd) and [Traditional 3D](traditional_3d/SpillLab.cmd) · Direct a finite stream, capture it, then reconnect the pools.

[Traction Lab](clearing/README.md#traction-lab) · [Microvoxel](microvoxel/TractionLab.cmd) and [Traditional 3D](traditional_3d/TractionLab.cmd) · Compare rolling, sliding and rest on two tracks.

[Block Lab](clearing/README.md#block-lab) runs nine contact and wind experiments in [Microvoxel](microvoxel/BlockLab.cmd) and [Traditional 3D](traditional_3d/BlockLab.cmd).

[Mill Lab](clearing/README.md#mill-lab) connects the turning head, rotor, right-angle peg transmission and upright rolling grindstone in [Microvoxel](microvoxel/MillLab.cmd) and [Traditional 3D](traditional_3d/MillLab.cmd).

[Yaw Lab](clearing/README.md#yaw-lab) explores wind steering and nested rotation in [Microvoxel](microvoxel/YawLab.cmd) and [Traditional 3D](traditional_3d/YawLab.cmd).

[Sail Lab](clearing/README.md#sail-lab) uses wind on pitched planks to turn a stone wheel in [Microvoxel](microvoxel/SailLab.cmd) and [Traditional 3D](traditional_3d/SailLab.cmd).

[Cross Lab](clearing/README.md#cross-lab) turns a load through 90 degrees in [Microvoxel](microvoxel/CrossLab.cmd) and [Traditional 3D](traditional_3d/CrossLab.cmd).

[Peg Lab](clearing/README.md#peg-lab) tests contact between ordinary cylinders in [Microvoxel](microvoxel/PegLab.cmd) and [Traditional 3D](traditional_3d/PegLab.cmd).

[Train Lab](clearing/README.md#train-lab) connects three supported shafts in [Microvoxel](microvoxel/TrainLab.cmd) and [Traditional 3D](traditional_3d/TrainLab.cmd).

[Contact Lab](clearing/README.md#contact-lab) uses the actual tooth profiles to transfer torque in [Microvoxel](microvoxel/ContactLab.cmd) and [Traditional 3D](traditional_3d/ContactLab.cmd).

[Gear Lab](clearing/README.md#gear-lab) pairs two supported shafts in [Microvoxel](microvoxel/GearLab.cmd) and [Traditional 3D](traditional_3d/GearLab.cmd).

[Mechanical Lab](clearing/README.md#mechanical-lab) runs the same supported shaft with stepped and smooth wheel outlines. Open [Microvoxel](microvoxel/MechanicalLab.cmd) or [Traditional 3D](traditional_3d/MechanicalLab.cmd).

[Air Lab](clearing/README.md#air-lab) compares the series and panel solvers on the same construction edits in [Microvoxel](microvoxel/AirLab.cmd) and [Traditional 3D](traditional_3d/AirLab.cmd).

Both games offer the same [village experiment](clearing/README.md#walk-the-village) with twenty independent ranges and one shared outdoor smoke simulation.

Both games consume one shared engine. They start with the [woodland clearing](clearing/README.md), a playable integration fixture with two geometry paths. Each game can grow independently. The games exercise the engine's public contracts and keep their own presentation and rules.

| Consumer | Distinct question |
|---|---|
| [Microvoxel](microvoxel/README.md) | Can a player cut, move and restore fine detail in a huge compact structure? |
| [Traditional 3D](traditional_3d/README.md) | Can standard meshes and terrain support the same interactions through native queries? |

Keep the [opening](../docs/Reference_Game_Design.md#two-reference-games), ventilation, thermal exchange and rain collection as common integration tests. Include the hybrid opening variant. Keep game-specific content, controls and integration here. Shared acceptance checks belong in [tests](../tests/README.md), measured workloads in [benchmarks](../benchmarks/README.md) and small standalone demonstrations in [examples](../examples/README.md). Neither game should depend on the other.
