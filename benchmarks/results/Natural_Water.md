# W6a · Terrain, streams and waterfalls

27 December 2026, following afc51f4. [Engine](../../engine/simulation/water/natural_water.cpp) · [Terrain recipe](../../examples/valley.cpp) · [Play guide](../../games/clearing/README.md#natural-water-lab) · [API](../../engine/simulation/water/natural_water.hpp) · [Physics tests](../../tests/natural_water.cpp) · [Client tests](../../tests/natural_lab.cpp) · [Benchmark](../natural_water.cpp) · [Raw CSV](2026-12-27-natural-water.csv).

**At the same 280 m³ inventory, damming the stream, removing the dam, cutting a bypass and raising the landing all changed where the water went.** A warmed valley starts with water flowing over the main ledge. Removing the dam after 20 seconds of ponding lowered the upstream level by over 0.1 m within half a second in the separate intervention test. Water already downstream kept moving.

## Try it

Launch [Microvoxel](../../games/microvoxel/README.md) or [Traditional 3D](../../games/traditional_3d/README.md). Use **P** to pause or resume, **F** for flow arrows and **1–5** for views. At **4**, raise the dam with **D**, wait 20 seconds and press **D** again. At **3**, **L** changes the landing under water already falling. At **5**, **B** opens the bypass. **E** cuts the main outlet lower. Each terrain key toggles that intervention. **A** adds 20 m³ at the upper pool. **R** takes 20 m³ when available. **F5** and **F9** save and reload. **Home** restores the warmed scenario.

## Authority and movement

The bounded 36 × 24 m scene uses ordinary aligned solids. The terrain recipe specifies two depressions, channel beds and editable obstructions. At setup and each edit the [domain](../../engine/spatial/spatial.hpp) query takes the first downward surface hit at the centre of each square metre. Incomplete evidence or a missing bed rejects the new terrain. The solver receives no river paths, lake identifiers or scripted discharge. A solver address only identifies a sample in this patch.

- Adjacent equal-height samples sharing an edge form a terrace. A single [Liquid](../../engine/simulation/water/water.hpp) owns its mass and sensible heat. The surface uses the constant-area case of [W1](Settled_Basin.md), with depth equal to volume divided by terrace area. Mixing is instantaneous within a terrace. Unequal beds exchange finite amounts across their common edge. A connected lake over an uneven bed can involve several terraces.
- Each 1/60 s step compares the old free surfaces. The higher bed sets the sill. A head difference and water above the sill must both exceed 0.1 mm. Each proposal uses hydraulicVolume with both inverse areas, gravity 9.81 m/s² and effective area 0.43 times the wetted edge section. A donor scales simultaneous requests together, limited by the largest individual equilibrating withdrawal above its sill and by available mass. Incoming water becomes available for onward transfer on the following step. This head-based closure has no carried horizontal momentum.
- A donating bed more than 0.75 m above the receiving surface releases a packet. It retains its liquid and sensible heat and follows the vertical [W2](Finite_Spill.md) free-fall law from rest. Each step checks the current landing level. Raising the ledge can intercept a pending packet. Lowering it can delay arrival. A landing that raises the surface can catch another packet during the same tick. The horizontal arc, arrows and spray are presentation choices. There is no kinetic-energy, hydraulic-work or splash ledger in W6a.
- Rebuilding the terrain partitions each old terrace's water by the area assigned to each new terrace, including water lifted by new material. The final share takes the remainder. Merging combines actual liquid batches. In-flight water stays with the same landing sample. Forming a dam can briefly shed displaced water. Work done by changing the bed is outside the model.
- At rest, with no transfers or pending arrivals, ticks advance the clock alone. Inputs and terrain edits reopen the solve. The active solver checks every terrace edge. The full patch rebuild remains the control for future localized updates.

## Controls and restart

The [tests](../../tests/natural_water.cpp) compare a four-column stepped basin against a separate W1 capacity curve. They check a spill threshold, branching and reunion around a dry island, splitting and rejoining a terrace after draining one side, a remote edit, an unavailable bed, box and grid providers, a two-stage cascade and mid-flight restart. The [SpatialLab comparison](../../docs/research/SpatialLab.md) informed the decision to measure first arrival and local levels alongside whole-patch inventories.

In the cascade, the first packet reaches a dry bed **39 travel ticks** after release from 2 m. Raising the bed to leave a 1 m drop changes this to **28 ticks**. The second 4 m drop takes another 55 travel ticks after its release. An initial check assumed only one packet would arrive at the first impact. With 350 kg fed upstream, that first receipt raised the pool enough to catch the following packet too. A 100 kg run isolates the single receipt. Both cases are now regression tests.

The NAT1 record includes the sampled bed, physical clock, ledgers, terrace inventories, pending packets and last displayed edge rates. Restore requires the same terrain samples and checks coverage, packet launch order, age, endpoints, free-flight height, allowed liquid energy, total balances and record checksum. It rebuilds connectivity and rechecks rest on advancement. VLY1 wraps the terrain recipe flags and NAT1. Tests also reject changed flags, impossible flights and mismatched terrain with recalculated checksums. The same-build restart checks compare bytes after subsequent evolution.

## Measured workload

Windows x64, Ryzen 7 7800X3D, LLVM MinGW C++20 Release, serial headless. Run from the repository root.

```powershell
cmake --build build --config Release --target natural_water_bench
.\build\natural_water_bench.exe
```

Each replay starts with 195 m³ upstream and 85 m³ downstream at 12 °C. The first 1,200 actual steps warm the valley through 20 s. Setup includes those steps and geometry preparation, with a median of 11.68 ms. Six consecutive intervals of 1,200 steps follow at 60 Hz, with one solve per host call and no frame pacing. The final interval changes the landing back, closes the bypass, adds 20 m³ and excavates the main outlet. The earlier steps retain 280 m³ and the last interval retains 300 m³.

One unrecorded replay precedes three measured repeats. Each time column reports its median over repeats except **peak**, which gives the slowest tick across all three. The step timer includes proposals, staging, flight, landings and publication. Terrain interventions, measurements, encoding and decoding are timed separately or excluded. Edits include generating geometry, taking all 864 probes, rebuilding terraces and redistributing water. Retained bytes are peak object and vector capacity after a step. Scratch, transient terrain, allocator overhead, renderer and disk costs are excluded.

| Interval | Edit µs | Mean tick µs | p95 µs | p99 µs | Peak µs | Retained B | Save B |
|---|---:|---:|---:|---:|---:|---:|---:|
| flow | 0.0 | 9.46 | 9.5 | 13.5 | 20.0 | 41696 | 17508 |
| dam | 743.5 | 10.80 | 14.0 | 18.1 | 38.0 | 90512 | 18992 |
| release | 831.3 | 9.86 | 11.4 | 18.5 | 58.7 | 45616 | 17508 |
| bypass | 744.7 | 10.56 | 11.1 | 15.8 | 30.0 | 55232 | 23972 |
| ledge | 785.1 | 11.61 | 11.7 | 18.8 | 27.6 | 60944 | 26104 |
| divert | 2272.8 | 11.31 | 12.8 | 16.7 | 29.0 | 78672 | 23556 |

| End time | Intervention at start | Upper level m | Lower level m | Peak in transit m³ | Peak packets |
|---|---|---:|---:|---:|---:|
| 40 s | None | 7.533 | 0.943 | 0.270 | 51 |
| 60 s | D | 7.489 | 0.979 | 0.646 | 540 |
| 80 s | D | 7.436 | 1.006 | 0.286 | 86 |
| 100 s | B | 7.226 | 1.054 | 0.284 | 187 |
| 120 s | L | 7.090 | 1.145 | 0.604 | 238 |
| 140 s | L B A E | 7.225 | 1.235 | 1.020 | 420 |

The maximum observed mass discrepancy was below 1.52 × 10⁻⁹ kg and the maximum sensible heat discrepancy below 0.000081 J across all recorded steps. Successive intervals have different starting conditions. The timings characterize one 495-terrace landscape and do not establish large-world scalability.

## Limits and next comparison

The patch has sealed borders and a single sampled floor per square metre, with at most 4,096 samples and a 1 MiB save budget. It cannot resolve caves, multiple crossing channels, subcell barriers, airborne obstacles between samples, sustained currents or accurate waves. A long connected flat transmits head instantly. Small residual films can persist below the movement tolerance. The next comparison should vary channel length and bed slope, retain the full rebuild control, and measure first arrival and reversal under a rising tailwater before reusing any established flow.
