# Benchmark workloads

[C3 paired measurements](results/c3/README.md) describe the unified client, headless suites and [session runner](../scripts/c3_measure.ps1). Historical references to two executables identify grid and traditional geometry runs. Use [one client](../docs/Application_Lifecycle.md) for current comparisons.

## Regional sessions

Build `regional_session_bench` with Clearing, then run it with no arguments. It checks two real loopback readers against an unobserved river and oak. Save stdout for the per-step CSV and stderr for total server bytes. Use [the original and regional controls](results/P1i_Wire.md#reproduction) and [transport wake comparison](results/P1i_Sessions.md). The engine-only `record_delta_tests --bench` compares bounded sparse and full encodings on synthetic records.

## Spatial queries and evidence

[Reproduction and decisions](results/SX1.md). Release targets `sx_address_bench`, `sx_bits_bench`, `sx_ray_bench`, `sx_evidence_bench` and, with Clearing, `sx_pick_bench`. Pass `water` to the evidence benchmark for Reed Hollow. The default measures edit and query policies. The optional shader and frame studies require Vulkan.

## Crown Massif and regional water

Build `watershed_bench` and run with `relief` for terrain profiles or `regions` for paired water histories. [Results and controls](results/Regions.md) · [Restart, view and airflow tests](results/Regions_Replay.md)

## Organic terrain and Reed Hollow

Build `watershed_bench` explicitly. Run with `plan` for region areas or no arguments for finite water, local and full updates and step comparisons. [Method, CSVs and play](results/Watershed.md) · [Client saves](results/Watershed_Replay.md)

## Western ranges and connected Dry Fork

Build `territories_bench` and `delta_bench` explicitly. [Template and rocks](results/Territories_CPU.md) · [Hydraulics](results/Delta_CPU.md) · [Both clients and cave timings](results/World.md). Use the default WQ4 survey for these tests. Set `SPATIAL_WQ3_TERRAIN=1` when repeating the older four-view Dry Fork study.


## Dry Fork and cave rendering

[Hydraulic benchmark](results/Fork_CPU.md) measures travel, storage, gate response, reversal and scale. [Regional tests](results/Regional_CPU.md) measure elevation, materials, placement and readmission. Compare [world replay](results/Fork_Replay.md) with [eight paced views](results/Dry_Fork.md). The [cave study](results/Caves.md) retains two historical shaders, diagnostic variants and two clients at the same poses.

## Eastern Ranges

[Landscape](results/Landscape_CPU.md#reproduce) compares full population with tile selection, two profiles and four densities. [Lakes](results/Lakes_CPU.md#reproduce) covers spill, lowering, overfill refusal, long runs and 1–1,000 independent copies. [Client replay](results/Eastern_Replay.md) reports tracked storage, publication and restart. [Seven views](results/Landscape.md) exercise both Vulkan clients.

## Wet chamber

[Geometry and liquid](results/Wet_CPU.md#reproduction) uses `chamber_water_bench` for a one-hour sweep, collar checks, edit history and retained versus repeated geometry. [Replay](results/Wet_Replay.md) compares saved worlds. [Play and frame costs](results/Wet.md) cover both Vulkan clients with `SPATIAL_WET_STUDY=1`.

## Sloped excavations

[GEO2k](results/Space_CPU.md#reproduction) uses `space_read_bench` with no options, `--reverse` and `--survey`. Compare complete reads and retained queries to a centre-sampling baseline. [Chamber views](results/Space.md) cover the two playable clients.

[GEO2j](results/Wedge.md#reproduction) adds `chisel_hits` with `--wedge` after the shader path. Use `SPATIAL_WEDGE_STUDY=1` with `--basin-study` for matched views in both clients. [CPU comparisons](results/Wedge_CPU.md#reproduction) use `wedge_cuts_bench` and `--reverse`.

## Overlapping excavations

[GEO2i](results/Union.md) adds `chisel_hits --overlap` after the shader path, plus `SPATIAL_UNION_STUDY=1` with `--basin-study`. [CPU comparisons](results/Union_CPU.md) use `union_cuts_bench` and `--reverse`. Try `--quick` for a shorter run.

## Red Basin outcrop

[GEO2h measurements](results/Chisel.md) use `chisel_bench` for clipping, inventory and replay, `chisel_hits` for first contact and material agreement, and `SPATIAL_CHISEL_STUDY=1` with `--basin-study` for both games. The [CPU study](results/Chisel_CPU.md) distinguishes temporary geometry, live exceptions and checkpoint costs.

## Intersections and shapes

[GEO2f](results/Joint.md) runs the Geography GPU study, the optional `joint_hits` contact and section comparison, [CPU transects and material inventories](results/Joint_CPU.md) using `joint_bench`, and [corner and fitting experiments](results/Profiles.md) using `profiles_bench`. Use both CPU benchmark orders before interpreting edit costs.

## Eastern mesa

Run `fit_bench` for the two fractures and the rectangular survey or add `--cost` for cut, packing and replay costs. Build `fit_hits` on Windows for the optional Vulkan trace comparison. Set `SPATIAL_FIT_STUDY=1` when running either client with `--basin-study`. [Comparison and reproduction](results/Fit.md) · [Separate laboratory mesa diagnosis](results/Mesa.md)

## Geography

Build `ridge_bench` for the 72 placement and representation comparisons. Run each Vulkan client with `--geography-study` for the two-pass draw, paired excavation and upload measurements. [Procedure and results](results/Geography.md)

## Adjustable crossing

Use `strata_bench --basin` for chart generation, dry capacity, edits and restoration. Set `SPATIAL_BASIN_LIGHTS=1` for the optional lighting breakdown with `--basin-study`, or `SPATIAL_STARTUP=1` for first-frame timings. [GEO2c evidence and controls](results/Seam.md)

## Red Basin

Build `strata_bench` and run `strata_bench --basin` for the paired region trial. Use `--basin-control` and `--basin-study` with each Windows client for the seven camera comparisons. [Reproduction and scope](results/Red_Basin.md) · [Integration method](results/Rock_Beds.md)

## Stone gates

Build the optional `strata_bench` target and follow the [CPU comparison](results/Strata_Queries.md). On the Windows host use `--strata-control` and `--strata-study` on each client for matched dry-lake and shaped-site poses, each run twice. [Settings and gallery](results/Gorge.md).

## Terrain wind, shaped water and pacing

Build `rock_site_bench`, `terrain_air_tests`, `microvoxel` and `traditional_3d` in Release. Run the first two for [G2 and I2d](results/Rock_Site.md) and [projection and recovery](results/Terrain_Air.md). Run the clients with `--falls-study` for the [9,000-step comparison](results/Terrain_Integration.md). Use `--pacing-study` and `--oak-pacing-study` with [the pacing controls](results/Terrain_Pacing.md). Keep measurement runs separate from compilation and other GPU work.

Build `reach_bench sculpt_population_bench` in Release with the clearing library enabled. Run `build\reach_bench.exe` and `build\sculpt_population_bench.exe .` from the root. See [three hollows](results/Ridge.md), [client tours](results/Ridge_Replay.md), [oak populations](results/Sculpt_Population.md), [device buffers](results/Oak_Allocation.md) and [timber ownership](results/Oak_Stock.md).


## Sculpted oak

Build `sculpt_oak_bench` with the clearing library. Run `build\sculpt_oak_bench.exe .` from the repository root for three CSV trials of the stove, arch, G2 trunk and new oak. [Report and gallery](results/Sculpting_G3.md) cover unpacked and compact data, surface generation and carving.

## Generated terrain and alternatives

For I2b and G2 build `twin_pools_bench cap_water_bench sculpt_arch_bench` in Release. Each emits CSV to standard output. The last requires the clearing library. See [reversible channels](results/Twin_Pools.md), [shaped capacity](results/Cap_Water.md) and [editable solids](results/Sculpting_G2.md). Run `--twin-pools-study` and `--terrain-study` separately in both Vulkan clients for [observed playback](results/Twin_Replay.md) and [lighting](results/Terrain_Light.md).

Build the requested Release targets with `cmake --build build --config Release --target terrain_water_bench sculpt_bench mutable_stock_bench ren_residency_bench`. Add `ren_comparison_bench` in a Vulkan build. The reports describe arguments and independent checks.

- [Finite water](results/Terrain_Water.md) measures a minute of closure, spill, excavation and observation controls. [Replay](results/Terrain_Water_Replay.md) uses `--terrain-water-study` in each client.
- [Sculpted solids](results/Sculpting.md) compares geometry and appearance at several scales. [Heated stock](results/Mutable_Stock.md) measures a receipt becoming independently mutable.
- [REN](results/Renderer_Comparison.md) separates GPU draw and preparation costs from terrain sampling, incremental publication and height errors.

See the [results index](results/README.md) for recorded measurements. Choose a [workload](../docs/Verification_and_Benchmarking.md#supplemental-workloads), record [populations](../docs/Verification_and_Benchmarking.md#population-accounting) for each phase and follow the [run protocol](../docs/Verification_and_Benchmarking.md#7-run-protocol-and-results-schema). Store actual run artifacts in [results/](results/README.md).

## Refinement and publication

Build `terrain_boundary_bench terrain_storage_bench observation_bench activation_staging_bench` and, with clearing, `terrain_view_bench` using `cmake --build build --target` followed by the desired names. Each prints CSV. The [terrain study](results/Terrain_Refinement.md) includes the Vulkan-only `--terrain-study` switch and baseline protocol. See the separate [storage workloads](results/Terrain_Storage.md) and [C2/C3 controls](results/Observation.md) for input paths, repetitions, excluded costs and reproduction.

## Activation and geological survey

Build the explicit Release targets `activation_bench`, `geology_bench` and, with clearing, `terrain_view_bench`. Each executable writes CSV to standard output. Keep each header with the data. The separate live traces require both Vulkan clients.

| Driver | Comparison |
|---|---|
| [Activation](activation.cpp) | Eager, polling, retained and selective discovery, including idle, sparse edits and bursts. [Physical checks and costs](results/Activation.md). |
| [Geology](geology.cpp) | Fixed requests at several extents, dense and compact regions, edit and save costs, mixed material brick study. [Controls](results/Geology.md). |
| [Terrain view](terrain_view.cpp) | Cold and stationary windows, traverses, page churn and restart. [Route, profiler and costs](results/Terrain.md). |

## Coupled motion and activity

Build the experiments separately in a Release configuration. Each driver writes CSV on standard output. Run the generators without a second benchmark competing for CPU time.

```powershell
cmake --build build --config Release --target moving_material_bench basin_channel_bench drift_log_bench activity_control_bench
.\build\moving_material_bench.exe
.\build\basin_channel_bench.exe
.\build\drift_log_bench.exe
.\build\activity_control_bench.exe
```

Use the [matched histories](results/README.md#moving-material-and-flowing-water) for free and supported motion, finite versus resolved tailwater, contact with and without aperture feedback, and polling versus skipping supported fixtures. The older atmospheric `activity_bench` remains independent.

## Settled water, pipes and levers

- Run [basin_spill_bench](basin_spill.cpp) for W2b. Include qualification, quiescence, a full save, expansion and a second release. Compare retained bytes and elapsed time separately. [Protocol](results/Basin_Spill.md)
- Run [water_line_bench](water_line.cpp) for W3. Compare gross and net mass, sensible heat and loss at matched interventions. Run [water_lever_bench](water_lever.cpp) with clearing enabled to test the changing hydraulic head at 30 to 960 Hz. [Protocol](results/Water_Line.md)
- Run [lever_bench](lever.cpp) with no arguments and again with `--population`. Separate prescribed mass exchange from external shaft work and stop losses. [Protocol](results/Guided_Lever.md)

## Spill and traction

Build `spill_bench` and `traction_bench` with or without the games. [Spill protocol](results/Finite_Spill.md) compares local work with a full sweep, a fixed wet footprint inside growing terrain and a widely active bed. Count flight and collected water. [Traction protocol](results/Disc_Traction.md) compares 60 and 240 Hz trajectories. Run again with `--population` for 64 Hz rolling, polling and known edits among balanced discs. Include final time catch-up.

## Waterwheel and shared profiles

[waterwheel_bench](waterwheel.cpp) emits 48-second histories or `--population` measurements. [Results](results/Waterwheel.md). The existing mill_matched_bench adds `--share` for [M1w](results/Mill_Matched.md#m1w-shared-relationship-profiles). Both are explicit clearing targets with headless execution.

## Winch and matched mill interactions

[winch_bench](winch.cpp) uses the playable gear profiles and reports 11 trials at three frequencies. Use `--population` for 1,000 independent drives. [W5b results](results/Winch.md).

[mill_matched_bench](mill_matched.cpp) copies pre-intervention states. Use `--switch` for 100 machines at two wind speeds or `--long` for the uninterrupted comparison. [M1v results](results/Mill_Matched.md). Both benchmarks are explicit targets with clearing enabled.

## Windmill phase and sluice

[Windmill comparison](results/Mill_Phase.md) · [mill_phase_bench](mill_phase.cpp) times 100 mills. Use `--history` to compare cumulative drift and `--edits` for independent sleeve insertions. The half-arc control runs outside the timings.

[Pressure-loaded gate](results/Sluice.md) · [sluice_bench](sluice.cpp) measures nine hydraulic histories at three rates. Use `--population` to compare resting gates with one or all counterweights changing. Both targets are explicit Release builds and write CSV to stdout.

## Retained windmill transmission

[M1t protocol and results](results/Mill_Retention.md) · [population benchmark](mechanical_scale.cpp) · [motion comparison](mill_retention.cpp). Compare the paired `--retained` run before changing step policy with `--coarse` or `--local`. The original M1s commands remain available.

## Mechanical populations, blocks and water

- [Mechanical scale protocol](results/Mechanical_Scale.md#reproduction-and-scope) · run `mechanical_scale_bench` and `mechanical_scale_bench --late` with clearing enabled. Keep timing separate from correctness and read costs.
- [Resting blocks](block_motion.cpp) · build and run `block_bench`. Each 64 Hz run applies the same one or ten 10 N load toggles per tick to independent resting stacks. Force a fresh solve by invalidating each untouched group, poll all groups with retention, then advance only the edited list. Catch up resting clocks before edits and at final read. Compare every final checkpoint byte and floor reaction against the baseline. Three repeats per size following a warm-up.
- [Block trials](block_trials.cpp) · run `block_trial_bench` with clearing enabled. Four seconds per setup, shelf withdrawn at 1 s. Compare 60 and 480 Hz calls, three repeats each after warm-up. Include timing and diagnostics, exclude fixture creation, shelf edit, drawing and saves. [Both results](results/README.md#block-motion-and-rest)
- [Settled water protocol](results/Settled_Basin.md#reproduce) · run `basin_bench` with or without clearing.

## Moving head transmission

Build `mill_bench` with clearing enabled. [Source](mill.cpp) runs the nine [Mill Lab](../games/clearing/README.md#mill-lab) kits plus kit 2 with the head locked. Each starts from rest and runs 960 ticks at 60 Hz with 14 m/s wind. Kit 1 starts aligned, all others at 45°. Repeat with a −90° wind change at 8 s and repeat both sets with the contact travel cap reduced from 0.003 to 0.0015 rad. Use kit 2 with and without the lock for the same starting wind.

Use 12 pegs on each wheel, 55 mm protrusion, 0.075 N·m·s/rad bearing drag and 1.375 additional steering drag. M1k rolls a 170 mm radius stone on a 320 mm orbit, 90 mm wide or 144 mm for kit 6, at 2600 kg/m³. The earlier M1j coaxial stones had radii of 225 and 325 mm and were 60 mm thick. Default resistance is 2 N·m. The brake adds 40 N·m. The load-free case sets useful resistance to zero. The vane sits 0.88 m aft or 1.12 m for the long arm. The input, shaft and stone dimensions differ from Sail Lab. [Matched rig test](../tests/README.md#moving-head-transmission).

CSV inertias are kg·m². Headings and wind are degrees. Spin is relative to the head, output relative to its fixed support. Signed air and contact work are per coordinate, positive into that motion. Positive and negative output revolutions are magnitudes. M1k reports total path in metres and signed stone revolutions and RPM around its own axle. Load work counts both directions. Brake heat is already included in heat. Max residual and sampled depth are over the entire run. The elapsed cost includes wind sampling, contacts, integration and diagnostics. Setup, drawing, saves and CSV writing are excluded. [Results](results/README.md#rolling-grindstone)

## Free yaw

Build `yaw_bench` with clearing enabled. [Source](yaw.cpp) writes one CSV row for each [Yaw Lab](../games/clearing/README.md#yaw-lab) trial at 60 and 120 Hz. Start at rest, heading zero, with uniform 14 m/s air from +45°. At 8 s switch to −45° and continue to 16 s. Two additional standard trials vary viscous head drag. Common spin drag is 0.16 N·m·s/rad.

The standard vane has eight planks at 0.74 m aft with 0.171 m² total face area (rounded), 8 mm thickness and 450 kg/m³ density. The rotor uses the [Sail Lab](#wind-driven-rotation) boards 0.36 m ahead of the pivot. Bare fixture inertias are 0.32 and 0.012 kg·m², with 4.2 replacing 0.32 in the ballast case.

Angles are degrees. Error is wind heading minus head angle wrapped to ±180°. First entry into ±5° and minimum signed error cover the first 8 s only. −1 s means no entry. Initial acceleration is in rad/s². Each work account covers the full run. Max residual is the largest absolute per-axis energy discrepancy at any tick. Divide serial elapsed microseconds by 960 for cost per 1/60 s including wind, pressure, integration and diagnostics. Exclude setup, graphics, saves and CSV output. [Results](results/README.md#free-yaw)

## Wind-driven rotation

Build the optional `sail_bench` target with clearing enabled and redirect its stdout to CSV. [Source](sail.cpp) runs 20 fresh [Sail Lab](../games/clearing/README.md#sail-lab) cases for 10 s each, first at 60 then 120 Hz with the same 0.003 rad travel limit. Measure the complete headless advance, including shelter construction when present, sampling, contact substeps and ledger checks. Exclude setup, graphics, persistence and CSV output. `us_per_60Hz` divides elapsed microseconds by 600 in both runs, so a 120 Hz row includes two ticks per interval.

Four arms of six 12 mm oak boards at 30° drive 12 against 12 pegs. Air is prescribed at 14 m/s and 1.225 kg/m³, C = 1.25. Use 0.075 N·m·s/rad drag per shaft and 2 N·m load on the output carrying a 0.185 m radius, 60 mm stone disc. Vary pitch, wind (7 or 18 m/s, 30° oblique, reversed or off), upstream geometry, arms, stone, peg count and length, separation and brake. Coast cuts the wind after 5 s. Record initial torque, inertias in kg·m², absolute peak rotor RPM, final signed speeds and travel, work channels and largest absolute mechanical residual. [Results](results/README.md#wind-driven-rotation)

## Perpendicular shafts

Run `peg_bench --cross` to time the nine [Cross Lab trials](../games/clearing/README.md#cross-lab) with the [Peg Lab protocol](#peg-wheels). Both kits use the same rig implementation. The contact geometry, inertias, supports and travel differ. The added CSV column `end_pushes` counts positive impulse rows from finite end or rim searches across all substeps. Several can occur in a single tick. The default command still runs the parallel set. [Results](results/README.md#perpendicular-shafts).

## Peg wheels

Build `peg_bench` with clearing enabled and redirect its standard output to CSV. [Workload](peg.cpp) uses the seven [game layouts](../games/clearing/README.md#peg-lab) with the same 5 N·m drive, 2 N·m load and 0.28 N·m·s/rad drag on each shaft. Time 360 ticks at 60 Hz from rest including discovery, response, diagnostics and ledger checks. Repeat with angular travel capped at 0.0015 rad instead of 0.003 rad. Reverse for one additional untimed second. Exclude setup, rendering, saves and CSV output. RPM and work columns sample six seconds, except reverse_rpm which reports the output at seven. A push tick contains at least one compressive impulse. Count the longest run without one, including startup and coast. [Results](results/README.md#peg-wheels).

## Rotor trains

Build `train_bench` in Release with clearing enabled and run it without arguments. [Source](train.cpp) · [Results](results/README.md#rotor-trains). Advance 360 ticks at 60 Hz from rest with a 6 N·m drive and a 2 N·m useful output load. Use 18 teeth at both ends, with 18, 22 or 27 teeth in the middle. Run the intact train, two adjacent cuts on B, two on C, 20 N·m extra C brake, and a C slide out after two seconds. Repeat with adaptive rows enabled. Time activation including the 128-sample qualification scan, control changes, both searches, simultaneous solves, advancement and diagnostic reads. Exclude rig construction, graphics, saves and CSV output.

For intact runs the ideal angular acceleration is 4 divided by Iₐ + (18 / teeth B)² Iᵦ + I꜀. Ideal RPM is zero-filled elsewhere. Only cut-B trials also record C RPM after one extra second of −6 N·m drive outside the timer. Report maximum tick-boundary residuals, the largest absolute unwrapped deviation from either ideal angle relation, substeps with both contacts active, per-interface retained substeps, advancing polygon tests and sampled geometric penetration. Free shafts can accumulate arbitrary phase. Geometric counters exclude the startup scan and retained rows.

## Adaptive gear contact

Build `retention_bench` in Release with clearing enabled. Run once without arguments and again with `--batch`. [Source](retention.cpp) · [Results](results/README.md#adaptive-gear-contact). Both paths use the same masks, mounts, initial alignment and receipts. Time the entire advance loop including discovery, transitions and diagnostics. Exclude construction, graphics and file output.

- Compare full contact and adaptive operation at 60 Hz for six seconds, starting at rest with +6 N·m and a 2 N·m B load. Run each kit intact, with one and two cut teeth and with input changes. In the changes trial raise B load to 3 at 2 s, reverse drive to −10 at 3 s and disconnect at 5.5 s.
- For the two-tooth overdrive jam, run three seconds at each combination of substep and profile factor 1, 2 and 4. Each step factor divides both detailed time and rim travel limits. Each profile factor multiplies flank segments and recomputes inertia. Reverse to −6 N·m for one extra second outside the timer. Only these rows use the reverse RPM column.
- First retained tick is one-based, −1 for none. Entries and exits count transitions. Sampled depth, peak tick-mean normal force, competing substeps and polygon tests cover geometric ticks only. Phase uses actual driver travel as in [M1c](#tooth-contact).
- Batch mode advances 96 independent pairs on one thread for 360 ticks, alternating the three kits. In the intact run all inputs stay constant. In the mixed run each successive four pairs have zero, zero, one and two cuts. For zero-based pair i raise load to 3 before tick 120+i and reverse to −10 before tick 228+i (zero-based). Record mean, nearest-rank p95, maximum and final 60-tick mean wall time. Sum useful work and report the largest absolute final balance error per pair.

## Tooth contact

Build `contact_bench` in Release with clearing enabled and run it without arguments. [Source](tooth_contact.cpp) · [Results](results/README.md#tooth-contact). Time an entire sequence of 60 Hz advances and diagnostic reads on one supported pair. Setup, ideal sampling, CSV writing, graphics and saves are outside the timer.

Each 18→27, 22→22 and 27→18 rig starts aligned at rest. Apply +6 N·m to A and 2 N·m resistance to B for three seconds. Repeat without candidate filters, remove the last one or two A teeth, increase spacing by 3 or 50 mm, or raise resistance to 12 N·m. Fast trials use 48 and 3 N·m for two seconds. The ideal columns always describe the intact nominal M1b pair under the same inputs.

Record summed receipts, elapsed microseconds per tick, substeps, polygon pair tests, pushing and competing substeps, sampled depth at substep starts and peak tick-mean force. Count only complete ticks without impulse after the first push, which is numbered from one (−1 if never). Phase is the largest absolute unwrapped B-angle error against the nominal ratio applied to **actual** A travel at tick boundaries. On a free shaft or with missing teeth, this can grow by design.

## External gears

Build `cmake --build build --target gear_bench` with clearing enabled. Run `build\gear_bench.exe` to print [CSV](results/README.md#external-gears). [Source](gears.cpp) · [controls](../tests/README.md#external-gears).

For each Gear Lab kit start at rest. Drive A at 6 N·m for 3 s. Balance with a productive B load for 3 s. Disengage for 1 s with unchanged inputs. Disconnect power and brake both shafts at 20 N·m for 5 s. Index B at rest and apply 6 N·m against a 10 N·m output load for 1 s. Reverse drive with 1 N·m load and 0.4 N·m per rad/s viscous resistance on each shaft for 3 s. In a separate reset, turn A one tooth in 1 s, capture B from rest and coast for 1 s.

Record signed RPM, transmitted torque, power and energy receipts. Reject absolute endpoint residuals over 1e−8 J. Each timing averages 100,000 passive sample and diagnostic calls across the most recent constant-input interval with a checksum. Exclude construction, edits, serialization, geometry and rendering. Use this as a single-pair query measurement only.

## Supported shaft

Build `cmake --build build --target mechanics_bench` in Release. Run `build\mechanics_bench.exe` for the [CSV](results/README.md#supported-shaft). [Source](mechanics.cpp) · [independent controls](../tests/README.md#supported-shaft).

Compare 1, 10, 100, 1,000 and 10,000 independent 2 kg·m² rotors over 12 simulated seconds. Start at rest, coast from 6 rad/s, accelerate from rest at 4 N·m, brake from 6 rad/s at 2 N·m, or switch between (+4 drive, 1 load) and (−3 drive, 0.5 load) each second. Reapply switch settings every half second. Mixed assigns successive rotors to these five cases cyclically. Small mixed populations need not contain all cases.

- Fixed120 visits every rotor at 120 Hz with an independent constant-acceleration trapezoid and stop split. Retained evaluates the analytical kernel only on edits and reads. Settings apply at the start of a batch and publication at the end. No viscous cases in this timing comparison.
- Publish every speed, angle and kinetic energy at 1 or 10 Hz. Compare aggregate checksums with relative allowance 1e−9 plus 1e−9 absolute, and bound each observed absolute ledger residual by 1e−7 J. The controls separately check individual trajectories.
- Report elapsed CPU-side wall time in microseconds per simulated second including dispatch, publication, balance and checksum, plus mean and nearest-rank p99 of 120 individual 100 ms batches. Event and publication timers include clock overhead. Publication includes evaluation and ledger checks, excludes checksum. Commits count physical state updates, reads count published records. No worker pool, renderer or operating system memory measurement.
- Retained bytes include motion, inputs and the changing index vector capacities. Published bytes cover the reusable sample vector. The timing array is a further 960 bytes. No per-step heap scratch. Initialization, part descriptions, geometry, persistence and vector allocator overhead are outside these figures. Repeat before treating any difference as a budget.

## Independent movement scheduling

R11j · [Cadence driver](air_lab_cadence.cpp) · [Results](results/README.md#independent-movement-scheduling) · [API](../engine/README.md#independent-movement-scheduling). Windows Release, clearing enabled. Run these separately with the machine otherwise idle.

```powershell
cmake --build build --target air_lab_cadence_profile air_lab_cadence
build/air_lab_cadence_profile.exe --movement | Set-Content -Encoding ascii build/r11j-profile.csv
build/air_lab_cadence.exe --movement | Set-Content -Encoding ascii build/r11j-repeat.csv
```

Use the Experimental profile. Unless marked otherwise, use exact grouped oxygen and indexed mixing (0.03375 and 0.0225 m²/s, 0.001 K and 10⁻⁶ g/m³ deadbands). Compare the existing schedule (`max_ms=0`) with fixed 100, 200, 400 and 500 ms ceilings and 400 ms guarded at 1 or 5 K. The 6 and 12 m chambers heat for 20 s and coast for 10 s. Include fixed oxygen, hybrid 2 m mixing, no mixing and 12/10 Hz controls in the diagnostic matrix. The ordinary executable rotates three passes through subsets on mixed chambers and the mixed 384 m pair. Use medians of per-phase means. Repeat timing excludes intermediate observation. CPU is sampled over the phase loop, including statistics and any diagnostics. Short phases can span very few Windows accounting quanta.

Reuse the [R11i pair and field](#block-owned-atmospheric-scheduling) with the same elapsed intervals. Also compare a single fire at (8.25, 0.25, 8.25) m over 5 s in 16, 64 and 256 m cubes. For the array, run 20 spread fires for 5 s, keep two burning for 10 s, then relight and relocate all 20 at 1 m spacing for 5 s. Earlier disturbances remain. The sealed chamber opens to a slit at 240.037 s and reopens at 300.021 s. Stop at 360 s. Include five one-minute burn and one-minute cooldown cycles and the sustained 12 m chamber through 200 s.

- The profile compares against the first 20 Hz indexed case per fixture and mixing setting at each integer second and phase end. `delta_*` are maximum absolute differences over those samples. Measure at the first burner, 2 m above it and through the shaft at y = 3 m or a single upward tile at y = 1 m for unenclosed cases. Oxygen and fire deltas are fractions. A row with zero samples has no comparison.
- `projections` includes basis fits and equivalent responses. `solves` measures fresh solves. `holds` concerns existing weak windows. `movement_holds` counts independent regional reuses. `refreshes` counts newly tracked thermal fields. Invalidation counters include new topology and checks that can precede window selection. `checks` counts temperature comparisons. `max_K` is the largest checked departure, including rejected holds. `oldest_ms` is the oldest held age through an accepted endpoint, truncated to milliseconds.
- `validity_us` times the regional guard. Preparation of the source list, retention and publication are included in complete advances. Stage costs are means per outer advance except maxima and summed split time. `peak_iterations` and `max_solve_us` are maxima of substep totals across regions. `peak_debt_us` carries excess elapsed cost forward within each phase and allows spare time to repay it. Inherit the [cadence accounting](#configurable-atmospheric-advancement).

## Spatial prefix experiment

[Standalone C++20 driver](spatial_prefix.cpp) · [Results](results/README.md#spatial-prefix-experiment) · [Addressing research](../docs/research/Hexadecimal_Spatial_Addressing.md). No engine or game link. Use a little-endian Release build.

```powershell
cmake --build build --target spatial_prefix
build/spatial_prefix.exe 262144 3 | Set-Content -Encoding ascii build/r11j-keys.csv
build/spatial_prefix.exe --hierarchy 262144 3 | Set-Content -Encoding ascii build/r11j-hierarchy.csv
```

Each case starts with one signed XYZ cell index per record at 1/1024 m pitch. Use a 64³ cube around zero, 512 clusters of 8³ cells or individual points distributed across a 61-bit range per axis. Use seed 721 and rotate trials over three passes. The 64-bit flat control and 48/32/16/8-bit packed offsets share open-addressed leaves with 32-bit IDs. Parent lookup uses a hash table or, for the extra 16-bit comparison, an ordered tree. Directory keys retain full origins in memory.

Record requested allocator bytes including directory, slack and reallocation peaks. Object bytes are separate. Exclude process overhead, fixture, oracle and wire buffers. Times are ns per operation. Query ordered and shuffled keys, six axial neighbours and masked lower corners at levels 1, 3, 8, 13, 16, 32 and 48. Move every eighth entry by +65,537 units in X and erase the next eighth. Serialize live entries and rebuild. The wire header uses 5 bytes. Each block writes three shared high parts and a 4-byte count, then occupied low parts and IDs.

The separate static hierarchy stores full points and compressed paths with 1, 2 or 4 bits per axis per level. Time construction including sorting per input and count queries per probe. Only occupied children are stored. Query half-open cubes at levels 0, 4, 8, 12, 16, 32 and 48 in shuffled order with every other X reflected across the origin. Compare every count against independent floor-based maps. This measures aggregate lookup separately from key packing.

## Block-owned atmospheric scheduling

R11i reuses the [cadence driver](air_lab_cadence.cpp), [clock and diagnostics](#configurable-atmospheric-advancement). Windows Release with `SPATIAL_CLEARING=ON`. Run serially. Omitting the option retains the R11h workloads and schema.

```powershell
cmake --build build --target air_lab_cadence_profile air_lab_cadence
build/air_lab_cadence_profile.exe --owners | Set-Content -Encoding ascii build/r11i-profile.csv
build/air_lab_cadence.exe --owners | Set-Content -Encoding ascii build/r11i-repeat.csv
```

Use Experimental with exact oxygen grouping and both mixing coefficients enabled. Compare 20 Hz indexed, 1 and 2 m events and 2 m hybrid. The ordinary executable rotates their order over four passes. The diagnostic executable runs once with stage clocks and allocation tracking. It adds 1 m sweep on tails and chambers, 10 Hz indexed and 10 Hz outer with subcycled heat below the chamber midpoint. See [policy definitions](../engine/README.md#block-owned-atmospheric-scheduling) and [measurements](results/README.md#block-owned-atmospheric-scheduling).

- **Tails.** Seed a 512 × 4 × 4 m strip with 1,600 separate 0.04 J atmospheric inputs from combustion over 80 s before measurement. Copy the same initial state for each policy. Include the initial fuel and inventory in balances. Apply 6 J at x = 16.25 m, relax, repeat at x = 64.25 m among the tails, then give the original location 28 kJ of atmospheric fuel at 1 kg/h. Each phase lasts 10 s followed by 20 s cooling. Time starts at the beginning of seeding.
- **Chambers.** Heat 20 s and coast 10 s in 6 and 12 m domains (only 6 m repeated). The profile also runs the sealed, slit and reopened shutter, the clipped four-source field with wind reversal, the 384 m pair over 60 s plus 120 s cooling, and an array of 20 burners at 1–4 kg/h each. The array starts 24 m apart for 5 s, then relocates to 1 m spacing for 5 s with earlier disturbances retained.
- Compare phase rows by test, edge, pass, rate and phase. Check columns `gas` through `error_m3` against indexed for equal-rate policies. Compare subcycle against both rates separately. No intermediate physical observations. For timing, take the median of per-pass means and retain the distributions. Windows thread CPU accounting is coarse on the short phases. Prefer elapsed advancement time there.

Additional fields after `metres` are per advance. `mixOwners` counts dispatched keys including empty edge probes. Heat and soot masks can overlap. `ownerSignals` counts calls with a live mask before fan-out and coalescing, `nextOwners` distinct queued keys. `ownerChecks` includes repeat visits, `secondChecks` the second pass subset. Heat and soot checks count eligible face calculations. `ownerCrossings` counts transferring faces across owner boundaries and `mixTiles` all transferring faces, including half steps. `mixCells` counts represented participating samples examined. Indexed work has zero owner counters. `scheduleUs` covers preparation through ordered gathering, within `mix_us`. Later notifications are charged to mixing or deposit work within transfer. End-to-end elapsed and CPU include publication. Live and peak allocation totals cover each trial excluding the retained seed and timing samples.

## Configurable atmospheric advancement

R11h [driver](air_lab_cadence.cpp) · [results](results/README.md#configurable-atmospheric-advancement) · [clock contract](../engine/README.md#configurable-atmospheric-advancement). Windows Release with `SPATIAL_CLEARING=ON`. Run serially.

```powershell
cmake --build build --target air_lab_cadence_profile air_lab_cadence
build/air_lab_cadence_profile.exe | Set-Content -Encoding ascii build/r11h-profile.csv
build/air_lab_cadence.exe | Set-Content -Encoding ascii build/r11h-repeat.csv
build/air_lab_cadence_profile.exe --spikes | Set-Content -Encoding ascii build/r11h-spikes.csv
build/air_lab_cadence.exe --pulse | Set-Content -Encoding ascii build/r11h-pulse.csv
```

At each of 20, 12 and 10 Hz run the named Experimental configuration with exact grouped oxygen and the extended movement budget. Match by fixture, size, mixing and physical end time. The profiling binary adds fixed oxygen controls at each rate, stage timers and an ordinary C++ allocation meter. The timing binary runs three passes with rotated frequency order and no internal timers or allocation meter.

- Sustained pair. Use the historical 512 × 4 × 4 m strip with 0.6 kg charges at (64.25, 0.75, 2.25) and (448.25, 0.75, 2.25) m. Burn both at 4.5 kg/h for two 30 s windows, then cool for 120 s. No panels or explicit mixing.
- Open timber chambers. Run [R11g](#independent-oxygen-storage) at 6 and 12 m with mixing off and with indexed heat and soot. Split the 200 s burn at 180 s. Profiling also repeats the mixed 6 m shutter and five heating and cooling cycles.
- Open field, profiling only. Light 1 kg/h at 0 s and 4.5 kg/h at 10.037 s, then two 2.5 kg/h fires at 20 s. Apply +0.75 m/s from 20 s. Move the stronger fire and reverse wind at 35.021 s. Turn off all fires and wind at 50 s. Finish at 80 s. No clipping for display or sampling.
- Pulse. Seed 6 J and 25 µg soot in one half-metre cell at (256.25, 256.25, 256.25) m in a 512 m cube. Hold still, apply 0.25 m/s then reverse, 20 s each. Vary explicit heat and soot mixing independently. Sample every 10 s and verify closure without pressure activation.
- Spikes. Repeat the 12 m mixed case at 20 Hz. Keep advances taking at least 8 ms during warm-up and every advance in the final 20 s. Compare solves, iterations, basis changes, support size and new gas keys.

`cpu_ms_s` uses phase thread time on Windows, including loop bookkeeping. Its resolution is coarse for short phases. `wall_ms_s` sums complete serial advance calls including appointment selection, retries and publication, excluding observations, file output and setup. Report nearest-rank median, p95 and p99, maximum and its physical endpoint. An overrun exceeds the represented duration of the call. This is an isolated service budget check. The benchmark has no renderer deadline. Clipped calls end or begin off-grid. Split time includes retry overhead. First and full times are phase-relative first publication and first burner-zero intensity ≥99.9%, with −1 if absent.

Counts of new keys, solves, held windows, deferred tiles and split causes cover the interval. Populations, temperatures, plume moments, inventories, cumulative receipts and ledger residuals are sampled at phase end. Probe 0.25 m above the shaft or 2 m above burner zero outdoors. Sum the lower opening's two directions separately. Internal timers are mean µs per call. Transfer includes mixing, oxygen and films. Live and peak requested bytes include the fixture and staged work above the pre-fixture baseline, excluding the timing vector. The ordinary timing build leaves allocation meter and internal timing columns zero. Oxygen capacities remain available in both builds.

## Independent oxygen storage

R11g [driver](air_lab_oxygen.cpp) · [layout](../engine/README.md#independent-oxygen-storage) · [results](results/README.md#independent-oxygen-storage). Windows Release with `SPATIAL_CLEARING=ON`. Keep the two runs serial.

```powershell
cmake --build build --target air_lab_oxygen
build/air_lab_oxygen.exe --profile | Set-Content -Encoding ascii build/r11g-profile.csv
build/air_lab_oxygen.exe --repeat | Set-Content -Encoding ascii build/r11g-repeat.csv
```

Both use the named Experimental pressure and gas configuration with the extended per-region tile budget and one step per 50 ms. Run the [open timber chamber](#sparse-atmospheric-transport) for 200 s in 6 m and 12 m cubes with mixing off and with indexed heat and soot mixing. Start with 1 kg dry stock at 4.5 kg/h. Fixed uses the prior oxygen layout. Exact groups only identical child amounts. Gradient compares children with the mean alone. Tail adds a ceiling on absolute deficit. Negative ppm identifies fixed.

- `--profile` runs fixed, exact, gradient at 0.1, 1 and 10 ppm and tail at 1 ppm. Add the capped 6 m shutter (sealed 240 s, 1/64 opening 60 s, fully open 60 s) and five 60 s on / 60 s off cycles in 6 m, both with mixing. In an open 16 m cube without mixing, burn at 1 and 4.5 kg/h at separate positions for 40 s, relocate the stronger fire next to the other and apply +0.25 then −0.25 m/s wind for 20 s each. Cool for 40 s and relight the stronger fire at its starting point for 20 s.
- `--repeat` runs three serial passes of each chamber combination, rotating fixed, exact and tail order. No stage timers or whole-domain reference comparisons. Time complete advances only. Windows are 20 s except for one-second samples early in shutter recovery. Report mean, nearest-rank p95 and p99 and maximum in µs. The sample, CSV and geometry setup are outside the clock.
- At every sample check cumulative heat including panel storage and export, soot including export and missing oxygen including export against fuel receipts. `full_s` is the first step reaching 99.9% intensity within the phase or −1. Source concentration and intensity refer to burner zero. Fuel includes all fires.
- In profiling only, compare every half-metre centre against the fixed run at the same tick. Record maximum absolute ppm, volume-weighted absolute difference in mL equivalent and signed source, intensity and cumulative fuel differences. These comparison columns and stage timers are unused zeros in repeats. `worst_merge_ppm` is local to the interval and `shift_m3` accumulates half the absolute extensive redistribution since startup. Repeated movements can count the same inventory.
- Report retained vector capacity in bytes including unused capacity. Fixed records include their key and padding. Directory includes ordering, neighbour and movement bindings. Scratch includes staging and spare buffers. Exclude inline object size, allocator bookkeeping, temporary function-local allocations, shared pressure fields, gas, geometry and fuel. These numbers describe the oxygen subsystem at each sample. Created and retired count parent addresses, merges and splits count representation transitions, skipped counts grouped parents bypassing donor work, and deferred tiles sum across ticks. Profile timers separate transport, packing, combustion including sampling, and publication. The fixed backend's order preparation and other common work remain in the complete step.

## Sparse atmospheric transport

R11f [driver](air_lab_mixing.cpp) · [survey](air_lab_storage.hpp) · [results](results/README.md#sparse-atmospheric-transport). Windows Release with `SPATIAL_CLEARING=ON`.

```powershell
cmake --build build --target air_lab_mixing
build/air_lab_mixing.exe --storage | Set-Content -Encoding ascii build/r11f.csv
build/air_lab_mixing.exe --tails | Set-Content -Encoding ascii build/r11f-tails.csv
```

`--storage` compares the R11e lookup with fixed-layout indexed mixing in the same build. Match by case, edge, phase and seconds. Run the 12 m burn with mixing disabled once as a cost control. Compare soot alone and both channels at 200 s, then both channels in 6 m, the 12 m unlit 1 MJ fixture, the 6 m sealed / slit / open shutter and a 12 m cycle of 60 s burning, 60 s cooling, 20 s unlit with 0.25 m/s wind and 60 s relit in still air. Use [R11e inputs and accounting](#local-atmospheric-mixing).

- Times cover each coupled advance with profiling enabled. Sampling, the aggregation survey and CSV output occur afterwards. Report interval means and nearest-rank p95. Mixing and oxygen are inside transfer. Indexed and idle count ticks, staged and published count gas records on the last tick. Peak scratch tracks the reported mixing buffers over the history, excluding pre-existing routing, other solver workspaces and allocator overhead.
- The four key columns count first insertions to the persistent gas transaction over each interval. A key can return after retirement. An advection arrival can subsequently receive mixing, film and source transfers. These counts describe who first wrote the address.
- Independently reconstruct each 1 m parent from eight half-metre amounts including implicit zeros. Pin parents touching panel tiles or containing a source. For two or more represented children, test replacing their values by the mean over all eight. Accept only if every reconstructed child stays within 0.001 K, 0.000001 g/m³ soot or one ppm oxygen fraction of its original value, per channel. Record scalar entries saved including the exact subset, half the sum of absolute changes in J, g or m³ and worst accepted intensive error. Weak counts and absolute amounts cover all nonzero values within those bands of ambient, including pinned regions. Verify totals against the live inventories. Never feed reconstructions back to the solver.

`--tails` releases 6 J and 25 µg of soot at (256.25, 256.25, 256.25) m in a 512 m cube. After 60 s apply +X wind at 0.25 m/s for 20 s, then release a second identical pulse at the original position on the first still step. Stop at 100 s. Measure fixed-volume half-metre probes at the source and 5 m downwind, centre, spread, peak soot, inventories, split and merge counts and mean advance time since the preceding sample. Compare both fixed paths, rebuilding adaptive, packed, compact and packed with all six neighbour checks. This isolates transport below pressure activation.

## Local atmospheric mixing

R11e [driver](air_lab_mixing.cpp) · [results](results/README.md#local-atmospheric-mixing). Windows Release with `SPATIAL_CLEARING=ON`.

```powershell
cmake --build build --target air_lab_mixing
build/air_lab_mixing.exe | Set-Content -Encoding ascii build/r11e.csv
build/air_lab_mixing.exe --pulse | Set-Content -Encoding ascii build/r11e-pulse.csv
build/air_lab_mixing.exe both shutter
```

- The [R11d fixture](air_lab_enclosure.hpp) supplies a 200 s dry burn or an unlit 300 s discharge from 1 MJ in timber. Use Experimental with the enlarged 262,144 tile limit. The 6 m capped test runs sealed for 240 s, opens a 1/64 m low gap for 60 s and then fully opens for 60 s. Keep the same gas, owners, fire and stock across edits. Phase time resets and the inventories, gross exchanges and peaks continue.
- Single cases take a policy and scenario. Policies are `off`, `heat`, `soot`, `both`, `half`, `zeroBand` and `wideBand`. Scenarios are `burn6`, `burn12`, `seed`, `seed12` and `shutter`. The full suite runs both burns for every policy and the remaining scenarios for off, both and half. At 50 ms on a uniform 0.5 m grid, the nominal coefficients reproduce the weight of the bounded Series mixing term at ambient density. The order of operations, pressure, gas storage and boundary conditions still differ.
- Report mean and p95 wall time per complete `advance` over the preceding sample interval, including material coupling. Exclude setup, edits, census and CSV. The first 20 s of reopening sample every second, otherwise every 20 s. Intake directions and shaft flow are instantaneous. Gross absolute mixed quantities can cross repeatedly. Exclude them from the balance. Check sampled heat error below 0.001 J, soot below 1e−8 g and oxygen deficit below 1e−8 m³ equivalent.
- Record bytes cover logical packed gas and oxygen entries. Peak mixing bytes count reserved temporary cells, lookup and panel area exceptions. Neither measures process memory. Mixing counters describe the current step before publication. Arrival tiles count transfers into implicit state for enabled channels, which can share a destination.
- The isolated pulse deposits 6 J and 0.000025 g at the centre of a 512 m cube. Still air stays below pressure activation. Stop unrestricted mixing at 40 steps and continue the other cases to 1,200 steps. Check both inventories and absence of pressure work.

## Atmospheric boundaries

R11d [driver](air_lab_boundaries.cpp) · [results](results/README.md#atmospheric-boundaries). Release with `SPATIAL_CLEARING=ON`. The suite writes physical observations only. For one case supply model, width, height, pressure padding and seed flag.

```powershell
cmake --build build --target air_lab_boundaries
build/air_lab_boundaries.exe --suite | Set-Content -Encoding ascii build/boundaries.csv
build/air_lab_boundaries.exe experimental 12 12 0 1
```

- Translate preset 6 horizontally to the centre of a W × H × W m world. Keep the floor, 26 timber sheets, 1 m² low intake, 2 m open shaft, still air and source unchanged. Seed 0 burns dry wood at 4.5 kg/h from 500 g for 200 s. Seed 1 distributes 1 MJ equally among installed sheets in fresh 12 °C air and stays unlit for 300 s. Log at 1 s, 5 s and every 20 s. Each run starts fresh.
- Compare `control`, `series` and `experimental`. Use 1 for padding except on Experimental, where 1–8 select metres and 0 projects the whole world. Experimental uses the equivalent execution profile with an explicit 262,144-tile ceiling. The playable limit remains 8,192 per region. Control stops at 24 m height and 31,104 cubic metres. The suite skips its two unsupported 48 m tall cases.
- Series variants change one policy at a time. `original` uses the original mixing law. `noInterior`, `noExterior` and `noHeatMix` suppress the heat gradient term between cells, at the world boundary or both, respectively. Oxygen and smoke retain explicit mixing in these three. `advect` drops all explicit gas and soot mixing. Advection, pressure, adaptive updates and panel films remain active.
- The three cuts use the original lab coordinates before translation. Positive is +X into the intake at x = 2 and +Y through the shaft at y = 3 and its mouth at y = 4. Each cut covers 1 m². Rates report both directional magnitudes on the sampled step. Carried and mixed joules are signed cumulative net transfers. Add them for each cut separately. These are internal crossings and may count the same energy at successive heights.
- Temperature probes sample the source, (3.25, 4.25, 3.25), (3.25, 5.75, 3.25) and (1.25, 4.25, 3.25) m. Near gas covers the original 6 m cube. Integrate density and excess temperature over half-metre tiles or use the Experimental inventory query. Far gas is the balance. Roundoff can produce tiny negative differences. Top and sides partition world export. External mixing is included in that export. Support bounds and ceiling / mean side contact fractions describe the Experimental projection containing the fire position. Blank cells are inapplicable.

## Adjustable openings

R11c [driver](air_lab_vents.cpp) · [results](results/README.md#adjustable-openings). Release with `SPATIAL_CLEARING=ON`.

```powershell
cmake --build build --target air_lab_vents
build/air_lab_vents.exe | Set-Content -Encoding ascii build/vents-final.csv
```

Use the grid client headlessly, still air, 50 ms steps, 500 g dry fuel and 4.5 kg/h. Each model owns its own gas, panels and fuel.

- **Capped.** Seal preset 9 for 240 s. Fork one coordinated save at eight positions. Hold for 60 s, fully open the shutter for 60 s with the fire still enabled, then extinguish and purge for 60 s. Check the first sample with full predicted air heating (12,600 W). Histories within a model start each branch identically. Different models already have different gas and fuel when the save is made.
- **Open shaft.** Start preset 8 cold in each position and run for 200 s. Compare full retraction with the [R11b](#air-lab-materials) permanently open intake.
- **Equal energy.** Use the R11b preset 6 geometry and all five stocks. Seed each of the three histories with 1 MJ evenly divided among 26 installed panels. Run 300 s from 12 °C air without ignition. This is a benchmark initial condition outside normal save semantics.

CSV times restart at each phase. Sample the first tick, 1 s, then every second for short phases and every 5 s otherwise. Branch identifies original travel in 1/64 m units. Travel gives the current setting. Positive opens low, negative high. Preset 6 has no shutter, so its zero travel and 1 m² opening are consistent. Inlet flows are positive into the chamber. Whole-face readings lack band resolution. Separate positive and negative totals preserve simultaneous opposing streams even within one band. The shaft probe is at Y = 3 m. O₂ is a fraction, soot is field-wide, fuel use and external heat export are cumulative. At every sample sum measured aperture areas against the shutter geometry, reconcile heat including exterior export to 0.001 J and soot to 1e−8 g.

## Air Lab materials

R11b [driver](air_lab_materials.cpp) · [results](results/README.md#air-lab-materials). Use a Release build with `SPATIAL_CLEARING=ON`.

```powershell
cmake --build build --target air_lab_materials
build/air_lab_materials.exe | Set-Content -Encoding ascii build/thermal-check.csv
```

Run the grid client's three histories headlessly for each uniform stock. Start in still air at 12 °C with the open 2 m shaft and low intake (preset 6), 26 installed panels, 500 g dry wood and 4.5 kg/h feed. Burn for 200 s, cool for 300 s, then relight for 20 s. The three runs have separate gas, solid and combustion accounts. At each sample check energy residual under 0.001 J, soot and oxygen residuals under 1e−8 in solver units. Check save size and budgets at each phase boundary.

Separately restart cold and seed the Experimental walls with 1 MJ distributed uniformly over installed volume. Set initial temperature rise to energy divided by installed heat capacity. Parked panels and gas start at ambient. Advance Experimental alone without burning for 300 s. Check gas, walls and exports against the prescribed energy every step. This isolates stored heat from prior gas and combustion history. Both conductivity and heat capacity still vary.

Sample at 50 ms and every whole second per phase, plus the initial state for equal energy. `burned_g` is cumulative. `net_return_J` is initial minus current panel energy during cooling or equal-energy discharge, zero by convention during firing. Temperatures sample the starting upper wall above the intake, inside (+X), core and outside (−X). `up_m3_s` sums signed flow on the square metre at Y = 3 m. Soot covers the full field. Local gas readings are at the source, oxygen is a fraction, and `air_W` is predicted heating at that sample. To compare persistence use the first cooling sample below 0.05 m³/s. This reporting threshold never enters the simulation.

## Three playable atmospheres

R11a [driver](air_lab_play.cpp) · [results](results/README.md#three-playable-atmospheres). Build Release with `SPATIAL_CLEARING=ON`.

```powershell
cmake --build build --target air_lab_play
build/air_lab_play.exe | Set-Content -Encoding ascii build/scale-play.csv
```

Advance the grid client without rendering at 50 ms per tick. Burn 500 g dry stock at a requested 4.5 kg/h for 200 s sealed in still air. Restore that LAB3 save separately for each shaft height. Use preset 6, then remove or add a ring of four panels for the 1 or 3 m variants. Burn for 30 s, extinguish for 60 s, cap for 10 s, uncap and relight for 20 s. Sample the same square metre at Y = 3 m throughout. That plane is the outlet of the short shaft and inside the other two.

Report endpoint signed upward flow, source temperature and oxygen fraction, total airborne soot, remaining active fuel and save size. Average elapsed microseconds per tick for each staged model and for the whole step including publication. `all_us` and `lab_bytes` repeat across the three rows of a phase. Exclude manual edits, restore, checkpoint encoding, endpoint queries and rendering from timing. Check clock alignment and the save size limit.

## Matched Air Lab replay

R10z [driver](air_lab_replay.cpp) · [fixture](../tests/air_lab_fixture.hpp) · [results](results/README.md#matched-air-lab-replay). Requires `SPATIAL_CLEARING=ON`. Run in Release. Each invocation emits CSV.

```powershell
cmake --build build --target air_lab_replay
build\air_lab_replay.exe grid pressure
build\air_lab_replay.exe mesh pressure
build\air_lab_replay.exe grid physical
```

**Inputs.** Use the playable DraftSite pair, grid or triangle placement, same 36 timber owners per history, 6 m cube, initial 500 g dry bundle at 4.5 kg/h, same source and 50 ms clock. Bind two separate sets of material owners using the existing Series geometry compiler for indexed and experimental CombustionAir. Every history consumes its own fuel. The initial seal, selected panel lift, replacement, shaft, crossflow and reversal follow the existing Draft Site trial. Keep a total of 620 s.

| Phase | Time in phase | Intervention |
| --- | ---: | --- |
| seal, breach, repair | 200, 20, 10 s | Layout 3, lift the upper X panel at (2,1,3), replace it |
| vent, wind, reverse | 30, 20, 20 s | Layout 6, layout 5 with +0.6 m/s, then −0.6 m/s |
| reseal, purge | 70, 60 s | Still air, layout 3, then extinguish and switch to layout 6 |
| cap, uncap | 20, 20 s | Layout 7, then 6, fire stays off |
| relight, cool | 30, 120 s | Resume the same bundle, then switch off again |

**Probes.** Record first tick and each simulated second, plus restart samples. Report hearth gas temperature and oxygen fraction, local soot at (3.25,1.75,3.25), integrated soot in the 2 × 2 × 2 m enclosure from 64 half-metre centres, whole-field soot, gas energy above ambient, cumulative exterior heat, total timber energy including parked panels and hottest core. Power follows the Air Lab HUD's next burn estimate. Shaft flux sums the 1 m² cut at Y=3 m, including when the shaft is absent. Only interpret it as chimney flow when present. Means accumulate within each phase. Time the uninterrupted paired game step once for both Series and Control rows and each standalone fixed-volume step separately. Exclude edits, audits, observations, auxiliary runs and serialization. Use these single-pass clocks as diagnostics only.

**Restart.** Fork on tick 2,500 and reload that branch again after ticks 5,700, 7,437 and 9,500. Record combined bytes on those rows. Deltas compare to uninterrupted history immediately before any reload on that row. Require byte-identical round trips. Pressure runs compare fixed-volume gas totals, deficit, timber, fuel and shaft flow every subsequent tick. All runs audit energy, tracer and oxygen closure each step. The physical control discards pressure inputs on each reload.

**Attribution.** At purge, fork the experimental case twice. Give the same hot timber to fresh ambient air without a source. Separately retain the existing hot gas and disable wall exchange. Both keep the open shaft throughout the remaining 250 s with the fire off. Report these extra columns only on experimental rows after the fork. The two nonlinear responses cannot be added.

## Local shelter and remote activity

R10y [shelter_bench](shelter.cpp) · [shared fixture](../tests/shelter_fixture.hpp) · [results](results/README.md#local-shelter-and-remote-activity). Build `cmake --build build --target shelter_bench` in Release and run `build\shelter_bench.exe` serially. The executable emits CSV. Three passes rotate the mixed run order across indexed reference, R10x equivalent with retained input membership and global invalidation, and the new experimental default. One isolated run each with only the structure or only remote activity supplies controls. All use the stock regional budget.

**Sequence.** A 128 × 4 × 32 m field contains two ongoing fires 16 m apart and four 5 mg pulses at the same spacing. They start before assembly of the 13-piece timber test chamber. Each sustained burner has 1 kg and requests 4.5 kg/h. At 50 ms per tick, run 32 warmup, 80 sealed burning, 80 shaft only, 96 inlet plus shaft, 56 extinguished, 24 capped, 24 with +0.5 m/s wind, 24 reversed, 48 calm with cap and one wall removed, 48 repaired with shaft open, 64 relit and 64 extinguished with all pieces parked. Retain each panel's heat through removal and installation.

**Accounting.** Time each tick including scene edits, panel and film compilation where changed, advance and publication. Exclude initialization, audits, probe reads and output. First, mean, nearest-rank p95 and maximum are per phase in µs. Aggregate by weighting means by ticks within each pass then take the median. Work counts are phase totals except peak tiles. Deferred tiles count tile-steps. Shaft flow is the mean signed flux across the 2.5 m outlet plane, including after removal. Other physical readings are phase endpoints. Net joules include gas and all timber after exports, with fuel channels outside this subsystem excluded. Audit heat, film receipts, soot, missing oxygen volume and fuel every tick. Errors are running maximum absolute discrepancies. [Tests](../tests/README.md#local-shelter-and-remote-activity) compare isolated histories each tick.

## Atmospheric optimization consolidation

R10x [active trials](fire_scale.cpp) · [renewal trials](sparse_evolution.cpp) · [results](results/README.md#atmospheric-optimization-consolidation). Build in Release. Run serially and capture each summary from standard output. Use separate trace paths. Examples follow.

```powershell
cmake --build build --target fire_scale_bench sparse_evolution_bench
build/fire_scale_bench.exe matrix retain expanded 1 build/retain1.csv
build/fire_scale_bench.exe matrix-profile both expanded 1 build/both-profile.csv
build/fire_scale_bench.exe controls solo expanded 1 build/solo1.csv
build/fire_scale_bench.exe verify-matrix
build/sparse_evolution_bench.exe schedule
build/sparse_evolution_bench.exe verify-schedule
```

**Active experiments.** [Connected protocol](#connected-pressure-solves), 400 steps of 20 Hz combustion per layout after the single-source warm-up. Use the expanded region limit in every comparison. Advance timing excludes the inventory audit. Compare 144 at 6 m and 32 m. Run three times with clocks off and one diagnostic run with clocks on. Ordinary run order was base, retain, fractions, both, then reverse, then fractions, base, both, retain. Save the summary and a trace around the join. Projection includes binding and receiver preparation. Gas time includes coefficient setup. Keep ordered publication and allocation peaks in scope.

| Method | Change |
| --- | --- |
| base | R10v equivalent, separable solver enabled, ordinary dense interval eligibility |
| retain | Base with updated gas membership on insertion |
| fractions | Base with shared outgoing rates for repeated movement |
| both | Both changes |
| solo | Predicted with separable enabled, disabling equivalent pressure sharing |
| indexed | Per-tick indexed numerical control with separable enabled |
| core | R10j coarser pressure trial with incremental routing. Its partition prevents interval and equivalent sharing and direct correction |

**Controls.** Repeat all seven methods three times on 20 fires at 32 m with one, eight and twenty strengths, then 20 at 2 m with one strength. Use the same source rate scaling and clocks off. Compare core separately for numerical differences. The exact replay compares base with both at 144 fires and 6 m. Check every inventory, export, record count and individual fuel each step. Compare the whole 72 × 6 × 72 m domain, including both incident faces per axis, at ticks 2 and 200, joining, later direct solves and connected hundredth ticks.

**Scheduling.** Reuse the [R10w pulse fixtures](#sparse-atmospheric-evolution) with 20 sources. Compare indexed, base, both and both with synchronous appointments. All use dense interval eligibility. The first three runs rotate order, with clocks enabled only for a separate fourth. Replay requires exact inventory and sampled local agreement between base and both. Record synchronous differences relative to indexed and base. Synchronization can change sampled forcing, so it is a separate numerical comparison.

## Sparse atmospheric evolution

R10w [source](sparse_evolution.cpp) · [Results](results/README.md#sparse-atmospheric-evolution). Use a Release build and run serially. Capture standard output separately.

```powershell
cmake --build build --target sparse_evolution_bench fire_scale_bench
build/sparse_evolution_bench.exe
build/sparse_evolution_bench.exe verify
build/fire_scale_bench.exe connected-profile separable expanded 1 build/burn.csv
```

- Measure 96 steps at 20 Hz after one 5 mg fuel pulse per site. Clean has one soot-free source. Spread and joined use 5 × 4 arrays at 8 and 2 m spacing. Restart adds 200 mg at every fourth spread site before measured tick 13. Dense uses one source in 6 × 4 × 6 m, 400 burning and 3,600 cooling steps before sampling. Nominal burn rate is 4.5 kg/h. No wind or barriers.
- Rotate four methods over three serial runs and a fourth with diagnostic clocks. Indexed is the per-tick reference. Combined is R10v equivalent with separable enabled. Packed-eager and packed add immediate or deferred sparse plans to combined. All have the expanded ceiling, no fixture here is large enough to require the direct solve. Interval limit is eight steps.
- Time advance alone, with early mean over ticks 1–24. Peak requested allocation includes retained state and scratch during sampling. Plan bytes estimate retained windows. Counts sum across ticks unless marked as snapshots or maxima. Gas and oxygen writes exclude settlement. Settlement counts rows, including any with only one participating channel. Plan and settlement clocks are totals in µs. Audit gas and oxygen against burn receipts and exports outside timing.
- Replay checks exact packed versus packed-eager inventories and record counts every step. Compare local gas, oxygen and upward face flow against indexed and combined on ticks 1, 13 and multiples of eight across the array and gaps. The separate [connected profile](#connected-pressure-solves) adds phase and donor counts to the full 144-fire burn trace. Binding, gathering, pressure work, receiver preparation and planning are inside projection.

## Connected pressure solves

R10v [fire scale](fire_scale.cpp) holds R10u equivalent sharing, predicted evolution, fine pressure and the expanded 262,144-tile budget fixed. Only the solver changes. Run in Release, serially. Repeat the first pair for 2 and 3 with fresh trace paths. Standard output contains summaries or verification samples. The optional final path receives per-tick traces. Run the instrumented pair separately.

```powershell
cmake --build build --target fire_scale_bench
build/fire_scale_bench.exe connected equivalent expanded 1 build/cg1.csv
build/fire_scale_bench.exe connected separable expanded 1 build/box1.csv
build/fire_scale_bench.exe connected-profile equivalent expanded 1 build/cg-profile.csv
build/fire_scale_bench.exe connected-profile separable expanded 1 build/box-profile.csv
build/fire_scale_bench.exe verify
```

After warm-up each method burns five simultaneous arrays for 400 ticks each at 20 Hz, in still air without panels. In a 72 × 6 × 72 m domain use 144 fires at 6 m, 100 at 5 m, 100 at 3 m and 144 at 1 m. Finish with 20 at 32 m in 512 × 6 × 512 m. Nominal fuel rate is 4.5 kg/h with 12.6 kW atmospheric input per fire. The 3 m case cycles through eight rates from 75% to 125% in placement order. Keep audit time separate from the full step. Compare the joining tick, later solves and ticks without fresh pressure work.

In the untimed replay, run both methods for the 6 m and 3 m arrays. Audit ledgers and compare support counts every step. On first connection, fresh direct solves and every hundredth tick while connected, visit every 0.5 m cell and its six faces, including cold gaps. Fail on nonfinite differences or absolute differences above 1e−9 m³/s flux, 1e−7 K, 1e−9 g/m³ soot or 1e−10 oxygen fraction. [Results](results/README.md#connected-pressure-solves).

## Equivalent pressure regions

R10u uses the [fire scale protocol](#fire-scale-and-distribution), [source](fire_scale.cpp) and [mixed history](coupled_history.cpp). [Results](results/README.md#equivalent-pressure-regions). Run serially in Release. Replace `equivalent` with `predicted` for the control and use repeat numbers 1–3 for pressure.

```powershell
cmake --build build --target fire_scale_bench coupled_history_bench
build/fire_scale_bench.exe pressure equivalent expanded 1
build/fire_scale_bench.exe variety equivalent expanded
build/fire_scale_bench.exe profile equivalent expanded
build/coupled_history_bench.exe evolution 20 equivalent
```

- **Pressure** measures 400 ticks per simultaneous start for one source, the distant pair and trio, five 32 m arrays and the largest 6 m and 1 m arrays. Expanded region size is opt-in for both modes.
- **Variety** uses 144 sources at 32 m. Repeat the nine offset groups, then vary the individual fuel rate from 75% to 125% in eight equal-sized groups or 144 distinct levels. Assign levels by row-major index modulo level count. Hold aggregate requested burner time and fuel consumption constant.
- **Profile** enables internal clocks. Run 20 separated fires through the longer burn, cooling, residual and restart phases and measure 144 simultaneous starts at 32 and 6 m separately. The appended microsecond fields are means per complete advance, zero with timers disabled. Component costs sit inside projection. Count projections, matches, builds and solves across each phase. Uncached counts unmatched requests beyond 32 retained examples. Skipped pressure rows come from the representative's actual solve.
- **Evolution** uses the existing R10t 20-site protocol with two fires still lit. Compare all reported ledger and probe values each measured tick. Full audits and probes are outside advance time.

## Fire scale and distribution

[Source](fire_scale.cpp) · [Results and limits](results/README.md#fire-scale-and-distribution). This headless follow-up to R10t uses the [original layouts](#open-fire-scaling) and R8n reference wood. Build Release and run each command separately. A fourth argument labels a repeat from 1 through 3. An optional final path writes a per-tick trace, overwriting that file.

```powershell
cmake --build build --target fire_scale_bench
build/fire_scale_bench.exe grid predicted stock
build/fire_scale_bench.exe grid predicted expanded 2 build/grid-ticks.csv
build/fire_scale_bench.exe far predicted stock 2 build/far-ticks.csv
build/fire_scale_bench.exe spacing predicted expanded
build/fire_scale_bench.exe recovery predicted expanded
build/fire_scale_bench.exe mature predicted stock
build/fire_scale_bench.exe ignition predicted stock 1 build/ignition-ticks.csv
```

**Controls.** Use `predicted` for fine half-metre movement with incremental routing, distributed eight-tick plans, deferred values and certified guard skips. Use `eager` for the same policy with explicit publication and temperature scans. `indexed` is the full-cadence fine control. `core` uses incremental routing, fine vertical and the 4 K horizontal refinement policy. Its coarser pressure partition changes the numerical model and disables interval reuse. `stock` caps any connected solve at 8,192 tiles. `expanded` lets one region use up to the existing world cap of 262,144. Never combine incomplete rows with complete timings. A budget refusal reports completed ticks and the last committed state. Numerical and ledger failures stop the process.

**Layouts.** Start still at 12 °C in a 6 m high, open, panel-free world. Each burner receives 1 kg reference wood at 4.5 kg/h, up to 12.6 kW to air. Start all simultaneously except in the offset control. Warm each invocation with a separate single burner. Measure 400 advances of 50 ms from ignition.

- `grid` includes empty, one, distant pair and trio, then 5 × 2, 5 × 4, 10 × 5, 10 × 10 and 12 × 12 grids at 6 and 1 m in a 72 m square. `largest` isolates the 12 × 12 case at 6 m. `spacing` sweeps the 10 × 10 grid from 6 down to 1 m in metre steps.
- `far` includes a single control (72 m), the same pair and trio, and all five arrays at 32 m in a 512 m square. The distant fixtures start at (64.25, 0.25, 64.25) m with the others offset +384 m along X and Z respectively. The third side is about 543 m. Compare the two equal legs for gap probes.
- `ignition` compares two separate 144-fire arrays at 32 m. First start all simultaneously for 400 ticks. Then light one of nine equal groups per tick starting on tick 1 and run through tick 404. Group is the row-major index modulo nine. Both schedules give 57,600 burner-ticks. Include ramp-up. Per-source ages and elapsed times differ.
- `cycle` extends nonempty grid runs through shutdown. `recovery` does this for the far set plus the 144-fire 1 m cluster. `mature` instead burns for 1,200 ticks with the distant pair, trio and the 20- and 144-fire 32 m cases. In each extended run, extinguish all for 3,600 ticks, record another 400 cooling ticks separately and relight for 100 ticks. Retain all state.

**Measurements.** Time the full advance, including selection, pressure, transport, combustion and publication. Internal diagnostic clocks are off. Exclude setup, diagnostics, audits and output. Report nearest-rank percentiles, mean over the final 100 completed ticks, one-based worst tick and ticks over 50 ms per phase. Allocation accounting covers ordinary C++ allocations, excluding the reserved sample arrays. Live bytes are sampled at phase end. Peak bytes include scratch. Writes include settlement. Trace rows count new pressure iterations weighted by unknowns in `rows`. A solve can reuse an existing operator.

Audit fuel debit, heat, soot and missing oxygen against independent wood conversion factors and cumulative world exports every committed step. Error maxima accumulate through each run. At phase end sample burner cell air temperatures and lowest oxygen fraction. Sample neighbouring horizontal midpoints at 1.25 m height. Count gaps reaching 17 °C. Ignore gap measurements with zero pairs and burner probes with no sources. Report total current air heating power in kW. Treat joined pressure bounds and warm gaps as separate observations.

## Deferred atmospheric evolution

[Source](coupled_history.cpp) · [R10t results](results/README.md#deferred-atmospheric-evolution). Build Release `coupled_history_bench`. Run `evolution N METHOD` for N = 1 and 20, one process at a time. Use `indexed`, `spread-interval`, `spread-incremental`, `deferred` and `predicted`. Indexed recalculates movement. The remaining four use distributed eight-tick windows. The final three share incremental routing. Deferred retains temperature scans. Predicted checks interval endpoints and schedules pressure triggers.

- Use the same 512 × 6 × 512 m open world, 4.5 kg/h sources and 20 Hz as the renewal trial. Burn for one minute. Extinguish the only fire or the last 18 of 20. After three more minutes, record 1,200 complete advances. Audit fuel, heat, soot and oxygen after every advance, including warm-up. Time the audit separately. Time one heat and oxygen probe at the last cooling site after each measured audit. Short probes approach clock resolution. Compare exports via the source-minus-export ledgers, sampled values, renewal counts and maximum errors across runs.
- Timing columns use µs. Settlement is inside advancement. Count gas and oxygen publication rows separately from settled tiles, each of which writes one gas and one oxygen record. Pressure gathers exclude skipped guards. Trigger visits count candidate metre parents. The trace's error columns repeat run-wide absolute maxima. The summary uses arithmetic means and nearest-rank percentiles. Held and renewal means select ticks with any hold or renewal, respectively. Zero indicates an absent class. With 20 sources these groups overlap. Peak live bytes use the maximum post-advance sample, excluding the preallocated trace.
- Repeat `move open fine 6 METHOD` for incremental eager and predicted execution. Compare all 68 minute records including the return and cooldown. In this revision `binding_us` covers gas route binding. Active selection and receiver preparation now occur after regional eligibility and count toward projection. Gas and oxygen publication columns exclude settlement. Use whole-step timings across revisions.

## Incremental atmospheric routing

[Source](coupled_history.cpp) · [Results](results/README.md#incremental-atmospheric-routing). Build Release `coupled_history_bench`. Keep the physics fixed within each comparison. Pair `indexed` with `incremental` at full cadence and `spread-interval` with `spread-incremental` at the [distributed eight-tick cadence](#distributed-regional-renewal).

1. Run `routing` three times serially. Use 0, 512 or 4,096 unrelated weak deposits in a 128 × 4 × 128 m world. Warm two 4.5 kg/h fires for 600 ticks. For 64 pairs of ticks place a weak source at a fresh location and revisit it once. The insertion can change the next tick's bindings. Compare both steps together. Then extinguish all three and relight one 4 m from its previous location for 272 ticks. Alternate which method runs first by pair. Time advance only. Check exact totals and populations after every measured pair of worlds. The trace's sites column here counts background records. Live bytes track allocation deltas for each world.
2. For each method run `move open fine 6 METHOD build/trip-METHOD.csv` followed by `fade open fine 6 METHOD build/cool-METHOD.csv`. Record standard output separately. The final path is optional and overwritten. Use the [history timing protocol](#distributed-regional-renewal). Compare all physical columns, cadence and fuel outside the timers. Audit per step and additionally compare recorded probes, exports and retained amounts by minute.
3. Separate the control's slowest 1%, its retry ticks, the ticks immediately following retries and its steady ticks from each method's own slowest 1%. Use the same tick numbers for paired comparisons, including the time of the previous insertion. A binding update does not imply every support was rebuilt.

**Trace additions.** All timing columns are µs. Gas binding includes selection and destination preparation. Oxygen binding, adjacency, rank runs and discarded speculative pass times are nested within oxygen. Layout timing covers the control's reconstruction of arrivals to date inside transport or the candidate's end-of-stage order preparation. Avoid summing overlapping timers. Gas publication includes the candidate's ordinal repairs. The neighbours of one oxygen row are six integer slots.

- `gas_probes` and `oxygen_probes` count tile lookups during movement binding, excluding direct attachment of new oxygen slots. `gas_kept` and `oxygen_kept` count reused boxes during changed bindings. Stable no-op binds report zero. `adjacent_rows` counts oxygen rows resolved, excluding reciprocal link patches.
- `discarded` counts projected oxygen donors visited in an abandoned pass. `appended` counts newly committed oxygen slots. `order_copies` counts 4-byte ranks written when interleaving changed runs. `layout_copies` counts existing 16-byte deficit entries replayed into a replacement. `gas_merge` counts the resulting 32-byte packed entries on the candidate's merge path. These are logical payload measures on this build. They exclude rehashing, vector relocation, sorting scratch, repeated accesses and cache traffic.

## Distributed regional renewal

[Source](coupled_history.cpp) · [R10r measurements](results/README.md#distributed-regional-renewal). Build Release `coupled_history_bench`. Use method names `indexed`, `movement`, `interval`, `spread-movement`, `spread-interval`. The last two change the first eligible duration with deterministic tile weighting. Use eight ticks except in the paired disturbance sweep.

- First profile `renew together 20 interval` before changing the scheduler. Then repeat `renew together 2 METHOD`, `renew together 20 METHOD` and `renew offset 20 METHOD` in separate serial processes. Each starts 2 or 20 fires for a minute. Keep the first two lit. Extinguish the others together or successively one tick apart. After three minutes from the first shutdown measure 1,200 advances. The offset case changes emitted quantities and has its own indexed comparison. Audit per step throughout. Rows are buffered outside timing and allocation totals.
- Repeat [move and fade](#regional-atmospheric-cadence) for each method. Append a new output path for per-tick CSV, e.g. `move open fine 6 spread-interval build/trip.csv`. Standard output retains the minute measurements. The trace file is overwritten. Time advancement separately from probes, ledger checks and writing. In the trace, sites denotes the 20 route stops or two stationary burners. The movement trial has two fires per stop.
- Run `pair` for the [cadence protocol](#regional-atmospheric-cadence) with both burners active, 384 m apart in a 512 × 4 × 512 m world. Use matching timber chambers during the sealed, vented and final residual phases. Scan the two translated 6 × 4 × 6 m probe boxes. Peak errors cover both. Event times track the second chamber. Each of four candidates uses periods 2, 8, 32 against one indexed world. Keep the original single-chamber `cadence` for its different boundaries.

### Renewal trace fields

`us` covers the call. `projection_us` includes eligibility checks, route preparation, pressure work and `plan_us` for attempted transport plan construction. `gas_us` and `oxygen_us` include normal transport and application of prepared increments. Use `plans` and `plan_tiles` for application counts. Per-donor clocks would perturb the loops. `publish_us` measures the gas publication phase and `support_us` the support selection phase. `allocations` counts ordinary C++ allocations during the call. `live_bytes` is the current allocation delta from the benchmark base.

- `expired` counts normal scheduled renewals. `new_windows` includes first entry and fresh calculation after failed validity. `invalidated` counts old windows lost to a changed support or failed guard. It can coincide with a new window. Optional maintenance is absent. `holds` counts reused projections. `age` includes the starting tick.
- `renew_tiles` and `largest` measure total and largest movement support renewed this step. `refusals` counts transport fallbacks. `basis_adds` and `basis_resets` count new thermal responses and restarts of a full basis. `solves` counts numerical pressure solves, `operators` new operators, `bindings` gas plus oxygen routing builds and `retries` oxygen restaging.

## Regional atmospheric cadence

Build Release [coupled_history_bench](coupled_history.cpp). [R10q measurements](results/README.md#regional-atmospheric-cadence) compare indexed execution with `movement` and `interval` under [these guards](../engine/README.md#regional-atmospheric-cadence). All advance at 20 Hz.

1. Run `residual` serially. Use the [layout trial](#selective-atmospheric-publication) with 2 or 20 separated fires for 60 s. Keep two burning, advance another 180 s outside timing and measure six 200-tick blocks in all six execution orders. The two-site case controls for overhead. Check each world's energy, soot and deficit against its own consumption and exports. Require exact agreement during initial growth and throughout the two-site case.
2. Run `cadence`. One 6 × 4 × 6 m world per candidate, one active burner plus a disabled stock, with periods 2, 8 and 32 against indexed. Burn 60 s, cool 6,003 ticks, blow +0.75 m/s for 31, settle for 407, relight inside a newly sealed timber chamber for 120 s, vent 60 s, then extinguish for 60 s. Scan all 1,152 centres at the first and last ticks of each phase and every 20th tick. Compare heat and soot concentrations and oxygen fraction to indexed. Compare total heat, wall heat, flue flow, intensity and all ledger balances every tick. Record the first phase-local tick with upward flow above 0.001 m³/s and the first lit tick below half intensity. A missing crossing is −1. Fixed comparison order. Queries and audits are outside advance timing.
3. Run `move open fine 6` and `fade open fine 6` with each execution argument appended. Follow the [history protocol](#coupled-atmospheric-histories), including per-step conservation and minute-end probes. Period eight. Compare the return, departures, retained histories and retirement. Separate shared-host timings from serial comparisons.

The [R10p fields](#prepared-atmospheric-transfers) still apply. Projection includes eligibility, planning and initial temperature capture. Gas and oxygen include applying the increments. `gas_faces` counts ordinary directed transfers, excluding planned changes. `renewals`, `holds`, `plans`, `plan_tiles` and `refusals` are mean new windows, reused projections, regions and tiles applying increments, and declined transport plans per step. `window_bytes` is peak simultaneous window objects and vector capacity in the candidate, excluding control blocks and old readers. `max_age` includes refresh. Use live and peak allocation counters for total history cost.

## Prepared atmospheric transfers

Build Release `coupled_history_bench`. [Source](coupled_history.cpp) · [Results](results/README.md#prepared-atmospheric-transfers). The optional final history argument selects `indexed` (default), `shared`, `selective`, `soa`, `local` or `scan`.

1. Run the 13 [R10m histories](#coupled-atmospheric-histories) with `indexed`. Repeat `move open fine 6` with `selective` and `shared`. Compare all 66 R10o columns outside clocks, allocations, deadline misses and experiment labels against the corresponding selective histories. Include gas and oxygen staging, writes and retries.
2. Run `transport` three times serially. Use the [R10o layout protocol](#selective-atmospheric-publication) with selective, indexed and shared execution in separate worlds. Preserve the original `layout` command for the gas column experiment. Repeat `quiet` with all six modes and check terminal inventories.
3. Run `chamber` three times. One timber chamber in a 6 × 4 × 6 m world goes through seven 300-tick phases. Heat sealed, open, apply +0.75 m/s wind, reverse, close, extinguish in calm air and release. Compare scan and all three transport choices. Rebuild panels between phases as needed. Time advances including pressure invalidation. Outside timing, enumerate every occupied gas centre before the last step and sample its six published normal fluxes afterwards. Count positive outgoing faces, distinct interior targets and exterior crossings. Check the first count against the transfer ledger. The chamber includes exterior air.

| Field | Scope |
| --- | --- |
| `binding_us` | Gas route rebind time averaged over all steps, included in projection. Includes destination preparation on indexed and shared paths. |
| `gas_us` | Gas staging and transport through the start of coupled exchange, including optional fraction production. This and oxygen time are parts of transfer. |
| `prepared_donors`, `gas_faces` | Mean projected donors with destination rows and all outgoing gas transfers per step. Unprojected wind can also move gas. |
| `weights`, `replayed_faces`, `replayed_donors` | Mean emitted fractions and accepted oxygen replay counts per step. Gas-only rows can go unread. |
| `prepared_bytes` | Maximum allocated vector capacity for receiver rows and optional stream in that window. Included in whole-history live and peak accounting at the corresponding observation times. |
| `oxygen_retries` | Total oxygen replays from committed inputs. Same quantity as the earlier history field `retries`. |

The [R10o commands](#selective-atmospheric-publication) remain available with an explicit `selective` argument.

## Selective atmospheric publication

Build Release `coupled_history_bench`. R10o compared `scan`, `local`, `selective` and `soa`. Use `local` to reproduce R10n. [Source](coupled_history.cpp) · [Results](results/README.md#selective-atmospheric-publication).

1. Repeat the 13 [R10m histories](#coupled-atmospheric-histories) with selective traversal. Also run `move open fine 6 local`, `move open fine 6 soa` and `still open fine 6 soa`. Compare the R10n minute fields excluding clocks, deadline counts, allocations and the execution label. Keep pressure, exports, errors, source probes, bindings and accepted donors in the comparison.
2. Run `quiet` three times serially using the [same pilot](#localized-atmospheric-execution). Check all four paths. On both selective variants require counts of staged and published records to match moving donors, with zero retries in the measured windows.
3. Run `layout` three times serially. Two or twenty simultaneous open fires burn in a 512 × 6 × 512 m domain, with pairs 384 m apart and 16 m between rows. Three separate worlds run cached full traversal, selective traversal and selective gas columns. Report the initial 1,200 ticks separately. Compare the next six 200-tick blocks using each of the six execution orders once. Check the ledgers and exact agreement of inventory and exports at block ends. Timings cover complete advances, including address maintenance and publication. Compare the two selective variants to isolate the gas layout.

History and quiet CSV fields `gas_staged` and `oxygen_staged` count existing slots prepared per tick, including cleared slots on discarded oxygen attempts. `gas_published` and `oxygen_published` count quantity slots written on commit, including unchanged quantities if copied. `retries` counts oxygen replays per window. Donors refer to the accepted pass. A staged slot need not change physically. Allocations measure ordinary C++ allocation requests. Diagnostics and inventory audits outside advance are excluded from tick timing.

## Localized atmospheric execution

Build `coupled_history_bench` and repeat all 13 [R10m commands](#coupled-atmospheric-histories). Append `scan` to any history command to select the original global loops. In particular run `coupled_history_bench fade open fine 6 scan` for a live cooldown control. Compare all earlier CSV columns except clocks, deadline misses and allocations against the [archived minutes](results/2026-12-25-r10m-history.csv). Keep the 512 m square, the exact source schedule, full ledger audits, both pressure modes and all boundary conditions.

- `idle_ticks` counts whole-field bypasses. `gas_bindings` and `oxygen_bindings` count movement-address rebuilds. `oxygen_layouts` counts local fallbacks to building a changed recipient dictionary. Counts are per minute.
- `gathered` is the mean number of gas records examined to populate projected temperatures per tick. `gas_donors` and `oxygen_donors` are mean records entering the movement path. A still, uncovered record skips that path but can still incur staging and publication. Rebinding and validation contribute to the timings.
- Run `coupled_history_bench quiet` three times serially. Seed 0, 64, 512, 2,048 and 4,096 remote addresses in a 128 × 6 × 128 m world using consecutive one-tick burns on a 1 m grid. A deliberately high radiant share leaves each deposit below the movement threshold. Disable the pilot and take one ordinary step. Time 1,200 ticks disabled, then enable a separate fire at (8.25, 0.25, 8.25) m for 1,200 warm-up and 1,200 measured ticks. Both slots exist throughout. Check unchanged remote heat and soot, zero local idle allocations, and matching final inventories against scan. Clocks within the solver are off here. [Recorded results](results/README.md#localized-atmospheric-execution).

## Coupled atmospheric histories

Build `coupled_history_bench` in Release. [Source](coupled_history.cpp) · [Checks](../tests/README.md#coupled-atmospheric-histories) · [Results](results/README.md#coupled-atmospheric-histories). Each command writes one CSV with its own header. Use a fresh process for each run.

```powershell
foreach ($schedule in 'still','move') {
    foreach ($walls in 'open','timber') {
        foreach ($mode in 'fine','mixed') {
            & build/coupled_history_bench.exe $schedule $walls $mode 6
        }
    }
}
& build/coupled_history_bench.exe still open fine 8
& build/coupled_history_bench.exe still isolated fine 6
& build/coupled_history_bench.exe leave timber fine 6
& build/coupled_history_bench.exe shuttle open fine 6
& build/coupled_history_bench.exe fade open fine 6
```

Use the [R8n wood schedule](history.cpp) in a 512 × 6 × 512 m world with a closed floor, open sides and top, no wind, 12 °C ambient, two separate 6 kg stocks and a maximum feed of 4.5 kg/h each. Start from ambient at 20 Hz. Half-metre gas cells and the 0.05 K movement activation threshold are fixed. Only pressure resolution varies. This fixed-volume experiment lacks the older solver's density and mixing model.

- **Still** runs 60 minutes at X = 64.25 and 448.25, Y = 0.25, Z = 256.25 m. Repeat open air with the upper boundary at 8 m and timber at 6 m with exchange disabled (isolated).
- **Move** uses Z = 96.25 + 16 × site for 20 three-minute stops. Disable both sources on the final tick of each stop. Return to site zero for three minutes. **Shuttle** follows the same timings alternating only sites zero and one. **Leave** moves fires once after three minutes, leaving the hot structures in place and burning outside for another three minutes. **Fade** heats for three minutes at the stationary coordinates and cools for an hour. All other runs cool for five minutes.
- **Timber** uses the [R10l fixture](../tests/lining_fixture.hpp). Move all 26 owners including parked closures, with their layer inventories, except in the leave control. Rebind the 22 installed panels at each placement. Check total material heat before and after each move. Gas stays at its world addresses.
- At each tick audit finite fuel, air plus wall energy, wall receipts, oxygen deficit and soot including world exports. Compare to fuel mass with independent default yields. In these open or vented fixtures the scheduled on-ticks also predict full fuel use. Fail at 0.01 J, 10⁻⁷ g soot, 10⁻⁷ m³ deficit or 10⁻⁸ kg fuel. Error columns give minute maxima. Export, release and other shares are cumulative. Wall transfers are minute sums. `other_J` includes direct material, radiation and drying allocations. Only convection changes the solids here.
- Time each complete advance including staging and publication. External commands, audit scans, probes, sorting, placement and I/O are outside. Report placement separately, including rebind. Each row summarizes 1,200 ticks. Use nearest-rank percentiles. Projection includes gathering temperatures. Transfer includes gas, oxygen, films, stock and deposits. Oxygen and the four film clocks are **subsets** of transfer. Film preparation includes receiver sampling and quiet checks. Copy measures new owner construction. Exchange includes conduction and reduction of receipts. Deposit covers staging signed changes. Profiling incurs overhead.
- Regions, tiles, pressure unknowns and vertical flow at Y = 2.5 m above the first burner are means. Builds, solves, response hits, copies and ordinary allocation calls are counts. Other populations and physical readings are end samples except incoming readings taken before the minute. Tile support is 0.125 m³. `gas` counts joint heat/soot records once. `hot` counts absolute departures above threshold. `remote` excludes the current 16 m Z band centred at floor(source Z). `old_active` counts previous burner centres outside the current pair covered by a pressure operator. `joined` checks adjacent previously visited sites sharing an operator. These probes can miss off-centre mergers. `unprojected` counts inventory outside the last movement solve, including newly reached cells.
- `record_bytes` counts occupied gas and deficit entries with addresses and padding. The [allocation meter](allocation_meter.hpp) gives retained live bytes above the pre-fixture baseline and within-minute peak including placement and temporary storage. The difference from record bytes also includes owners, spare capacity, scratch, indices and operators. It cannot isolate metadata or process RSS. No per-address allocation for absent gas.

## Two-way wall heat in shared air

Run `lining_bench` three times in separate serial Release processes. [Source](lining.cpp) · [Chamber fixture](../tests/lining_fixture.hpp) · [Results](results/README.md#two-way-wall-heat-in-shared-air). Use the same 50 ms steps, default [fuel charge](../engine/simulation/heat/fuel.hpp), 600 g per source at 4.5 kg/h, zero wind and 12 °C ambient throughout. Each fixture starts fresh. Preserve state between its phases. Compare fine and mixed pressure. The standard coefficient is 8 W/(m² K). Each 62.5 mm panel has two 7.8125 mm skins and a 46.875 mm core. The 13 owners include removable inlet and flue covers.

| Fixture | Procedure |
| --- | --- |
| room | Use the R10k 6 × 4 × 6 m world and 2.5 m³ enclosure including the shaft. Heat sealed for 150 s. Remove both covers, heat 30 s, disable 120 s, relight 30 s, disable 120 s. Run timber, stone and copper separately with identical dimensions. |
| isolated | Repeat timber. Stop wall exchange only at the first shutdown, retaining wall inventories and all barriers. Compare draft with the same gas and heat history up to shutdown. |
| pair | Two timber chambers in a 512 × 4 × 6 m world with open inlet and flue. Burn at (64.25, 0.25, 3.25) and (448.25, 0.25, 3.25) m for two consecutive 30 s windows. Disable both for another 120 s. |
| bare_pair | Same two chambers, stocks, panels and probes. Keep wall exchange disabled throughout. |

Time advancement, source, shaft and wall probes, and cumulative ledger checks. Exclude fixture construction, panel rebinding, ignition commands and reporting. The mean, nearest-rank p99, maximum, projection and transfer are in µs per step. Transfer includes oxygen transport, film exchange and fuel reactions as well as ordinary transport. Peak requested live heap tracks inventory, owners, panels, staging and scratch over the pre-fixture baseline excluding timing samples. It excludes allocator overhead and untimed construction peaks.

Temperatures in °C are local source readings and the hottest installed skin and core, which can belong to different panels. Local oxygen fraction, intensity and flue rate refer to the first chamber. Masses, integrated energy, exported heat and stored solid energy cover the whole world, including parked owners. Columns for transfers to air and walls give gross phase joules. Production and export columns accumulate from startup. The checks require total and independent wall errors below 10⁻⁵ J, fuel below 10⁻¹⁰ kg, soot below 10⁻¹⁰ g and oxygen-equivalent error below 10⁻¹⁰ m³. The isolated fixture freezes wall evolution, so each detached phase counts zero transfer.

## Combustion feedback in shared air

Build and run `combustion_air_bench` in Release. [Source](combustion_air.cpp) · [Geometry](../tests/combustion_fixture.hpp) · [Results](results/README.md#combustion-feedback-in-shared-air). Execute three serial processes. Use fine, mixed and core pressure with identical fuel, panels and wind. Include a one-fire Series replay as a behavioural comparison with its own density and mixing. Each row continues the previous phase within the same fixture and mode.

Use 50 ms steps. Each enabled burner requests 4.5 kg/h using the default charge, up to 21 kW total and 12.6 kW to air. Give each 600 g unless specified. The chamber tests use a 6 × 4 × 6 m world. Panels form a 2.25 m³ box with a 0.25 m² vertical shaft one metre tall. A low inlet spans up to 0.25 m². Both openings cover one fine face apiece. The first fire is at (3.25, 0.25, 3.25) m.

| Case | History in simulated seconds |
| --- | --- |
| open | No panels, 0.75 m/s X wind, 43.75 g initial stock. Burn 30 s, watch exhaustion during 15 s, cool for 120 s. |
| room / two | 0.5 m/s X wind. Seal 150 s, uncap only 10 s, open 12.5% of inlet for 20 s then fully for 30 s. Cap 120 s with inlet open, reopen 30 s, disable fires for 120 s. Two adds a source at (2.75, 0.25, 2.75) m. |
| pair | Still air, 512 × 4 × 4 m, fires at x = 64.25 and 448.25 m, y = 0.75, z = 2.25 m. Burn 5 s, disable 25 s, relight 5 s, disable 145 s. |
| sustained | Same distant pair. Burn continuously for two consecutive 30 s windows then disable for 120 s. |

Measure complete advancement, remaining stock, inventory queries, point probes, flow readings and cumulative ledger checks. Exclude fixture construction, sorting and CSV output. Times are mean, nearest-rank p99 and worst tick in µs. Peak bytes count ordinary live C++ heap requests above the pre-solver baseline, including overlapping staging and excluding precompiled panels and the timing vector. Series uses a diagnostic face snapshot each step. Its zero shared-operator counters and projection subclock mean unavailable. Avoid comparing solver speed across these instruments.

Oxygen is a fraction. Local readings and intensity are for the first source, inventories and consumption include all sources. `below_half_s`, `full_s` and `empty_s` are first qualifying phase-relative times, −1 if absent. Half power requires an enabled nonempty charge, full means at least 99.999%, zero exhaustion time means already empty. Flow columns average signed rates at inlet, flue and the tile immediately above the source. Record cumulative production, phase consumption and retained inventories. Maximum cumulative closure errors must stay below 10⁻⁵ J, 10⁻¹⁰ g soot, 10⁻¹⁰ m³ oxygen equivalent and 10⁻¹⁰ kg fuel. Compare cooldown separately from burn cost and inspect rebuilding even at steady feed.

## Independent movement resolution

Build and run `movement_bench` in Release. [Source](movement.cpp) runs fine, nominal 1 m, nominal 2 m, mixed and core [pressure policies](../engine/README.md#independent-movement-resolution) in that order. Use three separate serial invocations. Compare with the same-run 0.5 m response-fit solver. The packed direct 0.5 m inventory, 1 m halo, 0.05 K activity and 0.005 fit tolerance stay fixed. All panel-adjacent tiles remain fine. No fuel, oxygen, material exchange or physical diffusion.

Each 30 s phase has 600 steps of 50 ms. Apply 630 J and 0.13125 mg after transport for the first 100 steps at (4.25, 0.75, 2.25) m unless stated. Retain state across two phases. World size is 20 × 4 × 4 m.

| Case | Forcing and observation |
| --- | --- |
| plume | +0.75 m/s X for 16 s then reverse each phase. Track smoke at x ≥ 8 m. |
| pair | Still air in 512 × 4 × 4 m. Two heaters at x = 64.25 and 448.25 m. Target [446,450) m. Append 120 s without input. |
| apertures | +0.75 m/s, source x = 7.25 m. Walls at 8 and 11 m each leave 0.25 m² open at y = 0.5–1 and z = 2–2.5 m. Integrate signed flow across the first opening and track smoke beyond the second. |
| pulses | +0.75 m/s, same heat but replace source smoke with one 10 mg analytical half-metre cube centred at (0.75, 0.75, 2.25) every 2 s. Use DriftAir with limited implicit transport. Track x ≥ 8 m, total handoff, simultaneous boxes and deposit slices. |

Time release, advancement, ledger, target query, three temperature samples and source upflow. Report mean, nearest-rank p99 and maximum in µs. Projection includes numerical temperature assembly, operator work and face publication. The peak counts requested live heap bytes over the pre-construction baseline including staging, excluding the timing vector, control trace and prebuilt panels. No RSS or allocator overhead. Phase counts sum work, including multiple supports. `hits` counts reused thermal fits. `first_0p1mg_s` is phase-relative, zero if never reached. A preloaded target may qualify immediately.

Compare each step with the fine trace outside timing. Record maximum absolute differences for the source, 1 m above and 1 m downstream on +X, upward flux through the source's top tile, total retained heat and target smoke. Require ledger errors below 10⁻⁶ J and 10⁻¹⁰ g, pressure imbalance below 10⁻⁹ m³/s. Treat lost lift as failure even with perfect ledgers. [Results](results/README.md#independent-movement-resolution) preserve adverse rows.

## Analytical smoke transport

Build the Release target `drift_air_bench` and run `build/drift_air_bench.exe` three times serially. Prepend the run number. The [driver](drift_air.cpp) compares [R10h](#compact-atmospheric-storage) fixed packed and adaptive compact controls with analytical boxes and a fixed packed receiver. All numerical paths enable the limited implicit stencil. See [results](results/README.md#analytical-smoke-transport).

- **Journey.** Release 1 g in a 0.5 m cube centred at (64.25, 0.75, 2.25) m in a 512 × 4 × 4 m strip. Advance 10,240 steps of 50 ms at +0.75 m/s, reverse and repeat. Compare every tick with 3/80 m displacement per step and σ = 0.5/√12 m. Observe the 4 m target cubes at x = 448 and 64 m. Sample density at the expected pulse centre at each leg end. Expect 8 g/m³ under pure translation.
- **Wall.** Start the same cube at (4.25, 0.25, 1.25) m in a 16 × 4 × 4 m domain. Run 240 steps at +0.75 m/s. Compare a wall at x = 8 m with and without a 1 m² gap at floor level. Measure mass downstream inside the domain and sample (8.25, 0.25, 1.25) m. The sides and top allow exports.
- **Partial.** At +1 m/s start a 1 g, 1 × 0.5 × 0.5 m box ending at the x = 6 m projection boundary of the closed wall. Record steps 1, 2–10 and 11–20 as separate phases. Expect 0.05 g entering four tiles per step. Probe (5.75, 0.5, 1.5) m.

Time the step, inventory, target, flux probe and ledger check. Exclude seeding, panel compilation, statistics and additional moment checks. Journey also has an independent replay timed around each whole leg including queries and conservation checks. Use `batch_us` for this per-tick cost because individual analytical steps approach clock granularity. Zero indicates no batch replay. Report allocations as in R10h. `before_g` and `crossed_g` are phase sums of internal handoffs, `export_g` is cumulative world loss, and `first_10mg_s` measures time to at least 0.01 g inside the target since phase start. Zero peak or arrival time indicates no detection. Centre and width errors apply only to Journey.

## Compact atmospheric storage

Run the Release [driver](shared_air.cpp) with `build/shared_air_bench.exe --storage` three times serially and prepend the run number. Keep the [R10g fixtures, stage timing and allocation accounting](#persistent-atmospheric-addressing). Compare all six modes in one build. [Measurements](results/README.md#compact-atmospheric-storage) include both direct layouts under both resolution policies.

| Inventory | Reference execution | Direct, packed offsets | Direct, local slots |
| --- | --- | --- | --- |
| Fixed 0.5 m | `fine` | `fine_direct` | `fine_compact` |
| Adaptive 0.5 / 1 m | `rebuild` | `persistent` | `compact` |

Within each row compare all physical outcomes, pitch changes and pressure work against its reference. Across rows, compare plume spread and heating independently from time and memory. Fixed fine uses sparse occupied records at one pitch. It does not allocate the entire domain. Keep limited reconstruction on Rooms and Journey, first-order transfers on Pair and Plume. Re-run the previous three protocols separately.

`rebinds` counts complete packed offset rebuilds. `local_changes` counts individual parent run edits including creation, resizing, repartition and retirement. These operations have different costs. `end_single`, `end_partial` and `end_dense` count compact parents with one, two through seven, and eight occupied lanes. `slot_capacity` includes recycled and spare slots. All five additional columns are zero for noncompact modes. Compact initial attachment is charged to publication or cold setup. As with R10g, driver seeding and isolated priming happen before the timed phase.

## Persistent atmospheric addressing

Build the Release [shared-air driver](shared_air.cpp) and run `build/shared_air_bench.exe --persistent` three times serially. Prepend a run number and keep all rows. [Results](results/README.md#persistent-atmospheric-addressing) compare local fine, R10f full adaptive rebuilding and R10g persistent adaptive maintenance with the same profiling clocks enabled. Use the [R10f conditions](#adaptive-atmospheric-inventory) for Pair, Plume, Rooms (open, tagged and return) and Journey. Disable pressure shrink delay throughout. Run the no-argument and `--adaptive` protocols separately for regression checks.

**Isolated edits.** In a 512 × 4 × 512 m domain deposit 0.0001 g at each of 32 × 32 positions, 16 m apart, starting at (0.25, 0.25, 0.25) m. Use still air without heat or geometry. Prime one update at the first position, then repeat that deposit there for 600 timed ticks. Require 1,024 records, no movement cells and just 600 persistent summary recomputations. Include the full inventory and target queries as in other cases.

**Accounting.** Report phase totals for parent summary recomputations, request evaluations and reuse, direct writes including retained shares, ordered publications that avoid sorting, parent creation and retirement, packed offset rebinds and combined layout evaluations. Creation and retirement count directory edits during binding. A discarded cache can disappear as a whole. These are work counters. Actual transfers, splits, merges, motion work, physical profiles, target inventories and ledgers should agree between both adaptive executions.

Stage times are mean µs per step for pressure support selection, summary maintenance including initial binding, requests and combined flags, remapping including any resulting rebind, flow preparation and projection, transfer including scratch setup and deposits, then validation and publication. The complete tick includes probes, conservation checks, clocks and surrounding setup and cleanup, so stage means need not sum to its mean. Use the same-build rebuild control for timing comparisons. Measure retained bytes alongside allocation calls and temporary peak growth.

## Adaptive atmospheric inventory

Build `shared_air_bench` in Release and run `build/shared_air_bench.exe --adaptive` three times serially. Keep the original no-argument protocol available. [Recorded results](results/README.md#adaptive-atmospheric-inventory) use the [R10e fixtures and timing boundaries](#shared-exterior-atmosphere) with these settings.

- Fine uses local projection and 0.5 m inventories. Mixed retains the 1 m exterior with the earlier fixed detail boxes. Adaptive starts with a 1 m exterior and **no pinned boxes**, even around openings and measurement sites. Hold adds up to 20 steps of delayed pressure contraction. All retain 0.05 K activation and 0.5% response tolerance.
- Rooms and Journey use limited reconstruction wherever the equal-pitch implicit stencil permits. Extended projects the whole two-room domain and therefore uses first-order transport throughout. Seal the receiving room under adaptive selection. In the tagged branch copy only the fraction of each record inside the receiver. Use the exact translated 0.5 m cube as the Journey oracle. It holds 1 g at 8 g/m³ with X standard deviation 0.5/√12 m, centred at x = 448.25 m at reversal and 64.25 m on return.
- Plume and Pair use first-order transport everywhere. Pair places two identical plume sources at (64.25, 0.75, 2.25) and (448.25, 0.75, 2.25) m in the Journey strip under still air. Run two 30 s cycles, each starting with 5 s of prescribed input per source, then cool for another 120 s. Sample the second 4 m cube as target. Check that the middle has no operator at phase end and at most two regions were active.
- Count occupied parent splits and merges before transport, retained box steps and end-of-phase fine records. The untimed phase-end profile measures spatial maximum smoke concentration, smoke-weighted X centre and width (including uniform within-cell variance), and positive and negative energy separately. For Pair the width includes source separation. `peak_s` is time of the largest target mass within each phase, with zero for no arrival. A maximum at reversal or the end can be truncated. The step timer includes adaptive indexing, repartition and publication.

## Shared exterior atmosphere

Run the optional Release [driver](shared_air.cpp) from the repository root.

```powershell
cmake --build build --target shared_air_bench
build/shared_air_bench.exe
```

Repeat serially three times and prepend a run number to the CSV. [Recorded results](results/README.md#shared-exterior-atmosphere) include a single extended projection, automatic local regions with the same 0.5 m inventories, and the same selection with coarser exterior inventory. Unless stated otherwise, use 50 ms steps, ±0.75 m/s X wind, 1 m halo, 0.05 K activation and the 0.5% thermal response fit.

**Rooms.** In a 20 × 4 × 4 m domain use two 2 × 2.5 × 2 m rooms centred at x = 4 and 16 m with opposing 1 m² openings. The floor, roof and side walls are closed. Detail the 4 m cubes around both rooms. Deposit one gram at (4.25, 0.75, 2.25) m before timing. Advance 16 s toward the second room, reverse for 16 s, and separately reverse for 22 s with only the tracer present inside the receiving room at the turn. The tagged branch starts from an empty state, copies the selected mass and leaves the primary history intact. Passive tracer does not drive pressure. Compare with a sealed receiver. Results report instantaneous target inventory. A parcel can enter and leave more than once.

**Plume.** Remove all walls, keep the same detail boxes and target volume. Twice run a 30 s cycle with 5 s of 12.6 kW and 0.002625 g/s prescribed soot at the same source, wind reversal at 16 s and no reset. Compare the 1 m mixed case with fresh projection on the same support policy. The upward probe is a half-metre tile at (7.25, 1, 2.25) m. Inventory/temperature feedback is active. There is no oxygen, fuel or material feedback.

**Journey.** Use a 512 × 4 × 4 m atmospheric strip with 4 m detailed cubes centred at x = 64 and 448 m. Place one gram of passive tracer at (64.25, 0.75, 2.25) m. Fly 512 s in each direction, 10,240 steps per leg. Compare 0.5, 1 and 2 m exterior pitch. The limited variants use a monotonized central slope on equal-pitch implicit runs only. The 2 m pitch uses 2 m padding. No prescribed thermal input or geometry is present.

Each timed step includes preparation, transfers, publication, target and total inventory, the exterior probe and conservation checks. Exclude initial deposits, panel compilation and branch preparation. Mean, median, p95, p99 and max are microseconds per step. Ordinary C++ heap requests count calls per phase, live bytes at its end relative to setup excluding timing samples, and peak extra bytes over each step's start. Cells, regions and records are maxima. Builds, projections, rows, accepted fits and transfers are phase totals. `to_coarse_g` and `to_fine_g` count gross internal mass. Exports accumulate within each independent history. Peak times are seconds since the start of the phase. Reject discrepancies above 1e−6 J or 1e−10 g.

## Continuous thermal feedback

Build the optional Release [driver](thermal_flow.cpp). From the project root run

```powershell
cmake --build build --target thermal_flow_bench
build/thermal_flow_bench.exe
```

Run three times serially and prepend a run number to the CSV. [Recorded results](results/README.md#continuous-thermal-feedback) include all phases, with no discarded warm-up. Each row covers the previous 600 ticks of 50 ms. Feed the source for 30 s then cool for 30 s. The source is 0.25 m above the floor, offset +0.25 m in X and Z from the centre. Supply 630 J and 0.00013125 g of soot per lit step, equivalent to the atmospheric share of the default 4.5 kg/h wood burner at full output. Series advances its actual burner with oxygen feedback and audits against its own production.

- Plume uses a 4 m cube. Shaft adds four 1 m wide walls from y = 0.5 to 3.5 m around the centre. Wind uses this shaft with +0.5, −0.5, 0 and +0.25 m/s X wind in successive 15 s periods. Compare [all modes](../engine/README.md#continuous-thermal-feedback) including basis with zero tolerance and fits at 0.5%, 2% and 5%. Use Series as a separate behavioural reference.
- Fixed prescribes zero exterior motion in still air. Wide expands the footprint to 6 × 6 m. Tall raises the top to 6 m. Fine halves inventory pitch to 0.25 m and divides each deposit equally among the eight children of the original source cell. Report the mean temperature in the same physical source volume. Each variant has a fresh solve control.
- Pair runs three cycles on independent 4 m cubes centred 384 m apart in 512 m coordinates, with the second schedule delayed by 5 s. Sum heat, smoke and signed draft. Use the first source temperature. No common exterior, shared pressure or inter-box exchange is simulated.

Times include movement preparation, transport, publication, inventory audit and probes. Read draft across the central square metre at y = 2 m for the movement just used. Read inventory and temperature after deposition. Each phase reports mean, median, p95, p99 and max wall time. Counts cover that phase, fit residuals and errors are maxima, physical inventory and cumulative exports are endpoints. Delta columns compare against the **independent fresh history** at matching ticks. Zero counters for unsupported diagnostics such as Series fit residual are inapplicable. Solves count projection calls, including zero-iteration projections. Hits count accepted nonzero thermal patterns. Cold zero forcing needs no basis solve.

Ordinary heap requests use [allocation tracking](allocation_meter.hpp). Live bytes compare the phase endpoint with the pre-fixture allocator baseline, excluding precompiled geometry inputs and control histories. They include the Series probe snapshot at reporting time. Peak extra bytes measure the largest increase within a tick. Timing summaries exclude CSV formatting and sorting. The driver rejects budget discrepancies above 1e−5 J or 1e−9 g and checks tight trajectory agreement for the zero-tolerance variants.

## Independent atmospheric movement

Build the optional [probe](implicit_flow.cpp) in Release. From the repository root run

```powershell
cmake --build build --target implicit_flow_bench
build/implicit_flow_bench.exe
```

Repeat three times serially and prepend a run index to the emitted CSV. [Recorded runs](results/README.md#independent-atmospheric-movement) use single-threaded ordinary C++ allocation tracking. Times are microseconds per operation, with nearest-rank percentiles over batch means when batch > 1. Counts accumulate across all batches except cells (the represented count at the fixture's control state), peak and residual maxima. Retained bytes are additional live heap requests over the fixture start, excluding timing samples and inputs prepared before the fixture. Peak extra bytes measure the greatest increase over the beginning of any batch. Compiled panel inputs are measured separately. Zero fields for inapplicable counters convey no evidence for those capabilities.

- Calm, uniform +0.75 m/s wind and alternating wind include an update and X velocity query. Reverse with walls probes the first wall. Compile a 4 × 3 × 0.0625 m slab or 96 grid boxes. Compare repeated fresh solves at different halo sizes with the same solid wall and a 1.25 m bottom opening. The wall probe is horizontal m/s 0.25 m behind the wall. Gap and edit probes sum m³/s over the bottom three half-metre rows, including the partial row. Hold the gap for repeated updates and queries. Alternate two precompiled snapshots that change just the first wall in a population spaced 32 m apart.
- Pulse moves one unit of smoke and −100 J over 160 × 50 ms through a 4 × 3 × 4 m local grid. Time the update, transport, buffer swap and independent inventory/export audit. Probe reports mean m³ passed by occupied donors. Measure only after flow preparation. Compare each passive pitch with and without the gap wall.
- Heat cases alternate one half-metre air cell between +30 and +60 °C among prescribed +60 °C cells. Measure complete forcing replacement and Y speed at the first centre. Two distant cells are 384 m apart. Larger separated groups use 32 m spacing. The cluster uses 1 m. No active burners, oxygen, gas expansion or heat feedback in these cases.
- Series runs a 32 × 6 × 32 m domain with the same gap and wind, 100 warm ticks and 200 measured ticks. Include profiling and the integrated flow query for the original and prepared eight-sweep policies. Compare physical readings separately. The Series tick also evolves actual gas and cannot be timed as equivalent to a cached velocity query.

## Regional pressure invalidation

Build the optional [driver](regional_pressure.cpp) in Release. From the project root run

```powershell
cmake --build build --target regional_pressure_bench
build/regional_pressure_bench.exe
build/regional_pressure_bench.exe build/r8n
```

Repeat the first run three times. The optional final command requires the [R8n stationary wood checkpoints](#wood-fire-and-atmospheric-scale) at minutes 60 and 61. It replays the shutdown minute with full, R10a, regional and prepared forcing. Full and prepared must reproduce the archived endpoint. The [raw CSV](results/2026-12-25-r10b-pressure.csv) prefixes the driver output with a repetition number or history. See [measurements](results/README.md#regional-pressure-invalidation).

**Interventions.** The separated trials use a 512 × 6 × 512 m field with 2, 10, 50 and 144 fires at 32 m spacing except for the last probe source placed 384 m from the first. The 5 × 2 cluster uses 1 m spacing in 16 × 6 × 16 m. Warm all fires for 100 ticks. Prime each branch once before measuring 40 ticks. In separated and cluster runs stop the first 4.5 kg/h source. In weak runs start all sources at 0.01 kg/h and raise just the first to 4.5 kg/h. The unchanged branch continues the original regional inputs. Subtract its work from the disturbed regional branch. Each other mode gets the same disturbance.

**Forcing and solver comparisons.** The kernels run stops the first distant source directly after warmup and measures 400 steps. The paired shaft fixture starts from a separate 600-step burn with two identical timber structures 384 m apart. Measure 200 more steps of draft, cap only the first shaft for 100, reopen and apply −0.6 m/s X wind for 100, reverse for 100 and turn off wind and combustion for 600. Keep material owners across edits. Compare vertical-only forcing and prepared coefficients separately against full Series at each endpoint. Require byte-equal gas and soot checkpoints. Trial one, two and four full sweeps separately. An invalid reduced-sweep update retires that branch and marks its last successful prefix as rejected. The global and regional policies each use tolerance 0.0001. All other policies use the original eight sweeps unless testing a shorter solve.

**Accounting.** Rotate timing order each step. Time IndependentAir with profile, flow capture and installed material exchange. Exclude intervention setup, queries and rendering. Phase means split numerical row preparation, forcing, pressure including validation, gas transport, receiver exchange, gas publication and tracer stages. The difference from the total includes unpack, adaptation, mesh changes, burner work and other overhead. The tracer total includes the final commit. Report sorted p95, ordinary C++ allocation calls and peak requested bytes above pre-step live storage using the [allocation meter](allocation_meter.hpp). Do not add peak and end storage.

Work counts sum over completed ticks. Checked cells count input comparisons, distinct from every cell prepared. Faces count Jacobi range visits, including exterior ranges, with propagation checks separate. Regional counts partition into seeded, woken and retained patches. Relinked is a subset of seeded. The last source's pressure replacement count includes its own evolution. Only the disturbed regional population rows use remote_effect_C, the largest temperature difference there against the unchanged branch. Other errors compare source and 1.5 m higher samples at every burner against the disturbed full solve. In unchanged rows those errors include the intervention itself. Thermal residual includes gas, exports, timber and combustion. Shaft flows are upward at Y = 3 m.

## Atmospheric pressure reuse

Build the optional [R10a driver](air_reuse.cpp) in Release with clearing enabled. Comparison uses Series for both runs. Only the trial enables [pressure reuse](../engine/README.md#reusing-atmospheric-pressure). Neither run advances the separate AirField control. From the project root run

```powershell
cmake --build build --target air_reuse_bench
build/air_reuse_bench.exe
build/air_reuse_bench.exe --history build/r8n
```

Repeat the first measurement three times. The optional history command needs the [R8n](#wood-fire-and-atmospheric-scale) minute 60 and 61 wood checkpoints. The [CSV](results/2026-12-25-r10a-pressure.csv) prefixes each row with the repetition or `history`. See [results](results/README.md#atmospheric-pressure-reuse).

- Each tolerance starts from ignition. Use R9c's 6 m sealed box and wood stock. At 200 s breach the upper panel for 20 s, refit it one metre outward for 10 s, then open the shaft for two consecutive minutes. Cap, block only the inlet, reopen, reduce feed to 1 kg/h, drive wind at +0.6 m/s and reverse, each for 10 s. Stop wind and combustion for 80 s. Separately fork identical warm materials from the full solve at 200 s into two still atmospheres without burners for 80 s.
- In open air compare a pair 384 m apart in a 512 × 8 × 512 m domain with a 5 × 2 cluster at 1 m spacing in a 16 × 8 × 16 m domain, 60 s each. All start at 4.5 kg/h per source. These are fresh workloads. The two historical windows instead resume existing 6 m high fields with tolerance 0.0001 for one minute. Require the full solver to reproduce both original minute 61 files exactly.
- Alternate timing order every step. Measure the complete IndependentAir step with profiling, contacts where installed, thermal publication, smoke and flow capture. Exclude fixture edits, queries, comparisons, startup, rendering and file I/O. Record means, sorted p95, pressure rows executed and available, decision counts and maximum retained solution bytes sampled every tenth step and at phase end. Byte counts omit allocation overhead and transient overlap.
- Compare temperature, oxygen and soot every tick at first and last source positions, 1.5 m above them and above their midpoint in open air. In the lab add eye and shaft probes. Compare the Y = 3 m shaft and both halves of the original breach. Open-air rows have no flow probes. Record phase maximum absolute errors, combined heat balance drift, trial minus full endpoint inventories and signed rates. Empty source runs keep the original lab probe. Cumulative totals use each history's own charge and oxygen feedback.

## Atmospheric material exchange

Run the [Air Lab protocol](#air-lab) in Release plus the following two drivers. Keep timing runs separate from other tests.

- `build/air_material_tests.exe --report` outputs [material trajectories](results/2026-12-25-r9c-materials.csv). Start with still air in an insulated 4 m cube and a 1 × 1 × 1/16 m slab at 12 °C. Deposit enough joules to raise one 1/128 m skin to 92 °C. Vary density, specific heat and conductivity only. Record temperatures and energy after 1, 200 and 1,200 steps.
- `build/draft_site_tests.exe --coupling` outputs [stored heat and shaft flow](results/2026-12-25-r9c-cooling.csv). Compare Series with and without solid exchange for 200 s sealed. Stop combustion in the coupled run and switch to preset 6. Follow the continuous history and branch the heated stock into a fresh ambient field without burners. Compare with identical unheated stock. Measure at 1, 10 and 80 s since opening. The probe stays at the original fire position. Fire joules count only the atmospheric share. Outside joules are cumulative net exports. Check gas plus timber plus outside against incoming fire energy plus initial stock heat.

See [R9c results](results/README.md#atmospheric-material-exchange).

## Air Lab

Build `draft_site_tests` with clearing enabled. Run `build/draft_site_tests.exe --lab` for the [coupled CSV](results/2026-12-25-r9c-air-lab.csv). The [R9b CSV](results/2026-12-25-r9b-air-lab.csv) predates Series material transfer. Run CTest separately for assertions against the standalone histories. The [driver](../tests/draft_site.cpp) uses the playable 500 g dry bundle, 4.5 kg/h maximum feed and 50 ms steps. Each geometry provider starts fresh, then advances one continuous pair for 200 s sealed, 20 s breached at X (2,1,3), 10 s resealed, 30 s vented shaft, 20 s crossflow with +0.6 m/s wind and 20 s reversed. Crossflow moves the meter down to X (2,0,3). The lift column always measures the same square at Y = 3 m, even without a shaft.

Record each phase's paired tick mean and sorted index floor(0.95 × ticks), including staging and flow capture. Time one alternating view's face list and selected cut separately. Timing excludes edits, saves, graphics, smoke uploads and HUD. Both endpoint rows report the same pair costs. Never add them. Temperatures and oxygen are local at the source. Burned mass and soot production accumulate from ignition. Checkpoint sizes include both runs. [Results](results/README.md#air-lab).

## Adaptive cabin boundaries

Build `cabin_air_tests` in Release. Run `build/cabin_air_tests.exe --report` for the [CSV](results/2026-12-25-r9a-cabin.csv). The executable runs its assertions during reporting. [Test source](../tests/cabin_air.cpp) and [results](results/README.md#adaptive-cabin-boundaries).

Use a 6 m cube with open sides and top, a closed floor, a 2 m cube enclosure and a 1 × 1 × 2 m capped shaft. Start each solver with a separate 1 kg charge of dry wood at up to 4.5 kg/h, 12.6 kW delivered to air. Burn for 7,200 steps of 50 ms. Fork that state for each change. Only reverse continues the previous doorway trial. AirField uses its default adaptive mode. IndependentAir uses series mixing, independent soot and eight pressure sweeps. Partial windows are only available in the latter.

Rows give endpoint readings and cumulative fuel, energy and soot since ignition. Positive flow follows the positive coordinate axis. The inlet covers only the lower square when the full doorway is open. Escaped soot crosses the outer field boundary. Panel heat includes parked owners. Edit time includes scene compilation or control layout. The first step includes deferred binding. Mean and sorted index floor(0.95 × steps) include that step, subsequent adaptations, heat diagnostics and the final flow sample. Timers exclude checks and CSV output. Cell and face counts are endpoint populations, including covered faces in series. Pressure row and projection range counts sum over each branch. Mapping and transfer are mean milliseconds per step. The control lacks these counters and reports zeros there.

## Atmospheric patch storage and activity

Build the optional [activity benchmark](activity.cpp) in Release. Use the original [R8n snapshots](#wood-fire-and-atmospheric-scale) from both source types and both schedules. From the project root run

```powershell
cmake --build build --target activity_bench
foreach ($mode in 'local','exact') {
    build/activity_bench.exe $mode history build/r8n
    build/activity_bench.exe $mode population
    build/activity_bench.exe $mode isolated
    build/activity_bench.exe $mode circuit
}
build/activity_bench.exe local cooling build/r8n
```

**Controls.** Exact runs the original series equations with new storage. Local selects [local pressure](../engine/README.md#atmospheric-patch-storage-and-activity) and source-only refinement between scheduled passes. Keep the policy with the caller on restart. Run the earlier `history_bench series-replay` on each revision to compare uninstrumented step times. [Results](results/README.md#atmospheric-patch-storage-and-activity) include timings under different background loads.

- **History** replays 100 steps starting after minutes 1, 30 and the final cooled state, and a full minute starting after minute 60. Stationary fires turn off at 60. Moving fires return to the origin. Include reconstruction on the first step. Require exact minute 61 saves to match R8n byte for byte. Compare both methods with the stored result at 240 fixed probes. **Cooling** loads the last burning minute (60 or 63), extinguishes both fires and advances 6,000 ticks without reloading. Compare with R8n every minute. Delta columns are candidate minus control for inventories and maximum absolute probe differences for intensive values. Blank means no paired sample.
- **Population** repeats the 144 reference wood burners at 4.5 kg/h, 6 or 1 m apart, over the same 20 seconds as R8n. **Isolated** measures 1,200 empty steps, then the sixth tick in four separate 512 × 6 × 512 m fields. After five ticks with 1, 16, 64 or 128 fires, add one fire near x = 448 m while retaining the previous snapshot. Check old bytes and compare the complete result with direct projection. The index column gives the original count. Built and reused refer to projection ranges, not the complete overlay. Single tick timing is diagnostic only.
- **Circuit** compares three passes over the same 20 pairs of sites with 60 distinct pairs. Both start at ambient with two 6 kg stocks and follow the same 16 m Z spacing and wrap. For the fresh route only, shift both tracks inward by 16 m each lap. Keep the same first lap. Relocate without an off tick every five seconds, then shut down after 300 seconds. Verify equal delivery at every stop. Rows 1–60 cover 100 ticks each. Rows 61–65 cover five 12-second cooling intervals. This abbreviated experiment complements R8n's three-minute stops.

**Reading the CSV.** The published activity CSV prefixes each row with the experiment name. Time complete steps, excluding setup, checks and diagnostics after the step. Use nearest-rank p99. Rows and faces count pressure work across the window against eight sweeps on that method's partitions. Wakes count reactivations within a solve. Page counts and retained bytes describe the end of the window. Kept pages describe reuse on its last tick. Payload bytes include both page directories. The single-threaded benchmark measures the largest rise in live requested bytes above the start of any one tick through ordinary C++ allocation calls. That peak includes overlapping revisions, new retained data and scratch. It excludes allocator metadata, over-aligned or non-C++ allocations and process overhead. It cannot be added to the final retained figure to infer process peak.

## Wood fire and atmospheric scale

Build `fire_bench` and `history_bench` in Release. The [results](results/README.md#wood-fire-and-atmospheric-scale) use the following PowerShell commands. Keep the [original coupled histories](#atmospheric-history-and-local-graphs) in `build/history` for the reference pass. The new commands write their own snapshots under `build/r8n`. Use a fresh directory when keeping multiple trials.

```powershell
foreach ($method in 'series','coupled','fine') {
    foreach ($source in 'legacy','wood','small') {
        build/fire_bench.exe --compare $method $source
    }
}
foreach ($schedule in 'still','move') {
    foreach ($source in 'legacy','wood') {
        build/history_bench.exe series build/r8n $schedule $source
    }
    build/history_bench.exe series-reference build/r8n build/history $schedule
}
build/history_bench.exe series-replay build/r8n
build/fire_bench.exe --series-cost
```

- **Population.** The [open fire](#open-fire-scaling) floor, source positions and 400 ticks are unchanged. Start each case from still ambient air without panels. Legacy has 18 MJ per source and up to 21 kW to air with the original tracer. Wood and small use 1 kg of reference fuel per source at 4.5 or 1 kg/h with no extra water. Their maxima are 12.6 and 2.8 kW to air. Oxygen can reduce output. Match sources across solvers. Warm up with one series fire. Run series three times, coupled once and the fixed 0.5 m AirField once at each 144-fire endpoint. Time each step, exclude diagnostics and setup, use nearest-rank p99. Check the original residual and fuel tolerances at each step and compare final wood soot and oxygen production with the fuel conversion.
- **Readings.** Report final source mean temperature and concentration, minimum source oxygen fraction and the mean temperature of horizontal neighbour midpoints 1.25 m above ground. Count gaps at least 5 K above ambient. Tracer units are grams for wood and small, arbitrary units for legacy. Sample retained bytes after the first and every tenth subsequent tick and at the end. Series combines air and smoke plus projection maps, subtracting shared bytes once. Coupled uses the same support for both. Fixed reports its own cell and tracer counts. These estimates exclude temporary allocations and process overhead.
- **Cost breakdown.** Repeat the six 144-fire series cases once with step instrumentation in seconds 15–20. Rank the last 100 complete ticks within each case. Average stage times separately across the fastest 90 and slowest ten. Built and reused range counts are totals per group. The overrun count is for the whole 400-step run and repeats in both rows.
- **History.** Repeat the [384 m pair schedules](#atmospheric-history-and-local-graphs) with series active from the start. Use the original 90 MJ per legacy source or 6 kg per wood source at 4.5 kg/h. Continue for five minutes with both burners off. Check full scheduled delivery and the four field balances every tick and reconcile remaining fuel every minute. Record support edge lengths at the first location and retain snapshots after minutes 1, 30 and 60 onward.
- **Comparison.** Compare the legacy runs with corresponding coupled snapshots through shutdown, continuing coupled from its final live state for the same cooldown. At each saved minute take maxima across 240 probes at the 20 pairs of stops including the stationary position, offset by 0, 3 or 5 m vertically or 2, 4 or 8 m along +X. Require equal production. The wood histories have no matching long reference. Replay 100 steps starting at each early and final snapshot and 1,200 starting at minute 60. Include the first cold step, exclude loading and verification, and require the minute 61 save to match byte for byte after the shutdown or return.

## Boundary heat and recovery

Use Release. The history runs need the original [moving pair](#atmospheric-history-and-local-graphs) minute-60 checkpoint. Each invocation writes CSV with its own header. See [results](results/README.md#boundary-heat-and-recovery) and [workload](boundary.cpp).

```powershell
cmake --build build --target boundary_bench air_field_tests
build/boundary_bench.exe side
build/boundary_bench.exe centre
build/boundary_bench.exe recovery
foreach ($mode in 'coupled','plume','thermal','series') {
    build/boundary_bench.exe history build/history/move60.cha $mode
}
build/air_field_tests.exe --fuel-room
```

**Cycles.** Run five repetitions of 60 s burning and 60 s cooling, 50 ms steps. Start with 1 kg of [reference fuel](../engine/README.md#fuel-mass-and-thermal-refinement). Side places 1 kg/h at (2.25, 0.25, 4.25) in 8 × 6 × 8 m. Centre places 4.5 kg/h at (6.25, 0.25, 6.25) in 12 × 6 × 12 m. Recovery repeats the central setup with one burn and five minutes off. The air is initially still, with open sides, open top and sealed floor. Check fuel debits and full power when lit, and declining inventory and source temperature at the end of recovery relative to shutdown.

Use exhaustive fixed 0.5 m AirField as the first run. Compare each independent variant at the source, 1 m across and 1.5 m up, and 5 m above the source. Record each minute's maximum absolute temperature, oxygen fraction and one-metre transmission differences and maximum whole-field energy and soot differences. Half ticks count steps from shutdown to first reaching half the shutdown inventory. Zero means burning or unreached. Times include full steps with boundary reporting and exclude probing and accounting. P99 is nearest rank within that minute. Report end-of-minute cells, smoke supports and tracked bytes counting common topology once.

Plain uses local mapping with shared topology and ordinary front tests. Plume and thermal use R8k and R8l. Local and edge add the 0.025 K open-face guard to plain and plume respectively. Boundary and series apply the [mixing estimate](../engine/README.md#boundary-heat-and-recovery) to external faces or all faces on plain. The plume-prefixed counterparts start from R8k. Recovery uses a subset.

**History.** Turn both fires off in the same coupled state, separate when needed, run 6,000 ticks and report each minute. Preserve legacy tracer units. In all atmospheric runs, compare accumulated signed boundary heat to the change in exported heat every step, within 0.0001 J. Keep the R8l ledger tolerances. Pressure columns describe a signed part of the corresponding advection column. Maximum budget and boundary check errors accumulate from the start of each run.

**Enclosure.** The [separate geometry test](../tests/README.md#boundary-heat-and-recovery) uses the existing adaptive AirField with timber. Report each 30 s, including fuel fraction at the final tick of that interval and transmission from a one-metre uniform sample. Balance maxima reset per branch.

## Fuel mass and thermal refinement

Use Release. The last three [benchmark](combustion.cpp) runs require the original [coupled moving history](#atmospheric-history-and-local-graphs). Each command writes CSV to stdout. [Results](results/README.md#fuel-mass-and-thermal-refinement) retain all seven runs.

```powershell
cmake --build build --target combustion_bench
build/combustion_bench.exe profiles
build/combustion_bench.exe unguarded
build/combustion_bench.exe thermal
build/combustion_bench.exe fine
build/combustion_bench.exe cool build/history/move60.cha
build/combustion_bench.exe weighted build/history/move60.cha
build/combustion_bench.exe thermal-cool build/history/move60.cha
```

- **Source sweep.** Use a single 250 g charge at (16.25, 0.25, 24.25) in a 56 × 6 × 56 m open patch. Run 60 s lit, then 180 s off. Compare each tick with local R8g using identical production and the eight R8h offsets. Use R8k, then remove only its extra oxygen test, then try [thermal refinement](../engine/README.md#fuel-mass-and-thermal-refinement). Change one input at a time from the 4.5 kg/h case. Test 1 and 3 kg/h, 0.25 kg extra water per kg, zero and fourfold soot, half and double oxygen demand. Arrival is the first tick reaching 1 mg of cumulative soot export, zero if unreached. Time the candidate step alone including maintenance. Report each minute's mean and end storage with shared topology counted once. Errors are running maxima.
- **Fixed control.** Repeat the first minute for each base rate with a central fire in 12 × 6 × 12 m. Compare local R8g and four independent variants with an exhaustive 6,912-cell AirField at 0.5 m. Sample source, +3 and +5 m vertically, +2 and +4 m horizontally. Quarter uses a 0.025 K front scale with the same energy weight. Report final carrier cells and peak absolute errors including one-metre transmission.
- **Cooldown.** Branch before separation from the same minute-60 checkpoint. Extinguish both legacy burners. Verify identical starting inventory and exports, unchanged production and per-step balances through five more minutes. Compare R8k, R8k with only the extra neighbour weight of eight, and the thermal policy against coupled R8i. Sample all 40 former fire positions at 0.25, 2.25 and 5.75 m each tick. Export differences are signed candidate minus coupled at report time. Tracer is in the old arbitrary units.
- All runs use 50 ms ticks, calm air and no obstructions. Reject absolute ledger residuals ≥0.01 J or ≥10⁻⁶ in any other component's own units. The combined component residual is their largest numerical magnitude. Probe and flux comparisons are diagnostics.

## Plume accuracy and transfer maps

Use Release. The final two commands require the [coupled history](#atmospheric-history-and-local-graphs) files under `build/history`. [Results](results/README.md#plume-accuracy-and-transfer-maps) identify the comparisons and limits.

```powershell
cmake --build build --target condensed_tests history_bench
build/condensed_tests.exe --reference | Set-Content build/kref.txt -Encoding ascii
Get-Content build/kref.txt | build/condensed_tests.exe --compare
Get-Content build/kref.txt | build/condensed_tests.exe --isolate
Get-Content build/kref.txt | build/condensed_tests.exe --sensitivity
build/condensed_tests.exe --plume-relocate
build/history_bench.exe plume-return build/history
build/history_bench.exe mapping build/history
```

- [Isolation](../tests/condensed.cpp) crosses three air layouts with two tracer layouts for 1,200 ticks of the stationary wide pair. Report peak absolute errors against R8g at the eight R8h probes and first tick crossing 0.001 cumulative smoke export. Columns prefixed `coupled_` compare to R8i on the same tick. Counts are final. The sensitivity sweep varies the oxygen departure scale with independent tracer adaptation.
- Relocation uses the separate 37 × 7 × 37 m R8h case. [Return](history.cpp) repeats the R8j minute-60 branch with the plume policy, sampling all 20 left-side positions and checking restart. The two per-owner byte totals there each include any shared geometry.
- Mapping repeats three starting states with four rotated orders of four methods. Each starts from the same coupled checkpoint, then separates inventories. Exclude conversion and checkpoint I/O. Include initial projection and 100 complete profiled steps. Check balances and require identical final bytes across all methods and repeats per starting state. Report nearest-rank p99 and mean per window. Shared, direct and local enable patch sharing. Cached allows already shared geometry from conversion to survive. Total tracked bytes count common storage once. Built and reused ranges count work during projection changes, excluding ticks that reused the entire plan.

## Independent smoke transport

Generate coupled CHA1 controls with the [history commands](#atmospheric-history-and-local-graphs) first. Run the [same driver](history.cpp) in Release. The new commands read those checkpoints without overwriting them. Each emits a CSV stream.

```powershell
build/history_bench.exe smoke-still build/history
build/history_bench.exe smoke-move build/history
build/history_bench.exe smoke-arrival
build/history_bench.exe smoke-return build/history
build/history_bench.exe smoke-pairs build/history
cmake --build build --target condensed_tests
build/condensed_tests.exe --reference | Set-Content build/r8j-ref.txt -Encoding ascii
Get-Content build/r8j-ref.txt | build/condensed_tests.exe --smoke-errors
```

- **Still and move** run independently from cold using the same pair of burners, schedule and ledger checks as the coupled controls. Every simulated minute verify equal cumulative production and compare at 240 points. Sample both sides at all 20 stops, at the source, 3 and 5 m above, and 2, 4 and 8 m along positive x. Report maximum absolute point differences and signed export differences (independent minus coupled). Track the left source and origin separately.
- **Phase costs** average the preceding 1,200 ticks. Air includes carrier staging and production of the motion data. Smoke adaptation includes input staging, any new tracer graph and remapping. Map includes lookup or reconstruction. Transfer includes diffusion, advection and source deposits. Publication includes account checks and replacement. Complete step time also includes instrumentation and local destruction. Sampling, checkpoint reads and output are outside that timer. Finer counts are overlapping leaf pairs ordered by relative resolution. Internal counts interpolated faces. Divided counts subtiles smaller than their carrier face. Limited counts donor requests capped by available tracer.
- **Arrival** compares the first 1,200 stationary ticks with coupled evolution. Probes 0–7 use the left source, offsets +3 and +5 m vertically, then +2, +4, +8, +16 and +32 m along x. Threshold is 10⁻⁶ smoke concentration. Probe 8 measures cumulative export crossing 0.001. Tick zero denotes no crossing.
- **Smoke errors** compares 1,200 ticks against the earlier R8g local solver using the [R8h probe set](#variation-driven-condensation). It reports running peak errors, conservation and equal energy generation checks. Evaluate the reported differences against the existing R8h limits. This command measures a candidate and leaves the original `--compare` gate intact.
- **Return** begins both owners at the coupled minute-60 move checkpoint. Relight at the origin. Record the left probe at every stop through minute 61. Verify coupled continuation and an independent restart at tick 23 followed by 100 more ticks.
- **Pairs** compare four alternating 100-tick windows starting from the coupled stationary and moving minute 59 and the minute 60 return. Exclude conversion, include plan construction and require repeatable final bytes within each method. Coupled rows count the shared grid under air. Compare medians of window means. [Results](results/README.md#independent-smoke-transport) distinguish these from uninterrupted runs.

## Atmospheric history and local graphs

Build the [headless driver](history.cpp) in Release. Use a fresh output directory for each solver revision. Each long run writes one CHA1 checkpoint per minute and emits CSV on standard output. Keep the binary files under the build tree. [Recorded evidence](results/README.md#atmospheric-history-and-local-graphs) identifies the solver used for each run.

```powershell
cmake --build build --target history_bench
build/history_bench.exe still build/history
build/history_bench.exe move build/history
build/history_bench.exe report build/history
build/history_bench.exe report build/history move 39
build/history_bench.exe verify build/history move 30
build/history_bench.exe probe build/history
build/history_bench.exe profile build/history
build/history_bench.exe overlap build/history
```

- Two finite 90 MJ, 21 kW burners operate on a 512 × 6 × 512 m field at x = 64.25 and 448.25 m, y = 0.25 m. Still uses z = 256.25 m for 60 minutes. Move starts at z = 96.25 m, goes out for the final 50 ms of each three-minute interval, then advances 16 m with fuel remaining. The twentieth move returns to site 0 for three more minutes. Sample after each 1,200 steps. Times exclude sampling and checkpoint I/O. Report nearest-rank p99, steps over 50 ms, inventories, cumulative exports, peak absolute ledger errors and left-source readings. Incoming means before that minute's first tick, after any move.
- Report tests [merge causes](../engine/README.md#atmospheric-history-and-local-graphs) at minutes 1–6 and every third minute thereafter. Site −1 is the entire domain. Other rows group cell centres inside two 16 × 16 m footprints centred at the integer coordinates of visited stops. A coarse cell can span a footprint without its centre inside. The probe is always the left burner position for that row. An individual report prints data rows only. Verify takes the **starting** minute, replays the next 1,200 ticks with scheduled source changes and fails on any byte difference from the next checkpoint.
- Probe takes one step past the named minute then adds a remote burner at (16.25, 0.25, 16.25) m. Compare identical states and held allocations in 11 alternating pairs. Profile compares the next 100 steps after each checkpoint with reconstruction and reuse. Scratch includes staging, input validation, source lookup and numerical array setup. Adapt includes split decisions, graph includes building and binding, remap includes inventory transfer, solve includes flow and combustion, publication includes final cleanup. Compare end bytes. Overlap branches into old field alone, new fires on fresh ambient and new fires on the old field. Check the first step's combined stored plus exported energy, then observe five seconds. The grids and boundary exchanges can differ between branches.

## Variation driven condensation

Use a release build and run each [experiment](../tests/condensed.cpp) separately. The temporary reference stream is generated by the existing R8g local solver. [Results](results/README.md#variation-driven-condensation) retain aggregate evidence.

```powershell
cmake --build build --target condensed_tests
build/condensed_tests.exe --census
build/condensed_tests.exe --reference | Set-Content build/r8h-ref.txt -Encoding ascii
Get-Content build/r8h-ref.txt | build/condensed_tests.exe --compare
build/condensed_tests.exe --relocate
build/condensed_tests.exe --sustained
```

- The wide layout repeats the two 21 kW sources 384 m apart on the 512 × 6 × 512 m domain. Census profiles R8g by 100-tick windows. Count pages with each departure independently. Density-only excludes heat, oxygen fraction and smoke. Pressure-only means the continuous pressure mask is set without a separate transfer trigger. Below means a changed page with neither regular trigger. Guard counts exact ambient pages. Fine, unit and coarse count cells.
- Compare every tick for 60 s against R8g. Require equal cumulative source energy. Probe the first burner, heights 3 and 5 m above it and horizontal offsets +2, +4, +8, +16 and +32 m. Compare cumulative exports for the whole field. Report running peak absolute differences and first tick of smoke export ≥0.001 (zero while unreached). The separate 37 × 7 × 37 m trial heats for 20 s, shuts off for 10 s and relights at another location for 30 s. Probe both sites at the floor source, +3 and +6 m vertically and +3 m along X. Reload every 100 steps.
- Sustained runs time complete steps excluding audits, stats and reload. Record consecutive 100-tick windows with nearest-rank p99, maximum, counts by nominal edge and retained bytes. Each mode runs three first minutes. Extend the first repeat to 180 s of burning, 60 s of cooldown and 30 s after moving both sources 16 m along Z and relighting them. Reload each minute and at the end. The heat-only field evolves its own partition with the same burner configuration.

## Local pressure scheduling

Build `regional_air_tests` in release mode. Capture each command separately on an otherwise idle test host. [R8g results](results/README.md#local-pressure-scheduling) use the [regional test](../tests/regional_air.cpp) and [paired error checks](../tests/README.md#local-pressure-scheduling).

```powershell
cmake --build build --target regional_air_tests
build/regional_air_tests.exe --probes
build/regional_air_tests.exe --pressure
build/regional_air_tests.exe --cooldown
build/regional_air_tests.exe --reach
```

- `--probes` profiles the full solver over ticks 1–20, 21–100 and 101–120. Switch the sources off after tick 100. Repeat four numerical kernels five times in rotating order on each phase's final snapshot. Diffusion uses thermal exchange alone. Prescribed flow adds advection with the last committed face rates. Pressure plus heat recomputes flow and applies the donor bound. Coupled transport carries all gas quantities. Each replay includes scratch and a heat-change norm, excluding source injection, remeshing and publication. Compare the two resolved norms to 10⁻⁷ J. The remaining timing columns repeat that phase's per-tick means for real complete steps. Pressure time includes frame binding, scratch, drive, sweeps and rate construction. Publication includes gas classification and the directory update. Summary time covers final heat index publication. Preparation includes earlier regrids and their summaries. Destruction and overhead contribute to the complete step.
- `--pressure` runs three pairs per [R8f layout](#independent-air-pages), alternating order by repeat. Report elapsed step times outside the diagnostics, work summed over the run and final population and storage. The second row of each pair contains the peak absolute differences over all ticks. Sample at each source, 3 m above and 2 m along +X. Compare energy and smoke ledgers globally. The wide case runs 100 steps. Each other case runs 400.
- `--cooldown` runs four fires in a 12 × 6 × 12 m field at ordinary and one-millionth power. Burn for 180 s and cool for 360 s. Each minute reports elapsed milliseconds and work for that window, cumulative peak differences and final quantities. At each boundary reload the local field and compare 17 more steps with uninterrupted local evolution on a copy.
- `--reach` extends the wide pair to 1,200 ticks or the first workspace refusal, independently per policy. Report consecutive windows of up to 100 successful ticks and check balances after every step. Reload a refused field and check that retrying the step also refuses and preserves the checkpoint. This is a single duration and capacity trial.

## Independent air pages

Run the [regional test executable](../tests/regional_air.cpp) in release mode without concurrent benchmarks. Capture each CSV separately. [R8f results](results/README.md#independent-air-pages) include regressions.

```powershell
cmake --build build --target regional_air_tests
build/regional_air_tests.exe --edit
build/regional_air_tests.exe --fires
```

- `--edit` repeats the [local topology](#local-air-topology) inhibited-source split. Warm up once at each size, then alternate step order for 15 measured pairs. Time explicit preparation on a separate copy. Start both complete steps with unprepared fields. Compare both outputs and the prepared continuation with packed AIR v2. The packed refinement timer includes planning. Never subtract explicit preparation from a complete tick.
- `--fires` runs three alternating pairs per layout starting empty. Use 21 kW sources, 0.05 s ticks and calm air. Time only the step. Audit air, oxygen, smoke and heat residuals every tick, then require identical final AIR v2 bytes and thermal aggregates. Record nearest-rank p99, maximum, count strictly over 50 ms and accumulated graph reconstructions. Final retained byte estimates omit scratch, allocator costs and concurrent readers.

## Local air topology

From a release build, capture the following commands separately. [Results and limitations](results/README.md#local-air-topology) include the same R8d array and wide-field workloads.

```powershell
cmake --build build --target air_field_tests fire_bench
build/fire_bench.exe --edit
build/air_field_tests.exe --multi
build/air_field_tests.exe --packed
build/fire_bench.exe --multi --profile
build/fire_bench.exe --multi
build/fire_bench.exe --multi --spacing
build/air_field_tests.exe --tails
build/air_field_tests.exe --weak
```

Both executables accept `--packed` in place of `--multi` to request full reconstruction under the current staging policy. In R8e, maintenance of an existing pressure cache is timed with residency or refinement. Only a cold build during the solve contributes to the pressure timer. Fire-array maintenance counters accumulate across the run, including intermediate graphs. A kept face or row can still require an index adjustment. Join the 36 array rows and 12 spacing rows as in [R8d](#multiscale-air).

`--edit` compares both paths starting from the same populated field and warm pressure cache. Inhibited burners request detail without changing gas inventories. A uniform horizontal background at 0.5 m/s keeps the pressure solve awake. After the initial step, add one more inhibited burner inside an existing page. One metre block splits into eight leaves. Keep identical initial conditions for each measurement. Alternate execution order over 15 pairs after one warmup pair per size. Compare complete AIR snapshots outside the timer. The refinement timer includes planning, staging, topology, pressure cache preparation and packing. The two nested timers cover face emission and the two pressure contribution passes only. They exclude row storage assignment, rebasing and other preparation. The step timer includes the subsequent solve and publication.

## Multiscale air

Use the same release build and [open fire protocol](#open-fire-scaling). Run the following individually and capture standard output as CSV. See [R8d measurements](results/README.md#multiscale-air).

```powershell
cmake --build build --target air_field_tests fire_bench
build/fire_bench.exe --sparse --profile
build/fire_bench.exe --multi --profile
build/fire_bench.exe --multi
build/fire_bench.exe --multi --spacing
build/air_field_tests.exe --front
build/air_field_tests.exe --multi
build/air_field_tests.exe --tails
build/air_field_tests.exe --weak
```

Each profile reports one 400-step run per case after warmup. Pressure includes input preparation, wake checks, row construction when necessary and eight sweeps. Exchange includes rate limiting, transfers, solid contact, burning and validation. Summary timing covers page classification and index publication. The timers exclude parts of setup and final publication, so their sum can fall short of total step time. Combine the two unprofiled fire files with a single header. The extra columns count current 2 m cells and cumulative 2 m merges and expansions. Compare on repeat, source count and spacing.

`--front` adds the experimental mode to the fine-grid controls. The air test's `--multi` repeats the R8c extent experiment. `--tails` runs three matched nine-minute pairs with four burners. Each row times one simulated minute. Checkpoints, comparison against per-tick reference samples and inventory audits are outside the step timer. Maximum differences accumulate from ignition. `--weak` repeats the same experiment at one millionth of the burner rates to exercise persistent weak disturbances.

## Sparse atmosphere and summaries

Run from a configured release build. [R8c results and scope](results/README.md#sparse-atmosphere-and-summaries) cover these commands.

```powershell
cmake --build build --target summary_tests air_field_tests fire_bench
build/summary_tests.exe --bench
build/air_field_tests.exe --sparse
build/fire_bench.exe --sparse
build/fire_bench.exe --sparse --spacing
```

The first command after building checks the summary index against full scans. The second measures short extent trials, disconnected sources, a 512 m cube and a sustained run with cooldown. The last two repeat the [open fire protocol](#open-fire-scaling) on the opt-in solver. To compare the resulting CSVs, retain a single header and join on repeat, fire count and spacing. Count implicit ambient inventory once. Exclude it from explicit flow leaf, page, tracer and thermal departure counts. Empty fields can have no records. Run without `--sparse` for the conventional packed field.

## Open fire scaling

Build the optional [fire benchmark](fires.cpp) in a configured release build. It requires only `spatial_environment`. In PowerShell from the project root run

```powershell
cmake --build build --target fire_bench
build/fire_bench.exe build/fire-slices.txt | Set-Content -Encoding ascii build/fire-results.csv
build/fire_bench.exe --spacing | Set-Content -Encoding ascii build/fire-spacing.csv
```

The [published CSV](results/2026-12-24-fires.csv) combines both outputs with one header. The optional slice path receives the first repeat's 20 s temperatures for the ten multi-source cases in the main run. Each line starts with count, spacing and height, then 144 × 144 air temperatures in °C in Z-major order, X varying fastest. Sample centres start at 0.25 m and advance by 0.5 m. The [interactive report](results/2026-12-24-fires.html) embeds those samples rounded to 0.1 °C. Open it locally in a current browser. [Results and limitations](results/README.md#open-fire-scaling).

Each invocation warms up with a single fire for 400 steps. Three fresh repeats use identical inputs without randomness. The main run starts each repeat with zero and one source followed by 10, 20, 50, 100 and 144 at 6 m, then the same multi-source arrays at 1 m. The second invocation fills in 5 through 2 m spacing for 100. Time all 400 steps of each run separately, including periodic regrids. Exclude setup, observers, checks and file output. Percentiles use nearest rank. The final 100 steps cover seconds 15–20. Peak tracked bytes are the largest retained field size sampled between steps, excluding transient work. Air, oxygen, heat and tracer errors are absolute maxima across ticks. Fuel use must match generated heat within 0.0001 J.

Gap values are means at 0.25, 1.25 and 3.25 m. The warm count uses at least 17 °C at 1.25 m. Ignore gap values when pairs are zero and source statistics when no fires are present. Smoke inventory and export are in tracer units. Source smoke is concentration in units/m³. The six-metre spacing on control rows is a placeholder.
