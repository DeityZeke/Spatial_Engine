# Benchmark workloads

See the [results index](results/README.md) for recorded measurements. Choose a [workload](../docs/Verification_and_Benchmarking.md#supplemental-workloads), record [populations](../docs/Verification_and_Benchmarking.md#population-accounting) for each phase and follow the [run protocol](../docs/Verification_and_Benchmarking.md#7-run-protocol-and-results-schema). Store actual run artifacts in [results/](results/README.md).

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
