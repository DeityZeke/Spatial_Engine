# REN-P1 · Frame pacing in the survey and oak yard

[Later run with both additional lighting and geology experiments](Terrain_Integration.md#cost-and-remaining-work) · [26 more records](2026-12-29-terrain-expanded.csv). The current driver adds ore, placed light, arch, notch and open roof to the original terrain route. The original matrix remains below.

2026-12-29 · [104 trial records](2026-12-29-pacing.csv) · [Study driver](../../client/diagnostics/pacing_study.inl) · [Presentation](../../client/renderer/vulkan/presentation.inl) · [Policy tests](../../tests/pacing.cpp)

**The old host sleep explains the ridge's 59.7 fps.** Each loop spent 16.37 ms sleeping on average. Removing that sleep raised the ridge to 143.7 fps with FIFO and 521.5 with immediate presentation. In the cave, immediate presentation reached only 105.6 fps. There the GPU spent 8.76 ms on the terrain alone. The cost depends strongly on the view.

## Running the clients

The two independent controls apply to the [Windows clients](../../client/application/windows.cpp). Set them in the launch shell. To try a 120 fps ceiling with mailbox presentation in one PowerShell session, run

```powershell
$env:SPATIAL_FPS = '120'
$env:SPATIAL_PRESENT = 'mailbox'
.\build\microvoxel.exe --terrain
```

- `SPATIAL_FPS` accepts an integer ceiling from 1 to 1000, including 30, 60, 120 and 144. The default is 60. Set `0` to disable the application wait. `legacy` repeats the previous 16 ms deadline measured from just before simulation. Other values fail at startup.
- `SPATIAL_PRESENT` defaults to `fifo`. The Vulkan host checks the available swapchain modes whenever it builds the chain. A request for `mailbox` or `immediate` falls back to FIFO if unavailable. Immediate mode can tear. The console records available options, chosen mode and image count. `gpu` requires direct FIFO. `cpu` uses the existing Vulkan-to-Windows bitmap path, also the automatic fallback on ordinary direct initialization failure. `offscreen` is limited to the two studies below.
- **F3** shows measured loop rate, mean interval, application cap, requested and effective presentation, previous pacing wait, interval percentiles and update rate. **F2** moves the display. **F4** writes [the last 600 samples](../../client/diagnostics/profiler.hpp) beside the executable. The interval covers time since the previous draw finished, so `prior_pace_ms` belongs to that preceding loop. GPU timings belong to the submitted frame and become available after retirement.
- A positive cap counts from the beginning of the frame, including prior fence wait, and waits only for remaining time via a high-resolution Windows timer where available. The fallback uses the same steady-clock deadline. Actual intervals can overshoot. Live terrain checks with **Z F Space F3** and capture/export reached 58.8 fps at a 60 cap with FIFO in Microvoxel and 115.3 fps at a 120 cap with immediate in Traditional 3D. Both showed about 60 water updates per second.

Terrain movement, held controls and water still advance in 1/60 s steps. The host carries fractional credit and repays whole steps even after a slow draw. Explicit pause still permits viewing the scene. Minimization suspends advancement, discards the minimized wall-clock interval and keeps the fractional credit. An interactive key event can still land on a different tick with different input latency.

## Measured render loops per second

Each entry averages two wall-clock rates. Each loop submits one frame and retires its fence before reusing scene storage. FIFO, mailbox and immediate are the effective modes on this device. Only the first column has an explicit wait. A dash marks an unmeasured pair. Display refresh and compositor behavior determine how many of these frames can actually be seen.

| View | Legacy + FIFO | FIFO | Mailbox | Immediate | Offscreen |
|---|---:|---:|---:|---:|---:|
| Sky above the panorama | 59.1 | 145.2 | 1779.4 | 1769.3 | 2422.9 |
| Distant panorama | 59.9 | 143.8 | 541.5 | 539.8 | 593.0 |
| Grass | 59.7 | 143.8 | 314.0 | 315.8 | 345.7 |
| Ridge | 59.7 | 143.7 | 517.7 | 521.5 | 575.5 |
| Cave mouth | 59.5 | 144.2 | 161.5 | 161.8 | 175.4 |
| Deep cave | 59.2 | 111.3 | 105.5 | 105.6 | 113.1 |
| Deep cave with lamp | 59.8 | 114.4 | 103.4 | 106.0 | 105.3 |
| Active cascade | 59.4 | 144.3 | 569.8 | 574.0 | 644.8 |
| Oak direct | 59.6 | 143.5 | — | 1230.9 | 1548.4 |
| Oak mesh | 59.6 | 141.6 | — | 1078.0 | 1305.0 |
| Nine oaks direct | 59.6 | 143.8 | — | 911.9 | 1067.1 |

The release build used LLVM-MinGW Clang with `-O3 -DNDEBUG` on Windows x64, Ryzen 7 7800X3D and RTX 4070 Ti SUPER. Internal output was 1920 × 1080 on a 2560 × 1440 desktop reporting 143 Hz. The device exposed three swapchain images and 64 timestamp bits. Ambient CPU use sampled around 3–10%. Builds and other GPU studies paused for the matrix. Clock speeds and compositor timing were uncontrolled. This sample records the pacing patch over `9f3f823` during development, before the subsequent lamp changes. It measures short steady views, with limited evidence for small differences or long sessions.

## Where the time went

These figures average the two per-trial results in milliseconds. The interval p95 uses nearest rank. Draw includes preparation, HUD packing, acquisition, submission and the host present call. The GPU column spans initial commands through compute, including any raster work. Retirement wait overlaps GPU work and may include display synchronization. Adding these columns would double count work.

| View and mode | Interval p95 | Draw | Present call | Fence wait | GPU |
|---|---:|---:|---:|---:|---:|
| Ridge legacy FIFO | 17.37 | 0.37 | 0.05 | <0.01 | 2.63 |
| Ridge FIFO | 7.03 | 0.37 | 0.04 | 6.58 | 1.40 |
| Ridge immediate | 2.33 | 0.39 | 0.08 | 1.52 | 1.36 |
| Ridge offscreen | 2.12 | 0.31 | 0 | 1.43 | 1.34 |
| Cave immediate | 10.28 | 0.44 | 0.10 | 9.03 | 8.76 |
| Cascade immediate | 2.16 | 0.38 | 0.08 | 1.36 | 1.19 |
| Oak mesh immediate | 1.22 | 0.38 | 0.08 | 0.55 | 0.40 |

For the ridge, the explicit wait usually covered GPU execution. Without it FIFO spent 6.58 ms retiring work even with acquisition under 0.01 ms. A quick host call can still defer waiting to the queue. The single outstanding frame serializes work. At 60 fps there was little exposed fence time to recover in these views. Retaining one owner for the mapped buffers preserves edit and capture lifetimes. A second frame in flight remains untested, most relevant to high-rate rendering with substantial CPU preparation. No result here measures input latency, display scanout or power.

## Replay and checks

Run in a fresh PowerShell with an empty temporary save root. Each study overwrites a CSV beside the executable whose name includes study, client, requested presentation and cap. The published file adds a client column and joins these outputs.

```powershell
$env:SPATIAL_SAVE_DIR = "$PWD\build\pacing-fresh"
foreach ($case in 'fifo:legacy','fifo:0','immediate:0','offscreen:0','mailbox:0') {
    $env:SPATIAL_PRESENT, $env:SPATIAL_FPS = $case.Split(':')
    .\build\microvoxel.exe --pacing-study
    if ($case -ne 'mailbox:0') {
        .\build\traditional_3d.exe --oak-pacing-study
    }
}
```

Each pose warms for 12 draws with the HUD and profiler hidden, then primes once per trial. Oak mesh generation and terrain admission are outside the timing. The stopwatch spans each loop through the wait and retirement, including message handling, updates and simulation. Each trial ends after 75 scheduled ticks, 1.25 s of simulated time, with enough wall time to draw the final state. Static scenes still exercise the host tick. The matrix contains 56,355 measured loops. Offscreen retains the Windows surface, device-local output, overlay scan and fence, skipping the swapchain, copy to display and readback. The CSV reports the raster subset, GPU tail after compute, CPU operations, pacing, peak steps per frame and renderer allocation. `frames_with_wsi` counts frames with a swapchain. The [earlier bitmap comparison](README.md#renderer-foundation) remains separate.

The cascade uses **Z**, a 19 m³ transfer and an excavated channel. It advances 90 ticks before saving the initial state with water in flight. Each trial restores that state and runs 75 more ticks. All ten runs finished with checksum `2393603351` despite rendering from 76 to 809 frames. Each pair also compared the complete final water checkpoint byte for byte. This checks a fixed water history. Combustion, wind and latency under live input require separate comparisons.
