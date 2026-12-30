# GEO2j · Order, material and cost of intersecting tools

29 December 2026 · [Benchmark](../wedge_cuts.cpp) · [Forward run](wedge/cpu.csv) · [Reverse run](wedge/cpu-reverse.csv) · [Checks](../../tests/wedge_cuts.cpp) · [Earlier box study](Union_CPU.md)

**The same 500 mm wedge and box recovered 169.921875 L of rock in either order.** The second stroke only collected material still present. An undo after a box restored the first ramp, while an undo after a wedge restored the rectangular recess.

## One intersection

Place both tools halfway across a horizontal clay and sand contact, completely below the surface in Red Basin. A wedge removes the part of its cube above a 45° plane rising along +Z. Shift the box 250 mm farther along X and 125 mm farther along Z. The intersection has a triangular cross-section with 375 mm legs over a 250 mm width. Counting both gross cuts would credit **17.578125 L** twice.

| Order | Stroke | Clay, L | Sand, L | New rock, L |
| --- | --- | ---: | ---: | ---: |
| Box first | Box | 62.5 | 62.5 | 125 |
| | Wedge | 13.671875 | 31.25 | 44.921875 |
| Wedge first | Wedge | 15.625 | 46.875 | 62.5 |
| | Box | 60.546875 | 46.875 | 107.421875 |
| Either | Total | 76.171875 | 93.75 | 169.921875 |

The benchmark computes an independent integral. At each height the removed depth grows linearly from the front until the back clips it. Subtract two positive-part quadratics, evaluate their difference at the bed limits and multiply by the X width. Repeat on just the overlap and deduct it from the second receipt.

At 64 separated pairs the 500 mm mixed cases each recovered **4.875 m³ of clay and 6 m³ of sand**, or **18,431.25 kg**. Across all sizes and both runs the maximum difference for any single material in a preview or receipt was 3.39 × 10⁻²¹ m³. Cumulative bed volumes matched the integral. Every final per-bed balance of retained plus recovered volume and mass had zero measured residual in these binary-aligned cases.

## Cost of 64 pairs

Each row applies 128 strokes to a fresh recipe 7 outcrop. The pairs are one metre apart on an eight-by-eight grid. At 500 and 62.5 mm, the box sits half a width along X and a quarter width along Z from the wedge. Reversing stroke order preserves both positions. The two-box control uses the same bounds and removes more rock. At 15.625 mm the offset is one fine step in X only. At 7.8125 mm both bounds coincide. The wedge removes one half and the box takes the other. Reversing this finest pair leaves no material for a second stroke.

| Width, mm | Order | Full boxes + ramps | Support, B | Including undo, B | Edit, µs/stroke | Undo, µs/stroke | Point query, ns |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 7.8125 | wedge → box | 64 + 0 | 5,120 | 20,608 | 1.04–1.08 | 0.15 | 20.5–20.8 |
| 15.625 | box → box | 64 + 0 | 5,120 | 24,832 | 1.02–1.03 | 0.14–0.17 | 20.4–21.0 |
| 15.625 | box → wedge | 64 + 64 | 10,240 | 28,928 | 1.35–1.43 | 0.13–0.14 | 21.3–21.4 |
| 15.625 | wedge → box | 64 + 64 | 10,240 | 30,976 | 1.90–2.08 | 0.18–0.19 | 20.7–21.7 |
| 62.5 | box → box | 192 + 0 | 14,336 | 36,096 | 1.49–1.50 | 0.14–0.17 | 20.9–22.0 |
| 62.5 | box → wedge | 128 + 128 | 16,384 | 37,120 | 1.91–1.95 | 0.18–0.19 | 21.0–22.1 |
| 62.5 | wedge → box | 128 + 128 | 16,384 | 39,168 | 2.47–2.51 | 0.20–0.21 | 21.6–22.8 |
| 500 | box → box | 640 + 0 | 47,104 | 82,176 | 7.49–7.92 | 0.98–1.03 | 25.5–31.3 |
| 500 | box → wedge | 512 + 256 | 55,296 | 84,224 | 6.83–7.10 | 0.86–0.87 | 25.8–26.1 |
| 500 | wedge → box | 512 + 256 | 55,296 | 94,464 | 10.01–10.24 | 1.14–1.15 | 25.6–25.8 |

In this layout the 500 mm cuts cross half-metre page boundaries. Starting with a wedge costs more time and undo storage than finishing with it, even when both histories lead to the same number of pieces. A box crossing an earlier ramp must account for the rock below that ramp inside their shared bounds. A wedge crossing an earlier box can skip that overlap entirely. The timings cover the complete pair and cannot isolate one cause.

Support counts map entries and allocated vector capacities for full boxes and ramps. The larger figure includes the stroke, material and inverse-change vectors. Both omit fixed headers, allocator overhead, map node links, transient clipping work and chart providers. Every checkpoint took **1,112 B** for an 88 B base and 8 B per stroke. Across both runs serializing in memory took 4.2–9.5 µs and restoring both charts and replaying edits took 23.09–26.11 ms. No file I/O or rendering is included.

## Independent checks

- The [mixed-history test](../../tests/wedge_cuts.cpp) divides each 7.8125 mm cell in a buried half-metre cube into two triangular prisms. All tested diagonal planes meet the grid corners. A pair of 64-bit X masks per YZ row therefore represents every cut exactly. Reconstruct the masks from the published boxes and ramps after each edit and each undo after replay. Reject overlap, wrong page ownership, missing cells and incorrect receipts. One final full-width box replaces all earlier pieces with eight boxes across eight pages.
- The same suite checks an isolated crossing in both orders, native profile 12, half-open faces, points one representable step above and below the diagonal, revision and budget failures, malformed saves with valid checksums, earlier recipe refusal and a captured reader through retirement and readmission.
- A separate surface case samples 491,520 vertical columns of the uncut survey across sandstone and shale. Its midpoint integral agreed within 10⁻⁶ m³ per bed in both orders. This test checks clipping against the accepted chart. The buried closed-form results alone do not establish surface accuracy.

## Reproduction

Windows 10 Pro 19045, Ryzen 7 7800X3D, 32 GiB RAM, LLVM MinGW Clang 23.1.8 C++20 Release, one thread. Use a configured headless build. The second invocation reverses the order of benchmark rows. Ranges span those two invocations.

```powershell
cmake --build build-engine --target wedge_cuts_tests wedge_cuts_bench
ctest --test-dir build-engine -R '^wedge_cuts$' --output-on-failure
.\build-engine\wedge_cuts_bench.exe | Set-Content -Encoding ascii build-engine/wedge.csv
.\build-engine\wedge_cuts_bench.exe --reverse | Set-Content -Encoding ascii build-engine/wedge-reverse.csv
```

Verify previews and receipts on a fresh site. Save once and restore in reverse chart admission order under the playable piece limit. Undo all 128 strokes and reapply all 128, repeating 13 times on the restored site. Edit and undo columns show the median batch time per stroke with reused journal capacity. Point cost measures the median of 13 batches, each repeating the same 1,024 occupancy probes 16 times. Each group samples both tools, the incline and clear space. The short repeated tracks favour cache reuse. The benchmark excludes user input, interactive preview timing, GPU publication and world-scale edit histories.
