# C3 · Sharing observations across readers

28 December 2026, following `0bc24fe` · [Profile](../../docs/todo/Chunk_x_Chunk_AoI_Profile.md) · [Fixture](../../examples/observation.hpp) · [Checks](../../tests/observation.cpp) · [Driver](../observation.cpp) · [96 measured histories](2026-12-28-observation.csv)

**Retain the shared version-vector experiment for clustered readers.** For 64 readers looking at the same 800 records, preparation and delivery together took 11.97 µs per opportunity versus 28.42 µs with shared dirty sources. For 64 disjoint views the dirty control won, 53.12 versus 63.77 µs. After an observation gap it resumed with fewer copies. Keep direct and dirty controls. These are serial, in-process comparisons. They establish neither network throughput nor player capacity.

## What is shared

The question is whether sharing a stationary region's selected source versions and compatible transitions saves work **after** we already share prepared source bodies. All four paths share sparse address lookup for the requested centres, skip an unchanged world and unchanged view, and replace only changed source pages when the previous view remains usable.

| Path | Work per publication opportunity |
|---|---|
| Direct | Each reader queries current versions, reconciles with its last applied vector and prepares the required records independently. |
| Dirty | Same selection and reconciliation. Prepare each changed source body on first demand and reuse it across readers until another change. |
| Regional | Also share version selection per centre and appearance profile. Each reader retains its confirmed selection and builds its own transition. |
| Vector | Also share the prepared transition between identical old and new selections. Keep four opportunities of region history. A reader retains a weak reference to confirmed knowledge. |

Each source is a 16 m horizontal square with signed, half-open bounds. The fixture knows the entire selected area, including empty cells. It has no unavailable or streamed sources. Each occupied source holds at most 1,024 transforms. The synthetic producer supplies unique lifetime IDs, revisions, XYZ positions and appearance references. A move updates both memberships before a publication opportunity. Recreating an empty source assigns a fresh version. Switching region or profile sends a complete view, including empty slots. The two public profiles either include appearance or zero that field before sharing.

Each reader may hold one unanswered offer. Later requests wait. Delivery checks the offer, reserves space, copies the actual records and only then advances the reader's cursor. Delayed offers keep their immutable bodies. An expired vector triggers a complete baseline at the current accepted cut. This covers **replaceable state**. An entity that appears and disappears between samples need not be seen. Durable events, permissions, ID reuse, concurrent writers, independent ring clocks, byte-budget enforcement, transport and recovery of ordered event streams remain open. The [SpatialLab guide](../../docs/research/SpatialLab.md) led to read-only checks of EF.4C, its results, `Observation.cs` and `Survey.cs` for the distinction between holding an old sample and claiming it is current. Independent implementation here.

## Measurements

Windows x64, Ryzen 7 7800X3D, LLVM-MinGW Clang 23.1.8, C++20 Release `-O3`. Each case starts with an untimed direct reference run, then three measured runs per path with rotating order. Each run begins cold and covers 128 opportunities. The table gives medians of run means in µs, including the first delivery, cleanup and two full change bursts. The CSV also records nearest-rank median, p95, p99, maximum and individual intervention times. This host was shared during development. Differences under a microsecond offer little basis for selection.

| 5 × 5 workload | Records | Direct | Dirty | Regional | Vector |
|---|---:|---:|---:|---:|---:|
| One reader | 800 | 1.15 | 1.21 | 1.18 | 1.12 |
| 64 at one centre | 800 | 53.15 | 28.42 | 19.67 | 11.97 |
| 64 across nine overlapping centres | 1,568 | 45.60 | 24.99 | 19.85 | 15.86 |
| 64 disjoint centres | 12,800 | 54.78 | 53.12 | 57.67 | 63.77 |
| 64 at one centre, only five occupied sources | 10 | 19.60 | 14.99 | 9.34 | 3.63 |
| 64 at rest, no writes or bursts | 800 | 3.41 | 4.58 | 5.01 | 1.79 |
| 64 moving, mixed profiles, rates and delays | 2,240 | 58.73 | 30.48 | 29.66 | 19.47 |
| 64 with a common eight-opportunity gap | 800 | 37.92 | 19.82 | 15.28 | 11.56 |

Initial Y uses GEO1 seed 3701 surface height at each source centre. Subsequent transforms are scripted. One record changes per ordinary opportunity, 64 for disjoint views. All change at opportunities 32 and 96 except in the quiet case. Setup, synthetic input changes and request scheduling are outside the table. The CSV separates setup and source updates. In the quiet case all paths skipped 8,128 requests and had a 0.6 µs median tick. Cold initialization of reader storage dominates its means.

For the common centre, component medians in µs per opportunity follow. Preparation traverses changed slots, constructs typed bodies and binds them into the plan. Publication includes those phases, offer assignment and temporary cleanup. Delivery includes copying into individual reader storage and releasing the offer. The last column measures a full burst with delivery at opportunity 32. Component medians need not add up.

| Path | Region and selection | Reconcile | Prepare | Whole publication | Delivery | Burst |
|---|---:|---:|---:|---:|---:|---:|
| Direct | 5.59 | 7.13 | 23.36 | 37.95 | 14.49 | 1,144.9 |
| Dirty | 5.63 | 7.01 | 0.61 | 14.20 | 12.99 | 106.5 |
| Regional | 1.17 | 6.44 | 0.53 | 9.07 | 10.47 | 98.3 |
| Vector | 1.15 | 1.89 | 0.28 | 4.10 | 7.88 | 68.8 |

Direct prepared 409,600 records. All shared paths prepared 6,400. Vector built 128 plans versus 8,192 for dirty and regional. All four still copied 409,600 records to readers. During the second burst, immediately before delivery, all four held 2,503,680 tracked reader bytes. Additional tracked bytes follow.

| Path | Live selections | Prepared bodies | Pending plans |
|---|---:|---:|---:|
| Direct | 30,720 | 2,496,000 | 51,712 |
| Dirty | 30,720 | 39,000 | 51,712 |
| Regional | 480 | 39,000 | 51,712 |
| Vector | 960 | 39,000 | 808 |

This diagnostic counts shared buffers once and includes allocated vector capacity. It excludes producer rows, scratch space, map links, pointer control blocks and allocator overhead. It samples one instant outside timers. The memory cost of readers still scales with their number and retained capacities. In disjoint views vector and dirty both built 8,192 plans and held 652,800 prepared bytes. Vector kept 61,440 selection bytes versus 30,720 for dirty.

**Recovery changed the result.** At opportunity 65 after skipping 57–64, vector had lost all 64 old cursors. Rebuilding full views cost 68.9 µs versus 51.8 dirty and 44.1 regional. Vector copied 32,768 additional records over the run. Travelling readers moved between adjacent areas, jumped 512 m and returned, changed profile and switched from sampling every fourth opportunity to every second. Eight readers could apply only every seventh opportunity until the final flush. All paths blocked 232 requests and applied 2,888 offers. Vector had 952 expired cursors and copied 1,311,828 records versus 1,045,615 dirty. Its run means ranged from 19.35 to 27.07 µs. Compare longer histories and overlap-preserving moves before choosing a retention policy.

## Correctness and scope

[F-08, F-25, F-34 and F-37](../../docs/Verification_and_Benchmarking.md) motivate these bounded checks. The benchmark compared ordered digests of every applied slot, profile, receipt and transform every opportunity with the direct control. The independent test filters the full producer roster by world coordinates for 1 × 1, 5 × 5 and 9 × 9 views. It checks the slot, identity, revision and all fields after each delayed or immediate application, including signed seams, migrations, disappearing and new occupants, profile switches, oversize cells, stale inputs and wrong or repeated delivery IDs. It checks retained historical bodies and bounded retirement during repeated teleports.

In a separate C2 replay, zero, one and 64 observers matched **all 45 ACT1 checkpoints** across a shared support withdrawal, fall and return to rest. Only accepted positions feed the projection. Observation has no role in physical activation, residency or render visibility. No shared game, persistent replication or public engine interface was introduced.

Both `activation` and `observation` passed Release and a separate engine-only AddressSanitizer CTest run. An initial diagnostic mixing instrumented test objects with ordinary Release libraries reported a container overflow while relocating a vector of domains. Rebuilding the tests and **all** their libraries together with `-O1 -g -fsanitize=address -fno-omit-frame-pointer` passed without suppressions. Use a separate build tree with consistent instrumentation.

## C2 follow-through

[Earlier control](Activation.md) · [Additional tests](../../tests/activation.cpp) · [Staging driver](../activation_staging.cpp) · [Wake-only screen](2026-12-28-activation-screen.csv) · [Full comparison](2026-12-28-activation-staging.csv)

A four-beam deck moves 496 m onto a second supported group. A partial destination overlap rejects the staged falls and the clock. The corrected retry receives opposing impulses after a 375-unit interval and a swept arrival at the same owner. Nine visits produce eight evaluations. Four fall, four requalify, and intervening beams sleep. Retiring the journal during the fall preserves velocity. A separate branch removes a second geological support during the first cube's fall. Positions, velocities, impulses, impacts and losses agree with eager advancement. The moved deck affects both ends of one edit. Neither this nor the separate moving water workload demonstrates a nonlocal physical supply.

The [activation loop](../../engine/runtime/activation.cpp) reserves motion proposals for previously active owners. Would reserving every selected owner avoid costly vector growth on mass release? A short wake-only screen suggested 28.84 ms versus 30.30 ms current. The longer comparison failed to reproduce that saving. **Keep the existing reservation policy.** Reserving for 10,000 potential falls also requests about 4.16 MB for the proposal array even if every owner requalifies in place.

The driver qualifies 10,000 beams, then removes 1, 100 or 10,000 platforms, or republishes all supports unchanged. It checks 26 accepted 1/60 s steps, expected solves and impacts, physical time, total impulse and loss, and every final position and velocity along the fall. The timer covers `MaterialActivity::advance` alone. It excludes the terrain edit, independent water and save work measured in [C2](Activation.md). Four batches in current, presized, presized, current order give six values per configuration. The table uses the matched source link medians, in ms.

| All released | Current discovery | Current solve and stage | Current publish | Current whole | Presized whole |
|---|---:|---:|---:|---:|---:|
| Release | 2.354 | 23.678 | 4.489 | 29.65 | 31.62 |
| Falling, step 12 | 0.005 | 39.606 | 12.230 | 52.07 | 48.90 |
| Impact, step 24 | 0.005 | 67.465 | 18.757 | 87.97 | 85.46 |
| Requalify, step 25 | 0.006 | 6.537 | 1.480 | 8.29 | 7.99 |

Current impact ranged from 79.80 to 104.80 ms. With the current object linked from the normal archive, median impact was 82.79 ms versus 87.51 ms for presized. The capacity rule is identical during continuous motion. Treat the variation as noise. With all platforms retained, rechecking support cost 10.65 ms current versus 11.20 ms presized. No consequence was deferred.

Mass is already cached by [MovingMaterial](../../engine/simulation/motion/moving_material.cpp). The packet keeps one accepted fixed snapshot and drops proposal support references after solving. A stationary owner that loses its support can incur both the qualification query and a motion sweep. The sweeps cover different intervals and loads. Each staged mover copies its material owner, then the solver stages its motion map and placement edits. Publishing also updates the sleeping index and releases old state. The timers do not isolate individual allocations. Next compare staging only changing motion and placement while preserving rollback, held snapshots and the clock. ACT1 and GEO1 remain separate caller-coordinated saves. A moving support, delayed external input and an interrupted paired save would give a more useful transaction test than generalizing this fixture.

## Reproduce

Use the [Release build](../../README.md#build-and-play) from the repository root.

```powershell
cmake --build build --config Release --target activation_tests observation_tests observation_bench activation_staging_bench
ctest --test-dir build -R "^(activation|observation)$" --output-on-failure
.\build\observation_bench.exe
.\build\activation_staging_bench.exe
```

The CMake staging target uses the current archive. For the matched source comparison, compile both variants with the same Release compiler and libraries. Only an ignored build copy changes. The wake-only pilot stopped after step one and used the archive control.

```powershell
$cc = ((Get-Content build/CMakeCache.txt | Select-String '^CMAKE_CXX_COMPILER:').Line -split '=')[1]
$flags = '-Isrc','-Iexamples','-O3','-DNDEBUG','-Wall','-Wextra','-Wpedantic','-std=c++20','-static'
$libs = 'build/libdrift_fixture.a','build/libspatial_motion.a','build/libspatial_rigid_body.a',
        'build/libvalley_fixture.a','build/libspatial_environment.a','build/libspatial.a'
$code = Get-Content -Raw engine/runtime/activation.cpp
$code.Replace('changes.reserve(expected);',
  'if(policy==Policy::selective && !all) expected=work.size(); changes.reserve(expected);') |
  Set-Content -Encoding ASCII build/presize.cpp
& $cc @flags benchmarks/activation_staging.cpp engine/runtime/activation.cpp @libs -o build/current.exe
& $cc @flags benchmarks/activation_staging.cpp build/presize.cpp @libs -o build/presize.exe
foreach ($mode in 'current','presize','presize','current') {
    Write-Output $mode
    & ('.\build\'+$mode+'.exe')
}
```
