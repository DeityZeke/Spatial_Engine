# P1k · Falling timber and loose foliage

31 December 2026 · [Probe](../timber_session.cpp) · [Wind calculation](../../game/vegetation/leaves.cpp) · [Tests](../../tests/leaf_fall.cpp) · [Shared Riverlands](../../docs/Shared_Riverlands.md)

**A temporary bounds query reduced the median heavy owner step from 20.56 to 12.07 ms** with 128 falling logs and 9,046 loose groups in the isolated comparison. Both builds produced identical checkpoint bytes at every publication. One of 90 regional foliage updates still exceeded 16.67 ms. The ordinary steps between those updates took about 0.2 ms each. A separate merged build ran more slowly under concurrent load.

## Owner cost

Every third physical step advances airborne groups. The table reports that complete step, including log motion, foliage, terrain support and the other owner work. Each entry is the median of three runs of the indicated nearest-rank percentile over 30 such steps. All four scenes use two direct regional readers.

| Scene | Groups | Original p50 ms | Bounds p50 ms | Original p95 ms | Bounds p95 ms |
|---|---:|---:|---:|---:|---:|
| One shaken and felled oak | 68 | 0.050 | 0.050 | 0.057 | 0.055 |
| 128 falls without shaking | 454 | 0.503 | 0.428 | 1.374 | 0.913 |
| 128 shaken crowns left standing | 8,854 | 9.517 | 9.755 | 12.563 | 10.035 |
| 128 shaken crowns and falls | 9,046 | 20.561 | 12.070 | 23.413 | 12.768 |

For the combined scene, 90/90 → 1/90 regional foliage steps exceeded one 60 Hz interval. The slowest candidate took 17.60 ms. With complete images the same step fell from 20.40 to 12.04 ms at p50. These are manual owner timings. A slow individual step does not establish sustained scheduler debt. Each run covers 1.5 simulated seconds per scene and policy. At the end 124 logs still moved and 8,207 groups were airborne.

The original wind calculation transformed each sample into every log's local frame. With at least 32 logs and 32 flying groups in moving air, the candidate builds a [Domains](../../engine/spatial/spatial.hpp) snapshot once per active foliage update. Each log's transformed box encloses the existing radial and vertical cutoffs, including the 8 m reach. A closed point query supplies possible hits. Sorting by the low word of the common-seed tree IDs restores the original multiplication order. The same local ray, remaining crown and attenuation tests decide the result. The temporary bounds expire before the next motion. Smaller sets retain direct iteration. The thresholds are provisional, and heavily overlapping supports may still return every log.

## Publication pressure

The following medians use the bounds build with the session code frozen at `35bc24d`. Capture is included in publish. Apply measures the far reader's direct installation. The separate codec probe covers one shared root with a warm prior record, excluding local leaf pages, manifests, sockets and acknowledgements.

| Scene and policy | Capture µs | Publish µs | Far apply µs | Root B | Patch B | Encode µs | Delta µs | Decode µs |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| One, regional | 2.1 | 2.6 | 0.3 | 184 | 83 | 1.1 | 0.4 | 507 |
| Falls, regional | 26.4 | 27.4 | 12.3 | 8,480 | 3,886 | 20.4 | 14.8 | 930 |
| Standing, regional | 256.3 | 257.5 | 0.2 | 1,132 | 0 | 0 | 0 | 0 |
| Combined, regional | 192.1 | 193.7 | 17.6 | 9,328 | 3,886 | 32.9 | 15.9 | 1,138 |
| Combined, full image | 230.4 | 231.5 | 44.5 | 515,904 | 509,713 | 1,006 | 1,041 | 3,220 |

With only moving leaves, the regional root remained unchanged. Log motion reissued the structural record even to the distant reader. Decode includes patch reconstruction and semantic validation. The complete-image codec is a separate diagnostic control outside TCP protocols 2 and 3. The patch difference therefore cannot be read as a network saving.

In the combined regional trial the visiting reader received 1,036–1,080 groups at the oak and zero back at the plot. Application took a median 34.3 µs at the oak and 20.3 µs away. The fixed reader always saw zero local groups. Even with both away, owner capture still took 216 µs at the median. This build regroups every changed cloud before selecting pages. Readers apply sequentially, visiting reader first. Allocation reuse, fixed run order and uncontrolled machine load limit small timing comparisons.

## Checks and reproduction

- The fixture selects woody trees by horizontal distance from the focus oak, breaking ties by stand index. It requests all allowed shedding waves when enabled and four chops per felled tree, cycling the cut side. These ordinary Terrain operations precede a checked SRV1 resume. The synchronized start deliberately bypasses player aiming, walking and command pacing. There is no active river or GPU client.
- One observer stays at the plot. The other visits the oak, returns to the plot, then revisits the oak for ten publications each. Both take and confirm every frame. A separate unobserved Terrain advances from the same checkpoint. The probe checks byte equality with the owner every three steps, confirms the shared image, checks cuts, credit, poses and stages, and compares exact installed groups against an independent half-open world-space selection. Full images must match the entire group sequence. Changed records must survive patch and semantic decode followed by re-encoding.
- The [leaf test](../../tests/leaf_fall.cpp) checks horizontal velocity against exhaustive wind samples for one and 64 tilted logs in both wind directions. The baseline and bounds runs also emitted 240 length-prefixed checkpoints each. Binary comparison of the two 62,298,288-byte streams found no difference. All six CSV traces agree on checkpoint checksums. This covers observation independence and publication within these cases (F-08, F-09), using the same physical law across builds. It gives no independent validation of wind physics, dense worst cases or other platforms.

Windows 10 x64, Ryzen 7 7800X3D, LLVM-MinGW Clang 23.1.8, C++20 Release, seed 3701. The [baseline](p1k_timber/base1.csv) used frozen headers and Release libraries at `35bc24d`. The [candidate](p1k_timber/bounds1.csv) changed only `leaves.cpp` and `leaves.hpp` against that build. Further traces are [base 2](p1k_timber/base2.csv), [base 3](p1k_timber/base3.csv), [bounds 2](p1k_timber/bounds2.csv) and [bounds 3](p1k_timber/bounds3.csv). Runs were grouped by build with full images first. Base 3 and bounds 1 emitted checkpoint streams outside the timed sections.

**Merged build.** The [P1k session changes and bounds together](p1k_timber/combined.csv) also passed all 240 checkpoint comparisons and matched the entire original 62,298,288-byte stream. This run overlapped other measurements and is excluded from the isolated tables. Regional foliage updates with 128 falls and 9,046 groups took 18.68 ms p50 and 19.74 ms p95. The first 18 exceeded 16.67 ms, then all 12 remaining updates took less than 13 ms. Root decode time also fell from about 1.61 to 1.14 ms mid-run. The cause of the timing shift was not isolated.

A [quiet repeat on the final protocol 3 build](p1k_timber/quiet.csv) matched all 62,298,288 bytes again. Regional foliage updates in that scene took 11.89 ms p50, 12.28 ms p95 and 12.42 ms maximum across 30 samples. No other project runs were intentionally scheduled during this repeat.

Use the same probe and CMake target linked to `shared_session` in each isolated Release tree. First run the baseline with the output argument `build\exhaustive.dat`, then compare the candidate against that file. Omit the final argument for timing-only runs. The optional stream path must be new. Any nonzero exit invalidates a run.

```powershell
cmake --build build --target timber_session_bench leaf_fall_tests
.\build\leaf_fall_tests.exe
.\build\timber_session_bench.exe build\bounds.dat | Set-Content -Encoding ascii build\bounds.csv
fc.exe /b build\exhaustive.dat build\bounds.dat
```
