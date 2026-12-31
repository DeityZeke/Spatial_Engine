# Rain, dry-out and collection at the gully

[water_replay.cpp](../../tests/water_replay.cpp) ran with the two paused survey archives in Windows Release using LLVM MinGW. The generated CTest also passed in 4.10 s for both styles.

```powershell
ctest --test-dir build-wqwater -R '^water_replay$' --output-on-failure
./build-wqwater/water_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The rain test cuts and returns an actual GEO1 roof on a separate restore for each observer. The other trials place a Range cabin with the village layout on a temporary level lot at (-246, 49, 1267) m. The highest ground under the lot sets the elevation. The host checks the listener, stove and tap against survey air and passes this translation to the shelter solver and cabin save and load. The cabin and movable collection footprint belong to this headless trial. They do not persist in the survey file.

## WATER-01

The trial host changes the location of the existing 0.125 m² bucket collection area. It uses a vertical obstacle query against geological fragments and independently checks four footprint corners against the terrain owner. Its rim sits at 39.68 m under the gully roof at (-256, 47, 1269). The camera samples air from either the yard or the cabin throughout a four-second history.

| One-second stage at 1 mm/s | Added water |
|---|---:|
| Exposed ground | 125 mL |
| Bucket moved below intact roof | 0 |
| Roof excavated, survey saved and restored | 125 mL |
| Roof stock returned | 0 |

The indoor and outdoor histories produced byte-identical cabin records in each client. The rendered bucket stays at its ordinary location. The tested positions have complete cover or complete exposure within a single metre column. Fractional interception, moving geometry and windblown rain remain untested.

## WATER-02 and WATER-03

The pan starts with 250 g at 20 °C. Each boiling step must export the measured evaporated mass times 2,257,000 J/kg latent heat plus 418,000 J/kg sensible heat. The whole-history export also includes sub-boiling evaporation. Ten seconds after dry-out, the same wet cabin branches into a cold refill, a window experiment and a runoff experiment.

| Measurement | Grid | Mesh |
|---|---:|---:|
| First boiling (s) | 172.767 | 172.750 |
| Dry pan (s) | 317.350 | 317.350 |
| Pan export at dry-out (J) | 667,488 | 667,489 |
| Return to boiling after a second cold dose (s) | 8.867 | 8.867 |
| Remaining second dose (g) | 248.593 | 248.593 |
| Film before opening (g) | 0.89961 | 0.89961 |
| Film after 50 s, closed / open (g) | 0.86809 / 0 | 0.86810 / 0 |
| Room vapour, closed / open (g) | 896.68 / 824.31 | 896.68 / 824.44 |
| Cumulative net outward water, closed / open (g) | 13.99 / 88.42 | 13.99 / 88.30 |
| Mean air, closed / open (°C) | 48.95 / 39.31 | 48.95 / 39.32 |
| Relative humidity, closed / open (%) | 15.10 / 22.24 | 15.10 / 22.23 |

The door stays shut. The window opens fully before saving. The first resumed step checks net advective exchange plus exterior film drying. The cabin bytes match uninterrupted execution after one step and after 50 s. Opening the window removed vapour and cooled the air enough to raise relative humidity. The test reconstructs relative humidity from the two layer temperatures, vapour mass and saturation pressure.

## WATER-04

Roughly 48.81 mg was travelling at the start. An occupied placement refused the move unchanged. Shifting one collector to the middle shelf left its neighbour under the second sill outlet. The test loads the shifted state before advancing and again halfway through one second of falling drops. Every step checks that half the detached batch missed and carried the expected energy, the other half reached the fixed cup, and new film drainage entered transit. Cup receipts include subsequent evaporation. Misses totalled 12.32 mg on grid and 12.32 mg on mesh. The unshifted control had no misses.

Moving the cup outdoors under a canopy admitted zero rain. With the canopy removed, 50 s admitted 976.56 g and overflowed 61.13 g. The controlled pour transferred all 915.53 g of retained liquid and its sensible energy to the dry pan. The resulting cabin survived reload.

## WATER-05

The open and board-blocked tap runs start with identical 4 kg tanks. The test derives the initial head from tank cross-section and outlet elevation. The square root of head falls linearly at the discharge coefficient times aperture area times √(2g), divided by twice the tank area. It checks the predicted remaining mass and identical discharge histories every tick. An invalid negative aperture failed without changing the cabin archive.

Both jets gave their first zero-flow sample at 68.667 s with 610.352 g below the outlet. The unobstructed cup received 915.53 g including evaporative losses and overflowed 2,474.12 g. The blocked jet missed all 3,389.65 g. The board obstructed the falling water downstream of the measured aperture.

Across the thermal and vessel trials, the test independently sums the remaining doses, pan, cups, tank, glass film, travelling batches, overflow, misses, room vapour and exterior transfers. Energy also includes the stove solids, fuel, room, wall, glass and losses. Errors must stay within 1e-9 kg and 1e-4 J. The separate bucket tracks volume and spills only. The original well-mixed water, single pane, two prepared sill outlets and upright receiver assumptions remain in force.
