# Chimney draft and smoke transport between survey stations

31 December 2026 · AIR-10 through AIR-15 · [Headless replay](../../tests/draft_replay.cpp) · [Survey captures](Crown_Water.md)

**The exact regional solve matched every published flow in the two-flue trial. At 407 m the numerical smoke pulse reached the detection threshold 23.75 s earlier than the translating box.** The fresh seed 3701 test and both client saves passed.

The replay read the Crown pass at (472, 107.9375, 1044) m and the first Dry Fork bed at (862, 97.75, 928) m from both archived surveys. The horizontal separation of 406.886 m set a 407 m test interval along local +X. The fresh pass was 4 m lower. Both saves round-tripped exactly before and after testing. Grid and mesh panels produced the same results at the precision shown.

The experiments use a level floor, prescribed wind and controlled building layouts. The survey supplies spacing for the remote pressure, wind traversal and smoke probes. The shorter chimney and building trials use local fixtures. Terrain relief, forest shelter and natural weather are outside these checks.

## AIR-10 · Reopening a flue

Two 1 m square shafts had low intakes and outlets 3 m above the floor. One outlet closed at 0.75 s, reopened at 1.5 s and the wind changed to −0.5 m/s at 2.25 s. For 60 steps the exact [regional cache](../../engine/simulation/air/condensed_air.cpp) and full eight-sweep solve produced identical face flows, carrier masses, inventories and exports. Every tenth checkpoint also matched. The regional path retained 18 patch instances, woke 26 and skipped 1,130 pressure rows.

The closed outlet passed zero flow. The reopened outlet reached 0.0217302 m³/s before the wind change. Peak absolute inlet pressure difference in the solver's relative units was 0.009106 in both runs. The replay inferred the difference across one 0.25 m² horizontal intake tile as `(flow − wind × area) × 0.5 / (6 × area)`. It checked both cells were 0.5 m wide and bounded all six possible donor outflows below the limiter. Absolute pressures and the private iteration history were unavailable.

With strong sources the distant trace refreshed on the reopening step even in a branch that left the cap in place. With two weak sources and tolerance 0.0001 the local edit preserved the distant trace and retained 19 patches. A wind change invalidated all patches. Comparing each approximate step against a fresh solve of the same initial gas gave a maximum internal face discrepancy of 9.86 × 10⁻⁷ m³/s. A separate whole-field cache reused 17 of 24 steps and rebuilt on reopening.

## AIR-11 · Wind and a barrier

Sampling every 0.25 m across the empty interval at 0.75 m/s required zero [movement cells](../../engine/simulation/air/implicit_flow.cpp) and zero ordinary heap calls. A 4 m wide, 3 m tall wall stopped normal flow on its face. The table shows axial velocities at 0.75 m height, with the side probe 0.25 m beyond the edge.

| Padding m | Movement cells | 0.25 m behind, m/s | 1 m behind, m/s | Side, m/s |
|---:|---:|---:|---:|---:|
| 1 | 576 | 0.1369 | 0.5224 | 2.0696 |
| 2 | 1,600 | 0.1050 | 0.3898 | 1.7456 |
| 4 | 5,184 | 0.0945 | 0.3479 | 1.6228 |
| 6 | 9,984 | 0.0930 | 0.3420 | 1.6008 |

The far probe retained the background wind. An independent six-face sum over 0.5 m cubes around the wall found maximum absolute imbalance below 7 × 10⁻¹³ m³/s. Removing the wall retired the correction. The largest padding is a numerical comparison for a steady projection. This trial does not model turbulent eddies.

## AIR-12 · Heating and cooling

In a 5 m cube a 3 m shaft received 420 J per 50 ms tick for 4 s, followed by 8 s without heating. [ThermalFlow](../../engine/simulation/heat/thermal_flow.cpp) used the previous accepted inventory. Initial draft was zero. Net exhaust peaked at 0.149103 m³/s and fell to 0.093674 m³/s. The open boundaries exported 2,736.27 J of 33,600 J added.

Fresh and retained operators agreed within 10⁻⁹ m³/s at the outlet every tick, each with maximum cell imbalance 2.21 × 10⁻¹¹ m³/s. The retained operator built once. A separate basis trial reused 211 patterns with maximum relative residual 0.009888 against tolerance 0.01. Its worst outlet difference was 0.000551 m³/s. This last comparison started each tick from the fresh inventory and measures one-step error.

## AIR-13 · Smoke between buildings

Two roofed rooms 12 m apart shared a [24 × 8 × 16 m atmosphere](../../engine/simulation/air/shared_air.hpp). A 1 g tracer pulse carried 30 J in a 0.75 m/s wind. The receiving room exceeded 1 mg at 7.1 s and held 0.356569 g at its peak at 16.3 s. Removing both buildings at 18 s retired all movement regions while gas remained. By 25 s, 0.284927 g had left the world.

The final metre used 0.5 m cells in uniform wind. Every tick's entire export matched the previous last half-metre inventory times 0.075 for both smoke and heat. This tests the world boundary independently of internal projection cuts. Rebuilding and persistent compact addressing agreed exactly on every room receipt and total export, with 115 splits and 58 merges each.

| At peak receipt | Active records | Live requested bytes | Bytes per active record |
|---|---:|---:|---:|
| Rebuilding | 1,467 | 913,408 | 622.64 |
| Persistent compact | 1,467 | 1,046,540 | 713.39 |

The [allocation meter](../allocation_meter.hpp) counted live ordinary C++ requests added after input panels were built, including projections and retained scratch. Allocator overhead and stack storage are excluded. Compact addressing served 1,662,618 direct writes and required more memory in this trial.

## AIR-14 · An unobstructed 1 m/s wind

The [translating box](../../engine/simulation/air/drift_air.cpp) began with 1 g in a 0.5 m cube. The numerical control used 0.5 m donors and 0.25 s steps. Arrival required more than 1 mg in a 0.5 m probe. Each donor sent half of its contents forward every step. The resulting centre variance matched the binomial prediction of 0.0625 m² per step. Reported spread adds the within-cell variance of 0.25/12 m².

| Distance m | Box arrival s | Donor arrival s | Donor standard deviation at centre crossing, m |
|---:|---:|---:|---:|
| 64 | 63.75 | 53.75 | 4.003 |
| 200 | 199.75 | 182.50 | 7.073 |
| 407 | 406.75 | 383.00 | 10.088 |

The analytical pulse held its initial standard deviation of 0.14434 m until clipping began. Probe masses agreed with direct interval overlap. The final two steps exported half the mass each. This is passive axial transport with no local buoyancy.

## AIR-15 · Movement resolution

The same heating schedule ran for 32 s total under a 0.75 m/s wind with 0.5 m inventory cells throughout. The distant band from x = 20 to 24 m began 16 m from the shaft. Arrival required 1 μg in that band. Movement used fixed 0.5 or 1 m spacing, mixed refinement above 1 K departure, or focused refinement above 4 K with fine vertical spacing. Panel cuts preserved local detail.

| Movement | Mean pressure unknowns | Peak exhaust m³/s | Net exhaust m³ | Arrival s | Peak in band mg |
|---|---:|---:|---:|---:|---:|
| Fixed 0.5 m | 4,196.6 | 0.39722 | 9.1482 | 15.90 | 3.299 |
| Fixed 1 m | 1,471.7 | 0.38828 | 8.8763 | 15.95 | 3.272 |
| Mixed | 2,367.9 | 0.39846 | 9.1300 | 15.90 | 3.308 |
| Focused | 2,019.0 | 0.39820 | 9.1885 | 15.85 | 3.300 |

Every step balanced the four intake tiles against the four outlet tiles within 10⁻⁸ m³/s. Heat and smoke reconciled with inputs and exports within 10⁻⁶ J and 10⁻⁹ g. Unknown counts describe the pressure partition. This run did not compare runtime.

## Reproduction

Windows x64 Release, Clang 23.1.8. CTest uses the fresh grid survey.

```powershell
cmake --build build-sp-replay --target draft_replay_tests
ctest --test-dir build-sp-replay -R '^draft_replay$' --output-on-failure
.\build-sp-replay\draft_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
