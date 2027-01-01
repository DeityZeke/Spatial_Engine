# I3a · Wind over a gully and through a cut in its roof

29 December 2026 · [Headless test](../../tests/terrain_air.cpp) · [Survey points](../../examples/terrain_air_site.hpp) · [Engine interface](../../game/terrain/terrain_air.hpp) · [Terrain controls](../../games/clearing/README.md#terrain)

**One cubic metre changes the circulation.** On GEO1 seed 3701, the blind end of a gully lies under a thin roof. With a 4 m/s wind in +Z, removing the rock at `(-256,47,1269)` establishes a downward flow of 8.879 m³/s through that cell. Reversing the wind draws the same volume upward after settling. Returning the rock seals the opening. The probe measures a signed flux on the horizontal square with low corner `(-256,48,1269)`, positive upward. The solver receives the revised geology and the driving wind. It has no knowledge of which cells the player intends to excavate.

## What moves

The active region is the half-open box from `(-264,36,1258)` to `(-241,58,1279)` in metres, with 10,626 possible unit cells. These are GEO1 solids and voids. The dry domain excludes water, shaped surfaces, buildings and vegetation. The [response](../../game/terrain/terrain_air.cpp) reuses the [pressure projection kernel](../../engine/simulation/air/flow_projection.hpp) and the unit response approach from [ImplicitFlow](../../engine/simulation/air/implicit_flow.cpp).

* An interior face conducts only if both incident cells are open. A side or top boundary conducts only if its immediate exterior neighbour has a clear vertical ray to the sky. The lower boundary and truncated underground passages have zero normal flow. Unavailable geological support fails validation.
* Each open exterior neighbour carries a prescribed potential `−U·r`, with position relative to the centre of the patch. Unit conductance connects adjacent open cells. The solve balances signed flows at every cell. A sealed component starts at rest and has no forcing. Two solutions for unit +X and +Z winds suffice because the equations are linear. A query combines them with the current horizontal drive. Each velocity component interpolates between opposing face speeds along that axis, preserving the shared normal speed on open faces.
* The drive approaches the target exponentially with a 0.8 s time constant at 60 steps/s. The first 48 steps cover `1 − exp(−1)` of a change. Reversing from steady +Z to −Z leaves the old flow direction after 20 ticks. It changes sign after about 0.55 s. Geometry edits take effect as soon as a new projection is published.

This is a quasi-steady, constant-density potential flow approximation. It has no pressure propagation delay, turbulent wake, advection of momentum, heat or smoke, or accumulated gas inventory. Exact reversal and linear scaling are properties of these equations. The narrow vent speed depends on the pressure boundary and the absence of entrance losses. Treat its magnitude as a numerical result for this patch. The remaining air movement under the intact roof shows local motion near the gully. It does not establish net ventilation through a blind end.

## Measured responses

| Steady forcing | Roof | Exposed speed, m/s | Under roof, m/s | Vent, m³/s |
|---|---|---:|---:|---:|
| +Z 4 m/s | Intact | 4.02744 | 0.243323 | 0 |
| +Z 4 m/s | Cut | 4.0328 | 0.314419 | −8.87946 |
| −Z 4 m/s | Cut | — | — | +8.87946 |
| Calm | Cut | — | — | 0 |
| +Z 2 m/s | Cut | — | — | −4.43973 |

The two speed probes are at `(-255.5,55.5,1262.5)` and `(-255.5,43.5,1267.5)`. At +Z 2 m/s, widening the opening by one cell in +X changes the **combined** flow from −4.440 to −8.409 m³/s. The revised field agrees with a fresh construction at the interior probe. Returning both pieces restores the original interior response at equal drive.

With the roof restored, a 4 m/s +X wind crosses the gully. Each probe is 1.5 m above local GEO1 surface height.

| Probe | Position in metres | Speed, m/s |
|---|---|---:|
| Windward approach | −258.5, 50.5, 1271.5 | 3.744 |
| Near lip | −255.5, 49.5, 1271.5 | 4.423 |
| Sheltered floor | −254.5, 39.5, 1271.5 | 0.478 |
| Far lip | −248.5, 49.5, 1271.5 | 4.025 |
| Wider valley | −253.5, 39.5, 1276.5 | 1.886 |

## Accounting and independent controls

For +Z at 4 m/s the test checks every cell against independent column samples, examines every solid face for leakage, sums all external flows and measures the largest absolute cell imbalance. The volume balance error over the external boundary is under 10⁻⁸ m³/s in both cases.

| Roof | Air volume, m³ | Conducting faces | Combined solve iterations | In / out, m³/s | Worst cell imbalance, m³/s | Resident bytes |
|---|---:|---:|---:|---:|---:|---:|
| Intact | 6,026 | 18,187 | 337 | 1,039.43 / 1,039.43 | 1.95 × 10⁻¹² | 187,384 |
| Cut | 6,027 | 18,189 | 337 | 1,042.87 / 1,042.87 | 1.70 × 10⁻¹² | 187,408 |

In unobstructed space the computed velocity agrees with `(3,0,−4)` m/s within 10⁻¹⁰ m/s, including a sample immediately below the half-open edge at zero. A straight seven-cell underground duct has no through-flow when sealed or when only one end connects to an exterior shaft. Opening the second end gives the analytical 4 m³/s through every cross-section within 10⁻¹⁰ m³/s. Replacing the centre cell stops the current. After reopening it and allowing the journal entry to expire, synchronization reacquires the full response.

## Persistence and cost

One loaded response retains an index per possible cell in the bounded patch and two potentials plus an exterior-face mask per available cell. The temporary graph and iteration buffers go away after construction. Retained byte counts include objects and vector capacities once, excluding shared ownership overhead, allocator overhead, solve scratch, GEO1 and the client. The supported box has integer boundaries, up to 48 m per axis and 32,768 cells overall.

After 20 ticks of a wind reversal, the test saves the 124-byte TRA1 state. It keeps the physical tick, target, current drive, bounds, geological revision and geological checksum. Loading reconstructs the projection from matched GEO1. Stale, corrupted and mismatched records fail. A released instance retains 144 bytes, declines spatial samples and continues advancing the boundary state. After **2,100 further steps** its checkpoint matches both an observed instance queried once per tick and an unobserved instance restored from the save. Reacquisition reproduces the signed vent rate exactly. GEO1 remains available. This evidence covers a linear response with no transported inventory.

The [journal](../../engine/spatial/changes.hpp) must follow one geological history. Changes outside the site and its sky support reuse the response. A relevant edit or unavailable history rebuilds the entire patch. Signing the GEO1 checkpoint still touches every stored excavation at synchronization and save. Same-revision conflicts and stale revisions are rejected. A different history requires a matched restore.

Five process runs on Windows x64, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, C++20 `-O3 -DNDEBUG`. Median elapsed microseconds below. Run the [test executable](../../tests/terrain_air.cpp) for per-run output. One active site, same seed, location and dimensions in both worlds.

| World width | Initial solve | Distant sync | Roof cut sync | Advance per simulated second | 65,536 reads | Air save | Air restore |
|---|---:|---:|---:|---:|---:|---:|---:|
| 4 km | 10,073 | 0.8 | 10,103 | 0.230 | 2,203 | 1.4 | 10,036 |
| 64 km | 10,255 | 0.7 | 10,138 | 0.230 | 2,188 | 1.6 | 10,001 |

The advance measurement covers 36,000 ticks with wind reversed every 240 ticks, divided by 600 simulated seconds. Only the drive and clock evolve between edits. Read timings alternate the two speed probe positions. Sync timings start after excavation at `(300,0,100)` or the roof cell. Restore includes projection reconstruction. Sub-microsecond individual timings are approximate. The comparison varies logical world size at fixed activity and excludes graphics, host scheduling and disk I/O. Repeated edits, many simultaneous sites and larger active regions remain unmeasured.
