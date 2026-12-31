# WQ7 · Terrain receipts across both clients

30 December 2026 · [Integrated test](../../tests/land_replay.cpp) · [Regional water](Crown_Water.md) · [Ridge control](Ridge.md) · [Earlier regional replay](Regions_Replay.md) · [Capability register](../../docs/Capability_Inventory.md#terrain-and-geology)

The two live Terrain saves produced the same geological, ridge water and Crown water records as a separately commanded headless authority after two restarts, an obstructed build, construction with recovered stone, retirement of the edited Crown sheets and a return to both sites.

## Reproduce

Use a fresh wild survey on seed 3701 in each game. Pause with **P**, visit Crown with **0**, start the spring with **F**, then use **O B O F5**. This advances 30 seconds on the original bed, raises the saddle and advances another 30 seconds. Preserve each client file. Build `land_replay_tests` with clearing enabled and supply the Microvoxel file first.

```powershell
./build-cpu/land_replay_tests.exe build/wq7play/Terrain/grid.srv build/wq7play/Terrain/mesh.srv
```

CTest runs the generated case without file arguments. The two optional files were captured in the Vulkan clients and read by the Release CPU executable. The continuation drives the shared Terrain operations headlessly. The server role runs in the same process with independently generated providers and its own command stream. No connected network server or GPU readback is involved.

| Input | Bytes | Crown seam probes | Signed material queries | Stone placed / remaining kg | Receiver with / without dam kg |
|---|---:|---:|---:|---:|---:|
| Generated | 29,520 | 3,456 | 17,136 | 3,700 / 30,500 | 900.804 / 2,805.31 |
| Microvoxel | 29,520 | 3,456 | 17,136 | 3,700 / 30,500 | 900.804 / 2,805.31 |
| Traditional 3D | 29,520 | 3,456 | 17,136 | 3,700 / 30,500 | 900.804 / 2,805.31 |

## Acceptance scope

**LAND-01 · Shared boundaries after reload.** The authority regenerates the 4 km signed GEO1 survey and the eastern stations from the seed. It advances a joined Crown control and applies the 4 m saddle rise at the commanded time. An independent barycentric calculation tests both sides and the line of each internal sheet seam, including surface air, material immediately below it, and the published overview station. Three passes cover 1,152 probes each. Seven signed page checks cover X −892 through −877, Z 12 through 28 and Y 44 through 52, including 8 m cache boundaries. Both the client material query and resident page must match the independent GEO1 authority. This checks a particular paired catchment replay. The authority shares engine provider implementations with the client.

**LAND-03 · Construction with recovered parcels.** The ridge starts from a 19,000 kg fill. The channel tool recovers 22 intact cubes. Reconstructing the same cut one cube at a time on the independent authority checks every parcel identity, original material, stock volume, mass, thermal capacity and energy. The first restart occurs after 90 ticks with an active flight. Following a trip west and another 150 ticks, blocking the upper socket with a lantern refuses both returns. Removing the obstruction permits construction from the two original parcels at X −881, Z 21, Y 45 and 46. The bed rises to 47 m. A second restart and return check support, the remaining 20 parcels, water in all columns, flights, supply, collection and heat balance. The receiver comparison advances 303 ticks from the construction instant. This construction operation supports the recovered cubes in their original sockets. Relocation, free building and structural stability remain open.

**LAND-04 · Shoreline paging during movement.** The replay toggles section view, releases the eastern sheet cache, visits the signed ridge and the western gallery, then readmits the edited saddle. Retired reads of the saddle and displaced signed cache slots must report unknown. Published Crown levels match the joined control for every triangle. The edited pass survives both returns. Gross Crown transfer rises from 1,040.12 to 1,236.15 m³ while the observers travel. At equal physical ticks the Crown, GEO1 and ridge liquid records agree byte for byte. Gross transfer can include repeated crossings. The comparison excludes camera state and unrelated dry startup ticks.

**LAND-02 remains open.** The [dry gallery](Gallery_Air.md) and the ridge are distinct supports. This run does not open one sealed pocket and establish both liquid and gas connectivity through it across a restart.
