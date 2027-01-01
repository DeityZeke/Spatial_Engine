# Tie failure, tipping and spinning contact

[Frame replay](../../tests/frame_replay.cpp) passed on Windows x64 Release for
the fresh seed 3701 grid and the two archived surveys. The shared
[site fixture](../../examples/survey_pad.hpp) checked 12 occupied metres
cubed beneath a 4 × 3 m slab at (−310, 68, 1230) m. It checked clearance,
client picking and the grid or mesh surface above each column. Each
contact point was checked against the actual surveyed floor fragments.
All three input checkpoints remained byte-identical.

## Failure of a suspended deck

The [example](../../examples/frame_replay.hpp) holds a horizontal
62.5 kg deck on a pin and a vertical tie 1.875 m from the pin.
Gravity and 180 N at the free end require 519 N of tie tension by
moment balance. A nominal 25 × 5 mm section at an illustrative 5 MPa
holds 625 N. A 3 mm remnant holds the deck alone but breaks under the
added load. Removing load leaves that tie broken. An invalid floor
position leaves the previous support state intact.

The failed span swings on its surviving hinge. The existing pendulum
integrator uses equivalent inertia and gravitational moment, including
the sustained end force. Root finding on the rotating corners locates
the first floor contact. Corner geometry and independent quadrature
of the energy equation predict the 0.334477 s descent within 0.0000001 s.
The perfectly inelastic stop dissipates 583.875 J. Checks balance the
normal impulse about the pin and compare the loss with gravity and
applied work. The pin is fixed, the tie is massless and brittle, and
the end force represents a prescribed external load. This covers one
load path through first impact. It excludes debris and progressive
failure of a connected building.

## Rotating contacts

* A 0.375 × 1.25 m post tips about a fixed lower edge. At 0.05 rad
  below the angle that places its centre over the pivot it returns
  upright. At 0.05 rad above that angle it lands on its side. The
  measured impulses were 81.807 and 102.324 N·s. The independent
  check uses the potential drop to the appropriate resting face.
* A second cuboid tumbles freely with angular momentum on three axes.
  [Body3](../../engine/simulation/motion/rigid_body.hpp) advances the flight. A bound on total
  angular speed requires every vertex to descend, and a tied support
  vertex is rejected. Bisection followed by a frictionless impulse
  at one corner yields contact at 0.334955 s, impulse 165.624 N·s and
  loss 284.986 J with restitution 0.4. The test checks linear and angular
  momentum, restitution and energy. At 240 and 960 Hz the contact time
  and position agreed within 0.00001 s and 0.00001 m respectively.
  An uncertified slow descent failed without publishing a partial step.

The pin controls do not predict slip or lift-off. Free flight stops at
a single box-plane strike. Multiple simultaneous contacts, moving pairs
and arbitrary solid shapes remain open. Timings including pad queries
and verification were about 0.4–0.6 ms per site in one local run,
excluding survey restoration. No playable controls changed.

```powershell
cmake --build build-wqland --target frame_replay_tests
ctest --test-dir build-wqland -R '^frame_replay$' --output-on-failure
.\build-wqland\frame_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
