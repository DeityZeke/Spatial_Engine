# Experimental results

## Open fire scaling

2026-12-24 · [Interactive slices](2026-12-24-fires.html) · [Raw measurements](2026-12-24-fires.csv) · [Run instructions](../README.md#open-fire-scaling) · [Source](../fires.cpp)

One shared 72 × 72 × 6 m patch, sealed floor, ambient supply at the top and sides, 12 °C and 20.90% oxygen. No walls, roofs, wind or other objects. Each burner starts with 18 MJ at 21 kW nominal, in its own fine cell 0.25 m above the floor. The same centred rectangular layouts use 6 m spacing first and 1 m spacing second. All temperatures are **simulated air at 20 s**. Each gap sample is halfway between adjacent sources on a row or column, at 1.25 m above the floor. The source maximum is the hottest burner cell at 0.25 m.

| Fires | Spacing m | Mean gap °C | Max source °C | Min source O₂ % | Leaves | Tracked MiB | Mean ms | p99 ms |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 10 | 6 | 12.24 | 102.57 | 20.23 | 44,117 | 9.09 | 4.70 | 11.65 |
| 20 | 6 | 12.24 | 102.87 | 20.23 | 56,773 | 11.66 | 5.64 | 15.35 |
| 50 | 6 | 12.24 | 102.91 | 20.23 | 94,769 | 19.36 | 8.55 | 25.31 |
| 100 | 6 | 12.24 | 102.92 | 20.23 | 157,937 | 32.14 | 13.64 | 42.98 |
| 144 | 6 | 12.24 | 102.92 | 20.23 | 212,047 | 43.08 | 18.02 | 57.12 |
| 10 | 1 | 54.32 | 122.58 | 20.09 | 34,107 | 7.05 | 3.96 | 8.89 |
| 20 | 1 | 55.96 | 198.77 | 19.53 | 34,933 | 7.22 | 4.11 | 10.38 |
| 50 | 1 | 58.52 | 271.78 | 18.97 | 38,279 | 7.89 | 4.26 | 9.87 |
| 100 | 1 | 71.57 | 426.65 | 17.86 | 42,598 | 8.75 | 4.63 | 11.05 |
| 144 | 1 | 87.29 | 553.50 | 16.92 | 46,084 | 9.45 | 4.95 | 11.63 |

**Overlap.** In a supplemental 10 × 10 array, 6, 5, 4, 3, 2 and 1 m spacings gave 12.24, 12.76, 14.31, 19.26, 38.92 and 71.57 °C mean gap air. At 4 m none of 180 gaps reached 5 K above ambient. At 3 m all 180 did. This diagnostic threshold is specific to this height, time and array. The single-source control reached 101.98 °C at the burner. Wide arrays stayed near this value. In the 144-fire cluster mean source air reached 189.94 °C with a much hotter centre. Oxygen throttling reduced final aggregate power from 3,024 to 2,991.9 kW. Net smoke export rose from 2.53 units spread out to 31.78 clustered. The outer reservoir distance changes with array footprint. The open top bounds plume travel. This is a coarse transport model with no radiation between fires or calibrated fire dynamics.

**Cost.** Median of three run means and median of three within-run 99th percentiles, including ignition and refinement. The empty patch averaged 0.61 ms and one fire 3.93 ms. At 144 fires, the wide array ended with 4.6 times as many flow cells as the cluster. Wide runs averaged 17.93–18.07 ms across 400 steps, rising to 26.86 ms for the median final 100-step interval. Of 1,200 steps, 34 exceeded the 50 ms simulation interval, versus zero clustered. At 100 wide, four did. Regridding remains expensive. At 144 wide, steps with a rebuild averaged about 39 ms. The exact sleep rule left zero cells sleeping at the end of every lit run. Even small residuals and the pressure solve can keep a large patch awake.

**Scope.** Ryzen 7 7800X3D, Windows 10.0.19045, LLVM MinGW release, single-threaded CPU simulation following 0cf8b17. A full fine lattice here would have 248,832 cells. The tracked storage column uses retained capacities at 20 s, excluding temporary work, allocator overhead and rendering. Max absolute residuals across all 48 runs were below 0.000003 J, 0.000000004 reference m³ each of air and oxygen, and 0.0000000001 tracer units. This checks accounting. No steady state, visual frame rate or real-world temperatures are inferred.

## Atmospheric propagation and cooldown

2026-12-24 · R8b, Windows release, local desktop. [CSV](2026-12-24-r8b.csv) from [air_field_tests --front](../../tests/README.md#atmospheric-propagation-and-cooldown). Each row times full 50 ms simulation steps, excluding balance checks and output. One run per configuration. Compare 20 simulated seconds with identical inputs. Arrival is cumulative net export reaching 0.001 tracer units. A value of −1 means it never crossed. Peak error is the largest absolute difference in cumulative export from the matching fine run at any tick.

| Open fire | Arrival s | Export at 20 s | Peak error | Leaves | Tracked B | Mean ms | p99 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Uniform fine | 14.15 | 0.0282703 | 0 | 1,728 | 373,384 | 0.177 | 0.256 |
| R8 reactive policy | 9.40 | 0.0393902 | 0.011120 | 972 | 214,976 | 0.082 | 0.305 |
| R8b adaptive | 13.80 | 0.0289543 | 0.000684 | 1,476 | 321,488 | 0.117 | 0.440 |

The new rule cuts the excess from 39.3% to 2.4%, at a higher mean cost than reactive and higher p99 than either control. The shaft and wind runs match fine arrival at 13.10 s and 2.15 s respectively. The shaft's peak error falls, though reactive ends slightly closer. All sealed runs export zero. Adaptive retains 72 smoke records there versus 272 reactive at the same 412 flow leaves. This measures agreement within a shared numerical model.

**Cooldown.** The five cool rows continue the open adaptive run after shutdown. Times cover each additional interval. Ticks and arrival remain cumulative. No further comparison curve is computed for these rows or the quiet controls. After another 60 s the spreading plume occupies 1,602 leaves. At 300 s after shutdown, 198 merges have recovered 216 leaves and 49,928 tracked bytes. The remaining 0.004386 tracer units and 218 J keep the field awake. Storage counts retained vector capacities and tracked material storage. It excludes transient solver buffers, allocator overhead and rendering.

**Quiet control.** A separate calm 12 × 6 × 12 m patch with no forcing has 18 zero records, 864 cells and 2,736 faces. Scanning for wake-up and skipping all transport averaged 0.0061 ms against 0.0776 ms exhaustive over 400 steps. Active plumes and nonzero wind can eliminate this saving. No world streaming or region residency claim follows from these finite trials.

## Adaptive atmosphere

2026-12-24 · Windows release build, local desktop. [Test protocol](../../tests/README.md#adaptive-atmosphere). Each [headless comparison](2026-12-24-r8.csv) covers 400 fixed steps of 50 ms. Stage 0 is open, 3 sealed and 6 a shaft with a low inlet. Width applies to both horizontal axes. Height is 6 m. The solver tracks one active patch. There are no dormant world extents in these measurements.

| Workload | Adaptive leaves | Fine leaves | Mean adaptive ms | Mean fine ms | Adaptive p99 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Open, 6 m | 972 | 1,728 | 0.084 | 0.170 | 0.255 |
| Sealed, 6 m | 412 | 1,728 | 0.120 | 0.266 | 0.249 |
| Shaft, 6 m | 685 | 1,728 | 0.138 | 0.235 | 0.280 |
| Sealed, 12 m | 1,060 | 6,912 | 0.180 | 0.709 | 0.350 |
| Four sealed sites, 12 m | 1,648 | 6,912 | 0.457 | 0.893 | 0.901 |

The CSV includes final interface and tracer counts, splits and merges, estimated storage and residuals. Tracked bytes include container capacities and thermal storage estimates. They omit scratch space, some shared geometry, driver allocations and allocator overhead. The mean over every tenth tick includes adaptation checks, staging and transport. In the open run those ticks averaged 0.178 ms. Its adaptive p99 exceeded the fixed fine p99 of 0.227 ms. Timings exclude initial construction, saving and drawing. The benchmark creates only the required owners. The interactive trial reserves 36.

Compare 640 half-metre cell centres in a 4 × 5 × 4 m volume around the first site after 20 seconds. Relative to the uniform 0.5 m solution, adaptive temperature RMS differences were 0.086 K open and 0.068 K with a shaft. The 1 m control differed by 4.65 and 3.39 K. Local agreement does not guarantee matching travel times. The open adaptive patch had already exported 0.03939 tracer units versus 0.02827 fine, a difference of about 39%. With a shaft the corresponding values were 0.09190 and 0.09227. Compare plume arrival and export on larger domains before treating this as a general atmospheric model.

The [grid](2026-12-24-r8-grid.csv) and [mesh](2026-12-24-r8-mesh.csv) traces contain selected F4 columns during a live open-shaft view after venting a smoky box. At 1920 × 1080 on the RTX 4070 Ti SUPER, 263 and 264 frames had median intervals of 17.07 and 17.01 ms, p95 of 17.44 and 17.37 ms and p99 of 17.69 and 17.73 ms. These short paced runs include presentation and the profiler. They exclude construction edits. They are not peak throughput estimates.

## Regional visibility and lighting

2026-12-24 · Windows, RTX 4070 Ti SUPER, 1920 × 1080 FIFO. [Protocol](../../tests/README.md#regional-fields-and-visibility). These are short local runs with other desktop activity. Compare work counts first. GPU timestamps include raster work. Separate comparison captures are outside timed frames.

- R5b [grid](2026-12-24-r5b-grid.csv) and [mesh](2026-12-24-r5b-mesh.csv) each have 56 rows. In the lane, 8/16/32/64 m groups tested 345/481/648/1,225 parts against 2,301 flat tests, drawing the same 330. Looking away rejected the root. The overview tested every part plus the groups. Region payload includes a retained index until replaced. Build time sums rebuilds over the pass. Publication metrics repeat for each pose. All full-detail paths matched exactly. GPU + LOD changed 229,926 overview pixels in each client.
- R6 [grid](2026-12-24-r6-grid.csv) and [mesh](2026-12-24-r6-mesh.csv) each have 18 rows. Tiles reduced sampled overview visits from 321,600 to 19,072 with identical final pixels and shadow counts. Grid median GPU time fell from 7.58 to 7.22 ms there. The mesh street view ran slower with tiles. Sampled visits count surface list entries, including inactive entries in All. Each method forces one upload. First preparation may include a changed field. With the lamp off, opening the door raised mean path red from 30.12 to 47.71 in both games.
- [Torch field](2026-12-24-r6-torches.csv) uses the headless CPU implementation. For one million active sources, generation took 7.16 ms and indexing 74.63 ms with 124,524,068 payload bytes. A cached 64-probe batch took 0.0121 ms median versus 87.37 ms exhaustive. Visits fell from 64 million to 2,704 with 1,024 shadow tests and 906 contributions. In the 50,000-source cluster both methods visited 3.2 million records and tiles were slower. All 19 cases had zero RGB error. This excludes simulation, graphics and incremental updates.

## Modular village

2026-12-24 · [Grid](2026-12-24-r5-grid.csv) and [mesh](2026-12-24-r5-mesh.csv) compare four [R5 drawing modes](../../tests/README.md#modular-village) across seven poses. Each view publishes once. The placement bytes and publication time repeat across its four rows. Order starts at zero. Raster time is included in the GPU interval. Frame readback counts exclude the separate image comparison. The mapped selection counters still return to the host.

## Stove yard

2026-12-24 · [Grid](2026-12-24-r4-grid.csv) and [mesh](2026-12-24-r4-mesh.csv) each ran the [same interactive edit sequence](../../tests/README.md#stove-yard) across 100 stove placements. Count file transfers separately from GPU page writes. Private bytes and mesh bytes overlap. Each row includes a single publication and a subsequent 20-frame timing sample.

## Surface comparison

2026-12-24 · [Grid](2026-12-24-r3-grid.csv) and [mesh](2026-12-24-r3-mesh.csv) each ran the same six paths in nine views. [CPU cuts](2026-12-24-r3-edits.csv) record 12 independent stove edits for each of two extraction methods. See [protocol, thresholds and limitations](../../tests/README.md#surface-comparison). Each path pays its preparation cost once across the views. GPU time includes the raster interval.

## Native asset inspection

2026-12-23 · [Grid](2026-12-23-r2-grid.csv) and [mesh](2026-12-23-r2-mesh.csv) use one shared voxel path. See [protocol, allocation scope and independent image checks](../../tests/README.md#native-asset-inspection). Each row summarizes 60 timed frames. Repeated pairs hold the camera fixed. The two client columns in the summary are repeat measurements, not a comparison between meshing and traversal.

## Renderer foundation

2026-12-23 · [Protocol and timings](../../tests/README.md#renderer-foundation). Each trace contains three views of 120 measured frames apiece. Compare [grid bitmap](2026-12-23-r1-grid-cpu.csv), [grid direct](2026-12-23-r1-grid-gpu.csv), [mesh bitmap](2026-12-23-r1-mesh-cpu.csv) and [mesh direct](2026-12-23-r1-mesh-gpu.csv). The [village regression](2026-12-23-r1-village.csv) runs separately without display. [Castle wall](2026-12-23-wall.csv) and [cast iron stove](2026-12-23-stove.csv) are CPU fixture checks. Wall rows share one decode.

The [vessel regression](2026-12-23-r1-vessels.csv) repeats the hydraulic cases. All 132 village and 16 vessel workloads preserved cabin saves across three search methods. All 444 rows matched the earlier gravity-fed run on scenario, population, step count, smoke search counters and collection. At 1,000 houses, shared search took 7.02 ms grid and 7.04 ms mesh per tick with 20 established fires. Running 1,000 taps without fires took 6.98 and 6.74 ms respectively. These timings are headless samples on the development machine.

## Earlier results

The gravity-fed tank milestone repeats the [full village matrix](2026-12-23-hydraulics-village.csv) and [vessel trials](2026-12-23-hydraulics.csv), including an open versus closed tap at every house. See [timings and limitations](../../tests/README.md#hydraulic-head). Live profile exports append `tank_kg,tap_kg_s,tap_m2` for the focused house.

The containment milestone repeats the village sweep [before](2026-12-23-containment-before.csv) and [after](2026-12-23-containment-after.csv) runoff, then exercises [dry stands and active rain capture](2026-12-23-vessels.csv). See [vessel workloads](../../tests/README.md#liquid-containment) for commands, timings and memory scope. The benchmark keeps the same CSV columns. New live range profiles append current vessel masses, water in transit, misses, overflow, rain imports and transfers to the skillet in kg.

The [shared inlet sweep](2026-12-23-inlets.csv) repeats the village workloads with three search paths and adds 20 established fires in both 20 and 1,000 houses. See [collection measurements](../../tests/README.md#shared-inlet-search). [Grid](2026-12-23-pages-grid.csv) and [mesh](2026-12-23-pages-mesh.csv) repeat the live street walk with [incremental geometry publication](../../tests/README.md#village-publication).

The [headless village sweep](2026-12-23-village.csv) compares exhaustive and indexed smoke queries in 1–1,000 houses. [Grid](2026-12-23-village-grid.csv) and [mesh](2026-12-23-village-mesh.csv) capture a 20-house street walk at 1080p. See [workloads, counters and limitations](../../tests/README.md#village-scale) and the [benchmark source](../village.cpp). The final eight live columns describe resident and potentially visible houses, burning houses, focused house number, live and submitted puffs, possible and filtered inlet pairs.

The [grid](2026-12-23-moisture-grid.csv) and [mesh](2026-12-23-moisture-mesh.csv) traces cover [ventilating a wet cabin](../../tests/README.md#window-condensation). The final six columns record current room vapour, fractional relative humidity, glass temperature, film mass and signed net external moisture mass and energy (positive outward). The older `vapour_kg` and `vapour_J` fields still count cumulative pan emissions. Only the new `room_vapour_kg` field is airborne inventory.

The [grid](2026-12-23-water-grid.csv) and [mesh](2026-12-23-water-mesh.csv) traces cover [residual boiling and a cold pour](../../tests/README.md#open-water). The last seven columns are liquid mass, liquid temperature (zero placeholder when empty), cumulative vapour mass and energy, last-step boiling and total vapour rates, and iron interface resistance. Boiling contributes to total vapour. Rates describe the most recent simulation step, including while paused.

The [grid](2026-12-23-range-grid.csv) and [mesh](2026-12-23-range-mesh.csv) range traces cover [draft changes and pan movement](../../tests/README.md#live-range-measurements) after restart. The final eight columns give lower-layer oxygen fraction, equivalent oxygen consumption rate, fire fraction, outward flue flow, measured firebox area, pan temperature, net contact power into the pan and net radiation into the lining. Iron temperature here is the centre plate. Rates are instantaneous. Energy columns sum steps within the frame.

The Forge [grid](2026-12-23-forge-grid.csv) and [mesh](2026-12-23-forge-mesh.csv) traces follow [melting and removal after restart](../../tests/README.md#live-forge-measurements). The final columns track optical upload bytes, temperatures, wax liquid fraction and instantaneous transfer rates. Wax heat to air is positive for loss. The copper readings are inactive in this kit.

The [grid](2026-12-23-afterheat-grid.csv) and [mesh](2026-12-23-afterheat-mesh.csv) traces cover [secondary radiation after extinguishing the fire](../../tests/README.md#live-afterheat-measurements). The four appended columns record the switch, signed instantaneous watts into copper, total joules exchanged internally by radiation during the frame and surface preparation time on placement. Preparation is part of edit time.

The [grid](2026-12-23-radiant-grid.csv) and [mesh](2026-12-23-radiant-mesh.csv) sessions compare [direct, shielded and disabled radiation](../../tests/README.md#live-radiant-measurements). The final five fields give the toggle and instantaneous absorbed watts at each piece. They describe the state at sampling time. Do not add these powers to the existing energy totals.

The [grid](2026-12-23-exposure-grid.csv) and [mesh](2026-12-23-exposure-mesh.csv) copper sessions cover [paused comparisons, placement changes and live advancement](../../tests/README.md#live-copper-measurements). The five new fields report the cooling mode, geometric fraction exposed, two signed powers and the instantaneous copper rate.

The [timber comparison](../../tests/README.md#timber-publication-measurements) covers sawing through pickup in both Windows games. See grid [baseline](2026-12-23-wood-grid-before.csv) and [incremental](2026-12-23-wood-grid.csv), mesh [baseline](2026-12-23-wood-mesh-before.csv) and [incremental](2026-12-23-wood-mesh.csv). Both revisions were measured locally during the same milestone.

The [grid](2026-12-23-fuel-grid.csv) and [mesh](2026-12-23-fuel-mesh.csv) traces cover [finite fuel and cabin heat at 1920 × 1080](../../tests/README.md#live-cabin-measurements). Loaded fuel is a remaining inventory. Burned energy, signed heat returned from solids and net ventilation loss are frame totals.

The [grid](2026-12-23-hearth-grid.csv) and [mesh](2026-12-23-hearth-mesh.csv) sessions capture [hearth contacts and placement updates](../../tests/README.md#movable-hearth). Compare isolated edits with the earlier board runs. The three additional CSV columns report construction writes, current contact count and internal heat transferred during the frame.

The [grid](2026-12-23-build-grid.csv) and [mesh](2026-12-23-build-mesh.csv) profiler exports cover the [first construction sessions](../../tests/README.md#construction-and-live-profiling). They are interactive samples with pauses, captures and mode switches.

The [2026-12-23 immutable publication trials](2026-12-23-publication.txt) compare geometry and placement publication, exclusive refit, reader retirement, scattered IDs and complete transactions. See [controls and limitations](../../tests/README.md#immutable-publication).

The [2026-12-23 material transaction trials](2026-12-23-transactions.txt) compare three before and three after runs. See [phase timings and allocation boundaries](../../tests/README.md#localized-material-transactions).

The [2026-12-22 population runs](2026-12-22-populations.txt) include three CPU and three Vulkan trials. See [populations and measurement boundaries](../../tests/README.md#represented-and-active-populations) for the controls, timing columns, failures and limitations.

The [2026-12-22 fragmentation runs](2026-12-22-fragments.txt) vary both logical extent and hole count. See [reproduction and limits](../../tests/README.md#fragmentation-and-recovery) for state counts, edit latency and GPU publication.

The [2026-12-22 checkpoint and grid run](2026-12-22-checkpoint-grid.txt) records the [checkpoint fixture](../../tests/README.md#checkpoint-recovery) and [GPU packing comparison](../../docs/research/GPU_Rendering.md#local-vulkan-comparison). Future runs should use unique run IDs and include raw output, configuration, seed, code revision, hardware/software versions, baseline, correctness checks, repair/observation settings, repeat count, uncertainty and reproduction steps. See [Verification and Benchmarking](../../docs/Verification_and_Benchmarking.md). Link accepted evidence from [Architecture Decisions](../../docs/Architecture_Decisions.md), not by modifying the design to imply measured results.
