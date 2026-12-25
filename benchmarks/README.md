# Benchmark workloads

See the [results index](results/README.md) for recorded measurements. Choose a [workload](../docs/Verification_and_Benchmarking.md#supplemental-workloads), record [populations](../docs/Verification_and_Benchmarking.md#population-accounting) for each phase and follow the [run protocol](../docs/Verification_and_Benchmarking.md#7-run-protocol-and-results-schema). Store actual run artifacts in [results/](results/README.md).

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
