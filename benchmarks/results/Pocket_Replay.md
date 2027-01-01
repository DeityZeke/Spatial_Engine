# GEO1 eastern pocket · LAND-02 replay

30 December 2026 · [Integrated test](../../tests/pocket_replay.cpp) · [Geology](Geology.md) · [Client save procedure](Land_Replay.md) · [Capability register](../../docs/Capability_Inventory.md#terrain-and-geology)

The original cave contains a **2,040 m³ sealed pocket** east of the main chamber. A 17 m bore opened it on the final excavation. Both client saves and the generated case gave the same passage, levels and reachable volumes. Returning the final block closed both paths again.

## Edit and restart

The replay restores each survey, checks the exposed copper at the ore landmark and enters the main chamber. The normal movement command takes the observer to (15.5, 53.5, 36.5) m facing east. Seventeen crosshair picks and excavation commands recover one cubic metre of sandstone each at X 16 through 32, Y 53, Z 36. Each cut invalidates the metre cache before re-admission. The final rock return is refused while the observer occupies that cell. The observer travels through the bore to the pocket centre at (42.5, 53.5, 36.5) m, backs out and returns the last parcel.

The test saves and cold-restores four states per input, comparing the independently reconstructed results before and after each restart. It checks the sealed original, 16 strokes, 17 strokes and the final block returned. The remaining 16 parcels go back into their original sockets. Stock ends empty, both paths are closed, and the separate eastern water and land records stay byte-identical throughout the paused exercise.

## Geometric trace

The measurement window is X [12, 56), Y [44, 64), Z [24, 48) m. The client geology supplies material runs. The [shared geometry graph](../../engine/geometry/space_graph.cpp) joins only overlapping free faces with positive area. Splitting the window at X 32 m isolates the last metre of the bore. The [reachable capacity query](../../engine/geometry/reachable.cpp) measures the part connected to the pocket below each horizontal test level. Reflecting the accepted vertical intervals gives the corresponding calculation for air above the level.

A separate six-neighbour flood over unreflected bulk material reads counts the available fraction of each metre cell. With the bore closed, the entire pocket flood reaches no edge of the window. This rules out a hidden path around the measured boundary. The open chamber continues outside the window, so connected volumes after excavation cover only the measured space.

| Prescribed level | Water opening after excavation | Air opening after excavation | Through paths |
|---|---:|---:|---|
| 53 m | 0 m² | 1 m² | Air only |
| 53.5 m | 0.5 m² | 0.5 m² | Both |
| 54 m | 1 m² | 0 m² | Water only |

Both areas are zero with even one final block in place. At 53.5 m the reachable water-side volume rises from 1,143.5 to 2,168 m³ and the air-side volume from 896.5 to 1,416 m³. A separate [aperture query](../../engine/simulation/water/space_flow.cpp) on the measured opening gives a potential 0.448933 m³/s for imposed heads of 53.5 and 52.5 m. Reversing the heads reverses the sign. This is a local aperture diagnostic. It omits friction along the bore, trapped gas pressure and actual fluid inventories. The playable cave stays dry.

## Reproduction

Build the Release `pocket_replay_tests` target with clearing enabled. CTest runs a generated wild survey. The additional paired run takes the two 29,520 B seed 3701 Vulkan captures from [Land Replay](Land_Replay.md) and drives the same Terrain API headlessly from each.

```powershell
./build-cpu/pocket_replay_tests.exe build/wq7play/Terrain/grid.srv build/wq7play/Terrain/mesh.srv
```

All three inputs matched the independent reachability and capacity checks, round-tripped their checkpoint bytes and finished with identical GEO1 records. This verifies the LAND-02 connectivity criterion within the stated support. The replay adds no game controls or coupled atmosphere and water model.
