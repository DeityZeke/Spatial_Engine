# A gate and wheel at two surveyed drops

[Gate replay](../../tests/gate_replay.cpp) passed on Windows x64 Release
for the generated wild seed 3701 survey and both saved Terrain captures.
CTest runs the generated case. The executable also accepts the two
archive paths.

```powershell
ctest --test-dir build-wqwater -R '^(gate_replay|waterwheel|governor|wheel_lab|sluice|sluice_lab)$' --output-on-failure
.\build-wqwater\gate_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The test locates the Crown pass at (472, 1044) m and the highest of the
eight adjacent stations at (468, 1048) m. A second upstream mark lies
three quarters of the way along that transect. Downward rays and solid
samples check both marks and the pass. The upstream elevations are 110.25
and 108.53125 m. The pass rises from 103.9375 m in the generated control
to 107.9375 m in both saves.

Each drop sets the initial free surface difference in two vented, finite
1.5 m² columns. Tailwater starts 0.20 m above the shared sill. The
headwater starts at 25 °C and the tailwater at 12 °C. These are separate
test inventories. The experiment reads the terrain and keeps its
checkpoint byte-identical. It does not withdraw water from the Crown
simulation or install hardware in the clients. Both archives produce
the same headless results. All ticks below are 1/240 s.

## HYD-01 · Pressure, effort and obstruction

A 20 kg blade 50 mm wide has 140 mm travel, a 10 kg counterweight and
static and sliding friction coefficients of 0.005 and 0.004. The pressure
integral separates a submerged rectangle from the triangular pressure
above tailwater. Forces 0.1 N below and above the calculated threshold
hold and move the blade respectively. The same 300 N pull raises each
gate. At tick 100 the test releases it with and without a 30 mm lower
stop. The clear gate shuts completely. The obstructed gate takes an
impact and sustains a static 98.1 N stop reaction.

| Survey and mark | Head m | Lift threshold N | Guide dissipation during lift J | Mass through tick 100 kg | Stop impulse N s | Remaining flow kg/s |
|---|---:|---:|---:|---:|---:|---:|
| Generated high | 6.31250 | 150.059 | 5.699 | 12.750 | 19.600 | 10.320 |
| Generated intermediate | 4.59375 | 126.230 | 3.064 | 11.217 | 22.729 | 8.800 |
| Saved high | 2.31250 | 105.792 | 0.818 | 8.134 | 25.062 | 6.235 |
| Saved intermediate | 0.59375 | 98.824 | 0.070 | 4.145 | 25.634 | 3.145 |

## HYD-02 · Ratio and backdrive

The remaining tests use the high mark. Each ratio is mounted at rest.
The check computes acceleration in input coordinates from the two shaft
inertias and the reflected mass. After a 20 N m pull for 24 ticks, two
copies release the handle. One backdrives and closes. The other receives
50 N m braking torque and holds a leaking gap. Values below are one
second after release. There is no live gear change.

| Survey | Ratio | Lift threshold N m | Braked opening mm | Braked flow kg/s |
|---|---|---:|---:|---:|
| Generated | 1 | 15.006 | 9.173 | 3.164 |
| Generated | 3 | 5.002 | 64.675 | 22.259 |
| Saved | 1 | 10.579 | 15.408 | 3.214 |
| Saved | 3 | 3.526 | 71.168 | 14.796 |

## HYD-03 and HYD-04 · Reversal and gate feedback

A balanced gate stays fully open during the reversal test. The wheel
drives a 9 N m load. Exchanging the two stores after 180 ticks returns
energy to the jet before the shaft reverses. A mirrored rig matches
opposite speeds and signed masses exactly. A 200 N m load stalls a
third wheel without stopping flow. Checks cover the linear decline of
square-root head, momentum flux at stall, useful work from absolute
angular travel including the reversal, and the 34% jet work bound.

| Survey | First torque N m | Hydraulic energy J | Useful work J | Work returned to jet J |
|---|---:|---:|---:|---:|
| Generated | 138.094 | 7,335.577 | 422.446 | 439.867 |
| Saved | 50.725 | 1,606.283 | 179.447 | 77.865 |

For the feedback comparison both rotors start at rest with a fully open
gate and no external load. The linked wheel drives a 1 to 1 rack train.
It closes the inlet on tick 60 for the generated case and tick 98 for
the saves. After 2 s it has passed 7.500 and 7.415 kg respectively and
retains zero rotation. The independent wheels pass 96.106 and 57.974 kg
and retain 647.759 and 218.902 J.

### HYD-04 · Disconnecting and reconnecting a moving wheel

The [waterwheel](../../engine/simulation/water/waterwheel.hpp) starts linked with a 2 N m
brake. At tick 6 the gate is closing under live jet torque. Calling
`link(false)` preserves both speeds, wheel angle, gate lift and total
rotational energy. The brake follows the rotor. The detached rotor
then drives a 9 N m load for 180 ticks. The released gate coasts to
rest against guide friction. After removing the load the test calls
`link(true)` while the wheel is still spinning and water is flowing.

| Survey | Rotor energy at release J | Free load work J | Gap before locking mm | Rotor rad/s before → after | Clutch heat J | Ticks to close |
|---|---:|---:|---:|---:|---:|---:|
| Generated | 1.946 | 105.915 | 124.008 | 22.826 → 17.729 | 93.077 | 17 |
| Both saves | 0.265 | 41.040 | 125.527 | 9.494 → 7.374 | 16.102 | 38 |

Three copies at tick 426 show the effect on self-throttling. Both
connected branches have shut and retain zero rotational energy. The
detached branch still flows through the gap reported above.

| Survey | Always linked kg | Reconnected kg | Left detached kg | Left detached J |
|---|---:|---:|---:|---:|
| Generated | 7.570 | 34.982 | 76.052 | 612.922 |
| Both saves | 7.603 | 22.877 | 46.737 | 177.548 |

The check conserves angular momentum in rotor coordinates using
1.6 kg m² for the wheel and 0.460 kg m² for the train including the
two 20 kg masses at a 0.1 m arm. It computes heat from the drop in
kinetic energy across locking. This loss appears once in train impact
work and can be read separately through `clutchHeat()`. Internal
kinetic transfers cancel in the jet accounts. Signed rack work includes
the carriage's kinetic change at locking. Independently summed jet
torque times angular travel balances rotation, translation, load work,
guide friction, impacts, brakes and bearing losses within 10⁻⁶ J.

Switched rigs use WWH4. Unswitched rigs retain WWH1–3. Restoring both
before and after engagement reproduces uninterrupted checkpoints byte
for byte. A four-slot race also exercises repeated switching with a
moving gate and packets in flight. Invalid heat with a recomputed
checksum is rejected. Engagement with an external shaft load, manual
gate force, governor or motion into a hard stop leaves the rig unchanged.
This headless check models an instantaneous inelastic clutch at fixed
ratio. It does not bound peak contact stress, simulate clutch wear or
add client controls.

## HYD-05 · The last packets after closure

A 120-slot race delays each accepted departure by half a second. An
immediate wheel with the same supply provides the comparison history.
Every slot's mass and energy, delivered torque work and resulting speed
match that history shifted in time. The test applies a downward force
after tick 180. On tick 265 it rejects a store swap and an off-clock
step without publishing either, then restores the closed rig with packets
outstanding. Later checkpoints match uninterrupted operation exactly.

| Survey | First shut tick without discharge | Final arrival tick | Delivered kg | Shaft work after shutoff J |
|---|---:|---:|---:|---:|
| Generated | 240 | 359 | 43.996 | 264.947 |
| Saved | 237 | 356 | 26.305 | 90.382 |

The two physical tank inventories plus packets conserve water and
sensible heat. The last packet arrives once and storage returns to zero.
The delay is prescribed. Channel velocity and free-surface waves are
outside this check.

## HYD-06 · Removing the load

After 24 loaded ticks the test removes 9 N m of resistance and compares
the same state with the collar free or pinned. The opposed weights total
8 kg and the return spring is 1,200 N/m. Both branches restart 120 ticks
after load removal and match uninterrupted copies. The free gate travels
the full 140 mm. The pinned gate stays open for 480 ticks, then also
closes within 120 ticks of release.

| Survey | Loaded speed rad/s | Free peak rad/s | Pinned peak rad/s | Maximum closing speed m/s | Peak radial demand after restart N |
|---|---:|---:|---:|---:|---:|
| Generated | 6.683 | 17.588 | 28.439 | 1.117 | 679.371 |
| Saved | 2.267 | 10.873 | 16.507 | 0.467 | 228.813 |

Radial demand is the centrifugal force inferred from speed and radius
and checked against the train input torque at fixed lift. Structural
stress remains unmeasured. Independent sums of column potential,
moving weights, carriage and rotor kinetic energy, spring energy,
external work and losses close within 10⁻⁶ J throughout.
