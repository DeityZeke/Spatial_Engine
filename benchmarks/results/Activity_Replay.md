# Activation, terrain edits and observer replay

[activity_replay.cpp](../../tests/activity_replay.cpp) passed on generated wild survey 3701 and both paused client archives. Windows Release, LLVM MinGW. Generated CTest took 2.81 s. All timing tables use one archive run with grid / mesh values. They are local observations on a shared machine, with no performance threshold.

```powershell
ctest --test-dir build-wqwater -R '^activity_replay$' --output-on-failure
./build-wqwater/activity_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

## RUN-08 and RUN-09 · A working dependency

Each history restores the survey, places five 18.75 kg upright platforms on exact GEO1 supports, fills the ridge pool with 19,000 kg and opens the channel. The host advances the material calendar and survey for four physical seconds. The water keeps its 60 Hz step. Subscribers can retain previous material placements and check their immutability. They have no subscription to the current.

* On tick 18 a falling sphere contacted a sleeping platform over a kilometre from the channel. Its swept box supplied discovery evidence. The measured support impulse from LocalSupport supplied the opposing load on the platform. The check includes that impulse in the total bed reaction.
* On tick 31 the host advances 317 of the 1,000 time units, excavates one generated metre under the neighbouring platform at (-310, 68, 1230), then advances 683 units. An attempt with the stale terrain journal fails without changing the packet. Only the affected owner needs a solve. Initial fall speed agrees with gravity over those 683 units. The platform lands one metre lower.
* Water arriving at (-881, 18) supplies a vertical load from the previous accepted level, clipped to the height of the 0.5 × 0.5 × 0.125 m platform. It first rises on tick 63. Rising 250 mm triggers the actual return of the two original dam parcels on tick 82. With the linkage enabled, the receiver held 0.00005694 kg at four seconds. Leaving the channel open gave 548.064 kg. The rise and dam times are measured consequences.

| Mechanical policy | Additional snapshot readers | Restarts | Owner evaluations | Mechanical solves |
|---|---:|---:|---:|---:|
| Poll every owner | 0 | 0 | 1,205 | 220 |
| Selective | 0 | 0 | 227 | 220 |
| Selective | 64 | 0 | 227 | 220 |
| Selective | 64 | 2 | 236 | 220 |

Both the sleeping restart before tick 3 and the airborne restart before tick 38 reload terrain and material records and rebuild support evidence. The test compares all five centres, velocities and revisions, physical clock, impacts, loss, normal impulse, reach water and downstream receiver every tick. The final terrain archives match exactly. Qualification timestamps and diagnostic counters can differ. The trace also checks zero yaw and balanced material heat.

These are test-host dependencies. The level sensor uses prescribed hydrostatic forcing without subtracting displacement or returning momentum to the water. The physical consequence passed back to the reach is a discrete dam command. The arriving sphere is solved against a stationary target through its first strike only. Future commands and the linkage remain with the caller. The trial does not establish arbitrary coupled restart points.

## RUN-06 · Independent changes in represented and active work

Each patch begins at (-310, 1230) and represents the top two metres per column. Thirty-two upright material owners share the terrain view. Either one or eight spin about Y while fully supported. Each receives its starting yaw impulse during cold setup. The editing cases alternate removal and replacement of one metre every 16 steps, away from the rotors. This simple baseline rebuilds the complete support view on each edit. Active solve counts and the total supported weight are checked every step.

Times are µs over 128 measured steps. P99 is the 127th ordered sample. Cold includes support extraction, construction and first qualification. The timed total includes edits, rebuilding, mechanical advancement and replacing retained references. Publication is the mean internal MaterialActivity publication stage alone.

| Columns | Active | Edits | Cold | Mean | P99 | Publication | Allocations |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 64 | 1 | 0 | 247 / 181 | 4.9 / 4.8 | 5.8 / 5.9 | 0.48 / 0.46 | 10,047 |
| 64 | 1 | 8 | 134 / 171 | 8.4 / 8.2 | 64 / 63 | 0.47 / 0.44 | 11,403 |
| 64 | 8 | 0 | 164 / 170 | 37.2 / 36.1 | 47 / 44 | 3.93 / 3.58 | 76,792 |
| 64 | 8 | 8 | 160 / 175 | 39.9 / 39.8 | 100 / 92 | 3.66 / 3.62 | 78,148 |
| 1,024 | 1 | 0 | 1,337 / 1,170 | 4.8 / 4.8 | 5.3 / 5.3 | 0.44 / 0.45 | 10,047 |
| 1,024 | 1 | 8 | 1,336 / 1,210 | 80.8 / 69.2 | 1,235 / 1,050 | 0.45 / 0.44 | 30,203 |
| 1,024 | 8 | 0 | 1,346 / 1,170 | 36.1 / 36.3 | 45 / 43 | 3.64 / 3.58 | 76,792 |
| 1,024 | 8 | 8 | 1,365 / 1,233 | 115.6 / 100.3 | 1,330 / 1,075 | 3.98 / 3.64 | 96,948 |

The last row retained eight terrain and eight material references. Releasing them freed 1,251,760 bytes. Peak ordinary C++ allocation above the post-setup baseline was 1,518,016 bytes. Repeating without pins gave 446,224 bytes peak, no retained bytes and means of 115.6 / 98.7 µs. The smaller edited patch retained 78,448 bytes. The meter counts requested ordinary C++ allocations in this single-threaded executable. Allocator overhead, aligned allocations, GPU state, whole-world loading and other processes are excluded. The expensive edit tail includes rebuilding terrain representations and does not isolate the wake lookup.

## RUN-07 · Equal fire histories

The restored survey supplies an 8 × 8 m level footprint beginning at (-364, 54, 1358). Every column and source position is checked. The same 8 × 6 × 8 m air domain runs bare and with two open-door AirLab huts compiled by the client geometry provider. One source, a pair separated by 0.5 m and a pair separated by 4.24 m exercise three layouts. The last separation is local to this plateau.

Each dry source holds 50 g at 16.8 MJ/kg, feeds at 1.25 g/s and assigns 60% of released heat to air. Wind is 0.35 m/s. Both histories run 128 steps at 20 Hz, with 40 steps on, 24 off, 40 on and 24 off. Each source consumes 5 g. Gas plus exterior exports balance against fuel for air energy, oxygen deficit and soot. The upper-face source request at x = 8 m is rejected without adding a burner. No in-domain layout failed.

| Sources | Setting | Mean µs | P99 µs | Last 24 mean µs | Exported J |
|---|---|---:|---:|---:|---:|
| One | Bare | 114 / 113 | 477 / 430 | 159 / 164 | 103.28 |
| One | Huts | 352 / 343 | 1,408 / 1,388 | 379 / 367 | <0.001 |
| Clustered | Bare | 184 / 177 | 731 / 727 | 242 / 232 | 124.48 |
| Clustered | Huts | 353 / 346 | 1,453 / 1,396 | 330 / 318 | <0.001 |
| Separated | Bare | 194 / 187 | 662 / 597 | 242 / 229 | 13,877.1 |
| Separated | Huts | 343 / 336 | 1,348 / 1,356 | 362 / 357 | 0.00146 |

The timed steps include source switching and gas advancement. The hut runs additionally took 613–707 µs for cold construction. Distance to the exterior also changes with placement. No independent effect of separation is inferred. The huts obstruct flow with insulated sheets. Wall-film heat, residents, rendering, atmospheric feedback to terrain and long-duration regional scaling are excluded.
