# GEO2i · Cost of retaining and querying overlapping edits

29 December 2026 · [CPU benchmark](../union_cuts.cpp) · [Forward results](union/cpu.csv) · [Reverse results](union/cpu-reverse.csv) · [Earlier disjoint trial](Chisel_CPU.md)

**100,000 adjacent chips condensed to three boxes.** The current voids took 224 B in one half-metre bucket. Keeping every stroke reversible still took **19.01 MB** including those boxes. Dispersing the same number of chips prevented all merges and raised the total to **21.12 MB**. At 100,000 compact edits, indexed point queries took about 18 ns.

## Local queries and edits

Compare [Red Basin recipe 6](../../examples/basin_site.hpp) with a linear scan of the exact same stroke history. Both answer whether a point lies in a cut. The flat control reproduces the earlier scan at larger sizes. The older recipe itself refused overlaps and stopped at 128 cuts.

| History | Strokes | Buckets | Current boxes | Scan, µs/point | Indexed, ns/point | Add, µs/stroke |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Compact | 128 | 1 | 1 | 0.033–0.041 | 18.0–18.6 | 1.04–1.35 |
| Compact | 1,000 | 1 | 2 | 0.262–0.274 | 18.1–21.7 | 0.94–1.17 |
| Compact | 10,000 | 1 | 3 | 2.616–2.791 | 17.8–18.2 | 0.94–0.95 |
| Compact | 100,000 | 1 | 3 | 29.686–30.237 | 17.9–18.2 | 0.96 |
| Dispersed | 128 | 128 | 128 | 0.039 | 19.9 | 1.00–1.02 |
| Dispersed | 1,000 | 481 | 1,000 | 0.317–0.323 | 20.4 | 1.05–1.08 |
| Dispersed | 10,000 | 512 | 10,000 | 3.080–3.118 | 27.4 | 1.56–1.58 |
| Dispersed | 100,000 | 512 | 100,000 | 32.404–33.931 | 68.4–80.1 | 5.27–5.28 |
| Overlap | 128 | 3 | 3 | 0.035 | 18.2–18.6 | 1.38–1.74 |
| Overlap | 1,000 | 16 | 16 | 0.270–0.275 | 19.2–19.7 | 1.20–2.23 |
| Overlap | 10,000 | 32 | 176 | 2.621–2.634 | 20.4–20.7 | 1.51–1.55 |
| Overlap | 100,000 | 256 | 1,792 | 27.980–28.566 | 22.2–22.5 | 1.53 |

[Excavation](../../game/terrain/excavation.cpp) scans boxes within the selected bucket. At 100,000 dispersed edits the busiest bucket held 201 boxes. The same depth of overlapping cuts left at most eight boxes per bucket. Mutation also copies and sorts affected covers. How the cuts are distributed matters for both workloads.

## Memory and recovery at 100,000 strokes

| History | Current cover, B | Including undo, B | Undo / recut, µs | Restore, ms | Capture reader, µs | Admit A, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Compact | 224 | 19,005,664 | 0.2–0.3 / 1.0 | 119–122 | 1.5–2.6 | 10.05–10.13 |
| Dispersed | 6,307,840 | 21,118,976 | 3.1–3.3 / 7.4–7.6 | 507–508 | 915.2–1236.6 | 10.06–10.14 |
| Overlap | 103,424 | 23,434,240 | 0.2–0.3 / 1.3–1.4 | 174–184 | 37.6–49.4 | 9.86–9.87 |

Cover bytes count map key/value payloads and box vector capacities. Totals also count stroke, change, material and undo vector capacities. Stroke capacity alone reached 6,291,456 B. Fixed headers, chart providers, map node overhead, allocator costs and scratch storage are excluded. Overlap touched two beds in every stroke, increasing material history even with few boxes.

Each site save was **800,088 B** at 100,000 strokes, with an 88 B baseline and 8 B per command. In-memory serialization took 1.80–1.99 ms. Full restoration reconstructs both charts and replays the strokes. Reader capture copies current support and chart checkpoints. Admission decodes one chart from this snapshot. Retirement drops that chart and makes its probes unknown while the captured voids remain allocated.

## Workloads and checks

- **Compact** fills one bucket in X, then Z, then Y using 7.8125 mm cubes. **Dispersed** permutes a 256 × 256 × 32 lattice at four-cell spacing across the bottom metre. Each removes 47.684 L at full depth. The mass differs with the clay and sand fractions.
- **Overlap** sweeps a 62.5 mm cube along X in 7.8125 mm steps. Each of 100 rows starts fresh and takes 1,000 strokes. The clay/sand boundary bisects each cube. After the first cut of a row only one eighth of each box is new. Total removed was **3.073120 m³**, versus 24.414063 m³ if every stroke received full credit.
- A separate sparse integer mask records touched 64-cell X runs. Count new bits in each bed for every command. At each checkpoint rebuild another mask from the current boxes, reject intersections and require exact mask equality. The largest per-bed receipt difference was 1.70 × 10⁻²¹ m³. Cumulative per-bed chip errors and retained-plus-removed volume and mass residuals were zero at every checkpoint. These buried, binary-aligned cases make exact sums possible. They do not measure curved surface integration error.
- Check duplicate and stale requests, byte-identical reserialization after reverse owner restoration, cover and stock recovery, point samples before and after reader admission, and the latest command's undo and reapplication. This is bounded evidence for regional ownership and reconstruction. The headless trial exceeds playable budgets and excludes disk, GPU publication, rays and gameplay.
- Each depth uses 128 deterministic probes split equally among centres, low X faces, high X faces and clear points above the edits. Exact half-open hits match the integer mask and flat scan. Compact and overlap had 96 hits, dispersed 64. These repeated tracks favour cache reuse and sample only a subset of buckets.

## Reproduction

Windows 10 Pro 19045, Ryzen 7 7800X3D, 32 GiB RAM, LLVM MinGW Clang 23.1.8 C++20 Release (`-O3 -DNDEBUG`), one thread. The second run reverses scenario and query method order. Ranges span both runs. Use the median of five query batches, each with 64 indexed passes or eight flat passes through 1,000 edits and one flat pass thereafter. Add measures the mean since the previous depth, including command generation and receipt checks. Undo and recut use separate medians of 31 consecutive pairs on the restored site. Individual timings near 0.1 µs approach clock granularity. Save, restore, capture and admission are single samples per run.

```powershell
cmake --build build --target union_cuts_bench
.\build\union_cuts_bench.exe | Set-Content -Encoding ascii build/union.csv
.\build\union_cuts_bench.exe --reverse | Set-Content -Encoding ascii build/union-reverse.csv
```

Use `--quick` for a 1,000-stroke smoke test. The [SpatialLab guide](../../docs/research/SpatialLab.md) and the sibling's read-only `Consolidation.1C-Storage` trial informed the compact/dispersed comparison. This trial uses independent C++ fixtures and local measurements.
