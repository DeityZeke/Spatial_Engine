# Shelter, fuel and wall replay

31 December 2026 · [Integrated test](../../tests/workshop_replay.cpp) · [Cabin transfer](Cabin_Transfer.md) · [Board owners](../../games/clearing/workshop.cpp) · [Timber](../../games/clearing/timber.cpp) · [Wall heat](../../games/clearing/panel_heat.cpp)

**Both saved clients and the generated control agreed on rain capture, wood consumption and heat transfer.** The test restored each seed 3701 survey and sampled the ground at X −87 and −67 m, Z 640 m. These two elevations supplied the world translations for the workshop and shelter steps. The original Terrain checkpoint stayed byte-identical.

## MAT-05 · Build and recover a rain shelter

The test read the four material owners from a BAY1 workshop checkpoint. It removed their original scene entries, carried each board in turn and placed it horizontally over the outdoor bucket. The temporary roof measured 1.15625 × 0.875 m. The scene used grid boxes or mesh triangles according to the client. A ray beneath each board checked the placement after every move. A separate query against the physical obstacle index determined whether the bucket could receive rain.

| One second of prescribed rain | Bucket gain |
|---|---:|
| Four boards in the wall | 125 mL |
| Four boards over the bucket | 0 mL |
| Boards returned to the wall | 125 mL |

The four identities retained **104.3334961 kg** of oak in total. The test summed wall, hand and roof counts and checked thermal energy against the original plank dimensions, density, heat capacity and temperature. After dismantling, the workshop readmitted the moved owners with their updated placement revisions. All four returned to their original sockets.

## MAT-06 · Workshop handoff and fire

Each workshop began with 4.5 kg of timber. The first sawed a billet and split four 375 g quarters. It took quarter 2, refused a second pickup and reloaded with the same piece in hand. The trial exchanged the two complete Timber records. The second workshop put the carried piece on its bench, picked it up and loaded the hearth. This exchange preserves the uncut supply and the other quarters under their existing record. The application currently has no independent cross-workshop transfer of one quarter.

With the starter energy set to zero, the hearth burned the selected quarter. The test saved after 30 s of burning, restarted the second workshop and compared it with an uninterrupted control through exhaustion. The final cabin records matched byte for byte. A second restart after exhaustion preserved the totals.

| Account | Result |
|---|---:|
| Unburnt wood across both workshops | 8.625 kg |
| Ash | 0.00375 kg |
| Wood mass attributed to exhaust | 0.37125 kg |
| Heat supplied to stove solids | 1,999,183.017 J |
| Heat supplied to air | 4,300,816.983 J |

At restart and exhaustion the mass accounts summed to 9 kg. Heat delivered plus the loaded piece's remaining chemical energy matched 6.3 MJ within 10⁻⁵ J. The ash and exhaust fractions use the existing dry-wood accounting rule. They describe the consumed wood only.

## MAT-07 · Warm wall outdoors

At the second site a separate modular wall trial applied a prescribed 20 MJ pulse and measured one 1/60 s step per placement. The two face temperatures and panel energy survived the move to the outdoor rack. The check integrated each broad face over the thermal stencil, using the original material conductivity and half-thickness. It clipped the mounted indoor area against the floor and the boundary between air layers.

| Placement | Original inner face | Original outer face |
|---|---:|---:|
| Mounted | 464.437 W into the room | 1,709.868 W outdoors |
| Racked | 1,714.077 W outdoors | 1,709.831 W outdoors |

Room exchange fell to zero on the rack. Stored energy loss matched the combined predicted face fluxes times the step within 10⁻⁵ J. Reload preserved the outdoor pose, both calculated fluxes and the full cabin record.

## Scope and reproduction

The test adds temporary hand and canopy poses and a whole-stock handoff at the caller boundary. The roof tests direct rain interception with prescribed support. The test excludes structural stability, runoff, continuous hauling, wet fuel and heat coupling to the ground. The normal Terrain save and game controls remain unchanged.

Windows x64 Release, LLVM MinGW Clang 23.1.8. CTest ran the generated grid case in 1.40 s. The additional command used both local [Crown captures](Crown_Water.md).

```powershell
cmake --build build-wqland --target workshop_replay_tests
ctest --test-dir build-wqland -R '^workshop_replay$' --output-on-failure
.\build-wqland\workshop_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
