# W5a pressure-loaded sluice

27 December 2026 · following 44a4c4c · [Trajectories](2026-12-27-w5a-sluice.csv) · [Population](2026-12-27-w5a-population.csv) · [Controls](../../tests/sluice.cpp) · [Benchmark](../sluice.cpp)

**The same 27 kg counterweight held a gate shut in one trial and lifted it all the way in another.** With a 20 mm gap the water level difference slowly fell. The guides carried less horizontal load, which reduced their grip. At the first 60 Hz observation after 0.79 s the blade was moving. It reached the upper stop at about 1.97 s. The sealed trial stayed at rest with no transfer. Neither trial used a release timer.

## Model and boundaries

[Sluice](../../engine/simulation/water/sluice.hpp) joins two finite, vented, well-mixed columns with a common floor. Each has a horizontal section of 1 m² and a rim at 1 m in this fixture. The 20 kg blade travels vertically up to 0.30 m across a 0.25 m wide opening. A rigid, massless 1:1 linkage couples the counterweight. The blade's lower edge sets the aperture. There is no fluid inventory inside the zero-length opening.

- With left and right depths L and R, blade lift y and width b, horizontal force is ρgb × (max(0,L−y)² − max(0,R−y)²) / 2. At 800 and 200 L with a closed gate, this is 735.75 N. Static guide friction can oppose up to 73.575 N. The 27 kg counterweight supplies 68.67 N after subtracting blade weight. At 28 kg it supplies 78.48 N and starts moving.
- The [solver](../../engine/simulation/water/sluice.cpp) holds that pressure load for at most 1/240 s, splitting at reversals and stops. Sliding resistance is 0.08 times the load magnitude. Integrate constant acceleration over each segment with the combined moving mass. An inelastic impact removes the kinetic energy at arrival. The pin limits downward travel along the guide, leaving the actual gap open. Static friction alone can also hold the blade. Horizontal pressure does no direct vertical work.
- The mean lift over each accelerating segment sets the opening for flow. Submerged strips see the full head difference. Between the two free surfaces the speed falls with the square root of depth below the high surface. Integrate those strips up to the wet edge. The [falling-head integral](../../engine/simulation/water/water.cpp) uses that equivalent opening and a discharge coefficient of 0.62. The exposed fraction is approximate during a changing interval. Each transfer stops at equal levels and credits the same mass and sensible energy withdrawn from its source.
- The energy account includes gravitational energy of the columns, blade and counterweight, plus kinetic energy. Applied effort and mass changes are external. Added mass shares the current velocity. The counterweight's height datum is zero at maximum blade lift. Head loss, friction and impact are separate sinks. No dissipated energy heats water or drives an additional machine here.
- Only a supported stationary gate with zero flow can skip the coupled solve. Every active advance stages the mechanism and both inventories together. SLC1 saves geometry, loads, stores, motion, time and energy accounts. The [replay tests](../../tests/sluice.cpp) include 8,000 seeded steps with hand forces, counterweight changes, external tank swaps and repeated restores, plus invalid edits and corrupted records.

## Observations

Six seconds at 60 Hz. Water starts at 15 °C. Unless specified the blade starts closed and the left tank holds 800 L against 200 L on the right. Times are the first sample showing an impact. Signed mass counts only flow through the gate, positive toward the right.

| Trial | Counterweight | First impact, s | Final gap, mm | Net kg | Gross kg |
|---|---:|---:|---:|---:|---:|
| Smooth guides, 800 / 400 L | 28 kg | 0.617 | 300 | 200 | 200 |
| Lift | 28 kg | 1.083 | 300 | 300 | 300 |
| Held | 27 kg | — | 0 | 0 | 0 |
| Seep from 20 mm | 27 kg | 1.967 | 300 | 300 | 300 |
| Pin at 100 mm, start fully open | 10 kg | 0.417 | 100 | 246.901 | 246.901 |
| Same pin removed at 1 s | 10 kg | 0.417 | 0 | 85.491 | 85.491 |
| Reversed starting levels | 28 kg | 1.083 | 300 | −300 | 300 |
| Swap tanks at 1 s, close at 1.5 s | 28 → 10 kg | 1.083 | 0 | −65.917 | 146.002 |
| Both tanks dry | 28 kg | 0.617 | 300 | 0 | 0 |

The external swap exchanges whole stores at identical floor elevations. It changes which side holds the mass without counting a gate delivery. Removing the pin allowed reclosure by 1.317 s. Leaving the pin engaged kept transferring water at the six-second endpoint. The unobstructed lift reached equal levels by 4.517 s.

The smooth control admits an independent prescribed trajectory. Until the stop, lift is a × t² / 2 with a = 8g / 48. Then lift stays at 0.30 m. The aperture remains submerged. For these unit-area tanks the square root of the head difference falls from √0.4 by 0.62 × 0.25 × √(2g) times the integral of that lift, limited at zero. At 1, 60 and 960 Hz, every tested endpoint was within 10⁻¹⁰ m of the predicted water level. The impact absorbed 23.544 J and the columns lost 392.4 J. The seep control independently predicts the static threshold at 0.583333 m differential head, reached after 0.789 s.

The raw histories use 60, 240 and 960 Hz. At 60 Hz there are four internal pressure samples per full tick. At 240 Hz there is one. Compared at 60 Hz observation points against the 960 Hz run, the largest differences across all nine cases were 1.742 mm of lift and 0.327 kg of left water, both in the seep trial. All runs stayed below 1.4 × 10⁻¹¹ J mechanical imbalance, 1.8 × 10⁻¹² kg total mass error and 1.3 × 10⁻⁷ J total sensible heat error. A negative event time in the CSV means the event was never observed. The higher rate checks step sensitivity within the same model.

## Independent populations

Each trial polls every gate for 120 ticks at 60 Hz. All begin closed with a 27 kg counterweight. After 30 ticks either none, one or every counterweight increases to 28 kg. The table gives the median of five runs after one excluded sweep in microseconds per population tick. The means include the 30 initial ticks and all edits. Times for individual gates approach timer resolution.

| Gates | Held mean | One wakes mean | All wake mean | All wake activation tick | All wake p95 |
|---:|---:|---:|---:|---:|---:|
| 1 | 0.029 | 0.145 | 0.145 | 0.3 | 0.2 |
| 100 | 0.652 | 0.771 | 12.539 | 19.7 | 20.9 |
| 1,000 | 6.423 | 6.613 | 124.873 | 196.2 | 206.8 |

At 1,000 gates, the all-wake mean ranged from 124.70 to 126.13 µs. The one-wake case solved 361 intervals and took the rest path on 119,910 calls. Waking every gate solved 361,000 intervals and took the rest path on 30,000 calls. Contiguous payload was 200,000 bytes. The 1,000 checkpoints totalled 208,000 bytes, taking a median of 654 µs to extract in the all-wake trial. Allocation and copying of the initial population, checkpoint encoding and final audits are outside the tick timings. No spatial lookup, wake discovery, renderer or disk I/O was timed.

## Scope and reproduction

These are independent mechanisms with declared supports. The fixture omits fluid inertia, seal leaks, jet impact, blade displacement, pulley inertia, guide moments, slack, pressure waves and structural failure. Friction and discharge coefficients are experimental. A gate can stop in its travel while water continues to move through it. General mechanism discovery, network coupling and reusable hydraulic power remain open.

Windows x64 Release on the Ryzen 7 7800X3D development desktop, LLVM MinGW C++20, one thread and a monotonic clock.

```powershell
cmake --build build --target sluice_tests sluice_bench
ctest --test-dir build -R '^sluice$' --output-on-failure
& build/sluice_bench.exe
& build/sluice_bench.exe --population
```
