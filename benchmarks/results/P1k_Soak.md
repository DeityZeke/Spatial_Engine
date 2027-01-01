# P1k · Idle dedicated server and stalled embedded play

31 December 2026 · [Shared Riverlands](../../docs/Shared_Riverlands.md) · [Probe](../session_soak.cpp) · [Active trace](p1k_soak/active.csv) · [Replay checks](p1k_soak/checks.txt)

**The only client held physical step 61 while the owner advanced to 1,861.** On release the client installed step 1,861, the settled log, river state and pending command result in one 15 µs application. By then the sampled owner was at 1,863. The channel had replaced 599 unread observations. An unobserved replay matched the saved owner's 42,724 Terrain bytes exactly.

## Service and controls

One 60 Hz owner advances Riverlands seed 3701. The embedded client can skip replaceable 20 Hz observations. Command results must survive replacement and the owner must still perform one physical step per unpaused opportunity. This is a bounded [F-08](../../docs/Verification_and_Benchmarking.md) check with a stale view and recovery relevant to F-25 and F-34. It covers the direct channel only. TCP has its own 20 s application timeout.

1. Pause, pour 12,000 L, excavate the sill, shake the oak, chop it four times and return to the river. Verify each receipt and start the timed window after resume. The client steers its aim at a target 60 Hz with no translation.
2. One second after resume, request the river again. For 30 s leave the client copy and mailbox unread while the harness watches the owner's counters. On release, the first application must include the expected receipt and a serial at least as recent as the last sampled owner publication. Pause and save to a unique temporary slot after 120 s. Fail on a closed channel, refusal, rejection, stalled authority, lost physical advance, missing water or missing timber.
3. Stop the host and run a separate Terrain with the same initial idle advances and direct edits. Advance it without a scheduler, publications or client. At the last applied step before the hold and the first after it, compare water site, transfer number, collected and in-flight mass, every cell level and momentum, and timber identity, pose and settled state. Check the saved header and compare the entire final Terrain payload byte for byte. This tests observation independence at these points with the same physical solvers. It cannot establish solver accuracy, all intermediate state histories or general snapshot reclamation.

## Embedded measurements

The single run completed **7,200 physical advances in 120.004 s** with zero peak debt and no routine publications coalesced by the scheduler. Water remained active at every one-second sample. The client applied 1,801 of 2,400 publications. The channel replaced the rest during the hold. The client applied all 1,780 publications after recovery through the final sample.

| Measurement | Result |
|---|---|
| Client age outside hold, 5,357 samples | Median 1 step, p95 and p99 2 steps, maximum 3 steps |
| Clock offset over 7,149 samples | −30.27 to +6.82 ms, final −4.06 ms |
| Working set, first → recovery → last | 58.24 → 58.83 → 59.36 MiB |
| Private memory, first → recovery → last | 63.52 → 64.13 → 65.22 MiB |
| Process CPU time and cycles | 234.375 ms, 0.195% of one logical CPU, 2,701,299,844 cycles |
| Mean elapsed owner work from counter differences | 44.44 µs per tick and 13.62 µs per capture |

The first hold row and the release row are 30.006 s apart. Between those sample endpoints the owner advanced from step 62 to 1,863. The stale client still held step 61 until the first resumed application. The 15 µs timing covers just that application. The replay matched all 352 river cells and the log pose at steps 61 and 1,861. The timed interval began at physical step 2 and ended at 7,202. The subsequent pause and save captured step 7,203. The setup, save and replay are outside the timed interval.

Age is sampled owner physical step minus the displayed physical step after each poll, including polls that applied nothing. The counters and the mailbox are read separately, so a fresh observation can precede its metric update. The CSV phase and state describe the endpoint. Its nearest-rank age percentiles and maximum cover the interval since the prior row and can cross a phase boundary. The separate unheld statistics use all samples outside the hold, including release. The relative clock offset is elapsed owner ticks divided by 60 minus elapsed steady-clock time since the first measurement. It includes dispatch latency, the initial fractional tick and sampling jitter. Scheduler debt counts mandatory steps still due after dispatch. Zero reported debt allows ordinary late wakeups.

## Dedicated process with no connections

Two independent 65 s launches with an ephemeral loopback port and no administration. Both listened during initialization. The first positive tick report arrived 4.16 and 4.22 s after launch respectively, by which point process CPU had reached 3.375 and 3.313 s. The following windows run from the first positive tick report to the last report. Each contains 60 samples. The server reported equal physical and owner counts, zero peers, zero wire traffic, zero debt and zero peak debt throughout both windows.

| Run | Wall s | Steps | CPU ms | CPU, % of one logical CPU | Working set MiB, first → last | Private MiB, first → last | Relative offset ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| [Idle A](p1k_soak/idle.csv) | 60.684 | 3,641 | 15.625 | 0.026 | 50.72 → 50.70 | 52.77 → 52.72 | −0.67 |
| [Idle B](p1k_soak/idle-cycles.csv) | 60.509 | 3,630 | 109.375 | 0.181 | 48.18 → 48.15 | 52.77 → 52.71 | −9.00 |

Windows process CPU time moved in 15.625 ms increments. Idle A recorded just one increment. The repeat added a cycle counter and saw 475,042,008 process cycles, about 7.85 million/s. At these low levels the CPU-time readings vary substantially with accounting resolution and background load. Cycle counts also depend on clock frequency. Neither run supplies a stable per-tick CPU cost.

## Conditions and reproduction

Windows 10 Pro x64 build 19045, Ryzen 7 7800X3D, 16 logical CPUs, 32 GiB installed. LLVM-MinGW Clang 23.1.8, C++20, Release, `-O3 -DNDEBUG -static`. No affinity controls or load isolation. Other development work ran concurrently. Copied the existing `build` server, static libraries and headers at clean checkout `35bc24d` before the P1k implementation changes. Compiled the probe separately using the archived `regional_session_bench` link line. Excluded a preliminary probe that stopped polling after nine seconds. Its unsigned polling deadline could underflow on a missed sleep. Fixed the timer in the benchmark and reran from a fresh process. These measurements characterize the pre-P1k baseline.

Both workloads are headless. CPU and memory exclude other processes. Active process counters include both the owner and client plus sampling. CPU time has the same coarse resolution in both workloads. For instance the active run recorded 234 ms of process CPU while the owner recorded 320 ms of elapsed tick time. The latter includes any interruptions within ticks. Use the elapsed counters to study latency. Memory is sampled resident working set and private committed bytes divided by 1,048,576. These are short windows and cannot establish a long-term memory bound.

- Server SHA-256 `EAF2BA01CC71FA5FD566EFA80950F54226F543F5AAC0A1EBF30196A83018C54C`
- Session archive SHA-256 `0470BBBDB5C224DD4BED5F159A9E14BD89E0FB3EA77036736ED4BD316E8CC547`
- Probe executable SHA-256 `4393D42AFB84ED3C2F009D1CD5EF22780EB4E976B6B5D3494C77F7C420672D90`

The [five-second smoke test](p1k_soak/new-quick.csv) used a separate in-progress P1k build, executable SHA-256 `B72FEEF5D7B32557216FB3B4152A2485D3465DF7A64352BCB5A4D348E1679B0D`. Its [checks](p1k_soak/new-quick.txt) matched 26,020 Terrain bytes at step 304. Its timings are excluded above.

The [merged P1k repeat](p1k_soak/merged.csv) also ran for 120 seconds, overlapping play checks and compilation. The [replay](p1k_soak/merged.txt) matched at 61 and 1,861 and reproduced all 42,604 Terrain bytes at the saved step of 7,202. The owner advanced 7,199 steps between the first and last samples, with a final relative offset of −20.94 ms and zero recorded scheduler debt. The first installation after the hold took 18.8 µs, with 600 replaced observations. Unheld age remained one step at p50 and two at p95. Private bytes rose from 63.60 to 65.16 MiB. Each run compares against its own replay because the timing of the last pause can differ.

For an updated comparison build `spatial_server` and `session_soak_bench` in Release with `SPATIAL_CLEARING` enabled. From their output directory run the following in Windows PowerShell. Use fresh output paths. The optional `--quick` smoke test shortens the window to five seconds with a two-second hold.

```powershell
$p = Start-Process -FilePath .\session_soak_bench.exe -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput .\active.csv -RedirectStandardError .\checks.txt
if ($p.ExitCode -ne 0) { throw "Session failed" }
```

For idle A omit the cycle column, the `Add-Type` block and the cycle query. For idle B sample on receipt of each line from the server as below. Sampling and stdout buffering contribute to the timing uncertainty.

```powershell
$ErrorActionPreference = "Stop"
Add-Type -Namespace Probe -Name Kernel -MemberDefinition @"
    [System.Runtime.InteropServices.DllImport("kernel32.dll")]
    public static extern bool QueryProcessCycleTime(System.IntPtr h, out ulong cycles);
"@
$start = [System.Diagnostics.ProcessStartInfo]::new()
$start.FileName = (Resolve-Path ".\spatial_server.exe").Path
$start.Arguments = "--port 0 --save idle.srv --seconds 65"
$start.CreateNoWindow = $true
$start.UseShellExecute = $false
$start.RedirectStandardOutput = $true
$server = [System.Diagnostics.Process]::Start($start)
$watch = [System.Diagnostics.Stopwatch]::StartNew()
"elapsed_ms,cpu_ms,working_bytes,private_bytes,cycles,log" | Set-Content idle-cycles.csv -Encoding ascii
while ($null -ne ($line = $server.StandardOutput.ReadLine())) {
    $server.Refresh()
    [UInt64]$cycles = 0
    if (![Probe.Kernel]::QueryProcessCycleTime($server.Handle, [ref]$cycles)) { throw "Cycle count unavailable" }
    "$($watch.ElapsedMilliseconds),$($server.TotalProcessorTime.TotalMilliseconds),$($server.WorkingSet64),$($server.PrivateMemorySize64),$cycles,$line" | Add-Content idle-cycles.csv -Encoding ascii
}
$server.WaitForExit()
if ($server.ExitCode -ne 0) { throw "Server failed" }
```
