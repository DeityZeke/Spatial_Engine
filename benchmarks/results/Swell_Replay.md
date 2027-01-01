# Wind setup, waves and return flow in High Tarns

The [headless replay](../../tests/swell_replay.cpp) passed in Windows x64
Release for the generated wild survey (seed 3701) and the grid and mesh
archives. All three restored the same 51 m transect of the western lake.
The test chooses the longest eastward line of wet metre centres with at
least 1 m of depth. Each sample has the correct triangle owner and a
vertical ray independently checks the bed. The first centre is
(1033.5, 95.8, 1135.5) m. Depths range from 1.05 to 4.683 m. A unit-width
strip at these depths represents 176,550 kg of water. This is a separate
experiment using the saved level and bed. The Terrain checkpoint stays
byte-identical.

| Trial | Observed in all three surveys |
|---|---|
| Calm, 60 s | No surface motion or discharge |
| Four seconds of 12 m/s target wind | Downwind crest +0.235 mm, trough −0.224 mm, first sign reversal at 11.183 s |
| Same forcing with opposite sign | Elevation and flux reversed on the same uneven bed to within 10⁻¹⁴ |
| Gust energy after 60 s | 0.063006 J wind work, 0.058917 J interlayer loss, 0.000560 J bed loss, 0.003529 J retained |
| Steady wind, higher bed resistance, 900 s | 0.770 mm end-to-end rise, centre surface +18.819 mm/s, deep −1.061 mm/s |
| Vertical transport in steady wind | 2.339 mm/s upward in the west end cell, 2.357 mm/s downward at the east end |

The [prototype](../../examples/swell.hpp) uses linear long waves, reflecting
ends and distinct horizontal velocities in the top 25 cm and the deeper
water. Pressure gradients act on both. Vertical exchange follows from
continuity in the deep layer. The gust uses the 60 Hz boundary relaxation
of [TerrainAir](../../game/terrain/terrain_air.hpp) with a prescribed initially calm
drive. Only the drive is shared. Wind exposure across the lake is uniform
and air receives no feedback. Surface stress in Pa is 1.2 × 0.0015 ×
wind × |wind|. Interlayer and bed shear equal density times a coefficient
times relative velocity. Coefficients are 0.012 and 0.006 m/s respectively,
with 0.12 m/s bed resistance for the separate steady test.

## Independent checks

- On a 48 m flat strip of depth 2 m, sinusoidal stress excites one
  standing mode with angular frequency π√(gH)/L. The forcing stops after
  half a period. Over one period, maximum dimensionless surface and flux
  error falls from 0.006942 to 0.001735 to 0.000434 at 24, 48 and 96 cells
  with timestep halved each time.
- At steady state, zero net transport and the two static stress balances
  predict a separate pair of velocities at every measured depth. The
  maximum discrepancy was 1.55 × 10⁻¹⁰ m/s. The test also sums the
  predicted pressure gradient and compares the observed rise.
- Implicit midpoint integrates both layers and surface together. Independent
  sums check volume change below 10⁻¹¹ m³, impulse error below 2 × 10⁻⁷ N s
  and work error below 10⁻⁷ J. A six-second restart reproduces uninterrupted
  checkpoints. A changed bed fails restoration and an out-of-bounds wind
  sample leaves the last step intact.

This trial covers small-amplitude, long waves and circulation in two
depth bands. It excludes moving shorelines, breaking, short wind chop,
water-temperature stratification, calibrated turbulence and client display.

```powershell
ctest --test-dir build-wqwater -R '^swell_replay$' --output-on-failure
.\build-wqwater\swell_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
