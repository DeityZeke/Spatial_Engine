# Weighing a granular load and testing a suspended cloth

[Fabric replay](../../tests/fabric_replay.cpp) passed in Windows x64
Release on the generated seed 3701 site and both archived clients.
The [survey adapter](../../examples/survey_pad.hpp) verifies the
4 × 3 m ground at (−310, 68, 1230) m and the cloth anchor footprints.
All three gave the same physical results and unchanged Terrain snapshots.

## Cord and cloth

The [prototype](../../examples/fabric_replay.hpp) connects point
masses with tension-only elastic links. Its midpoint step uses a
secant of the stored energy across the two lengths, including changes
between slack and stretched states. Viscous drag transfers work to a
separate heat total. Failure to converge with a very stiff link leaves
the accepted node states unchanged.

A stretched 0.5 m cord with a 0.25 kg end mass and 25 N/m stiffness
contracts to 0.554031 m after 0.1 s without gravity or damping. The test
compares displacement and velocity with the analytical oscillator
while the cord stays taut. A slack control under gravity falls freely
to a length of 0.42405 m.

The horizontal 1.2 × 0.8 m panel has 35 masses, four pinned corners,
58 edge links at 350 N/m and 48 diagonal links at 180 N/m. Each node
weighs 0.04 kg. The three 3 s phases ran at 360 Hz with drag of
0.95 N·s/m per moving node.

| Centre load | Centre sag | Combined vertical support |
| --- | ---: | ---: |
| Empty | 0.189061 m | 13.734 N |
| Measured sample weight | 0.338774 m | 23.544 N |
| Unloaded | 0.189061 m | 13.734 N |

At each equilibrium the test reconstructs elastic forces from positions
and checks each free node within 0.00001 N. All steps balance kinetic,
gravitational and elastic energy against applied work and drag within
0.000001 J. Drag dissipated 2.598402 J. The model omits bending stiffness,
self-contact and fabric tearing.

## Granular control

Eight spherical grains, each 125 g with a 62.5 mm radius, start as a
3 × 2 bed with two grains in square pockets above. The rigid support
service uses the verified ground union and four walls in a spatial
snapshot. Its geometry adapter takes aligned grid boxes or analytical
boxes for the mesh client. The original grid or triangle surfaces
remain available for survey ray checks.

The supported pile transmits 9.81 N. A separate trial applies that
measured weight to the cloth as a centre force. There is no dynamic
grain-to-cloth contact. Removing one side of the bin after 20 steps
at 240 Hz invalidates retained support. Two grains clear the opening
completely during the next 140 steps. The sealed control stays at rest.
Every position and velocity agrees with explicit half-space controls.
The test checks pair clearance and accounts for 0.075639 J of contact
and integration loss. The grains are frictionless. No angle of repose
or bulk material law is inferred.

One local run took 53–54 ms per site including checks and pad queries,
excluding Terrain restoration. The trials add no client controls.

```powershell
cmake --build build-wqland --target fabric_replay_tests
ctest --test-dir build-wqland -R '^fabric_replay$' --output-on-failure
.\build-wqland\fabric_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
