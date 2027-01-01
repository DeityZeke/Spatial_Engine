# P2 · Preparing terrain after a cold start or camera jump

31 December 2026 · [Terrain](../../games/clearing/terrain.cpp) · [Probe](../terrain_view.cpp) · [Checks](../../tests/terrain_view.cpp) · [Whole-frame comparisons](P2_Riverlands.md)

**The Riverlands relief atlas took 250 ms instead of 891 ms at the median.** Replacing the whole near window took 4.94 ms instead of 15.88 ms. The data sent to the renderer stayed identical.

| Operation | Samples per build | Bytes per call | Original p50 / p95 ms | P2 p50 / p95 ms |
|---|---:|---:|---:|---:|
| Rebuild 4 m atlas | 6 | 8,016,008 | 891.469 / 900.355 | 250.084 / 273.355 |
| Jump to 256 new pages | 48 | 1,638,400 | 15.876 / 20.867 | 4.943 / 6.814 |
| Slide by one 8 m strip | 192 | 102,400 | 1.075 / 1.172 | 1.102 / 1.202 |
| Stay at the same eye | 192 | 0 | 0.0004 / 0.0005 | 0.0004 / 0.0005 |

The sliding path still runs serially. Its measured median rose 27 µs. Two runs cannot isolate a difference that small from scheduling, code layout and concurrent development activity. These times cover CPU preparation only. Corner projection, vegetation, actual GPU writes, draw, presentation and optional packet file output are outside the timed interval.

## Ownership and coverage

The existing display retains a 4 m atlas for the recipe and an overlapping 128 × 192 × 128 m ring of metre-scale geological records. A one-tile slide keeps 240 of 256 pages. When building the atlas or admitting at least 128 new pages, the caller can use up to three extra tasks. The lane count is half the reported logical CPUs, clamped to 1–4, with deferred execution allowed. The threshold is provisional.

The caller admits regional data first, selects slots in world order, then hands each worker disjoint whole rows or page slots. Each slot occurs once because the window spans one complete ring period along each horizontal axis. Workers read stable geology and use local scratch. All work completes before returning the ordered upload list. If preparation throws, the scheduled pages become unavailable until a complete retry. This remains a blocking refresh. There is no background queue, new authority or change in geometry precision.

An experimental 4 KiB table of conservative height maxima allowed the shader to skip batches of five clear-air probes where the original step length saturated. It improved the alpine view but cost time in several ground views. The selected build drops the table and retains the old offsets. See [GPU comparisons](P2_Riverlands.md).

## Reproduction

Both builds used the same probe with seed 3701, Windows x64, Ryzen 7 7800X3D and LLVM-MinGW Clang 23.1.8 Release. The control linked the original `ca60deb` libraries. The candidate substituted the P2 terrain translation unit. Run order was [control](p2_admission/ref.csv), [P2](p2_admission/trial.csv), [P2](p2_admission/trial2.csv), [control](p2_admission/ref2.csv). The table uses nearest-rank percentiles pooled by build. Each run constructs three complete atlases, jumps 24 times, repositions once for the sliding route (the separate `start` row), slides 96 times and holds still for 96 samples.

Every packet records its destination word offset, length and exact content. All four streams matched byte for byte over 74,901,936 bytes each, including the reposition. The tests also regenerate every station independently from the provider and check upload ordering, edit invalidation, vertical movement and half-window replacement.

Build the same [probe](../terrain_view.cpp) in both Release trees. Run once in each with a new path, then compare the resulting files.

```powershell
cmake --build build --target terrain_view_bench terrain_view_tests
.\build\terrain_view_tests.exe
.\build\terrain_view_bench.exe --riverlands build\candidate.dat | Set-Content -Encoding ascii build\candidate.csv
fc.exe /b .\build\control.dat .\build\candidate.dat
```
