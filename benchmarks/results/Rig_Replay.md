# Five mechanical controls on restored survey ground

[rig_replay.cpp](../../tests/rig_replay.cpp) passed on a fresh wild survey with seed 3701 and both archived client surveys. Windows Release, LLVM MinGW. The generated CTest took 1.19 s. The archive measurements below agreed across grid and mesh to the displayed precision.

```powershell
ctest --test-dir build-wqwater -R '^rig_replay$' --output-on-failure
./build-wqwater/rig_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The test searches the signed western survey for a ledge, a flush change of surface material and a contiguous flat patch. It saves and reloads the observer over each station and verifies the picked cell and material. Every support cell is also checked with four vertical probes against the GEO1 fragments represented by the selected client provider. The original survey bytes remain unchanged.

These are headless trials with existing mechanics interfaces. A fixed interface is used only after the ground qualifies. The coefficients and gravity of 10 m/s² are test inputs. The rig checkpoints live separately from the terrain. No terrain deformation, automatic material calibration, arbitrary ground contacts or playable mechanics integration follows from these measurements.

## RIG-01 · Loaded crate

At (-339, 82, 1230) the ground drops one metre in +X. A 66 N shove acts on an 8 kg translating crate beneath a separate 4 kg payload for 0.6 s. Both friction coefficients are 0.25. The control extends the upper ledge over the lower bed. Both runs begin with 120 N support including 40 N carried load.

The payload slips at startup. The crate accelerates at (66 − 30 − 10) / 8 = 3.25 m/s² and the payload at 2.5 m/s². Their speeds match at 1.65 m/s after a further 0.06 s. The check integrates sliding to the trailing edge, then adds the ballistic traverse and deducts the tangential landing impulse before the last slide.

| Path | Crate travel (m) | Payload travel (m) | Vertical support over 3 s (N·s) |
|---|---:|---:|---:|
| Continuous guide | 1.2375 | 1.0890 | 360 |
| One-metre drop | 1.4875 | 1.3390 | 360 |

Only the drop includes a zero-support interval. The checkpoint at one second falls in flight for that run. Both runs regain the full 120 N reaction. Halving the ledge step from 1 ms to 0.5 ms changed travel by less than 1 mm. An overlapping payload replacement failed unchanged and the qualified rest remained reusable through 12 s. This translating control cannot tip.

## RIG-02 · Gravel to soil

The transition at (-317, 72, 1234) is flush. The gravity-loaded disc rolls into the seam under an axle force of 6 N/kg. Assigned grip and sliding coefficients change from 0.40 and 0.28 on gravel to 0.12 and 0.10 on soil. A matched control retains the approach coefficients. The test host switches the track at the exact crossing.

After another 0.2 s driving, soil tread slip was 0.60 m/s and control slip was zero. After release the expected tread deceleration is 3 μg = 3 m/s². Slip measured 0.003 m/s at 0.199 s and zero at 0.2005 s across a rig reload. Over 0.4 s coasting, the transitioned disc covered 1.14 m and the control 1.12 m. Both finished at 2.80 m/s. No rolling resistance is supplied, so the distance is measured over a fixed interval.

## RIG-03 and RIG-04 · Free motion and support

Twelve cells at (-310, 68, 1230) qualify a 4 × 3 m slab. A homogeneous 8 kg cube takes an impulse of (8, 16, 0) N·s at a 0.125 m X offset. The independent trajectory uses ballistic motion with angular momentum 2 kg·m²/s about Z and principal inertia 1/12 kg·m². Both trajectories reload halfway through 0.25 s. Maximum basis-vector error against the six-radian analytical rotation fell from 5.00e-5 at 600 steps to 1.25e-5 at 1,200 steps. The test separately checks centre, velocity, angular momentum and energy.

A 2 kg sphere of radius 0.125 m drops through 0.2 m with 3 m/s horizontal speed. The first strike at 0.2 s gives a 5.60 N·s normal impulse, −0.56 N·s tangent impulse and −5.60 rad/s spin. After the rebounds and skid it rolls at −17.143 rad/s. Loss including numerical capture was 6.5714 J. Final local X, spin and loss matched the zero-elevation plane within 1e-7 in their respective units. This uses the plane specialization within the certified footprint.

## RIG-05 · Simultaneous and separated strikes

Four 2 kg spheres share gravity above the slab. The striker travels at 64 m/s across a 0.5 m initial gap. The test confirms no hit one 65,536th of a second before the first strike at 1/128 s. It compares the split trajectory, restored at that instant, with an uninterrupted exhaustive sweep. An inconsistent initial clock was rejected for the whole packet.

| Receiving row | First active contacts | Striker impulse magnitude (N·s) | Elastic islands over full run | First loss at restitution 0.5 (J) |
|---|---:|---:|---:|---:|
| Touching | 3 | 192 | 1 | 2,304 |
| 0.25 m gaps | 1 | 128 | 3 | 1,536 |

For the touching row, compression shares momentum at 16 m/s and elastic release gives X speeds of −32, 32, 32 and 32 m/s. The separated row exchanges speeds pairwise. At 5/256 s both retain 4,096 J horizontal kinetic energy and 128 kg·m/s horizontal momentum. The test checks individual positions, speeds and accepted times, including the common fall. These impacts are frictionless.
