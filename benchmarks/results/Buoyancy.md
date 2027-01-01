# W6c · Guided flotation and displacement

27 December 2026, following a971969. [Solver](../../engine/simulation/water/buoyancy.cpp) · [Interface](../../engine/simulation/water/buoyancy.hpp) · [Tank recipe](../../examples/float_tank.cpp) · [Checks](../../tests/buoyancy.cpp) · [Benchmark](../buoyancy.cpp) · [30 recorded runs](2026-12-27-buoyancy.csv).

**Two iron plates leave just 87.5 mm above water. A third sinks the assembly in 1.82 seconds.** The timber is completely submerged with two plates. The submerged portion of the iron then provides the extra displacement needed to stay afloat.

## Try the tank

Launch Natural Water Lab in [Microvoxel](../../games/microvoxel/README.md) or [Traditional 3D](../../games/traditional_3d/README.md). Press **7** for a fresh tank, **2** for the profile and **F** for forces. **D** presses the timber down by up to half a metre and releases it. The unladen raft goes entirely under, raising the waterline by 46.875 mm. Watch the surface fall as the raft rises.

**B** fits a plate. Wait for the assembly to settle before the next one to reproduce these measurements. Each plate has a mass of 613.28125 kg in this model. **X** removes one. After sinking, removing just the top plate gives a slow ascent with only 54.69 kg of excess displacement capacity. **A** adds 4 m³ at 12 °C. **R** drains up to 4 m³. Try draining all the water and adding three batches. The bare raft lifts off the bed by 120.31 mm.

| Plates | Mass kg | Level m | Draft m | Lift kN | Weight kN | Outcome with 36 m³ |
|---:|---:|---:|---:|---:|---:|---|
| 0 | 1,687.50 | 1.57031 | 0.45000 | 16.554 | 16.554 | 300 mm of wood exposed |
| 1 | 2,300.78 | 1.59587 | 0.61354 | 22.571 | 22.571 | 136.46 mm of wood exposed |
| 2 | 2,914.06 | 1.62142 | 0.91250 | 28.587 | 28.587 | Only part of the upper plate exposed |
| 3 | 3,527.34 | 1.62695 | 1.12500 | 29.890 | 34.603 | Bed carries 4.713 kN |

The overflow run starts by filling nine times without advancing time. After settling, another fill reaches the rim. Fitting one plate then forces **560.31 L** over the rim during the descent. The raft rebounds and the water settles 5.12 mm below the rim. Total discharge including the external fills was 6.42359 m³. Intervention timing matters near the rim.

## Ownership and equations

One [SettledBasin](../../engine/simulation/water/basin.hpp) owns the retained liquid and sensible heat. A separate receipt holds all spill. The [MaterialAssembly](../../engine/materials/transfer.hpp) owns local supports, density, thermal state and the shared domain pose. Its [compound mass](../../engine/simulation/motion/compound_mass.hpp) and a vertical area profile are derived on construction. Motion calls the existing placement operation, retaining local geometry and issuing pose changes. A sleeping body leaves the snapshot untouched. [MaterialCheckpoint](../../engine/persistence/checkpoint.hpp) carries the material, clock and a BOY1 payload for basin bounds, speed, liquid and spill. FLT1 also checks the lab recipe when restoring.

The tank has area A = 24 m² and a 3 m rim. Disjoint material boxes add a horizontal section at their bottom and subtract it at their top. Integrating each constant section gives displaced volume V(d) at submerged depth d. With body bottom y above the floor and retained water volume W, solve

`A d − V(d) = W − A y`.

There is a positive free area through every band. A binary search and linear interpolation find the unique waterline. Capacity at the rim uses the same submerged volume. A downward move that would exceed it stages the ejected liquid before publishing the pose. Upward force is 1,000 × 9.81 × V(d) newtons. At 60 Hz the solver brackets midpoint speed under gravity, buoyancy and linear damping. The damping rate rises from zero when dry to 3/s at half immersion and stays there. Bed impact arrests downward motion. With no support needed, speed and acceleration below 10⁻¹⁰ in SI units allow sleep.

The fixture uses a 3 × 0.75 × 1.25 m timber support at 600 kg/m³, plus 1 × 0.125 × 0.625 m plates at 7,850 kg/m³. The material source is the same for both clients. An external operator swaps the whole stock for a new domain at the previous bottom and velocity, supplying or removing the plate and its motion. This is a loading experiment. Recoverable plate inventory, a loading impact and permanent construction edits remain open.

## Verification and cost

The independent level check clips every fragment at each of 48 bisections. Maximum disagreement was 5.77 × 10⁻¹⁵ m. Across the measured steps, maximum pool-plus-spill mass error was zero at recorded precision. Sensible energy differed by up to 1.43 × 10⁻⁶ J. The largest single-step increase in the sum of retained liquid and solid gravitational potential and body kinetic energy was 6.98 × 10⁻¹⁰ J. This diagnostic excludes external interventions. Damping, impact and exported water can remove mechanical energy. Their losses are not returned as heat.

Additional tests cover free fall, neutral density, stepped immersion, exact restart during ascent, invalid input, previous query snapshots and equal displacement across grid, analytical box and mesh surface providers backed by filled material. For a 10 mm release, the first three seconds follow the damped oscillator with finite-area stiffness multiplier 24 / (24 − 3.75) within 0.02 mm. These narrow checks concern [F-18, S-01, S-02, S-07 and S-24](../../docs/Verification_and_Benchmarking.md). Full scenario acceptance remains open. Overflow here is displaced liquid. S-15 covers recovery reserve safeguards separately.

Windows x64, Ryzen 7 7800X3D, single-threaded LLVM MinGW C++20 Release with `-O3 -DNDEBUG`, linked directly to the Release libraries. A second run using the CMake target reproduced every non-timing field in all 30 rows. Run from the root.

```powershell
cmake --build build --config Release --target buoyancy_tests buoyancy_bench
ctest --test-dir build -R "^buoyancy$" --output-on-failure
.\build\buoyancy_bench.exe
```

One warm-up then three repeats in fixed order. Each trial advances 1,800 ticks over 30 simulated seconds. Timings cover the solve, spill, journal and geometry placement. Setup, commands, audits, saves and rendering are separate. The table uses medians across repeats except for the worst individual tick. The timer resolution dominates idle cost. The repeated release uses **D** every two seconds. Checkpoints range from 572 to 1,196 bytes.

| Run | Active ticks | Mean µs | p95 µs | p99 µs | Worst µs |
|---|---:|---:|---:|---:|---:|
| At rest | 0 | 0.034 | 0.1 | 0.1 | 0.1 |
| Release | 962 | 2.821 | 5.4 | 5.5 | 13.3 |
| First plate | 904 | 2.662 | 5.4 | 5.6 | 11.6 |
| Second plate | 945 | 2.734 | 5.3 | 5.5 | 14.4 |
| Third plate | 109 | 0.326 | 4.5 | 5.1 | 6.9 |
| Refloating | 1,726 | 4.910 | 5.3 | 5.6 | 17.0 |
| Drain | 29 | 0.081 | 0.1 | 2.5 | 6.6 |
| Refill | 914 | 2.712 | 5.4 | 5.5 | 13.6 |
| Overflow | 905 | 2.669 | 5.4 | 5.6 | 10.9 |
| Repeated release | 1,800 | 5.163 | 5.4 | 5.7 | 16.4 |

**Scope.** The vertical guide carries all moments. The model assumes free communication around the body and under it at bed contact. The pool settles instantly, with no entrained air, waves, horizontal currents, added water inertia or arbitrary hulls. The [channel](Channel.md) and tank still run separately. A next comparison could let a finite pool feed a channel while a moving body changes the available storage, checking both participants against one combined mass and heat ledger.
