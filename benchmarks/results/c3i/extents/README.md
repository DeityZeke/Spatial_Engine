# WS1 initial extent probes

1 January 2027 · Windows x64 · AMD Ryzen 7 7800X3D · Clang 23.1.8, Release, C++20 · C3i work on `08c2bca`

**Riverlands still requires a 4 km square.** A generic GEO1 provider admitted all 21 width and seed combinations. The connected Riverlands provider rejected all 18 combinations outside 4 km. The game's own atlas entry point also refused a generic provider of each nonstandard width. No unsupported world was launched. See the [source audit and WS1 plan](../../../../docs/research/World_Extents.md) and [probe](../../../world_extents.cpp).

## Matched local work

[Measurements](world.csv) use geology seeds 3701, 7793 and 9187, no regional recipe, 384 m depth and fixed physical feature sizes. Each local fill covers 16 × 16 × 16 unit cells from (−8, 56, −8). For each seed, direct point queries on the 4 km provider supply the reference array. Both bulk fill and retained columns must match every material at every width. The diagonal work samples `surface(x,x)` once per integer X across the full square.

| Width km | Fill median µs | P95 | P99 | Max | Retained median µs | Diagonal median ms | Calculated flat atlas bytes |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 54.2 | 60.6 | 65.2 | 69.7 | 17.4 | 0.252 | 504,008 |
| 2 | 54.8 | 60.1 | 63.3 | 63.4 | 17.7 | 0.551 | 2,008,008 |
| 4 | 54.2 | 57.9 | 59.6 | 60.5 | 17.6 | 1.160 | 8,016,008 |
| 8 | 53.6 | 57.7 | 61.1 | 64.3 | 17.2 | 2.365 | 32,032,008 |
| 20 | 54.1 | 80.3 | 95.3 | 105.2 | 17.5 | 6.000 | 200,080,008 |
| 32 | 53.5 | 57.2 | 59.5 | 60.9 | 17.5 | 9.528 | 512,128,008 |
| 64 | 53.1 | 57.1 | 59.4 | 61.1 | 17.3 | 19.150 | 2,048,256,008 |
| 128 | Rejected | — | — | — | — | — | 8,192,512,008 |

The table shows seed 3701 with nearest-rank percentiles over 100 local trials and eight diagonal trips. Across all seeds the fill medians were 52.6–55.2 µs. The highest individual fill was 140.4 µs. Retained reads took 16.8–17.7 µs median, excluding preparation of the 256 columns. The columns and output occupied 43,008 bytes together. The width sweep showed little change in fixed local work. The longer diagonal visits proportionately more locations.

The rightmost column uses `8 × (width_metres / 4 + 1)²`, two 32-bit words per sample with both endpoints. These are **calculated payloads**, excluding vegetation, terrain owners, other GPU buffers, staging and copies. Only the 4 km atlas was allocated. The 128 km line is arithmetic beyond even the generic provider's width range.

### Edits, observation and population

At each extent a fresh owner reported 112 bytes via `storageBytes()` and a 36-byte GEO1 checkpoint. One 1 m³ granite removal at (0, −220, 0) transferred 2,710 kg and increased the checkpoint to 60 bytes. Dig medians ranged from 1.1 to 1.4 µs. Restoration into a reused destination took 1.2–1.6 µs median. The restored owner reported 1,120 bytes, with a new journal starting at the saved revision. These figures measure the provider's own accounting and serialized size. They omit allocator overhead and process residency.

The [checks](../../../world_extents.cpp) compare checkpoint bytes before and after passive observation, require restoration to reproduce the original bytes, verify retained-column occupancy through removal and replacement, reject repeat digs, and check the deep half-open boundaries against granite and unknown cells. Direct sampling and fill share the generator, so agreeing on the 4 km array tests traversal and width invariance without independently proving generated geography.

At 4 km we varied **remote edit count** without changing the returned 16³ block. All removals lie at Z ≥ 128 m. The table gives median µs per batch of 32 deep fills, each batch repeated 100 times.

| Removals | Same X interval | Other X interval | Reported provider bytes | Checkpoint bytes |
|---:|---:|---:|---:|---:|
| 0 | 1.1 | 1.2 | 112 | 36 |
| 64 | 5.6 | 1.2 | 73,328 | 1,572 |
| 512 | 61.6 | 1.3 | 524,912 | 12,324 |
| 1,024 | 123.6 | 1.3 | 1,041,008 | 24,612 |

[Geology::fill](../../../../game/generation/geology.cpp) starts at an ordered lower bound and scans until the X window ends. Unrelated edits at X = 0 still enter the scan. Moving them to X = 1,024 skips them. This is a real spatial selectivity cost even though logical width by itself was inexpensive. Retain this control when comparing a regional edit directory.

## Riverlands controls

[Admission log](admission.csv). GEO1 allows even widths from 1,000 through 64,000 m. The probe rejected 998, 1,001, 64,002 and 128,000. Generic depth endpoints 128 and 4,096 passed, and 127 and 4,097 failed. The regional constructor requires 4,000 m, depth 384 and base geology seed 3701. A connected Riverlands layout also requires an organic recipe and nonzero region seed. The table below changes the **region seed**, retaining the base geology seed.

| Region seed | Atlas ms | Terrain start ms | Stand creation ms | Stand entries | Published bytes | Publish median ms |
|---:|---:|---:|---:|---:|---:|---:|
| 3701 | 254.04 | 258.83 | 466.92 | 48,435 | 3,004,860 | 7.34 |
| 7793 | 251.68 | 256.99 | 449.11 | 45,366 | 2,879,696 | 7.04 |
| 9187 | 291.36 | 256.58 | 480.91 | 49,738 | 3,061,524 | 7.41 |

Each atlas, connected terrain start and first stand construction is a single sample. The atlas was measured separately. The stand includes ground plants and scree as well as trees. In this headless process the first call to the forest shape library generated 38,603,400 bytes of words in 1.337 s. The normal packaged loader was not used. This separate one-time cost precedes all three stand trials. Each publication built a fresh directory and records 16 times, with exact equality checked outside the timer. No Vulkan rendering, server join, vegetation physics or whole-game loading was timed.

## Reproduce

Use a configured Release Ninja directory with `SPATIAL_CLEARING=ON` and `SPATIAL_PREVIEW=OFF`. The executable accepts no input, writes CSV measurements on standard output and the admission log on standard error. A failed invariant produces a nonzero exit code.

```powershell
cmake --build build-i-scale --target world_extents_bench geology_tests watershed_tests
ctest --test-dir build-i-scale -R '^(geology|watershed)$' --output-on-failure
./build-i-scale/world_extents_bench.exe
```

The [two existing controls](ctest.txt) passed. A second build with `SPATIAL_CLEARING=OFF` repeated the [provider probes](provider-only.csv) and [regional constructor checks](provider-admission.csv). That path still links the game-specific geology model. It omits terrain and forest experiments. None of these runs qualifies a variable-sized playable world.
