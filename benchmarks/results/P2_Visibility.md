# P2 · Screen tiles for moving views

31 December 2026 · [CPU experiment](../riverlands_visibility.cpp) · [Raw comparisons](p2/visibility.csv) · [Original route](P2_Riverlands.md)

**Test screen lists on the GPU before considering a switch.** On the 192 m forest flight a screen list reduced the number of standing instance bounds tested by 70% at 570 m reach. Every sampled ray returned the same set of candidate identities. This measures the cost of finding possible trees. It cannot predict frame time or establish a speedup for the exact tree shader.

## Measurements

Windows, clang++ Release. One pass each over the archived [Microvoxel](p2/grid.csv) and [Traditional 3D](p2/mesh.csv) camera columns. Their moving poses are the same, so these are two CPU repetitions. Each uses the 48,435-instance Riverlands stand for seed 3701, five 40-frame turns and 128 flight frames. There are 8,160 sampled pixel centres per frame on a 16-pixel stride at 1920 × 1080. Timings are mean milliseconds per sampled view. The candidate includes building a full viewport of 32 × 32 pixel lists each frame. Counts are totals per route phase for either pass.

| View | Reach | World column tests of instance bounds | Screen list tests of instance bounds | World ms, grid / mesh | Screen ms, grid / mesh |
|---|---:|---:|---:|---:|---:|
| Flight | 570 m | 57,874,459 | 17,226,356 | 6.107 / 6.231 | 1.941 / 2.008 |
| Canopy turn | 570 m | 17,669,614 | 5,063,140 | 6.173 / 6.242 | 1.969 / 2.002 |
| Roots turn | 570 m | 13,728,604 | 4,149,996 | 5.227 / 5.509 | 1.687 / 1.758 |
| Leaf turn | 570 m | 14,149,054 | 1,938,284 | 3.768 / 3.747 | 1.161 / 1.111 |
| Flight | 32 m | 9,129,840 | 3,890,560 | 0.558 / 0.576 | 0.197 / 0.199 |
| Leaf turn | 32 m | 7,214,626 | 358,468 | 1.092 / 1.052 | 0.091 / 0.090 |

- Building the screen lists alone cost 0.263 / 0.277 ms per 570 m flight view. The heaviest frame had 44,613 entries, or 178,452 bytes for packed 32-bit IDs alone. Across these poses, the nested CPU vectors retained 482,848 bytes of capacity including list headers. There are no per-list caps or silent overflows.
- The [existing region index](../../engine/spatial/regions.hpp) with a 32 m leaf pitch added 1,096,524 bytes of logical storage and took 11.18 / 11.52 ms to construct once. Both participants used the same 2,712,360 bytes of derived instance supports. These figures exclude allocator metadata, the shared stand and packet, test rays and result recording.
- Timers alternate participant order. Both include walking the structure and collecting ray/ID pairs. Input parsing, stand generation, packet publication, one-time indexing, sampling directions, result sorting and validation are outside the timers. The CSV records time totals per phase.

## What is actually compared?

1. Follow the [real forest directory](../../game/vegetation/forest.cpp) per ray, stepping across 16 m horizontal tiles and rejecting tiles by their recorded vertical envelope. Count every surviving reference, including repeated tests when a canopy spans multiple tiles. This models the candidate stage of [groveRay](../../client/renderer/shaders/forest.glsl) with double precision and exact tile edges.
2. Visit the same standing instances using the region hierarchy and [existing conservative frustum test](../../engine/geometry/visibility.hpp). Rasterize their projected rectangular bounds into screen lists. Anything accepted across the eye plane covers the full screen. Rebuild lists from the current view, including previously hidden objects.
3. For each method, intersect the same static axis-aligned supports derived from the occupied model's radial extent and vertical range at its fitted root. Check the complete sorted, deduplicated set of ray/identity pairs. Probe one rotating ray per view and reach against a linear stand scan, independent of both indexes. Force an additional half-turn from within an oak support.

Across all poses, 13,060,946 pairs at 570 m and 2,280,171 at 32 m matched per pass. The flight at 570 m yielded 459 identities present in a frame's sampled intersections and missing from its predecessor, counted across successive frames. Repeat appearances contribute again. The CSV calls this `new_ids`. It measures candidate turnover under motion and sparse sampling. It cannot establish how many trees were visible through foliage.

## Limits and next comparison

This headless study uses two fixed reach limits, with neither terrain occlusion nor termination at a visible leaf. The 32 m case also rebuilds its region selection with that known limit. In an actual frame, rays have different available depths. Exact shape tests, fade, light and shadow rays, cuts, moving logs, edited grades, uploads and draw submission remain unmeasured. No accelerated path is installed by this experiment.

[Niagara's early and late passes](https://github.com/zeux/niagara/blob/4a6e611ffe68ecdead6ca86b665dd9cf0093b472/src/niagara.cpp) motivate explicit recovery for newly revealed content. The sibling SpatialLab's `tools/Spatial.Viewer/OctreeWorkloadLab.cs` separates envelope discovery and candidate replay. This experiment uses only local engine code. Compare the [existing indexed draw path](../../client/renderer/vulkan/visibility.inl) or a GPU list builder against the full shader, with current-frame terrain depth, a conservative overflow fallback and exact image checks through movement and edits. Preserve the current directory for shadow rays and moving logs unless they have separately valid coverage.

## Repeat

Run from the repository root in a Release build with game targets enabled. Failures in pair checks, the linear probes, reversal or route length return a nonzero exit code. Each run prints its own table. The archive prepends the source name.

```powershell
cmake --build build --target riverlands_visibility
.\build\riverlands_visibility.exe benchmarks/results/p2/grid.csv
.\build\riverlands_visibility.exe benchmarks/results/p2/mesh.csv
```
