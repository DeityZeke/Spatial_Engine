# P1 · Causal scheduling evidence

31 December 2026 · [Interface](../../engine/runtime/causal_schedule.hpp) · [Dispatch](../../engine/runtime/causal_schedule.cpp) · [Fixtures](../../tests/causal_schedule.cpp) · [Raw timings](p1_schedule/results.txt)

**Use one scheduler per owner and group related work.** Schedule the physical owner, then use the existing support journal and activation logic to locate the bodies that need work. A heap entry per dormant body would spend memory on work the engine can already discover. Preserve manual advancement for comparisons.

## Contract and control

- The host supplies nondecreasing unsigned elapsed nanoseconds from an epoch. Each periodic stream uses phase plus the ceiling of the **absolute** occurrence times one billion times denominator divided by numerator. Numerator and denominator each range from 1 to one billion. Splitting quotient and remainder avoids long-run product overflow. The maximum unsigned value means no representable next appointment. Epoch rollover requires host intervention. Physical duration stays in the model's units.
- An indexed binary min-heap contains armed entries only. Register once before dispatch. Ties use registration order with replaceable work last. Mandatory callbacks run serially. Registration establishes order among due jobs. The caller remains responsible for input freshness, coupling, transaction validation and coherent publication. A signal lives in the host until the owner detaches it. Producers must never call the scheduler concurrently.
- Multiple wakes of one dirty event keep its earliest deadline. The owner keeps distinct commands and quantities in its own ledger. Re-dirtying an already serviced event within one pump retains a later wake, at least one nanosecond past the pump time. Use a mandatory periodic stream for work required at **every** catch-up step. Event handles are process-local. Reset and fresh construction invalidate old handles. Cancelling a physical stream is prohibited. A callback failure stops dispatch until reset. The host must recover model state before resuming.
- The defaults permit four catch-up steps **per stream** and 64 total callback opportunities per pump. Reaching the oldest stream's cap blocks later work until the next pump. Debt counts outstanding mandatory periodic steps. A caller may supply a time budget checked before starting optional work. This cannot preempt a running callback. Late counts compare the supplied pump time with the logical deadline. They exclude in-pump execution latency.
- A simulated one-second stall at 60 Hz executes four steps and reports 56 owed. Repeated pumps at the same time retire all 60 before the last 20 Hz snapshot. Nineteen snapshots coalesce. A further second with zero optional budget suppresses all 20 observations and preserves all 60 steps. Scripted jumps of 40 years at 7.5, 10, 20, 30, 50, 60 and 120 Hz hit the exact expected deadline and count. These test integer arithmetic through replaceable streams.
- [F-23](../../docs/Verification_and_Benchmarking.md) uses a 60 Hz producer, a one-second consumer and a 7.5 Hz observer. Start and stop callbacks at 200 and 400 ms change input after their respective integration steps. The consumer receives exactly 1,600 J once despite both endpoint powers being zero. A separate fixture rejects obsolete [evidence](../../engine/spatial/evidence.hpp), a wake from another schedule and a wake from a retired generation.

## Headless measurements

Windows x64, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, C++20, O3, static link. Run the causal schedule test executable with `--bench` to include the larger workloads. The standalone build linked spatial_motion, spatial_rigid_body, spatial_environment and spatial. Single local samples during development, unpinned. Treat elapsed costs as indicative.

One scripted hour with 216,000 physical deadlines at 60 Hz, two invalidations per step and a 20 Hz observer executed 504,000 callbacks. The run retained 216,000 dirty deliveries and 72,000 publications, merged 216,000 redundant wakes, ended with zero debt and averaged **0.038 µs per physical step** including dispatch and trivial callback bodies. Peak armed depth was three. Entry and index vector capacities stayed at 488 bytes combined, excluding callable captures, object header and allocator overhead.

| 10,000 sleeping [assemblies](../../engine/runtime/activation.hpp) | Manual | Scheduled | Discovery | Solve | Publication |
| --- | ---: | ---: | ---: | ---: | ---: |
| One loses support | 13.7 µs | 10.3 µs | 0.4 µs | 3.1 µs | 4.8 µs |
| All lose support | 25.97 ms | 29.42 ms | 1.43 ms | 23.08 ms | 4.71 ms |

Both paths remove one support and advance one mechanical step after confirming a dormant step evaluates zero owners. The scheduled path includes a removal event, 60 Hz mandatory advance and dirty delivery. Every position, velocity, revision and physical clock matched the manual control. The 9,999 unaffected bodies stayed unevaluated in the small edit. Manual ran first. The differences between these single observations cannot isolate dispatch overhead. Simultaneous activation exceeds a 60 Hz frame budget on both paths.

## Dispatch experiments

A one-second deterministic replay delivered nine commands and preserved 60 physical commits. Probing every microsecond used 1,000,001 opportunities. Periodic probes or sleeping solely for physical deadlines used 61 and waited up to 16.67 ms for command discovery. Waking for input **and** deadlines used 70 with no imposed delay. Dormant signal-driven replay used 11 probes including start and end. The pure deadline sleeper discovered all commands only at the end when dormant. This measures scheduling policy. OS wake latency, blocking costs and socket processing require host measurements.

For 10,000 timers across 1,024 discrete slots with 20% cancelled, a full scan cost 4.43 ms, direct buckets 0.30 ms and the indexed heap 1.74 ms including registration, cancellation and expiry. Simultaneous expiry cost 4.40, 0.095 and 1.39 ms respectively. The ordered outputs matched. Buckets use a known finite horizon and tombstones. The heap accepts arbitrary dates and immediate removal, at 1,966,080 bytes of entry and index capacity in this run. Prefer direct batching for a homogeneous finite set. The runtime uses the general queue for a small number of heterogeneous streams. Hierarchical wheels remain untested.

3,000 independently phaseable one-second maintenance jobs ran 20 times each. Every strategy produced identical final arrays. Sampling at 60 Hz gave 1,200 opportunities. The initial offset may change by up to 59/60 second. Subsequent rounding lag stayed within 1 ns.

| Phase choice | Peak jobs | Mean µs | P95 µs | P99 µs | Maximum µs |
| --- | ---: | ---: | ---: | ---: | ---: |
| Synchronized | 3,000 | 3.26 | 0.1 | 196.5 | 204.4 |
| ID modulo 60 | 50 | 4.45 | 4.3 | 29.2 | 30.1 |
| Stable hash | 69 | 4.70 | 6.0 | 6.8 | 12.0 |
| Greedy estimated cost | 87 | 4.61 | 7.3 | 7.6 | 11.0 |

Every sixtieth job was expensive, exposing correlation with ID modulo. Spreading independent deadlines lowered spikes at higher mean cost. Preserve real simultaneous physical events.

On a synthetic 32-round integer kernel with prebuilt activity, a sorted list won at one and 32 active records. At 512, one persistent worker plus the owner with static halves and a barrier took 5.08 µs versus 8.96 µs serial. At 10,000, the pair took 124.6 µs versus 167.7 µs serial. Outputs matched dense and [bitmask](../../engine/spatial/activity_mask.hpp) controls for all six densities. The split timing includes the first synchronization. Neither discovery nor list construction is timed. No general parallel threshold follows. Keep physical callbacks serial until measured owner workloads justify partitioning.

## Comparative reading and limits

- UltraSim at `1ec876c1235db53a66ea4e77fb2f2af146b2a9b3` separates [cadences](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Docs/Plans/PF3_CADENCE_PERFORMANCE_POLICY.md), [world time](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Server/Runtime/WorldClock.cs) and [compiled systems](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Kernels/ECS/Systems/SystemScheduler.cs). The [scheduler notes](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Kernels/ECS/SCHEDULER.md) informed the distinction between ordering and fresh input. We could not confirm a general reuse license.
- RunUO at `71b2794f12eb6f948b1c5598ae8b350401a22d4d` illustrates [signal-driven dispatch](https://github.com/runuo/runuo/blob/71b2794f12eb6f948b1c5598ae8b350401a22d4d/Server/Main.cs), [timer slices](https://github.com/runuo/runuo/blob/71b2794f12eb6f948b1c5598ae8b350401a22d4d/Server/Timer.cs) and [queue exchange](https://github.com/runuo/runuo/blob/71b2794f12eb6f948b1c5598ae8b350401a22d4d/Server/Network/MessagePump.cs). The repository carries [GPL v2](https://github.com/runuo/runuo/blob/71b2794f12eb6f948b1c5598ae8b350401a22d4d/LICENSE) and Timer.cs states GPL v2 or later. Both sources served as concept references only. No code, assets or runtime dependencies were imported.
- P1 does not compile resource-conflict graphs, estimate historical costs, persist transient appointments or provide a general worker pool. Hosts must reconstruct appointments from durable obligations. These measurements leave broad water, air and mechanism scheduling, worker utilization, live multiplayer staleness and GPU contention to integration studies.
