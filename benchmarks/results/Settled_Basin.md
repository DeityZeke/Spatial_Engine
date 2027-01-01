# W1 settled water in an irregular basin

27 December 2026 · following b8c7d46 · [CSV](2026-12-27-w1-basin.csv) · [Benchmark](../basin.cpp) · [Tests](../../tests/basin.cpp) · [Research and scope](../../docs/research/Water_and_Fluids.md)

The tested [SettledBasin](../../engine/simulation/water/basin.hpp) stores one liquid inventory in kg and sensible joules per open basin. It derives stage and gauge pressure from geometry. A level query used almost the same time at 8 and 512 distinct floors. **Rebuilding connectivity during a floor edit was the expensive operation.** At 512 columns a raise-and-revert cycle took about 532 µs, including two validations.

## Reproduce

From a configured Release build on Windows, run these commands in the repository root.

```powershell
cmake --build build --target basin_tests basin_bench
ctest --test-dir build -R '^settled_basin$' --output-on-failure
build/basin_bench.exe
```

One single-threaded x64 run on Windows 10 Pro 19045, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, C++20 Release. Master design v0.3. All histories use explicit operations in a fixed order, 1,000 kg/m³ water, 9.81 m/s² gravity toward negative Y and no correction reserve. No world, host ticks, GPU, saves, worker synchronization or user input. Timing uses the monotonic wall clock. No CPU affinity or frequency control.

## Independent controls

- **S-07 numerical subset.** The tests enumerate one-metre cells and partially fill the top layer in eighths for rectangular, L-shaped and terraced interiors. The five canonical areas give 360 m³ capacity and a 2.5 m surface at 100 m³. At Y = 1.5 m in the water, the result is 9,810 Pa gauge. Rendered agreement remains open.
- **S-08 bounded case.** Two separate owners meet at an explicitly chosen spill elevation of 1 m. The upper owner takes 900 kg then 100 kg. The second remains dry until the next 250 kg arrives. The caller hands that excess to the second owner, whose level rises by 0.25 m. The test separately rejects a low–high–low floor sequence as a single owner. Finding spill routes and merging two pools above the ridge remain open.
- **F-18 bounded case.** Rebuilding an unchanged curve preserves the inventory and level. Other controls cover warm and cold mixing, bed displacement into an existing receiver, excavation, draining and 1,000 repeated fill/edit/drain cycles. Overlaps, corner-only links, topology-breaking edits, invalid transfers and unresolved tiny mass changes exercise rejection. Comparisons use a tolerance of 10⁻¹¹ times the larger of 1 and the expected magnitude.
- Each benchmark case compares 257 fill states to an independent integration over preordered columns and validates one spill cycle before timing. The CSV's maximum absolute stage and pressure differences were zero at printed precision. Measured net kg and sensible J differences across each repeated workload were also zero. These fixtures use binary fractions. Arbitrary edits and transfers remain subject to floating-point error.

## Population and timings

Each lake occupies a 128 × 128 m footprint divided into N equal strips with floors at 8i/N m for i from zero through N−1. The rim is at 16 m unless specified. This changes detail and slightly changes capacity. Every timed owner starts full at 20 °C. Construction and destruction are measured separately. Four warmup blocks precede 101 timed blocks per operation. The CSV reports mean, median, nearest-rank p95 and p99, and maximum of **per-block average times**. Its checksum includes the warmups. Short timings are sensitive to clock granularity and machine load.

| Columns | Owner bytes | Build µs | Direct scan ns | Curve ns | Point ns | Edit cycle µs | Edit p99 µs |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 152 | 0.20 | 51.2 | 50.8 | 15.0 | 0.39 | 0.61 |
| 8 | 656 | 1.00 | 52.0 | 51.2 | 13.7 | 1.24 | 1.51 |
| 64 | 4,688 | 5.80 | 88.3 | 51.2 | 30.3 | 11.90 | 12.00 |
| 512 | 36,944 | 270.30 | 381.3 | 51.2 | 175.0 | 532.40 | 543.20 |

Columns other than the final timing show medians or byte counts.

- **Build** copies geometry, validates all column relationships, constructs the elevation curve and destroys the empty owner, once per block.
- **Scan and curve** each withdraw a fraction of capacity, derive level once and return the same liquid, 256 times per block. The fractions visit every multiple of 1/256 below one. The direct baseline integrates successive areas until the selected volume fits. It assumes sorted input. Both histories retain the same validated owner and pay the same transfers. Only the level calculation differs.
- **Point** samples pressure on the lower boundary of each column in turn, 512 times per block. The owner linearly searches footprints. At full capacity the level lookup returns the rim immediately.
- **Edit** raises the last bed by 0.5 m, captures excess, lowers it and pours the excess back. Each transaction stages, validates and commits the affected basin. Blocks contain 16 cycles for up to eight columns and one cycle otherwise. Sorting and construction are local to the basin, with quadratic pair checks. The test exposes a cost for a single detailed shoreline even with one changed column.

**Depth control.** Raising the eight-column rim to 16,384 m increased capacity from 204,800 to 268,378,112 m³. Both owners retained 656 bytes. Median drain/curve/refill times were 51.2 and 50.4 ns. This deep fixture stresses representation only. It assumes constant density and omits compression.

**Resident control.** With 1, 100 and 10,000 eight-column owners, one known owner repeatedly edited took 1.24, 1.06 and 1.05 µs per cycle at the median. The 10,000 owners retained 6,560,000 bytes. The benchmark directly addresses one hot owner. Other owners receive no calls. These measurements exclude finding the owner, scheduling disturbances and establishing whether other basins depend on it.

**Memory scope.** Owner bytes count the object and its vector capacities. At 512 columns a rebuild stages another 36,944-byte owner. Its index order, visit flags and queue together have 8,704 bytes of logical payload on this build. These are separate estimates of temporary storage, with different lifetimes. Allocator metadata, growth transients, process peak, stack, benchmark input geometry and timing arrays are outside the retained count.

## Limits and next experiment

Only known, stationary, vented columns with disjoint footprints, a common rim and open shared sides are eligible. Every column must reach the lowest one along a path of nonincreasing floors through positive-length shared edges. Geometry providers must supply exact shared coordinates. A domain with unresolved coverage cannot establish this precondition. A rejected edit leaves both water owners unchanged. There is no dynamic surface, trapped gas, automatic topology split, material transport time or accounting for mechanical work by the moving bed. The energy assertion covers the liquid's sensible heat.

Next, compare finite spill and gravity-driven spreading against a fixed-step control, with quantities tracked in transit. For detailed shores, measure a local connectivity update against this full rebuild, including the case where one edit cuts off a distant pool.
