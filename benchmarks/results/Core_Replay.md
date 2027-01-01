# A 16 m granite core beneath the ridge

31 December 2026 · [Headless trial](../../tests/core_replay.cpp) · [Local provider](../../examples/thermal_core.hpp) · [Region partition](../../engine/spatial/condensed.hpp) · [Summary index](../../engine/spatial/summaries.hpp) · [Capability register](../../docs/Capability_Inventory.md)

## Authority and admission

The trial restores each Terrain save and freezes that survey. It asks the signed GEO1 provider for the material fragments in X [−896, −880), Y [−192, −176), Z [16, 32) m. Admission requires one uniform solid fragment covering this exact support. The application material query and resident page lookup independently checked all 4,096 metre cells on every admission. Each returned granite.

Inside the block two engine partitions own the branch's material and thermal observations. Outside it queries delegate to Terrain. The base survey carries no additional mass in the branch inventory. The summary index caches weighted readings from the thermal partition. It also guards against drilling through measured or unavailable support, since this trial transfers only unheated granite to stock. An observation crossing an existing void is equally inadmissible.

These are **bounded headless trials** for SP-05 and SP-06. The clients supplied the source surveys. Their ordinary saves, controls, renderer and metre-scale excavation commands remain unchanged. The branch does not follow concurrent base edits, exchange heat, simulate drilling work or transfer a hot parcel.

## SP-05

The pitch is 1/128 m, or 7.8125 mm. A square bore one pitch wide runs along X through all 2,048 samples, immediately beside the warm corner. It removes 0.0009765625 m³, or 2.646484375 kg at the granite density. Returning the entire parcel restores uniform material while retaining the detailed heat field.

| State | Occupied fine cells | Material leaves | Thermal leaves | Summary nodes |
|---|---:|---:|---:|---:|
| Admitted | 8,589,934,592 | 1 | 1 | 0 |
| Drilled after observations, reloaded | 8,589,932,544 | 5 | 38 | 11 |
| Repaired before retirement | 8,589,934,592 | 1 | 38 | 11 |
| Last observation retired | 8,589,934,592 | 1 | 1 | 0 |

An independent 2,050 × 3 × 3 stencil checks the shaft, its neighbours and both end caps, including the return to ordinary terrain. The test checks half-open ownership at the entry and upper faces. A held snapshot stays intact through drilling and a second held snapshot retains its opening after repair. Retained and detached volumes, mass, thermal capacity and energy balance against the original granite and supplied heat whenever all evidence is present.

## SP-06

Thermal observations occupy aligned 2 × 2 × 2 groups of fine cells within the first two metres of each axis. The first corner received a rise of 20 K above 12 °C. A neighbouring record held a measured zero rise. Eight further observations from 4 through 11 K straddled the eight one-metre children at their common corner. An extra marker withheld evidence over one tile across a restart. This suppressed the mean and complete energy inventory. Its removal returned the implicit geological baseline.

The independent sum uses 2,710 kg/m³ and 790 J/(kg·K) for every represented fine cell. The cached parent equalled the sum of the eight children and the direct cell count, including known coverage and missing volume. Two fine-grid windows also check partial records. Ten known records covered 80 cells and contained **653.350830078125 J** of excess heat. Retiring the observations exported that amount to the caller, cleared every cached node and restored the original layer bytes. A measured zero contributes weight. An absent reading contributes none.

## Persistence and failure checks

The test stores the original Terrain bytes and a TRC1 layer in a checked envelope. TRC1 binds the GEO1 checkpoint checksum and rock type to one optional bore and an ordered observation list. Its support and scale are fixed by the version. The layer occupied 28 B empty and 268 B with ten known observations. Restart rebuilds the partitions and derived index. A limit of sixteen observations keeps canonical reconstruction below the partition depth bound even at six new planes per observation.

Rejected cases included a bore through live readings, a second bore, a failed refinement budget, invalid coordinates, duplicate observations, negative heating, a seventeenth observation, a changed source revision and an edited source block. A corrupt envelope and a resealed layer putting the bore through a thermal tile also failed. The unchanged survey remained byte-identical.

## Reproduction

Build Release `core_replay_tests` with clearing enabled. CTest runs the generated seed 3701 wild survey. The additional run below used LLVM MinGW Release and both 29,520 B client captures. All three branches produced identical drilled TRC1 bytes.

```powershell
./build-wqwater/core_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
