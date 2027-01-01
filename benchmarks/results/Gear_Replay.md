# A mounted drivetrain on the Crown survey

[Gear replay](../../tests/gear_replay.cpp) passed on Windows x64 Release
for a generated wild seed 3701 survey and both archived Terrain inputs.
CTest covers the generated case and the two headless contact suites.
The final command adds the two archives.

```powershell
cmake --build build-sp-replay --target gear_replay_tests train_tests tooth_contact_tests
ctest --test-dir build-sp-replay -R '^(gear_replay|gear_train|tooth_contact)$' --output-on-failure
.\build-sp-replay\gear_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The bench stands over the surveyed pass at (472, 1044) m. A 2 × 1 m
footprint and the accepted surface heights place the shaft axes at
105.625 m on the generated ground and 108.875 m on both raised sites.
The engine resolves the three bearing frames relative to the base.
Six downward rays identify the correct grid or mesh stand and separate
terrain queries verify the ground below each support. The experiments
reuse those world poses. Their mechanical results agree across the three
placements. The bench is temporary and all Terrain checkpoints remain
byte-identical. The trial assumes rigid stationary bearings throughout.

## DRIVE-01 and DRIVE-02 · Shaft work and engagement

The flywheel has an 80 mm wide, 280 mm radius steel rim on a 25 mm
radius shaft. The analytical inertia counts the solid disk and the
remaining 920 mm of shaft once. An input of 12 N m runs for 2 s against
0.3 N m friction. A one-second coast ends at 3.79733 rad/s. The 18 N m
brake absorbs 43.14012 J of 46.15971 J supplied. Bearing dissipation
accounts for the remainder. The test checks the stopping arc, a refused
refit while spinning, and exact motion after a coast checkpoint.

The separate 18 and 27 tooth pair has 25 mm module. The first gear
rotates one pitch in 0.5 s while the other carries a 2 N m load.
An early attempt to engage fails without changing the save. On phase,
capture loses 0.699819 J, matching the energy difference after projecting
the angular momenta onto a speed ratio of −2/3. A 6 N m drive then
reverses to −12 N m. Unwrapped phase, opposite speeds, internal power
cancellation and checkpoint replay agree through the reversal.

## DRIVE-03 · Removing a tooth and inserting a stop

After six ticks the [train](../../engine/simulation/mechanics/gear_train.cpp) refused a tooth
edit while moving. At rest it removed driver tooth 17, replacing its
16 profile vertices with the root arc. The removed mass was 0.625966 kg
and its polar inertia was 0.0301355 kg m². The edit preserved shaft angles
and time. A duplicate cut and an invalid index left the checkpoint
unchanged. Restoring required the updated train recipe. Reversing contact
search order after restore gave identical checkpoints throughout.

On restart a 6 N m drive produced one 60 Hz tick with a compressive
impulse on tooth 17 of the intact control and no impulse on the edited
train. The middle shaft coasted at unchanged speed through that tick.
Transfer resumed on another tooth.

The third mount carried a removable stop with one remaining tooth,
number 13. An obstructed insertion while moving failed without changing
the checkpoint. After stopping, the third rotor turned −0.130218 rad
to clear the flanks for insertion. All three trials held its brake
capacity at 100 N m and applied the same 6 N m input.

| Third rotor | Middle speed after 1 s, rad/s | Final torque from mesh, N m |
|---|---:|---:|
| Withdrawn | −1.220977 | 0 |
| Seated blank with all teeth removed | −1.220922 | 0 |
| Seated single tooth | 0 | 4.271790 |

At stall the measured contact point was within 1 µm of both tooth
outlines by an independent point-to-segment check. Its moment arm
and normal impulse reproduced the reaction on the stop. The impulses
on the middle shaft cancelled. From insertion to stall the input did
0.152896 J of work. The stop slipped 0.000852 rad and dissipated
0.085182 J. Normal contact accounted for 0.032862 J and implicit
integration loss for 0.034853 J. These figures exclude the earlier
service stops, which charged the train's kinetic energy to brake heat.

Withdrawing the stop under unchanged drive restored middle-shaft speed
to −0.606774 rad/s in 0.5 s. The seated branch stayed still with zero
additional drive work or brake heat. This establishes a stationary
service edit and a mounted spur obstruction on supported parallel
axes. Fracture under power, a loose wedge, and continuous axial motion
during insertion remain outside the trial.

### Separate two-shaft controls

An intact pinion transfers a normal impulse at tooth 17 during one
60 Hz appointment in which its cut counterpart coasts without contact.
The cut profile has lower inertia. It transmits impulses both before and
after the gap and agrees byte for byte with unmasked contact search
throughout the trial.

A removable shoe occupies a separate spatial domain over the driven
shaft. A radial query detects the shoe at 250 mm. A prescribed 400 N
normal force and 0.5 friction coefficient then set the shaft brake
capacity to 50 N m. Both shafts stall under drive and the brake absorbs
6.77245 J. Removing the shoe restores useful output.

Here the cut profile is specified before motion. The shoe supplies a
passive shaft load independently of the three-rotor obstruction trial.

## DRIVE-04 · Retained contact and fallback

Under steady input the adaptive solver retains 175 of 200 appointments.
Useful work is 10.48988 J against 10.43906 J with continuous tooth
search. The test allows 4% differences in cumulative useful and input
work and output angle at this point. A saved retained state then supplies
two independent branches. One doubles the load, the other withdraws
the driven gear. Each falls back on the very next appointment and
matches the full solver's motion and work from that same state exactly.
The unchanged branch stays retained. Withdrawal produces no tooth impulse.

## DRIVE-05 · Locking the final rotor

An 18–27–18 train drives a 2 N m load for 1 s before a 20 N m brake
locks the output. The brake absorbs 2.79336 J. During the final 30
stalled ticks the measured normal and moment arm give −6 N m at the
input against the applied +6 N m. The middle impulses cancel. Output
reaction averages 6.14345 N m with the sampled tooth profiles. Reversed
search order yields identical checkpoints. Releasing the brake starts
the output again. Withdrawing the locked output instead frees the
input while leaving the final rotor still.

## DRIVE-06 and DRIVE-07 · Peg overlap and pin ends

Each parallel spindle carries four eccentric 1 kg pegs. An axial slide
changes 62.5 mm clearance into 62.5 mm overlap. The input pulse closes a
1 µm radial gap. The mean output reaction of 0.242188 N m agrees with
the angular impulse for equal inertias and moment arms. A blocked
translation fails without changing the checkpoint. After an unloading
pulse the test withdraws one spindle. The output then coasts with zero
transfer while the matched overlapping pair resumes pushing.

For perpendicular axes the test repositions a pair of 25 mm radius,
100 mm long pins from a clear pose to three endpoints. A 1 N m pulse
lasting 100 µs probes each endpoint. The end and rim samples use 1 µm
clearance inside the solver's 2 µm contact skin. A 15 mm transverse
offset leaves a 20 mm chord half-width on each rim. Those dimensions
determine the expected witness and normal independently.

| Endpoint | Expected opposing torque N m | Observed N m |
|---|---:|---:|
| Flat end against side | 1 | 1 |
| Rim against rim | 0.36 | 0.359981 |
| Past the end by 1 mm | 0 | 0 |

The contact checks allow 5 µm witness error and 0.002 absolute error
in unit normal and reaction fraction. These are short supported probes
after swept placement edits. Continuous translation under power and
general orientations beyond these fixtures remain unverified.
