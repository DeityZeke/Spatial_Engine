# C3 qualification measurements

31 December 2026 · [Implementation and gaps](../../../docs/Consolidation_Report.md) · [Application checks](ui/README.md) · [Historical P2e](../P2_GPU_Visibility.md) · [P1k](../P1k_Burst.md)

Windows x64, Ryzen 7 7800X3D, GeForce RTX 4070 Ti SUPER, pinned LLVM-MinGW Clang 23.1.8, Ninja Release. The controls are the pre-migration Release binaries from the clean P2e checkout. The candidates use the same machine, compiler family, seed and route. These are short single-machine development measurements. CPU compilation and desktop checks overlapped portions of the server trials. The first timing pair was separated by other development work. The second pair ran back-to-back. The results support correctness comparisons and identify costs worth repeating under isolated conditions. They do not establish statistically significant improvements or deployment capacity.

The paired timings and standalone host benchmarks were collected during consolidation, before the last 29 stations and menu details were added. They did not run those stations. The renderer comparison was repeated with all 137 stations compiled in. [Release, core and focused Debug results](verification.txt) list the individual checks. The [preview-free server](manual.txt) advanced 72,000 intervals with no active work. Its elapsed time does not measure a busy world.

## Presentation

The original grid Terrain route and its new in-process equivalent use seed 3701, uncapped immediate presentation, the normal renderer, 22 phases and 1,308 frames. Frame identity checks and photo readback run separately from timings. The 137-station executable matched [all frame hashes](verified-frames.csv) and [all 24 PPM digests](photos.sha256) using [compare_riverlands.ps1](../../../scripts/compare_riverlands.ps1) with -AllFrames and -Photos. Both checkpoints matched, 13,904 bytes at checksum 2933454798 and 34,052 bytes at 2342353703. This is the deterministic survey renderer control. Actual shared sessions use a different shader variant, camera markers, instruments, a running authority and asynchronous delivery.

Each phase excludes its first four frames from warm quantiles. The pooled movement subset is the turn phases plus flight, reverse, fall and spill, 856 samples. Times are milliseconds. Frame time is the application's total_ms, which includes its draw and waits. It is not a monitor scan-out measurement.

| Capture | Startup | Moving GPU p50 / p95 | Moving frame p50 / p95 / p99 / max |
|---|---:|---:|---:|
| [Control A](old.csv) | [2855](old.txt) | 8.50 / 11.07 | 9.36 / 11.97 / 12.91 / 14.64 |
| [Candidate A](packed.csv) | [1311](packed.txt) | 9.06 / 11.60 | 9.96 / 12.69 / 13.45 / 16.30 |
| [Control B](old2.csv) | [2696](old2.txt) | 9.04 / 11.62 | 9.92 / 12.60 / 13.71 / 15.00 |
| [Candidate B](packed2.csv) | [1289](packed2.txt) | 9.01 / 11.57 | 9.92 / 12.44 / 13.70 / 15.42 |

[Pair A](paired.csv) and [pair B](paired2.csv) include cold transitions, all per-scene medians and tails, uploads, allocation, hits, preparation counts and skipped candidates. Both sides had 353 colour hits among 1,220 warm frames. In B, stationary canopy recorded 24 hits on each side, GPU medians 0.0193 and 0.0196 ms, frame medians 0.483 and 0.490 ms and p95 0.705 and 0.823 ms. Watch had 56 hits, frame medians 0.540 and 0.538 ms and p95 0.872 and 1.028 ms. Flight p95 increased from 13.34 to 13.58 ms. Render allocation in this route stayed at 99,400,432 bytes. This excludes CPU memory, driver caches and server state.

The first moving run regressed. The repeat largely matched. There is no demonstrated moving speedup or general 120 Hz result. A warm median above 8.33 ms leaves too little budget for that target. These runs retain the earlier unsuccessful tree filtering variants as optional experiments.

[Forest pack comparison](forest.txt) loaded and validated 38,604,116 bytes in 49.55 ms. Regeneration plus exact comparison took 1423.83 ms. First process use is included in each route startup. Disk caches were not flushed. The complete generator and the read path produced identical reports and 9,650,850 words. The cold path still has to create placements, upload device resources and prepare terrain. Moving preparation to build time adds an artifact and transient read storage. Rejection falls back to runtime generation.

## Simulation, delivery and regional return

The table compares old and final binaries. The control used wire 3 and the candidate used wire 4. TCP totals depend on heartbeat and acknowledgement timing. Burst durations and steps vary. The publication microbenchmarks include reconstruction but exclude drawing.

| Workload | Control | C3 |
|---|---:|---:|
| Active river and leaves, no reader, tick p50 / p95 µs | [11.7 / 24.7](control/observers.csv) | [11.5 / 24.1](candidate/observers.csv) |
| Idle, no reader, tick p50 / p95 µs | 0.1 / 0.2 | 0.2 / 0.2 |
| 16 together, shared plan, publish / apply-all p50 µs | 2.5 / 20.9 | 2.5 / 21.4 |
| Same readers, delivery-all p95 µs | 38.5 | 37.5 |
| 128 stems with leaves and logs, regional mean capture / decode µs | [247.67 / 1137.03](control/timber.csv) | [231.28 / 1090.53](candidate/timber.csv) |
| Two TCP readers, 304 steps, final sampled outbound counter B | [1,170,911](control/regional.csv) | [1,093,403](candidate/regional.csv) |
| Both away, 48 rows, mean capture µs | 10.57 | 6.58 |
| 8-reader burst peak queued B | [80,960](control/burst8.csv) | [80,992](candidate/burst8.csv) |
| 16-reader burst peak queued B | [179,904](control/burst16.csv) | [179,968](candidate/burst16.csv) |
| Held reader, last sampled private / working B | [67,588,096 / 61,915,136](control/soak.csv) | [68,608,000 / 62,676,992](candidate/soak.csv) |

Both active no-reader runs and shared-plan variants ended at checksum 55252670. Idle ended at 828514397. All regional river checksums agreed by step. The 62,298,288-byte timber checkpoint streams shared SHA-256 A5A8E815E479DF0CF04F8ADE02EF76A8784EDE330AD8CAEE60712B8CBBAFBE79. Peak scheduler debt in both bursts was zero. The 8 and 16 reader runs ended at steps 184 and 184 in the control and 187 and 186 in C3. Reported total server transmissions including barriers were 2,914,223 and 3,048,287 bytes for eight peers. C3 sent 6,162,529 bytes for sixteen. Per-phase files omit some setup and teardown bytes. The five-second soak exercised a two-second hold, replacement and recovery. Longer reader stalls remain a separate test.

[Settled litter](litter.csv) compares alternating full and incremental capture of the same changing source on the build with retained pages. Sixty-four oaks supplied 1,088 settled groups. One further release brought the total to 1,105 in 44 pages. Thirty paired updates matched every page and the field clock. Capture p50 / p95 was 29.5 / 40.5 µs for regrouping and 2.5 / 4.6 µs with settled page prefixes. This advantage depends on a previously settled interval. It does not characterize the simultaneous 128-stem release or end-to-end frame rate.

[Two-client dedicated](new-dedicated.txt) and [listen](new-listen.txt) traces include OS working sets and private bytes at a station, guest refusal, reload, return and disconnect. A listen host includes the server in the first process. These counters cannot be summed as unique resident memory. Both the [dedicated](final-dedicated.txt) and [listen](final-listen.txt) runs passed again with 137 stations. [Vulkan game frames](pair/wheel.png) and [return after reload](pair/restored.png) provide visual evidence. [Desktop resize](Resize.txt) and [survey image replay](SurveyResize.txt) cover both profiles. [Dedicated imports](imports.txt) exclude Vulkan and window libraries. [Four prior saves](legacy.txt) were loaded from copies. Exact v1 re-save checks are now automated.

## Reproduction

Build the standard Release configuration. From a developer shell with its CMake and Ninja available, use fresh output directories. Each server study expects a new timber.dat. Run the same protocol against an independently built control with its corresponding historical target names.

```powershell
cmake --build build-unified --target regional_session_bench region_burst_bench session_soak_bench shared_observer_bench timber_session_bench litter_delivery_bench
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File scripts/c3_measure.ps1 -Build build-unified -Output out/run-c3 -Observers
.\build-unified\litter_delivery_bench.exe
```

For each presentation run put the executable, compiled shaders and matching forest.asl when available in a new folder. Set SPATIAL_REGION_SEED=3701, SPATIAL_PRESENT=immediate, SPATIAL_FPS=0, SPATIAL_STARTUP=1, SPATIAL_ROUTE_MOTION=1 and a fresh SPATIAL_SAVE_DIR. Invoke `A_Simple_Little_World.exe --riverlands-study`. For the independent verification pass add SPATIAL_ROUTE_VERIFY=1 and SPATIAL_ROUTE_PHOTOS=1 and compare the two route-grid directories. Keep the captures out of timing runs. The application can also produce interactive profiles with F3 and F4.

The combined graphical runs are functional checks. They do not substitute for controlled GPU, CPU and memory comparisons during simultaneous moving clients, overloaded station mixes and save recovery. A matched embedded, listen and dedicated frame-time campaign with those interactions remains open.
