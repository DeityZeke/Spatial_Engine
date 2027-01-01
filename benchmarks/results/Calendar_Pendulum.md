# Calendar profiles and the first M4c pendulum control

27 December 2026 · following dced411 · [Game policy](../../docs/Reference_Game_Design.md#calendar-and-mechanical-timekeeping) · [Clock contract](../../docs/Interaction_and_Simulation_Contracts.md#calendar-mapping) · [Tests](../../tests/calendar.cpp) · [Raw periods](2026-12-27-calendar-pendulum.csv)

**A one-metre pendulum took 2.00607 physical seconds per cycle at small amplitude and 2.15287 s at 60°.** Changing calendar speed left the physical history unchanged. Changing the mass distribution altered the period.

## Clock checks

[WorldCalendar](../../engine/runtime/calendar.hpp) maps explicit physical durations to a calendar with integer arithmetic. The final unit before each first midnight still belonged to day zero at all five host cadences. The next unit advanced to day one at exactly 8,640 physical seconds for Normal and 3,600 for Fast. Pause, resume, an off-cadence profile switch and a paused CAL1 restart preserved the mapping. Tests also rejected overflow, an invalid rate, corruption and a valid-checksum record with unreachable counters.

The host control used 16, 17, 20, 30 and 50 ms publication intervals. Each ran a damped pendulum for 60 physical seconds, including two signed impulses at 7 and 26 s. The pendulum advanced on a separate 240 Hz schedule. With identical physical inputs the final mechanical checkpoints matched byte for byte across both profiles and all host cadences on this build. Repeated passive reads left both checkpoints unchanged. These are isolated controls for F-02, F-08 and S-24. The game clients retain their existing time policies.

## Physical control

[Pendulum](../../engine/simulation/mechanics/pendulum.hpp) uses a fixed pivot, uniform slender rod of mass r and length L, and point bob of mass b. The angle θ is measured in radians from the downward vertical. With inertia I = (b + r / 3) L², gravitational coefficient K = (b + r / 2) g L and viscous bearing coefficient c, the equation of motion is I θ″ = −K sin θ − c θ′. An angular impulse J changes speed by J / I. Its signed work equals the change in kinetic energy.

Fourth-order Runge–Kutta advances angle, speed and the integral of bearing power c θ′². The numerical residual is release energy plus external work less present energy and integrated bearing loss. Release and current potentials use 2 K sin²(θ / 2). A call covers up to one physical second, subdividing to at most 1/240 s and further for short arms or high initial speed. The CSV frequency is the **requested** call rate. The 0.25 m fixture uses two internal steps per 240 Hz call.

The independent undamped period check uses the energy integral. For release angle A, substitute sin(θ / 2) = sin(A / 2) sin x to remove the turning point singularity. Integrate 1 / √(1 − sin²(A / 2) sin² x) from 0 to π / 2 with 2,048 midpoint samples. Multiply by 4 √(I / K) for the reference period. The simulation estimates descending crossings through zero by linear interpolation. The reported mean divides the time between the first and last such crossings by their number of complete cycles.

| Length | Bob | Rod | Release | Measured mean at 240 Hz | Reference |
|---:|---:|---:|---:|---:|---:|
| 1 m | 1 kg | 0 | 0.001 rad | 2.006066806 s | 2.006066806 s |
| 1 m | 1 kg | 0 | 60° | 2.152874666 s | 2.152874667 s |
| 1 m | 4 kg | 0 | 60° | 2.152874666 s | 2.152874667 s |
| 1 m | 1 kg | 1 kg | 60° | 2.029749702 s | 2.029749701 s |
| 0.25 m | 1 kg | 0 | 60° | 1.076437334 s | 1.076437333 s |

Each row ran for 60 physical seconds with g = 9.81 m/s² and zero bearing loss. The small-angle point mass also agreed with 2π √(L / g) within 0.2 µs. Separate tests compare viscous decay against the linearized solution, check signed impulse work, reject an excessive impulse without publication and resume a moving PND1 checkpoint for 50 matching steps.

At 10° with a 1 kg bob, 1 m massless rod and no drive or damping, the 240 Hz trajectory accumulated +0.665 µs of elapsed period error over 1,790 complete cycles within 3,600 s. Over 4,298 cycles within 8,640 s it accumulated +0.911 µs. Maximum absolute energy residual in the latter run was 2.10 × 10⁻⁸ J or less. These values measure agreement between two numerical methods for an ideal mechanism. Bearing losses, impulses from a real escapement, finite drive and gear contact could introduce much larger timing errors. The next test should measure tooth release and impulse work against oscillation phase.

## Reproduction

Windows x64, Ryzen 7 7800X3D, LLVM MinGW C++20 Release, single thread. The raw CSV measures physical agreement only. It includes the 1,200 Hz comparison and the two long reference runs. The ordinary test omits those long runs.

```powershell
cmake --build build --target calendar_tests
& build/calendar_tests.exe --measure
```
