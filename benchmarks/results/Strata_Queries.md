# GEO2 · Causeway geometry checks and CPU measurements

29 December 2026, following `a8ca5d6`. [Provider](../../game/terrain/strata.hpp) · [Site](../../examples/strata_site.hpp) · [Tests](../../tests/strata.cpp) · [Benchmark](../strata.cpp) · [GEO1 control](Geology.md)

The local chart preserves the sloping floor and overhang together. A direct pick is practical for occasional short rays. For repeated long rays the existing engine obstacle index repays its build cost quickly. The dense controls are fast point samplers with measurable losses at opening edges.

## Geometry evidence

The chart spans X [−128, −64), Z [544, 608) m. From the base at −12 m to the rounded-up upper bound at +10 m, **24,006.944340 m³ is solid and 66,105.055660 m³ is available**. The latter includes 879.998728 m³ between a floor and a ceiling. This integrates the gap at each ceiling triangle's centroid times its projected area. It includes low clearances and says nothing about a player's reachable volume.

- The exposed surface has 25,452 triangles, including 2,220 ceilings. Adding a base and sides for accounting gives 47,284 triangles at 23,638 unique positions. Every directed edge pairs once in reverse and every vertex has one cyclic fan. Signed tetrahedra and the material ledger agree to the shown precision. Sampling just above and below each exposed triangle checks orientation and material.
- At 1,281 ceiling centroids with a gap of at least 2 m and a roof at least 1 m thick, successive upward probes found floor, soffit and crest. Another 96 oblique rays matched exhaustive triangle queries. Shared edges, zero reach, grazing, negative ownership boundaries and starts inside rock have separate controls.
- A synthetic six-triangle depression removes 0.25 m³ each of granite and limestone, 677.5 kg and 650 kg. Clipping by height gives a footprint of 0.75 m² and capacity of 0.0625 m³ at half depth. At the surrounding rim these become 3 m² and 0.5 m³. The depth is 0.5 m at the deepest point.
- A 2/1024 m wide fracture under a 1/1024 m lid checks straight sight lines with zero, one and two open ends. One floor cut increases the triangular throat from 2/1024 to 2.25/1024 m² and replacement restores it. Cuts through the entire lid fail.
- The first qualifying interior knot used for three 0.25 m cuts in the authored chart transfers 0.0703125 m³ in total. The closed surface and ledger then give 24,006.874027 m³. Recovery checks volume, mass, thermal capacity and energy by material across undo and restart. Tests also cover journal retirement, stale edits, incompatible layouts, corruption and resealed invalid records.

These are geometry checks. A single floor and at most one overburden interval per column cannot represent arbitrary stacked caves. General connectivity, fluid transport, air exchange, independent playability and arbitrary input manifoldness remain outside these checks.

## CPU results

Windows x64, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, C++20 Release. Nine timed batches on a shared desktop, medians below. Each generation builds and validates a fresh chart including authored relief. Each query batch reads 65,536 random positions in the same box using seed 3701. Direct GEO1 recomputes procedural rock there and describes different terrain.

| Logical width | Generate and validate, ms | GEO2 points, ms | GEO1 direct points, ms |
|---:|---:|---:|---:|
| 4 km | 6.594 | 4.469 | 19.132 |
| 16 km | 6.481 | 4.434 | 19.081 |
| 64 km | 6.508 | 4.505 | 19.180 |

The 1 km world ends before the site's first Z coordinate. Larger extents leave this bounded resident workload unchanged at 10,712 knots, 431,024 tracked provider bytes, 430,528 live allocation bytes and 1,216,960 peak requested allocation bytes during generation. Expanding the active region was not measured.

### Sampling cost and lost detail

Dense controls sample the same chart at cell centres and store rock IDs as bytes. The build column excludes chart generation. Point lookups have a known in-bounds precondition. Each disagreement count is out of 65,536 positions. All mismatches include rock substitutions and solid/air errors. Top errors compare the highest occupied boundary at the probe's horizontal position, so missing a thin roof can expose a floor metres below. They are sampled vertical distances.

| Pitch | Dense bytes | Build, ms | Points, ms | Solid, m³ | Solid/air errors | All mismatches | Top RMS / max, m |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 m | 90,112 | 0.218 | 0.073 | 24,043.000 | 1,172 | 1,689 | 0.751 / 11.494 |
| 0.5 m | 720,896 | 1.243 | 0.093 | 23,988.625 | 577 | 652 | 0.468 / 8.587 |
| 0.25 m | 5,767,168 | 6.809 | 0.107 | 24,009.422 | 255 | 257 | 0.370 / 8.587 |

### Derived geometry, revisions and recovery

Extracting all exposed triangles cost 0.252 ms and held 3,085,056 bytes of vector capacity. Full extraction plus an `Obstacles` index cost 10.310 ms, held 3,159,288 allocated bytes and peaked at 8,687,736 additional bytes. Neither ray loop allocated. Every sampled hit or miss agreed within 1e−8 m. Direct picks additionally identify the face and editable knot. The index answers distance alone.

| Reach | Rays | Hits | Direct per ray, µs | Indexed per ray, µs |
|---:|---:|---:|---:|---:|
| 6 m | 2,048 | 915 | 1.257 | 0.565 |
| 60 m | 256 | 142 | 47.435 | 0.451 |

Direct picking scans the horizontal rectangle bounded by the ray endpoints. Reusing an index is attractive for long rays on stable geometry. An index would need refresh after edits. The edit timer measures only the source and journal. It excludes derivative rebuilds, renderer work and display latency.

A full material ledger took 202 µs. After filling the journal, 128 consecutive ceiling cut and undo pairs cost 432.8 µs, about 3.38 µs per pair. The batch made 8,448 allocation requests and peaked 8,704 bytes above its starting state. After three outstanding cuts the provider tracked 439,824 bytes. The checkpoint grew from 28 to 76 bytes. Encoding took about 0.5 µs near timer precision. Regenerating and restoring took 6.566 ms. This replay needs the original site rules and compatible layout.

## Reproduction

The run used direct Release driver compilation against the project's Release libraries. The CMake targets build the same sources.

```powershell
cmake --build build --config Release --target strata_tests strata_bench
.\build\strata_tests.exe
.\build\strata_bench.exe
```

The allocation meter counts ordinary C++ allocation requests, excluding object storage on the stack, allocator metadata and GPU memory. The raw rows report maxima above each operation's initial live bytes. Time excludes the result check and destruction of returned objects. The checksum sums consumed outputs to keep work observable.

<details><summary>Recorded benchmark output</summary>

```text
work,width_m,batch,repeats,max_live_growth_B,max_peak_growth_B,max_allocations,median_batch_us,max_batch_us,checksum
generate_validate,4000,1,9,430528,1216960,37,6594.3,6730.7,3879216
# nodes=10712,provider_bytes=431024,checkpoint_bytes=28
point_GEO2,4000,65536,9,0,0,0,4469.1,4672.6,745911
point_GEO1,4000,65536,9,0,0,0,19131.6,19948.2,282618
# region_height_m=22,solid_m3=24006.9443397
resample,4000,90112,9,90112,90112,1,217.9,262.3,216387
point_dense,4000,65536,9,0,0,0,73.3,76.9,747567
# pitch_m=1,solid_m3=24043,solid_air_disagreements=1172,all_disagreements=1689,max_top_m=11.4935947506,rms_top_m=0.750541615063
resample,4000,720896,9,720896,720896,1,1242.9,1386.9,215897.625
point_dense,4000,65536,9,0,0,0,92.9,176.9,746271
# pitch_m=0.5,solid_m3=23988.625,solid_air_disagreements=577,all_disagreements=652,max_top_m=8.58693717455,rms_top_m=0.467530608801
resample,4000,5767168,9,5767168,5767168,1,6808.8,9172.8,216084.796875
point_dense,4000,65536,9,0,0,0,106.5,513.6,744930
# pitch_m=0.25,solid_m3=24009.421875,solid_air_disagreements=255,all_disagreements=257,max_top_m=8.58693717455,rms_top_m=0.370319425549
extract,4000,1,9,3085056,3085056,1,251.8,364,229068
extract_index,4000,1,9,3159288,8687736,4,10309.7,10753.2,28433592
pick_GEO2,4000,2048,9,0,0,0,2574.1,2629.4,10887.7337049
distance_index,4000,2048,9,0,0,0,1157.9,1232.6,10887.7337049
# reach_m=6,hits=915
pick_GEO2,4000,256,9,0,0,0,12143.4,13190.2,5533.75828718
distance_index,4000,256,9,0,0,0,115.5,256.4,5533.75828718
# reach_m=60,hits=142
ledger,4000,1,9,0,0,0,202,211.1,216062.499057
edit_undo,4000,128,9,0,8704,8448,432.8,436.5,12105
checkpoint,4000,1,9,128,192,8,0.5,1,684
regenerate_restore,4000,1,9,430624,1216960,49,6566.4,6679.9,0.6328125
# edited_bytes=439824,checkpoint_bytes=76,stock_m3=0.0703125
generate_validate,16000,1,9,430528,1216960,37,6481.4,6670.6,3879216
# nodes=10712,provider_bytes=431024,checkpoint_bytes=28
point_GEO2,16000,65536,9,0,0,0,4433.7,4478.3,745911
point_GEO1,16000,65536,9,0,0,0,19080.8,19374.7,282618
generate_validate,64000,1,9,430528,1216960,37,6508.2,6604.7,3879216
# nodes=10712,provider_bytes=431024,checkpoint_bytes=28
point_GEO2,64000,65536,9,0,0,0,4504.6,4607.7,745911
point_GEO1,64000,65536,9,0,0,0,19179.5,19730,282618
```

</details>
