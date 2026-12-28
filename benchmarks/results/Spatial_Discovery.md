# Shared spatial discovery for moving spheres

27 December 2026, after the [original M3b trials](Impact.md) following 55b9195. [Review](../../docs/Physics_and_Spatial_Services.md) · [Source](../impact.cpp) · [Raw measurements](2026-12-27-shared-discovery.csv) · [Independent bounds checks](../../tests/spatial_contact.cpp).

**Every search produced byte-identical final body records within each fixture.** Adaptive sweep was fastest on separated pairs and rows. The fixed X sweep had the lowest average tick cost in the lattice. The hierarchy rebuilt at each search did less pair testing on the lattice, but its total cost still exceeded both sweeps. The default stays unchanged.

## Reproduction

Windows x64, Ryzen 7 7800X3D, LLVM MinGW C++20, CMake Release. Run the serial benchmark in the repository root.

```powershell
cmake --build build --config Release --target impact_bench
.\build\impact_bench.exe --discovery
```

One warm-up then three recorded runs per combination in fixed order. Each uses 1,000 spheres of 1 kg and 1 m diameter for 120 ticks at 60 Hz. A simultaneous event at 0.5075 s requires a second search within its tick, giving 121 searches. The pairs are spaced along Z under common gravity. Each of 100 rows has a striker and nine touching targets. The contracting 10 × 10 × 10 lattice forms one island with 2,700 contacts. The restitution coefficients are 0.75, 1 and 0.75 respectively.

The table gives separate medians across runs. Pair tests count full box comparisons over the entire run, including leaf comparisons for the hierarchy. They exclude node visits. Sweep timing includes input checks, staging, motion bounds, sorting or tree construction, traversal, contact response, integration and publication. Fixture setup, independent checks, checkpoint encoding and restore are outside the tick. Times are in microseconds. P95 describes ordinary ticks here because only one tick contains the impact.

| Fixture | Search | Pair tests | Mean µs | P95 µs | Impact µs |
|---|---|---:|---:|---:|---:|
| pairs_z | exhaustive | 60,439,500 | 705.17 | 711.50 | 1441.60 |
| pairs_z | fixed | 30,689,500 | 621.33 | 631.00 | 1942.80 |
| pairs_z | adaptive | 60,500 | 187.41 | 190.40 | 316.00 |
| pairs_z | hierarchy | 237,644 | 239.58 | 258.20 | 442.80 |
| rows | exhaustive | 60,439,500 | 675.82 | 713.80 | 1383.50 |
| rows | fixed | 15,689,500 | 421.52 | 438.20 | 904.50 |
| rows | adaptive | 544,500 | 206.88 | 211.70 | 376.70 |
| rows | hierarchy | 413,728 | 268.50 | 318.50 | 521.70 |
| lattice | exhaustive | 60,439,500 | 704.16 | 853.30 | 3810.90 |
| lattice | fixed | 6,489,500 | 295.42 | 363.20 | 3229.00 |
| lattice | adaptive | 6,489,500 | 303.50 | 347.50 | 3229.00 |
| lattice | hierarchy | 523,399 | 308.32 | 384.50 | 3778.90 |

## Interpretation and limits

Across the 121 searches, each method forwarded 1,000 overlapping box pairs in pairs_z, 97,000 in rows and 45,464 in lattice to the same sphere test. The harness checks predicted final positions and velocities, momentum, angular momentum, energy loss, event counts, checkpoint round trips and equality against the exhaustive run. Separate tests check pair sets directly, including flat and touching bounds.

In the lattice the hierarchy performed 12.4 times fewer pair tests than the adaptive sweep. The impact took about 3.78 ms versus 3.23 ms. The two strategies do different work before reaching a leaf. This trial cannot isolate construction from traversal or predict the cost of refitting a retained hierarchy.

The CSV reports 200,000 bytes of body capacity and 208,000 bytes of checkpoint payload per population. Those exclude transient search and solve storage. The benchmark starts with all moving participants supplied. It excludes world placement discovery, geometry paging, local wake, rendering and disk I/O. The [tray and material checks](../../tests/spatial_contact.cpp) exercise fixed spatial support separately.
