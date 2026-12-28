# Traditional 3D game

[Play the triangle clearing](Play.cmd) · [Terrain](Terrain.cmd) · [All launchers for both games](../README.md) · [Controls and limits](../clearing/README.md)

Open [Impact Lab](ImpactLab.cmd) and press **0** for [moving material](../clearing/README.md#moving-material). Try [Natural Water Lab](NaturalWaterLab.cmd) with **9** for [drifting timber](../clearing/README.md#drifting-timber) or [Air Lab](AirLab.cmd) for [ventilation and smoke](../clearing/README.md#air-lab).

The current cabin uses procedurally constructed triangle surfaces with a planar roof. The goal is a construction and survival sandbox using standard 3D assets, material assignments, mesh instances, colliders and terrain. A general game-asset importer remains open. The separate [asset inspection](../clearing/README.md#asset-inspection) uses the same native voxel tracer as Microvoxel.

Start with the [shared opening](../../docs/Verification_and_Benchmarking.md#shared-opening-fixture). Place a wall asset and a separate moving shutter. Query the surfaces directly, then move a jamb without changing the visual level of detail. Keep the shutter reusable over voxel terrain.

The [clearing](../clearing/README.md#reading-the-draft) uses a sliding pane that transmits light and blocks air. Later, compare acoustic transmission and imported surfaces. Follow the [provider guarantees](../../docs/Spatial_Information_and_Representation.md#geometry-providers) for thin or open surfaces. No full-world voxelization is required.
