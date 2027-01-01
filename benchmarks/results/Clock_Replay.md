# Two weight-driven clocks

[Clock replay](../../tests/clock_replay.cpp) ran for 600 physical seconds
on the generated grid survey and both seed 3701 Terrain archives.
At the final observation the grandfather clock indicated **600 seconds**
and the tower clock indicated **598.5 seconds**. Each site produced the
same physical results and retained its original survey checkpoint.

## Escapement and controls

The [headless example](../../examples/clock_replay.hpp) uses a
[pendulum](../../engine/simulation/mechanics/pendulum.hpp) and the existing
[rotary motion integrator](../../engine/simulation/mechanics/mechanics.cpp). The pendulum starts
at rest 0.08 rad from vertical. A crossing of the centre in the required
direction withdraws the current locking pin. The opposite pin sits an
odd number of half pitches away. The next tooth accelerates through half
a pitch under the torque of a falling weight. Reflected inertia includes
the hanging mass and a solid disk.

At arrival an inelastic tangential impulse transfers energy to the
swinging crutch. A stationary lock takes the remaining wheel momentum.
The two losses are accounted separately. On every capture a geometric
check enumerates all tooth tips and requires a tip at the receiving pin.
The test also checks the first capture time against the small-amplitude
period correction plus the accelerated flight from rest.

| Property | Grandfather | Tower |
| --- | ---: | ---: |
| Case height | 2 m | 3.875 m |
| Pendulum length | 0.9934 m | 2.2349 m |
| Bob mass | 2 kg | 8 kg |
| Escape wheel teeth | 30 | 20 |
| Driving mass | 2 kg | 9 kg |
| Available fall | 1.15 m | 2.45 m |
| Fall used | 0.251327 m | 0.564073 m |
| Captures | 600 | 399 |
| Mean interval between observed captures | 1.000654 s | 1.502303 s |
| Released gravitational energy | 4.931044 J | 49.802002 J |
| Supplied to pendulum | 0.992475 J | 12.993812 J |
| Collision loss | 3.873984 J | 35.560099 J |
| Lock loss | 0.064585 J | 1.248091 J |

The test balances the descent against wheel energy, impulse work and
both losses. The pendulum independently accounts for bearing heat.
A shortened weight travel permits three captures. The hands then stop
while the pendulum loses energy. Releasing at the bottom without an
initial swing leaves the wheel locked. A tilted mounting is refused.
An oversized crutch moves too quickly for contact and the failed
capture preserves the previous physical state.

## Observation and scope

The 10× and 24× calendar profiles produced identical pendulum checkpoints
and wheel angles. A paused interval consumed no physical time. The
120 Hz and 240 Hz runs agreed on capture counts and final swing angle
within 0.000001 rad. The hands follow ideal compound reductions of
60 and 12 from the escape shaft. At the final time the test places
case panels, bob, weight, dial and hands using engine domains and the
client's grid or mesh geometry. Rays at the predicted hand positions
must hit the corresponding domains. Both sets of feet are checked
against the [surveyed floor](../../examples/survey_pad.hpp).

This is a two-pin escapement with ideal point teeth and prescribed
locking geometry. Sliding pin actuation, backlash, gear losses,
rewinding and long-run rate adjustment remain outside the experiment.
The clock placements are temporary. No client interface, render loop
or save format changed. A Windows x64 Release run took about 77 ms per
site for both scales, controls, placements and checks, excluding Terrain
restoration.

```powershell
cmake --build build-wqland --target clock_replay_tests
ctest --test-dir build-wqland -R '^clock_replay$' --output-on-failure
.\build-wqland\clock_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
