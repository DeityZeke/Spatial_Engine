# Support edits, finite contacts and a falling beam

[support_replay.cpp](../../tests/support_replay.cpp) passed on both paused survey archives and a generated wild 3701 survey. Windows Release, LLVM MinGW. The generated support test took 1.72 s. Both styles gave the measurements below.

```powershell
ctest --test-dir build-wqwater -R '^(rig_replay|support_replay)$' --output-on-failure
./build-wqwater/support_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The trial saves and restores a station over the 4 × 3 m plateau starting at (-310, 68, 1230). It verifies all 12 ground cells through the survey picking provider, checks four metres of free space and sums exact GEO1 fragment volume. That fully occupied top metre supplies a single rectangular contact slab. The gully experiment below uses a separate restore and directly consumes a geological edit.

The temporary support rigs have their own domain placements and change history. The grid run uses aligned boxes, the conventional run filled boxes. Both providers use their own geometry for the mixed beam. This trial does not infer filled volume from arbitrary meshes. Gravity is 10 m/s². No moving rig is written into terrain persistence.

## RIG-06 · Pulling the rails

Two rails 250 mm high each carry a vertical stack of four 1 kg spheres. Each working region fits one entire rail face and the common ground. At 120 Hz the test removes the rails on separate accepted steps. It compares the cached region solve with an eager plane solve every step, including positions, speeds, wall impulse, loss and numerical integration work.

Each stack carried 40 N at rest. Removing the first support released its pile and left the other qualified for reuse. Each pile dropped 250 mm and returned to 40 N. The largest single-step average reaction was 720 N, a discrete solver result dependent on the step duration.

## RIG-07 · Changing one support and then all

A 64 × 32 array places two spheres on each 31.25 mm high support. At 240 Hz the local solver uses the edited bounds to find the bottom sphere and follows its transmitted load to the upper one.

| Removal | Directly selected | Active and moved | Eager active |
|---|---:|---:|---:|
| One support | 1 | 2 | 4,096 |
| Remaining supports after the first pair settled | 2,047 | 4,094 | 4,096 |
| All in one edit from the original resting state | 2,048 | 4,096 | 4,096 |

The control reconstructs every sphere from the accepted state and solves the full population at release, around landing and at final rest. It compares every pose origin, velocity, spin momentum, supporting domain and reaction plus total work and wall impulse. At both ends the static vertical reaction was 40,960 N. These counts establish which bodies woke in this layout. They do not establish an execution-time speedup.

## RIG-08 · Rotated features

A vertical 10 m/s launch passes a yawed pedestal with 10 mm offsets on either side of each transition. The continuous reference computes the first possible centre height from the sphere radius and horizontal clearance to the solid. Fresh trials 0.1 µs before and after this time bound the contact. A second check recovers the entry fraction from the measured impulse on the projected 10 ms drift.

| Transition | Negative offset | Positive offset |
|---|---:|---:|
| Face to edge | Face, 5.00000 ms | Edge, 5.02001 ms |
| Edge to corner | Edge, 7.08712 ms | Corner, 7.10895 ms |

In a second setup the unconstrained path misses a side stop. A 45° ramp redirects the vertical motion into 50 mm each of horizontal travel and descent. With the stop present, a further solver pass limits both to 31.25 mm. The reference covers entry timing. The solver projects a bounded drift onto contact constraints and does not publish an exact event trajectory.

## RIG-09 · Removing real support

A sphere slides in each direction in separate histories on the gully roof at (-256, 47, 1269). Its signed slip starts at ±1.4 m/s and falls to zero in 0.2 s. Translation and spin reach rolling contact at ±1 m/s and ∓8 rad/s. The work check includes numerical integration dissipation and gives 0.28 J total loss during capture.

After 0.25 s the survey excavates the supporting cell. Its exact fragment disappears and the geology journal advances. A stale journal with the cleared snapshot was refused without changing the body. With matching evidence the sphere fell for 0.1 s with constant spin, horizontal momentum and zero friction work. Every step checks angular motion or signed slip, linear impulse and energy. The path remains inside the one-cell horizontal footprint.

## RIG-10 · Airborne cut

A 20 kg timber portion and a 40 kg stone portion start as one upright beam on a removable shelf. The supported reaction was 600 N. After release, a prescribed impulse gives 0.8 m/s horizontally, 0.2 m/s upward and 0.8 rad/s yaw. The beam is cut after 0.2 s. Stale revisions and an insufficient staging budget fail without changing the checkpoint.

Rays against retained and current snapshots identify the original and detached owners. The test checks the two child velocities against rigid motion about the original centre, sums linear momentum and spin plus orbital angular momentum, and checks 117.3 J kinetic energy across the cut. Material records retain 480 kJ and 800 kJ above the 10 °C reference. An airborne restart matched uninterrupted bytes at every subsequent step. Both parts reached the survey slab and lost 601.2 J of vertical energy in total. Their yaw rates persisted. This is an upright, full-face, frictionless landing model without pitch, roll or mutual impact response between detached prisms.
