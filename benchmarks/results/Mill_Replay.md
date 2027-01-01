# Loaded drives at Dry Fork

31 December 2026 · DRIVE-08 through DRIVE-15 · [Replay](../../tests/mill_replay.cpp) · [Captured surveys](Crown_Water.md)

**The sheltered rotor stalled under the same 0.2 N·m load that the open rotor carried. The full mill stopped at 12 N·m and recovered after unloading.** The fresh seed 3701 and both captured surveys passed. With the mill turning under load, withdrawing one peg forced the solver to abandon its retained crossing. Reinstalling it restored the fast search.

The replay translated the [20-lot village](../../game/gameplay/village.cpp) to Dry Fork's gate row at (862, 96.0625, 992) m. The village provided shelter and placement for physical shaft markers. The lever and drive network used mounts beside the first two lots. The yaw, runner and peg comparisons used local mechanical rigs with prescribed winds or torque, independent of the survey's air and water. The tests left the survey checkpoints byte-identical. They did not save new machines into the clients.

## DRIVE-08 · Shelter and stall

Each of the 24 [oak sail boards](../../game/vegetation/wind_trial.cpp) sampled the first cabin's outdoor wind at its moving centre. Both mounts faced the ambient diagonal wind. The open mount was at local (−5, 1.5, −1) m and the sheltered one at (3.9, 1.5, 2.5) m. The initial torque cross-check summed the area, radius and squared local speed of each board with normal projection cos(30°) and tangential share 1/2. The axial solver used a 0.01 N·m·s viscous coefficient in addition to the load.

| Location | Initial mean wind m/s | Initial torque N·m | Speed after 4 s, rad/s | Useful work J |
|---|---:|---:|---:|---:|
| Open, both | 4.24264 | 0.415056 | 2.38016 | 1.07661 |
| Behind grid cabin | 1.42547 | 0.047153 | 0 | 0 |
| Behind mesh cabin | 1.42570 | 0.047167 | 0 | 0 |

This uses the village's five upwind obstruction probes and a prescribed density of 1.225 kg/m³. The first cabin alone supplied shelter. The rotor draws no momentum from a simulated atmospheric inventory.

## DRIVE-09 and DRIVE-10 · Steering, stall and recovery

The [yaw rig](../../game/laboratories/yaw_lab.cpp) ran for 8 s at 14 m/s from 45°, then 8 s from −45°. Summed external moments times measured angle increments matched net supplied work. Each axis also reconciled kinetic energy and bearing heat.

| Assembly | Error before turn | Final error | Final spin rad/s | Net work J |
|---|---:|---:|---:|---:|
| Vane fitted | −6.56° | −6.55° | 15.97 | 598.75 |
| Vane removed | 179.88° | 179.99° | −16.08 | 424.11 |

The [rolling mill](../../game/laboratories/mill_lab.cpp) started free to steer. The wind turned 90° at 3 s. Resistance increased at 6 s and returned to its initial setting at 12 s. Wind increased from 14 to 18 m/s at 13 s. Recovery therefore includes a wind increase. The replay summed load times absolute runner travel and checked the signed path and ideal rolling constraint every tick.

| Interval s | Resistance N·m | Final output rad/s | Work J | Work in final second J |
|---|---:|---:|---:|---:|
| 0–6 | 2 | −1.9801 | 13.1895 | 3.5992 |
| 6–12 | 12 | 0 | 11.4542 | 0 |
| 12–18 | 2 | −4.7783 | 28.3401 | 8.9239 |

## DRIVE-11 · Spatial discovery and publication

Following the [population experiment](Mechanical_Scale.md), ten mills began turning and ten started idle. Tick 120 either changed all 20 together or began one change per tick in lot order. Moving mills turned the wind by 90° and raised resistance. Idle mills received wind. The direct and installed runs alternated execution order. All machines matched individual checkpoints every 30 ticks.

Each tick used 20 bounds queries against an immutable [domain snapshot](../../engine/spatial/spatial.hpp) to select the machines. One off-axis marker represented each input shaft. Only changed poses entered the next snapshot, with the first snapshot kept readable. There were 2,400 pose writes together and 2,300 staggered. Values below are medians of three run means over 180 ticks, in µs per population tick.

| Client and schedule | Direct step | Discovered machines step | Queries | Pose preparation and publication |
|---|---:|---:|---:|---:|
| Grid together | 429.0 | 434.1 | 3.94 | 6.78 |
| Grid staggered | 438.3 | 442.0 | 4.64 | 8.05 |
| Mesh together | 449.6 | 447.1 | 11.92 | 7.62 |
| Mesh staggered | 451.2 | 442.3 | 11.44 | 8.66 |

The timings include lookup of known installation areas and exclude checkpoint comparisons. Runs overlapped other workstation activity. These results cover marker discovery and motion publication. Contact searches stayed local to each mill. Shared-machine collision discovery and larger populations remain unmeasured here.

## DRIVE-12 · Retracting a moving peg under load

The [rotary solver](../../engine/simulation/mechanics/cylinder_contact.hpp) accepts an axial slide of one off-axis output cylinder between ticks. The trial shortens the roots of all twelve output dowels by 6 mm during assembly, leaving their working tips in place. An ideal guide allows each dowel to move back into that clearance. During the slide the shaft angles and speeds stay fixed. Mass, distance from the rotation axis and rotary inertia are unchanged. The fixture supplies axial motion outside the rotary energy account. Axial speed, actuation work, guide friction and machining are outside this model.

With the carrier locked, the input received 5 N·m of torque against 2 N·m of output resistance. At 0.416667 s the output was turning at −0.308872 rad/s. Part 6 on the output was the strongest witness in a step with end contact, nonzero reaction and positive delivered work. A 7 mm retreat would enter the board. A longer move to a clear endpoint would pass through it. Both failed without altering the live crossing, its phase profile, the last reaction or the physical checkpoint.

Withdrawing the peg 6 mm succeeded. The edit checked the entire swept translation against the assembled cylinders and checked the reference pose used to reconstruct the rig. It cleared the contact witness and invalidated the retained crossing and phase profile. The edited assembly rejected the intact profile. Reload succeeded against the changed geometry and failed against the original recipe. The untouched twin kept its own profile.

| Interval after withdrawal | Contact search | Substeps |
| --- | --- | ---: |
| First second | Detailed fallback with the peg withdrawn | 753 |
| Next two seconds | Qualified crossing with the peg restored | 3,632 |

Of 60 trial returns on disposable copies, six were blocked at the current shaft angles. At one second the actual return succeeded and the crossing qualified again. Both edits preserved the unwrapped angles, angular speeds, clock and every rotary work and loss account exactly. The test compared physical checkpoints with a separate detailed run every tick, checked a restart of the withdrawn rig and independently summed signed output travel and resistance times absolute travel. All three surveys gave −4.089648 rad and 8.179297 J over the three seconds. Peak cumulative work difference from the untouched twin was 0.043967 J. The regular assembly used the retained geometry search with the standard integrator. The test requests phase stepping during the irregular interval to verify fallback.

### Separate stationary service control

The [crossing](Mill_Retention.md) carried 5 N·m of input torque, 2 N·m of resistance and a 40 N·m brake. At 3 s the retained path still reported two pushes, nonzero reaction and angular speed below 10⁻¹⁸ rad/s. The replay stopped the bearings, rotated the part descriptions to their accepted angles and reduced the contacting output peg's radius by 2 mm. The rig API requires reconstruction for this geometry change.

The altered ring rejected the intact checkpoint, the retained crossing and the shared phase profile. After releasing the brake, all 180 subsequent steps agreed exactly with a separate detailed run of the edited geometry. The output turned −3.179103 rad and delivered 6.358206 J, compared with 6.218113 J for intact geometry. The edited run recorded 3,424 contact pushes.

An additional intact control continued without rebasing. Its maximum angle-vector difference from the rebuilt intact control was 9.46 × 10⁻⁵ rad and maximum work difference was 0.000136 J. Both stayed below regression bounds of 0.001 in their respective units. This radius replacement starts a fresh work account at rest. Changing the mass of a rotating peg remains outside the trial.

## DRIVE-13 · Shared profile and independent handover

Two compatible mills shared a [2,376-byte profile](Mill_Phase.md). A third built its own profile. After 180 matching ticks, the first mill lowered its output bearing. Its profile became unavailable while the second retained its copy. A detailed branch began at that same pre-edit checkpoint and made the identical change. For the next 90 ticks the detached branch matched detailed stepping byte for byte over 5,341 fallback substeps. The untouched mill matched its independent profile control and used 983 bound steps. Cumulative useful work reached 6.740 J detached and 8.822 J attached.

## DRIVE-14 and DRIVE-15 · Lift and isolated loads

The [guided lever](Guided_Lever.md) lifted 12 kg against an 8 kg counterweight with 0.65 m equal arms. A 60 N·m drive moved the beam from −0.48 to +0.48 rad. World-space pin travel matched the predicted 0.600313 m. Axle work was 57.6 J. The upper stop dissipated 34.0437 J. On restart the drive was removed and the return dissipated 23.5563 J at the lower stop, matching the net gravitational energy released.

The [shaft network](../../engine/simulation/mechanics/shaft_network.hpp) used a 24-tooth drive and two 36-tooth branches under 1.5 and 3 N·m loads. After 1.5 s at 9 N·m the input speed was 0.521502 rad/s. With ratios −2/3 the reflected momentum equalled 9 N·m·s. Sliding out the second branch preserved every speed and total kinetic energy. The split survived reload.

In the next 0.1 s the remaining drive gained 0.8 N·m·s of reflected momentum and reached 0.599655 rad/s. The isolated branch gained +0.3 N·m·s against its negative rotation, reaching −0.328679 rad/s. Its unloaded twin coasted at −0.347668 rad/s with identical speeds on the other shafts. Unsynchronised reconnection failed without changing the checkpoint. The stations use ideal spur gearing and prescribed loads.

## Reproduction

Windows x64 Release, Clang 23.1.8, Ryzen 7 7800X3D. CTest uses a fresh grid survey. Repeat the final command three times for the timing comparison.

```powershell
cmake --build build-sp-replay --target mill_replay_tests
ctest --test-dir build-sp-replay -R '^mill_replay$' --output-on-failure
.\build-sp-replay\mill_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
