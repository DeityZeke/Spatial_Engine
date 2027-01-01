# C3g laboratory advancement

The eight active stations took **315.75 µs per interval with the reviewed path and 279.77 µs with the selected path**. The selected path won all eight paired rounds. It reduced ordinary allocation requests by 19.5% and requested bytes by 22.7%. Peak live allocation growth rose by 33,864 bytes. A rejected action that actually needs reconstruction remains expensive.

This is a single-threaded headless measurement at the [Laboratory](../../../../game/laboratories/stations.cpp) boundary. The eight stations are independent, armed at once and advanced in sequence. Terrain, normal Riverlands activity, network delivery, observers and rendering are outside this timer.

## Decision and evidence

Before changing either transaction mechanism, the [initial timing runs](initial-timing.csv) and [initial allocation census](initial-alloc.csv) exercised the station code from `e0d127e18cac3cbaf513520b0abb1c69fda38d13` in the working tree. The benchmark and its build targets were new. Over 228 intervals the air station requested 190,426,696 bytes against 114,009,996 in the direct solver. The clock with 512 commands requested 16,383 bytes per interval to protect a 4,116-byte recipe. A single reconstruction requested 1,060,176 bytes in 513 calls even at zero elapsed ticks. Those results motivated three changes.

1. Stage the active native type locally and require nonthrowing move assignment after all checks. Skip staging when the air or heat owner is between appointments. Heat retains its own clock. Its scheduling helper consumes only a paused or inert tick. The arm, hold and save semantics stay the same.
2. Keep one live writer per [RPL1 trial](../../../../game/laboratories/replay_station.cpp). Before changing the solver, retain the accepted tick and length of the append-only input history. On error, restore the tick, remove a possible last event and quarantine the solver. Inspection and saving can still use the last accepted state. The next operation requiring the solver rebuilds it from that prefix. Another allocation failure during recovery leaves that same prefix available. A failed tick holds the station until reset.
3. Reserve the validated event count once on restore. Grow new command storage geometrically before model mutation, up to 512 events. Both paths in the paired run share this storage change. The initial files retain the original growth behaviour.

The reviewed control remains selectable with `Laboratory::Advancement::reviewed`. It allocates and copies a native state or serializes the full replay recipe before each tick. The default is `staged`. Only isolated lab fixtures use this policy. Coupled production installations need transaction boundaries covering all exchanging participants.

## Paired advancement

[Timing rows](paired-timing.csv) and [allocation rows](paired-alloc.csv) come from separate executables. Each timing entry below is in microseconds. Mean, P50, P95 and P99 are medians of eight per-round statistics. Max is the largest individual interval across all rounds. Within a round percentiles use nearest rank. Time windows can round to zero at the observed 100 ns timer granularity. Allocation counts and requested bytes cover a full 228-interval window. Prewarming, arming, history construction, the final save and checking are outside the window.

| Work | Path | Mean | P50 | P95 | P99 | Max | Calls | Requested bytes |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Eight active | Reviewed | 315.75 | 104.30 | 845.45 | 965.35 | 1,214.20 | 623,076 | 237,277,392 |
| Eight active | Staged | 279.77 | 52.80 | 842.80 | 908.15 | 1,074.00 | 501,448 | 183,361,464 |
| Air | Reviewed | 182.74 | 41.85 | 574.95 | 654.15 | 959.50 | 521,490 | 190,426,696 |
| Air | Staged | 155.91 | 0.10 | 566.00 | 631.05 | 850.50 | 409,994 | 143,485,352 |
| Heat | Reviewed | 40.84 | 2.00 | 120.40 | 127.20 | 328.20 | 9,576 | 4,559,008 |
| Heat | Staged | 39.47 | 0.10 | 119.70 | 122.35 | 182.00 | 4,688 | 2,618,208 |
| Wheel | Reviewed | 2.12 | 2.20 | 2.40 | 2.80 | 4.70 | 684 | 2,757,888 |
| Wheel | Staged | 2.07 | 2.20 | 2.35 | 2.65 | 4.50 | 456 | 1,969,920 |
| Delivery events | Reviewed | 4.50 | 0.50 | 16.10 | 20.65 | 30.20 | 4,652 | 308,172 |
| Delivery events | Staged | 4.18 | 0.30 | 15.75 | 18.95 | 31.60 | 3,284 | 293,808 |

The combined trace arms pendulum, delayed wheel, heat, three air models at one site, range, valley, air delivery events and the tower and case clocks with 256 profile toggles. Mixed round means ranged from 312.25 to 345.64 µs reviewed and 276.98 to 286.96 µs staged. The peak increase over the initial live allocation count in bytes was 2,001,422 reviewed and 2,035,286 staged. Both ended 787,284 bytes above the starting live total. Due work still drives the tails. Range and valley means moved less than 1%. The idle loop allocated nothing with either path.

## Copy cost, traffic and retained work

The [driver](../../../lab_transactions.cpp) also copies the warm owner in isolation and separately advances the direct numerical owner with the same 60 Hz inputs. Copy rows repeatedly construct and destroy a copy at tick 12. Direct means cover ticks 13 through 240. Values below describe this particular warm state. Deep storage grows during the run.

| Owner | Body bytes | Nested requests per copy | Nested bytes per copy | Mean copy µs | Mean direct tick µs |
|---|---:|---:|---:|---:|---:|
| Wheel | 624 | 1 | 4,320 | 0.10 | 1.91 |
| Heat | 440 | 8 | 1,560 | 0.29 | 38.73 |
| Air | 3,360 | 264 | 158,693 | 12.18 | 125.83 |

The reviewed native path additionally requests a 3,456-byte outer state per tick even for the pendulum. The staged path retains copies for due ticks, including the wheel whose solver also prepares an internal candidate. The station must still be able to reject an invalid readout after a solver returns. For heat and air only 76 of the 228 ticks require a full native candidate. The delayed wheel's 4,320-byte queue is copied once by the direct solver and twice by both station paths.

The counters cover requested ordinary scalar and array C++ allocations. They exclude allocator headers, aligned allocation, direct C calls and stack use. Body sizes are `sizeof` values. The benchmark measures allocation traffic and encoded data sizes. It has no hardware cache-line or DRAM bandwidth counters. For example, the reviewed full clock recipe writes 938,448 logical payload bytes over 228 ticks and visits 937,536 bytes for checksums, before vector growth. The selected path eliminates those routine encodes.

[Independent checks](../../../../tests/lab_transactions.cpp) compared every delivery-event reading with an uninterrupted single writer through the full 240-tick horizon. A deliberate second writer forces [SharedAir](../../../../engine/simulation/air/shared_air.cpp) to rebuild derived scheduling state. The [measured counters](transactions.txt) recorded 3,135 mix owners for the live path and 1,816 for repeated copying, both with 5,873 owner crossings. Total energy and smoke matched within the tested tolerances. Copying this solver would change visible work diagnostics. The counters alone do not establish a speed advantage.

## Recipe history and recovery

These are median round means in µs. Each history contains an even number of accepted profile toggles at tick zero, preserving the clock's final configuration. The checkpoint column encodes the owner at tick 240. Restore includes construction and replacement. Each row covers 228 calls to advance or encode and 100 calls to restore per round.

| Commands | RPL1 bytes | Reviewed tick | Staged tick | Checkpoint | Restore at 0 ticks | Restore at 240 ticks |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | 20 | 0.87 | 0.64 | 0.25 | 0.24 | 147.17 |
| 32 | 276 | 1.47 | 0.63 | 0.84 | 0.75 | 148.72 |
| 256 | 2,068 | 4.94 | 0.63 | 4.29 | 4.07 | 150.19 |
| 512 | 4,116 | 8.77 | 0.63 | 8.10 | 7.85 | 155.16 |

At 512 events the staged solver requested zero allocations per normal tick against 14 for the reviewed path. A restore after preallocation requests 13,656 bytes in two calls. Elapsed numerical work still dominates long reconstruction. A rejected command at the hard limit plus hold and resume took 89.43 µs reviewed and under 0.1 µs staged. Rejecting a second pending air pulse at tick 120 plus hold and resume cost 286.36 and 285.26 µs respectively. This second case forces reconstruction in both paths, including the first operation needing the solver after a deferred failure. Longer histories and other model horizons can be much more expensive.

## Checks and reproduction

The focused tests compare the exact sparse save, steps, flags and eight readings across all 137 stations, including a control attempted during the run and extra inspections. Direct wheel, heat, air and replay payloads are checked at selected intervals through tick 240. Fault injection denies the first, middle and last ordinary allocation of selected wheel, heat and delivery-event ticks. The prior payload stays available, another station progresses, and the failure survives reload. Additional cases deny event growth and reconstruction, exhaust 512 events and reject a pulse before and after prior numerical work. These tests sample failure points. They do not prove arbitrary numerical or system failures safe.

The machine ran Windows 10 Pro 19045 x64 on a Ryzen 7 7800X3D, eight cores and 16 logical processors. The build used LLVM-MinGW Clang 23.1.8, Ninja, Release `-O3 -DNDEBUG`, preview disabled, on 2027-01-01 local time. The process had no affinity lock. Background activity and timer granularity limit comparisons near the noise floor. The paired driver alternates execution order by round and rejects mismatched station save bytes. The historical initial files contain two timing rounds and one census, captured before the implementation edit. They omit the later body-size column and refusal probes.

With matching compiler and build tools on PATH, run from the repository root.

```powershell
cmake -S . -B build-c3g-labs -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release -DSPATIAL_PREVIEW=OFF
cmake --build build-c3g-labs --parallel 4 --target lab_transactions_bench lab_allocations_bench lab_transactions_tests shared_stations_tests replay_station_tests land_sites_tests geometry_sites_tests air_drive_sites_tests
ctest --test-dir build-c3g-labs --output-on-failure -R '^(shared_stations|replay_station|air_drive_sites|land_sites|geometry_sites|lab_transactions)$'
.\build-c3g-labs\lab_transactions_bench.exe 8 | Set-Content -Encoding ASCII paired-timing.csv
.\build-c3g-labs\lab_allocations_bench.exe | Set-Content -Encoding ASCII paired-alloc.csv
```

The timing binary leaves allocation columns zero. The separate census binary omits timing. The CSV field `peak_delta` measures maximum additional live requested bytes over the beginning of each window. `live_delta` is the signed difference at its end. `largest` records the largest single request and `body_bytes` is populated for direct and copy controls. Divide `total_ns` by `n` for each round's mean.
