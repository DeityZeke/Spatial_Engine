# P1i · Two Riverlands clients over loopback

31 December 2026 · [Probe](../regional_session.cpp) · [Shared play](../../docs/Shared_Riverlands.md) · [Record codec](P1i_Delta.md) · [Session totals](p1i_wire/totals.csv)

**Server traffic fell 87.9% over the complete route** from 10,063,860 to 1,221,007 bytes. This includes the joins, water and oak edits, travel, a stalled reader, catch-up and both clients returning to the river. The command-to-application timing varied with polling and scheduling.

The largest savings came when both clients left the active area. Neither away phase encoded any live field records. Returning costs more. The last three travel commands alone took a median 48,344 server bytes after regional filtering versus 1,360 before. By then the old clients already held all water and foliage.

## Results

Each row compares **the same steps** under both protocols. The river changes throughout the run, so comparing different rows would confound location with the size of the disturbance. Bytes per step cover all readers. The held reader stops applying for 16 steps while the operator continues. Every other phase spans 48 steps.

| Readers | Steps | Global B/step | Regional B/step | Saved | Global → regional B/frame | Barrier p50 ms | Barrier p95 ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| River and river | 1–48 | 19,225 | 2,562 | 86.7% | 9,514 → 1,281 | 61.86 → 41.58 | 64.05 → 55.33 |
| River and plot | 49–96 | 21,885 | 2,714 | 87.6% | 10,505 → 1,303 | 61.70 → 41.27 | 75.91 → 55.47 |
| Both at plot | 97–144 | 30,070 | 600 | 98.0% | 14,728 → 300 | 61.81 → 41.60 | 64.14 → 60.82 |
| River and held reader | 145–160 | 18,277 | 8,664 | 52.6% | 16,246 → 7,701 | 61.64 → 41.50 | 64.01 → 61.69 |
| Both at shaken oak | 161–208 | 38,184 | 1,266 | 96.7% | 18,513 → 620 | 61.81 → 41.56 | 64.12 → 59.63 |
| Oak and river | 209–256 | 44,460 | 11,871 | 73.3% | 21,556 → 5,936 | 62.84 → 41.30 | 63.98 → 60.45 |
| Both at plot after shake | 257–304 | 47,692 | 624 | 98.7% | 22,892 → 300 | 62.76 → 41.49 | 64.09 → 60.66 |
| **All measured steps** | **1–304** | **32,780** | **3,559** | **89.1%** | **16,336 → 1,783** | **62.05 → 41.44** | **64.39 → 60.63** |

Across just the measured step windows the server sent 9,965,068 → 1,082,081 bytes and received 42,624 → 42,528. Barrier p99 was 77.14 → 67.08 ms. Mean owner capture time per requested step rose from 5.85 to 8.27 µs. The owner still prepares active fields even with both readers away. The bandwidth result includes the effects of both page selection and byte deltas. This comparison cannot attribute the savings to either technique alone.

**Treat latency as descriptive.** Both builds used timed polling. The runs were grouped by build, with uncontrolled machine load and substantial timing variation. Global p95 ranged from 64.07 to 75.91 ms. Regional p99 ranged from 62.54 to 69.52 ms. These runs cannot establish a latency improvement caused by regional publication.

## What was checked

- One real TCP listener, two remote worker threads and a 60 Hz owner ran in one headless process. The first client paused, both visited the river and the operator poured 12,000 L and cut the sill. Every command had to receive the matching accepted sequence. The harness waited for application of its publication before proceeding. The host's regular publication was reduced to 1 Hz for this test. Each command still triggered immediate publication.
- A separate unobserved Terrain received the same changes and the same 304 physical advances. Initial idle host ticks are excluded. At each applied river step the probe compared the cut cells and the full water checkpoint byte for byte. The same check ran on return after both readers left and when the stalled reader caught up. All six runs passed. The CSV checksum tracks the control, including steps away. The control shares the physics code and tests observation independence within this route (F-08), without validating water physics itself.
- The operator shook the oak after step 160. Every oak-local step and the final oak return matched the control's 17 groups by tree, group, count, position and velocity or resting normal, allowing page order to change. All three regional traces show only the local river or local groups at split stations, and neither at the plot. The held reader deliberately retains its last applied view until release.
- The complete route includes recovery and travel outside the measured steps. A row's `session_bytes_out` is cumulative through that step. Subtract its predecessor and the row's `bytes_out` to find intervening traffic. The [last totals](p1i_wire/totals.csv) include the three travel commands after step 304. Socket counts include application framing and exclude IP and TCP headers. Heartbeats and acknowledgements can straddle intervals.
- Barrier time begins before command submission and ends after the required applications, including queueing, polling, simulation, encoding and decoding. Control stepping and comparisons run outside it. Client application queues a confirmation whose arrival can fall in the next interval. `ticks`, `step_us` and `capture_us` are deltas of the owner's reported cumulative counters. Multiple idle ticks can occur per request. `encodes` counts whole images on the old path and individual records on the new path. `baseline_hits` counts frame reuse. No rendering, GPU, memory peak, Internet latency or sustained player capacity is measured here.

An [idle polling check](p1i_wire/poll.csv) timed 64 consecutive calls to `Transport::poll(1)` and then 64 to `poll(2)` on a fresh loopback listener with no peers. Each call returned no events. On this machine the requested 1 and 2 ms waits took 11.05 and 13.09 ms at p50, 16.04 and 18.52 ms at p95. These waits merit separate investigation. They do not isolate the cause of the application latency.

## Reproduction

The regional build uses `1e4cb86`, with its encoder cache keyed by revision and periodic socket polling before transport wakeups. Windows 10 Pro x64, Ryzen 7 7800X3D, LLVM-MinGW Clang 23.1.8, Release, C++20, seed 3701. With `SPATIAL_CLEARING` enabled, run the following from the repository root after configuring a Release build.

```powershell
cmake --build build --target regional_session_bench
.\build\regional_session_bench.exe | Set-Content -Encoding ascii regional.csv
```

The probe writes one CSV row per requested physical step to stdout and the final server byte count to stderr. A nonzero exit invalidates the run. To repeat the older protocol, use the same probe source and CMake target linked with `shared_session` in an isolated checkout of `6e98bf1`. The measured control used its frozen headers and Release libraries. Both paths use the same loopback driver and seed.

Three fresh runs of each build, global first. Per-run byte means divide summed bytes by steps or completed frames. Timing percentiles use nearest rank. The table takes the median of each statistic across three runs and computes savings from median byte totals. Raw traces are [global 1](p1i_wire/global1.csv), [2](p1i_wire/global2.csv), [3](p1i_wire/global3.csv) and [regional 1](p1i_wire/regional1.csv), [2](p1i_wire/regional2.csv), [3](p1i_wire/regional3.csv).
