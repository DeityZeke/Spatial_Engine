# SX1 · Where the slow cave frames wait

30 December 2026 · [SX1](SX1.md) · [WQ6](Regions.md#play-and-frame-timing) · [Trace collection](../../client/diagnostics/pacing_study.inl) · [Fence timing](../../client/renderer/vulkan/presentation.inl)

**The long frames recur under FIFO in both clients.** The observed delay was inside the host fence wait. Its underlying cause is still open. The geometry shader's timed execution stayed near 6 ms through the first Traditional 3D spike sequence.

## Protocol

On the WQ6 machine run either executable with `--basin-study`, `SPATIAL_CAVE_STUDY=long`, `SPATIAL_RANGE_STUDY=1`, `SPATIAL_FPS=0` and `SPATIAL_FRAME_TRACE=1`. Set `SPATIAL_PRESENT` to the mode shown. Use `SPATIAL_WQ5_TERRAIN=1` for the older terrain comparison. Vulkan at 1920 × 1080. Eight unchanged poses with three warm-ups each, two primed passes per pose and 120 frames per pass. Files named `frames-*` contain intervals, buffered until each pass ends. The retained traces below contain both passes of underground_3. Each run link supplies all pose summaries.

The first five runs used the instrumented build before selecting the picking and water defaults. The last five use those defaults. The HUD is hidden in this study so it does not exercise interactive picking. No shader or presentation policy changed. The two builds and repeats were sequential development runs without locked GPU clocks. The offscreen comparison omits swapchain work and has different tail costs.

| Run | Mode | Mean GPU ms | Frame p95 ms | p99 ms | Frames >16.67 ms | Largest p95 across all poses ms |
|---|---|---:|---:|---:|---:|---:|
| [Traditional](sx1/cave-mesh.csv) | [FIFO](sx1/trace-mesh.csv) | 6.16 | 20.28 | 20.86 | 7 | 20.28 |
| [Microvoxel](sx1/cave-grid.csv) | [FIFO](sx1/trace-grid.csv) | 6.17 | 20.73 | 21.59 | 7 | 20.73 |
| [Traditional WQ5](sx1/cave-wq5.csv) | [FIFO](sx1/trace-wq5.csv) | 5.94 | 7.61 | 20.57 | 2 | 13.35 |
| [Traditional](sx1/cave-offscreen.csv) | [Offscreen](sx1/trace-offscreen.csv) | 6.41 | 7.80 | 8.06 | 0 | 14.19 |
| [Traditional repeat](sx1/cave-repeat.csv) | [FIFO](sx1/trace-repeat.csv) | 5.87 | 7.41 | 20.35 | 3 | 13.08 |
| [Traditional final](sx1/cave-post.csv) | [FIFO](sx1/trace-post.csv) | 6.47 | 8.27 | 12.03 | 1 | 14.25 |
| [Traditional final](sx1/cave-mailbox.csv) | [Mailbox](sx1/trace-mailbox.csv) | 6.92 | 8.32 | 8.69 | 0 | 15.55 |
| [Traditional final](sx1/cave-immediate.csv) | [Immediate](sx1/trace-immediate.csv) | 6.57 | 8.19 | 8.29 | 0 | 15.24 |
| [Traditional final](sx1/cave-afteroff.csv) | [Offscreen](sx1/trace-afteroff.csv) | 6.93 | 8.12 | 8.52 | 0 | 15.11 |
| [Microvoxel final](sx1/cave-postgrid.csv) | [FIFO](sx1/trace-postgrid.csv) | 6.53 | 8.00 | 8.51 | 0 | 13.69 |

Except for the last column, values describe underground_3 pass two. In the first Traditional trace, frames 14, 32, 48, 70, 83, 101 and 114 lasted 20.28–20.98 ms. Gaps ranged from 13 to 22 frames. Fence waits were 19.85–20.43 ms. GPU compute measured 5.90–6.35 ms on those frames. Draw took 0.34–0.54 ms, simulation less than 0.007 ms and the application limiter was disabled. GPU allocation stayed at 40,774,384 bytes. No stable frame period emerged.

Draw includes host acquire, submit and present calls. Retirement includes the fence wait. GPU timestamps overlap those waits. Adding all columns would double count work. These counters do not identify device scheduling before the first timestamp, display completion, compositor timing, individual CPU allocations or OS descheduling. A lower p95 can hide several isolated stalls. The final FIFO runs still include individual 32.64 and 43.12 ms frames elsewhere. Keep FIFO by default. For a follow-up use matched interleaved trials and a queue/display timeline before changing buffering or synchronization.

## GPU geometry control

Rebuilt `fit_hits` with its existing shader. Run `fit_hits.exe fit_hits.spv` and repeat with `--tower`. The [vault](sx1/fit_base.csv) and [tower](sx1/fit_tower.csv) checks compared 320,000 probes with CPU depth before and after excavation. No misses or discrepancies above 1 mm. The largest measured error was 0.09153 mm. This verifies the existing chart shader on those fixtures. The new [CPU packet trial](SX_Ray.md) has no shader counterpart.
