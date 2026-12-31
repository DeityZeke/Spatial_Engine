# Calendar and pendulum over an active survey

31 December 2026 · [Headless replay](../../tests/time_replay.cpp) · [Clock contract](../../docs/Interaction_and_Simulation_Contracts.md#calendar-mapping) · [Isolated control](Calendar_Pendulum.md)

## TIME-01

Each input enters with Crown feeding, the barrier in place, 600 hydraulic sweeps completed and 2,160 m³ in reserve. The trial visits the gallery and arms a pendulum release. Both original terrain clocks continue from their own histories. The generated baseline starts Dry Fork at tick 3,600. The two actual saves start it at 3,850. The test checks that precise offset through every host update.

The host prepares an explicit calendar epoch by accepting 8,639 physical seconds under Normal before admitting the survey. This places the experiment at 23:59:50 on day zero. That choice supplies a test date only. No terrain history is inferred from it.

| Physical time from admission | Calendar in the switching run | Action |
|---|---|---|
| 0.4 s | 23:59:54 | Select Fast |
| 38,237 / 60,000 s | 23:59:59.6948 | Pause and save |
| 0.65 s | 00:00:00, day one | Verify exact rollover |
| 1 s | 00:00:08.4 | Select Normal |
| 8 s | 00:01:18.4 | Compare final records |

The test checks the unit immediately before midnight and the unit that changes the day. Its independent counter assigns 10 calendar units to each Normal unit and 24 to each Fast unit. Unswitched runs finish on day one at 00:01:10 and 00:03:02 respectively.

Pause leaves 237 accepted units beyond both the last 60 Hz Terrain tick and the last 240 Hz mechanical appointment. A checked test envelope holds the existing CAL1, PND1 and complete Terrain records. The host recovers the pending fraction from the physical counter. An attempted 73 s before restore and 11 s after restore leave the paused bytes unchanged. The next mechanical appointment precedes the next Terrain tick as expected. A damaged envelope and a resealed envelope pairing a later clock with earlier instruments both fail.

The trial stages all participants in a copy for each accepted interval. A clock overflow and an injected failure after stepping the staged participants leave the prior records intact. This is a correctness control. The clients retain their existing clock policies and file formats.

## TIME-02

A 1 m uniform rod of 1 kg carries a 2 kg point bob. The release is 0.25 rad from vertical with zero initial speed and no damping. The first descending crossing triggers the finite gallery pulse before **Terrain tick 30**. A timed angular impulse of 0.1 kg·m²/s follows at 7 physical seconds, after the four crossings used for the period estimate.

The reference uses the arithmetic-geometric mean of 1 and cos(0.125), with the equivalent pendulum length computed from the separate rod and bob contributions to inertia and torque. The reference period was **1.94564224242 s**. The mean over three measured cycles was **1.94564224479 s**. All six runs from each input matched the mechanical record and every observed crossing.

| Calendar policy | Uninterrupted host cadence | Pause and reload cadence |
|---|---|---|
| Normal | 16 ms | Irregular |
| Fast | 50 ms | 16 ms |
| Switching | 50 ms | Irregular |

The irregular cadence repeats 101, 1,020, 4,229, 600 and 1,250 physical units. Updates split at commanded boundaries. An independent uninterrupted Terrain run scheduled the pulse from the analytical first crossing, bypassing the calendar and pendulum. After 480 ticks every full Terrain checkpoint matched this control for its own starting save. Crown reserve fell to 2,128 m³, and 999.924926421 g of tracer remained in the gallery. The retained and exported tracer summed to the original charge. Crown, gallery and pendulum records matched across all three inputs.

## Reproduction

Build Release `time_replay_tests` with clearing enabled. CTest uses a generated seed 3701 survey. The additional run used LLVM MinGW Release and the two 29,520 B client captures.

```powershell
./build-wqwater/time_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

This bounded headless trial covers accepted elapsed time, rollover, interruption and a mechanical signal driving a world action. It does not add a playable clock, wall-time pacing, gearing, a finite drive or an escapement.
