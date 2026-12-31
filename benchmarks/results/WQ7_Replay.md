# Two live sites in a saved Terrain world

WQ7 · LLVM-MinGW Release under Windows · seed 3701 · [Play guide](../../games/clearing/README.md#terrain)

The two clients wrote separate saves from real keyboard runs. The replay tests also run without arguments, using independent fresh fixtures for 3701, 7793 and 9187. Keep the water and air pairs in separate directories because F5 replaces the active slot.

## WATER-29 · Crown spill

Pause with **P**, go to **0**, start the spring with **F** and advance once with **O**. Raise the pass with **B**, advance again, then save with **F5**. Both clients produced 29,520-byte saves. Returning the fill, cutting a lower pass, advancing and recovering water changed the scene. **F9** restored the raised, wet pass. The pass is already wet at the time of this edit. In the [paired benchmark](Crown_Water.md) the three interventions instead precede the release.

The [independent replay](../../tests/crown_replay.cpp) reconstructs the commands on the joined control, including the change at tick 1,800. The joined and regional water records agree exactly at tick 3,600. Retire the landscape for 313 more steps, readmit it, remove the barrier and excavate. Both paths agree with 128 m³ of loose material after cutting. Recovery returns 2,400 m³ within 10⁻⁸ m³ and clears published water levels. The comparison isolates storage, timing and reload behaviour. Both layouts share the same transfer law.

## AIR-21 · Skylight Hall

In a fresh paused survey use **Shift+0 F B O F5**. Each client wrote 14,920 bytes. Both held 999.92 g after 30 seconds. Reopen the north entrance, reverse the wind and seal the shaft with **B T Y**. Another **O** leaves about 0.29 g. Visit the spring, turn it on, advance 30 seconds, then load the previous save. The cave, inspection light, shutter and tracer return together.

The [replay](../../tests/gallery_replay.cpp) matches the gas inventory to a fresh release. It checks the sum of tracer samples, runs a second trajectory after the reversal with only one copy feeding Crown, and requires identical gas records while water differs. The 42,400-byte joint checkpoint reloads exactly. The pulse cannot be duplicated. Smoke retained plus exported agrees within 10⁻⁷ g. The [geometric control](Gallery_Air.md) independently checks the connected component, areas and sensitivity to resolution.

## Reproduce from the build directory

```powershell
.\crown_replay_tests.exe .\water\grid.srv .\water\mesh.srv
.\gallery_replay_tests.exe .\air\grid.srv .\air\mesh.srv
```

These checks establish that the two sites can run under the same clock and survive travel. They are separated by geography and have independent physical boundaries. There is no implied water to air exchange or global catchment.
