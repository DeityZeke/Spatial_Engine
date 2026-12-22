# Reference games

Both planned games consume the shared engine through its public contracts. Each serves as a playable test bed and showcase. These directories currently contain design notes only.

| Consumer | Distinct question |
|---|---|
| [Microvoxel](microvoxel/README.md) | Can a player cut, move and restore fine detail in a huge compact structure? |
| [Traditional 3D](traditional_3d/README.md) | Can standard meshes and terrain support the same interactions through native queries? |

Begin with the [shared scene](../docs/Reference_Game_Design.md#two-reference-games) and include its hybrid variant. Keep game-specific content, controls and integration here. Shared acceptance checks belong in [tests](../tests/README.md), measured workloads in [benchmarks](../benchmarks/README.md) and small standalone demonstrations in [examples](../examples/README.md). Neither game should depend on the other.
