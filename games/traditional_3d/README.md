# Traditional 3D game

Planned consumer of Spatial Engine. The goal is a construction and survival sandbox using standard 3D assets, material assignments, mesh instances, colliders and terrain. Asset formats and renderer remain open.

Start with the [shared opening](../../docs/Verification_and_Benchmarking.md#shared-opening-fixture). Place a wall asset and a separate moving shutter. Query the surfaces directly, then move a jamb without changing the visual level of detail. Keep the shutter reusable over voxel terrain.

Later, fit a glass pane in a cabin and test ventilation, daylight and sound. Supply an explicit sealing boundary where needed. Follow the [provider guarantees](../../docs/Spatial_Information_and_Representation.md#geometry-providers) for thin or open surfaces. No full-world voxelization is required.
