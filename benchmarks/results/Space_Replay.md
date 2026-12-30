# GEO2k · Persistent chamber replay

29 December 2026 · Base revision `4047a90` plus GEO2k · [Integrated test](../../tests/chamber_replay.cpp) · [Recorded rows](space/replay.csv) · [Client inspection](Space.md) · [Headless controls](Space_CPU.md)

**LAND-16 passed within the three measured supports.** In a fresh survey each client saved the enlarged opening. Both 880-byte files were byte-identical. The test restored each file and required the district bytes to match a fresh uninterrupted run before undoing either cut. The client rows in the trace import the actual file at phase 2. Phases 0 and 1 build the comparison history. Phases 3 and 4 exercise undo from the imported state.

| Phase | Shaft path | Area (m²) | Wall void (L) | Additional sand in stock (kg) | Survey bytes |
|---|---|---:|---:|---:|---:|
| Initial chamber | Closed | 0 | 0 | 0 | 864 |
| Wedge | Open | 0.125 | 62.5 | 103.125 | 872 |
| Box | Open | 0.25 | 125 | 206.25 | 880 |
| Undo enlargement | Open | 0.125 | 62.5 | 103.125 | 872 |
| Undo wedge | Closed | 0 | 0 | 0 | 864 |

![The wedge after undoing the saved box in Traditional 3D](space/mesh-laststep.jpg)

## Independent checks

- Keep a headless owner resident. For the interrupted run, publish the district packet, travel to the vista, retire the district and demand unknown material inside the former room. Require unchanged remote checkpoint bytes. Restore, revisit, compare the entire recentered checkpoint with its pre-travel value and repeat the measurements. Apply the same interruptions to both client-file runs.
- At each reading sample 1,536 points independently via world material queries across three planes through the wall. The triangle admits exactly half the paired samples. The set avoids the diagonal. Check all 33 depths from 0 to 2 m in 62.5 mm steps. For depth D the room holds 4D m³. With h = clamp(D − 1, 0, 0.5), expected areas are 0, h²/2 and h/2 m². Check these binary quantities exactly. Require recovered mass within 1e−8 kg of the analytical value at 1,650 kg/m³.
- Require measurement and retirement to leave authoritative bytes unchanged. A new read cannot infer empty space from a retired district. The separate [interaction checks](../../tests/chisel.cpp) cover undo blocked by the return camera, an occupied setup site and protecting the preparation strokes in chamber mode.

The route covers only the room, wall and shaft. The [fixture checks](../../tests/space_read.cpp) independently test burial on the other five faces. No claim is made about arbitrary worlds, fluids, dynamic obstruction or finite-body clearance.

## Reproduction

Run the ordinary paths without a renderer using the clearing build.

```powershell
cmake --build build-cpu --target chamber_replay_tests
ctest --test-dir build-cpu -R '^chamber_replay$' --output-on-failure
```

For the client-file comparison set `SPATIAL_SAVE_DIR` to a separate directory such as `$PWD\build\spaceReview` in the launch environment. Run each fresh client with `--terrain`. Press **Page Down**, **X**, **T**, **Y**, **X**, **F5**. The test accepts the two saved files as read-only inputs.

```powershell
cmake --build build --target chamber_replay_tests
.\build\chamber_replay_tests.exe build/spaceReview/Terrain/grid.srv build/spaceReview/Terrain/mesh.srv
```
