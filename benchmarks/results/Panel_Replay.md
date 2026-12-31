# Removable timber and opposing airflow

[panel_replay.cpp](../../tests/panel_replay.cpp) ran against both paused survey archives and a fresh 3701 survey in Windows Release with LLVM MinGW. CTest took 1.67 s. The figures below matched in grid and mesh runs to the displayed precision.

```powershell
ctest --test-dir build-wqwater -R '^panel_replay$' --output-on-failure
./build-wqwater/panel_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The test places a 6 m AirLab cube above the gully at (-259, 49, 1266) m. It measures the highest ground in the footprint, requires support beneath and checks all 216 metre cells for air. A local TerrainAir projection over restored GEO1 supplies horizontal inflow. After 25 s of adjustment in each direction, the prescribed ±0.5 m/s gave +0.494756 and -0.402738 m/s at the respective upwind probes. Both values survived a projection checkpoint and rebuild.

This coupling goes one way. The level deck is temporary. The experiment holds the measured component at a boundary and later switches it or sets it to calm. The local gas, burner and material owners run at 20 Hz. They preserve the original terrain bytes. AirLab geometry does not alter the geological projection or persist inside the survey archive.

## AIR-09

The mixed timber and copper hut first burned with its shutter fully open for 1.8 s and closed for 7 s. Its timber shutter retained the three separate layer temperatures exactly through removal, lab reload, 12 parked ticks, wind reversal and placement one metre farther west. The test checks the control, series and experimental owners separately. The experimental panel resumed heat exchange, going from 2.00582 to 2.00829 J.

A branch adds a 2 × 0.25 × 0.0625 m timber beam to that live experimental gas and stock with the burner off. Both clients compile the member with their geometry provider. A prescribed 150 kJ warms one skin. After 0.5 s installed the skin was 39.9677 K above ambient. Removing the beam and presenting its stale geometry to the solver failed with unchanged gas checkpoint and owner. The insulated beam retained its gradient over one second parked and a material save, reload and 4 m shift. Local horizontal flux changed from +0.13691 to -0.10431 m³/s. The beam released another 66.05 J over the next half-second. Air, material and exports closed within 1e-5 J throughout. The extra beam uses an independent material record outside the fixed 36-slot lab format.

## AIR-16

The mixed hut stayed closed for another 0.9 s. The test extinguished the dry charge by command, waited 0.4 s, opened the shutter and chimney cap and flushed for 4 s with reversed wind. Oxygen deficit declined from 15.0835 to 15.0598 g. Fuel stayed unchanged while off. A checkpoint before relighting produced byte-identical state to uninterrupted execution after 1.2 s burning again.

Total dry fuel used was 13.625 g. Of the 137,340 J assigned to gas, the final gas held 123,191 J, panels held 13,307.8 J and 841.4 J left the domain. Oxygen deficit reached 16.8354 g with 0.11415 g exported. Soot exports reached 0.000193 g. The test independently sums region energies and uses dry fuel constants to check air heat within 1e-4 J, oxygen within 1e-9 kg and soot within 1e-9 g. The other 40% of nominal fuel energy belongs to prescribed non-air shares. Automatic starvation and charge exhaustion remain outside this short run.

## AIR-17

With the burner and imposed wind off, the test reads all four pressure faces at one shutter before cancellation, checks them against the displayed aperture totals and requires simultaneous opposing signs for 20 steps. After one second a low 1/64 m slit passed 0.03023 L/s each way. The upper slit passed 0.05593 L/s each way. This is a lateral split between adjacent half-metre tiles. A 40/64 m opening also resolved separate lower inflow and upper outflow of 3.308 L/s. A cold control gave zero. Invalid 65/64 travel left the archive unchanged.

| Matched 28-sheet layout | Installed capacity (J/K) | Stored after burn (J) | Low slit each way after 1 s (L/s) | Heat in fresh ambient gas after 2 s (J) |
|---|---:|---:|---:|---:|
| Copper | 6,036,800 | 4,380.36 | 0.03041 | 1.010 |
| Insulation | 122,500 | 2,473.46 | 0.02995 | 39.402 |

Both builds used equal fuel and matching projected geometry. Conductivity also differs. The last column isolates residual panel heat in a fresh chamber without a burner, prior movement or forced wind. The resulting slit flows were tiny, 3.7e-10 and 1.87e-8 m³/s respectively. These are numerical responses of a partial-area model with broad-face films. No velocity profile inside a 15.625 mm gap or physical calibration is established.
