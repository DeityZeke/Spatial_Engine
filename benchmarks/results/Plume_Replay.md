# Outdoor smoke, room circuits and settlement attribution

31 December 2026 · FIRE-06 through FIRE-08 · [Replay](../../tests/plume_replay.cpp) · [WQ7 captures](Crown_Water.md)

**Moving the screen across the intake reduced porch collection by 65% on grid and 60% on mesh. All three settlement searches agreed on every source and destination.** Both captured surveys and a fresh seed 3701 passed. Smoke quantities below use the solver's tracer units.

Each captured survey survived an exact load and checkpoint comparison. The test sampled solid ground at Ice Gate and Great Bend, then placed each fixture 0.25 m above the highest local sampled surface. The two stations are over a kilometre apart. The terrain supplied positions and the distant viewpoint. Weather, building geometry and air paths came from the fixtures. The trials omit terrain occlusion and the renderer.

## FIRE-06 · Moving a screen across the plume

The [ridge](../../game/terrain/ridge.cpp) fire warmed up sealed for 30 s at Ice Gate. After 7 s with open vents and the screen parked, the replay copied the entire state. One copy kept the panel parked. In another it slid 6 m sideways across the plume, outside the porch sampling plane. The measured apertures stayed fixed and the initial pressure-driven link rates matched exactly.

| Tracer received | Grid | Mesh |
|---|---:|---:|
| Porch before move, 7 s | 0.0174881 | 0.0190486 |
| Porch with panel parked, next 4 s | 0.0229368 | 0.0236648 |
| Porch with panel across plume, same 4 s | 0.0080036 | 0.0094180 |
| Uphill cabin with panel parked, same 4 s | 0.0236517 | 0.0243873 |
| Uphill cabin with panel across plume, same 4 s | 0.0115918 | 0.0133405 |
| Porch after returning panel to parking position, later 4 s | 0.0199584 | 0.0206187 |

A third copy sampled outdoor density at the Great Bend camera position every covered tick. Density there stayed zero. The near-site receipts and uphill smoke agreed exactly with the unobserved copy every tick. Final plume records and smoke counters matched byte for byte. At each step the sum of room smoke, retained outdoor tracer and dispersed tracer agreed with total emissions within 10⁻⁹.

## FIRE-07 · Series, closed loop and dead end

At Great Bend, prescribed 75 m³ chambers had 60 m³ lower layers, 15 m³ upper layers and equal 0.5 m² openings in the lower layers. Two chambers in series faced a 2 m/s wind. The pressure head divided equally over three openings. Both clients matched the predicted internal pressures divided by density of +2/3 and −2/3 m²/s². Flow was 0.506228 m³/s. The second room held 0.000421619 tracer after five 1/60 s steps from an initial 0.6 in the first room.

In a separate closed triangle the first lower layer began at 32 °C and the rest at 12 °C. The links ran at heights 1.5, 1 and 0.5 m, with a fourth room on a dead-end branch. For each step the independent control computed buoyant lift as `b(T) = 9.81 (T − 12) / (273.15 + T)` and circuit head as `H = b(A) − (b(B) + b(C))/2`. Equal openings give `Q = 0.62 A_open sqrt(2 H / 3)`. Initial flow was 0.202959 m³/s. After 120 steps rooms B and C held 0.00402219 and 0.0000134599 tracer. The branch carried zero flow and its room stayed clear.

Both circuits checked the [network solver](../../engine/simulation/heat/environment.cpp) against equal incoming and outgoing rates and a simultaneous update from the previous step's concentrations and temperatures. Absolute tolerance was 10⁻⁹. These are fixed-volume, lower-layer controls with a specified graph.

## FIRE-08 · Four fires among 20 buildings

The [village](../../game/gameplay/village.cpp) ran for 180 ticks at Great Bend under exhaustive search, filtered search and a [shared inlet index](../../engine/simulation/air/inlets.hpp). At 2 s the test moved two existing exhaust parcels from lots 7 and 17 to the same inlet of lot 2. This prescribed displacement exercised competing sources without changing the tracer amounts or their owners. It provides no evidence for a naturally occurring gust.

| Client | Lot 7 to 2 | Lot 17 to 2 | Exhaustive candidates | Filtered candidates | Shared candidates |
|---|---:|---:|---:|---:|---:|
| Grid | 0.000089846 | 0.000220025 | 1,542,624 | 600 | 600 |
| Mesh | 0.000089894 | 0.000220189 | 1,542,624 | 600 | 600 |

Before each tick the test replayed each collector on copies of individual outdoor pools. All 400 source-to-destination entries matched exactly every tick. Row and column sums reconciled with each building's exhaust, retained and dispersed parcels and intake. Room balances and global tracer conservation held within 10⁻⁹. All 20 cabin saves matched byte for byte every 30 ticks. Attribution tracks the latest outdoor emitter and does not trace material through re-emission. The counts measure candidate pairs only. The replay checked individual cabin records and did not persist the translated village.

## Reproduction

Windows x64 Release, Clang 23.1.8. The CTest case uses a fresh grid survey. The last command reads the two archived client files.

```powershell
cmake --build build-sp-replay --target plume_replay_tests
ctest --test-dir build-sp-replay -R '^plume_replay$' --output-on-failure
.\build-sp-replay\plume_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
