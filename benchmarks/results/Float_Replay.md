# Free pitch and two-way displacement at Dry Fork

The [headless replay](../../tests/float_replay.cpp) passed in Windows x64
Release on the generated wild survey (seed 3701) and both saved Terrain
clients. The grid and mesh material assemblies gave the same reported
values. **A level floating timber with zero initial spin pitched by
0.09367 rad in the first five seconds of a surge.** A separate tilted
release changed the surface at a downstream gauge by up to 6.403 mm
relative to an empty channel carrying the same liquid.

## Scope and setup

As in [Reach Replay](Reach_Replay.md), nine saved row minima define a
straightened 36 m profile starting at (862, 97.75, 928) m. It falls
0.875 m along local +X, aligned with survey +Z. The engine samples the
slabs in this frame at 0.5 m pitch. The trial adds parallel walls 2 m
apart and reflecting ends. Its inventories are separate from the live
river. Both archives and the generated Terrain checkpoint remain unchanged.

The [prototype](../../examples/river_beam.hpp) takes a single rectangular
material support, 1.5 × 0.375 × 0.375 m at 600 kg/m³, weighing 126.5625 kg.
Translation along the reach, heave and pitch evolve freely at 60 Hz.
The trial places the material at the resulting world pose every second.
The pose and dynamics live in the headless experiment.

The [engine convex clipper](../../engine/geometry/space_poly.cpp) intersects the
rotated prism with each occupied section and its water plane. The
surface rises until gross capacity minus submerged volume equals the
actual liquid volume. Buoyancy, slope force and drag act at the submerged
centroid of each slice. Drag coefficients are 3 s⁻¹ along the stream and
4 s⁻¹ vertically. Water receives the opposite horizontal impulse.
The [channel face law](../../engine/simulation/water/channel_flux.hpp) uses the displaced
surface for pressure. Mean free cross-section fraction scales transport
and advected momentum. No water is created by changing the pose.

## Tilted release

The initial surface before insertion is 0.75 m above the first bed,
plus a 0.65 m pulse over the first 6 m. The pulse sections start at
24 °C and the rest at 12 °C. Water totals 93,300 kg. The beam starts
13 m downstream at +0.10 rad from horizontal, initially motionless.

| Measurement over 14 s | All three runs |
|---|---:|
| Initial rise at 12.75 m from insertion | 58.506 mm |
| Submerged volume | 0.114027 to 0.151309 m³ |
| Lowest pitch | −0.092904 rad |
| Highest pitch after 1.5 s | +0.042326 rad |
| Maximum downstream travel | 4.000 m |
| Highest rise of the centre | 0.288 m |
| Return speed toward the inlet | 0.701 m/s |
| Final position along the reach | 15.534 m |
| Largest surface difference at 20.25 m versus the empty control | 6.403 mm |

## Controls and bounds

- Before immersion, 24 free-fall ticks reproduce every level and current
  in [OpenChannel](../../engine/simulation/water/channel.cpp). At rest a 225 mm draft balances
  the full weight. Opposite initial inclinations give opposite restoring
  torques. Starting level under a pulse isolates rotation induced by flow.
- Independent strip integration splits the rectangle at corners and water
  crossings. Two-point Gaussian quadrature measures volume and first
  moments. The replay checks each section's volume within 10⁻¹¹ m³, then
  checks lift, torque, centre acceleration and angular acceleration.
- Water mass and sensible heat stay within 10⁻⁶ kg and 0.001 J of their
  initial values. Each tick, independently integrated pressure on bed
  steps and end reactions account for combined axial momentum change
  within 10⁻⁷ N s. The model has no vertical fluid momentum or full
  mechanical energy guarantee.
- A three-second restart matches later checkpoints byte for byte. Invalid
  records, wrong water inventories and inadmissible placements fail.
  A step leaving the reach fails before publishing any transfer or motion.

The fixed section model omits yaw, roll, lateral drift, grounding,
added mass, breaking wakes and natural bank geometry. It approximates
resistance and immersed blockage. The numerical surge and gauge response
have no field calibration. No client interaction or automatic exchange
with the live river is installed.

```powershell
ctest --test-dir build-wqwater -R '^float_replay$' --output-on-failure
.\build-wqwater\float_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
