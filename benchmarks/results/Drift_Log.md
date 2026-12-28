# W6e · A guided log in a moving channel

27 December 2026, following 1811309. [Log and hydraulic coupling](../../examples/drift_log.cpp) · [Headless checks](../../tests/drift_log.cpp) · [Client checks](../../tests/natural_lab.cpp) · [Driver](../drift_log.cpp) · [60 runs](2026-12-27-drift-log.csv) · [Controls and pictures](../../games/clearing/README.md#drifting-timber)

**The current turned the timber across the channel. At eight seconds it reduced the flow past the screen by 16.2%.** Removing the screen then allowed the timber to move another 5.15 m by the end of the run. The open and contact-only controls had identical water histories. A contact without a change in the hydraulic opening produces no backpressure here.

## How to reproduce

In Natural Water Lab choose **9**, then **F**. Pause at the screen, save with **F5**, press **X** and resume. Load with **F9** and resume without lifting the screen. **K** starts a fresh run with the next density. The benchmark issues the same commands at exact tick boundaries.

```powershell
cmake --build build --config Release --target drift_log_tests drift_log_bench
ctest --test-dir build -R "^drift_log$" --output-on-failure
.\build\drift_log_bench.exe
```

Start at x = 31 m, yaw 0.72 rad, bottom 1.525 m in the [finite basin trial](Basin_Channel.md). The high warm pool on the right feeds the reach toward decreasing x. The screen at x = 27 m has no hydraulic resistance by itself. Each run advances 900 steps at 60 Hz. Signed volumes integrate the accepted flow through that face. A negative number indicates flow toward the left.

| Density kg/m³ | Screen history | First reaction s | Mean wet depth at 8 s, m | Flow at 8 s, m³/s | Volume by 15 s, m³ | Final centre x, m |
|---:|---|---:|---:|---:|---:|---:|
| 600 | Absent | — | 0.222 | −2.102 | −29.053 | 16.416 |
| 600 | Contact only | 3.45 | 0.222 | −2.102 | −29.053 | 27.188 |
| 600 | Held | 3.45 | 0.222 | −1.762 | −25.915 | 27.188 |
| 600 | Remove at 8 s | 3.45 | 0.222 | −1.762 | −27.658 | 22.042 |
| 920 | Held | 3.45 | 0.340 | −1.620 | −24.509 | 27.188 |
| 1,400 | Held | 3.60 | 0.375 | −1.575 | −24.212 | 27.188 |

The heavier stock sank and slid on the frictionless floor. All three turned broadside with their upstream faces exposed to the current. Density changes inertia and the depth of immersion. A bed with friction could substantially change the result.

## Authority and approximation

- One [moving assembly](Moving_Material.md) owns the 1.5 × 0.375 × 0.375 m stock in its material frame. The bed used to query elevations also supplies contact support. The experimental guide takes transverse reactions and tilt moments. Translation in x and y and rotation about y remain free.
- On the accepted pre-step pose, 16 × 4 samples each contribute immersed mass equivalent to the liquid under their footprint up to the wet depth. Evaluate lift once as that mass times gravity. Apply linear drag at 3 per second against local relative horizontal speed and damping at 4 per second against vertical speed, both scaled by immersed mass. These are trial coefficients. Corner impulses enforce the removable unilateral plane. The screen bars and brass bands are decoration.
- Within 25 mm of the screen, project wetted width times immersed depth onto the section. Divide by the adjacent wet area and reduce the existing channel gate aperture by that fraction. The contact-only control calculates this diagnostic and holds the aperture fully open. The screen command, flow, material and work records advance on a staged copy. Forcing and wet-depth readings describe the last sampled step.
- **The feedback changes flow area only.** The reach has no capacity correction for the immersed log. It receives no opposite drag impulse. Bed and screen reactions go to fixed supports. This is a bounded two-way response with separate ledgers. The tank remains the [independent displacement control](Buoyancy.md). A future coupling must reconcile displacement, directed momentum and work before claiming a closed system.

## Cost and checks

One warm-up per combination then five recorded runs with rotated mode order. On the local Windows Release build the table gives medians across the five 600 kg/m³ runs, in microseconds. Worst is the largest individual tick across those runs. Timing includes copying and advancing both owners and the scheduled release. Audits and rendering are outside the tick.

| Screen | Setup | Mean tick | p95 | p99 | Worst | Save | Restore |
|---|---:|---:|---:|---:|---:|---:|---:|
| Absent | 9.5 | 6.413 | 6.6 | 7.4 | 12.4 | 0.3 | 4,137 |
| Contact only | 9.2 | 7.033 | 7.4 | 8.9 | 16.7 | 0.3 | 4,671 |
| Held | 10.2 | 7.018 | 7.3 | 8.6 | 15.7 | 0.3 | 4,691 |
| Remove at 8 s | 9.4 | 6.688 | 7.3 | 7.8 | 14.7 | 0.4 | 4,355 |

The worst tick over **all** densities and controls was 156.5 µs. The two tracked owner payloads at finish were 9,960 and 1,904 bytes. These counts exclude map and allocator overhead, temporary staging, shared trees and the fixed bed. LOG1 is a checked 24-byte replay recipe for this fixture. It rebuilds up to 15 seconds of history synchronously. General saved worlds will need direct state and versioned migration.

Across all measured runs the largest absolute residual in body mechanical energy versus applied work less screen and bed losses was below 2.2 × 10⁻¹² J. Final water mass and sensible heat errors were below 1.1 × 10⁻¹⁰ kg and 1.2 × 10⁻⁵ J. The driver compares reconstructed water and motion checkpoints byte for byte. Tests also check longitudinal impulse, release around first contact, a lodged restart, repeated removal and the duration limit. These checks establish internal accounting within the stated model.
