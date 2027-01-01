# High Tarns · Water on a shaped divide

29 December 2026 · WQ2 · [FL-13 and FL-14](../../docs/research/Geographical_Formations.md) · [Terrain recipe](../../examples/lake_beds.hpp) · [Liquid owner](../../examples/lakes.cpp) · [Controls](../../tests/lakes.cpp) · [Benchmark](../lakes.cpp)

At the unmodified divide a **1,000 m³ addition to the western tarn** starts a natural spill at 0.469 m³/s. With the original water stocks, lowering the pass by 2 m instead starts a discharge of **18.02 m³/s**. Adding 2,000 m³ on the eastern side of that cut reverses the flow to **−10.59 m³/s**. The small pond stays separate in all three runs.

## From geometry to water

The [landscape](../../examples/landscape.hpp) owns the initial terrain. A bounded [recipe](../../examples/lake_beds.hpp) bends the axes of three irregular hollows and rounds their shoulders into the valley. Its parameters influence terrain only. The liquid owner reads the accepted 1/16 m station heights, material and shared diagonals. It never calls the authoring function. The 192 × 192 m search spans X 992–1184 m and Z 1056–1248 m. It intersects four landscape tiles. The moving water crosses their X = 1088 m seam.

1. Start with the 49 × 49 stations. Process them in ascending elevation up to the **99 m qualification ceiling**. Reject a wet outer edge. A plateau drains as a unit to its lowest adjacent station on the six mesh edges. Ties resolve by station index. Distinct sinks identify three candidate stocks. Only after discovery do their locations give them the names west, east and southern pond.
2. Label each of the 4,608 triangles by its lowest vertex. Exactly 435 west, 373 east and 205 pond triangles have some space below the ceiling. The others have no water storage in this model. A label identifies which level to apply **after** the surface has been clipped against the actual sloping floor. The labels stay fixed through supported edits to avoid reassigning wet stock.
3. Measure available space by dividing square prisms at the shared diagonal and clipping each half against its own terrain plane. [CapacityCurve](../../engine/geometry/reachable.cpp) rejects a side whose positive sublevels do not each form a single component. The opposite side of the control surface is excluded from each measurement. No new terrain material is assigned at this interface.
4. For every mesh edge separating owners, intersect its vertical face with the two station heights and the ceiling. Keep the complete collection of positive-area polygons. Reject a new wet face into an unowned area or the pond. The [WQ1 transfer](../../engine/simulation/water/space_flow.cpp) accounts for all the open parts of this winding boundary. The first pass lies at **(1088, 96, 1144) m**. At 96 m a single point connects the levels and there is no flow. More than one part can open as the water rises.
5. For a lowering, first stage the new geometry, measure both affected curves and the shared opening again, and require all remaining inventories to fit. Keep the pond curve. Each step lowers 21 shared stations, 0.5 m in the centre with two standard 250 mm increments and a lateral taper in 125 mm increments. This is a broad grading operation on 4 m triangular supports. Its affected triangles span X 1072–1104 m and Z 1136–1152 m. The exact integral of each linear basis over one triangle is one third of its 8 m² plan area. Each step transfers **96 m³ or 129,600 kg of soil** to stock. Four steps are supported. No edge is lowered into the granite.
6. For the inverse operation, compute how much of each former wet volume is occupied by returning soil and raise its level locally. Reject the whole edit if either stock would overflow. A restoration returns the original parcel and assumes an external intervention. It cannot undo water that crossed the divide.

### Independent geometry controls

The [test](../../tests/lakes.cpp) rebuilds the current terrain as a separate Strata chart. Four clipped partitions meet at the tile seams. The full graph finds two components at 99 m and matches the five measured pass heights from 96 to 94 m in 0.5 m steps. It also checks reachable volume exactly at the pass and 10 mm higher. Blocking the lowest station in the independent control diverts the lowest path over a **96.1875 m** pass. Withdrawing one region makes the query unavailable. [Strata::pocket](../../game/terrain/strata.cpp) finds an escape to the search perimeter at 106.25 m, beyond the modeled levels. No exterior receiver is simulated.

For each side at each cut depth the test independently integrates water against the sorted triangle heights. A partial triangle near its low corner contributes the projected wet area times one third of the peak water depth. At higher stages add the dry corner correction to the signed integral over the entire triangle. Over 15,375 comparisons the worst absolute difference from the retained curves was 2.01 × 10⁻¹¹ m³. The tests also exercise reverse flow, tailwater, equal heads, a full receiver, a dry pocket, current stock, corrupted records and an interrupted run.

## One-hour trials

[Measurements](lakes/flow.csv) at 0, 1, 10, 60, 600 and 3,600 s. Each trial has one 64,000 m³ endowment at 12 °C. It starts with 4,522.264 m³ in the west, 3,285.154 m³ in the east and 205.793 m³ in the pond. The remaining 55,986.790 m³ stay in the reserve. Initial stages are 95.8, 94.75 and 95.5 m respectively. Capacities at the ceiling are 12,574.976, 12,017.600 and 3,082.334 m³. Transfers with the reserve precede each run. Positive crossing goes east. At 1,000 kg/m³, one cubic metre corresponds to 1,000 kg.

| Initial intervention | Wet area m² | Initial m³/s | Net east m³ | West after 1 h, m | East after 1 h, m |
|---|---:|---:|---:|---:|---:|
| Untouched | 0 | 0 | 0 | 95.8000 | 94.7500 |
| West +1,000 m³ | 0.872 | 0.469 | 405.046 | 96.1037 | 95.0276 |
| West +1,000 m³ and east drained | 0.872 | 0.469 | 405.046 | 96.1037 | 91.7307 |
| Lower 0.5 m | 0.577 | 0.313 | 329.540 | 95.6103 | 94.9564 |
| Lower 1 m | 3.491 | 3.145 | 880.440 | 95.2856 | 95.2856 |
| Lower 1.5 m | 8.029 | 9.269 | 891.803 | 95.2621 | 95.2621 |
| Lower 2 m | 13.369 | 18.022 | 903.459 | 95.2367 | 95.2367 |
| East +3,000 m³ | 2.895 | −2.088 | −703.350 | 96.1570 | 96.1570 |
| Lower 2 m, east +1,000 m³ | 13.369 | 14.442 | 386.980 | 95.5273 | 95.5273 |
| Lower 2 m, east +2,000 m³ | 15.425 | −10.594 | −132.294 | 95.8030 | 95.8030 |

The two natural spills with extra western supply still ran at 0.03120 m³/s after an hour. Both receiving surfaces remained below the lip, so they exerted no backpressure. The shallowest cut still carried 0.02889 m³/s. All other histories reached rest. Across 2,160,000 ticks, the largest imbalance including the reserve was 4.03 × 10⁻⁷ kg and 0.00733 J, compared with 64,000,000 kg and 3.21024 × 10¹² J. The accounting covers mass and sensible heat. There is no numerical correction to either.

[Edit cycle](lakes/edits.csv) advances ten seconds between actions. Four successive repairs displaced 82.734, 75.596, 64.824 and 53.057 m³ locally. All soil was returned, and 352.766 m³ remained transferred to the east. In a separate overfill check the trial refilled the west to the 99 m ceiling after a 0.5 m cut. Repair would remove 37.667 m³ of west storage. The owner rejected the repair and the complete water and cut record stayed byte-identical.

## Costs and alternatives

[Operation samples](lakes/profile.csv) · Windows Release, Ryzen 7 7800X3D, one thread, nine measured batches after warm-up. Median microseconds per operation. Ordinary C++ new and new[] instrumentation includes vector slack and adds timing overhead. Counts and peak extra bytes cover a whole batch. Stack, allocator overhead, aligned and external allocations, landscape creation, drawing and physical disk I/O are outside these figures.

| Operation | Batch | µs each | Heap calls | Peak extra B |
|---|---:|---:|---:|---:|
| Discover and prepare three pools | 1 | 9,834 | 43,048 | 1,251,312 |
| Lower pass | 1 | 7,897 | 34,325 | 1,265,536 |
| Return soil | 1 | 8,001 | 34,317 | 1,265,760 |
| Save water and grade | 256 | 0.454 | 2,048 | 192 |
| Restore one cut and water | 1 | 17,979 | 77,388 | 1,289,088 |
| Save and rebuild before every tick | 2 | 17,511 | 154,792 | 1,292,504 |
| Active tick using retained geometry | 3,000 | 3.520 | 0 | 0 |
| Resting tick | 100,000 | 0.00207 | 0 | 0 |

The repeated save and reconstruction control reproduces the retained trajectory exactly over two steps. Its time includes both the unedited admission and remeasurement after a cut. Keep retained curves. A complete remeasurement of both live sides on each edit is still expensive. The [chamber](Wet_CPU.md) has much simpler faces and fewer cubic inversions. Its per-step cost cannot be applied to this workload.

The 112-byte water record contains version, a stamp over all search stations and materials, grade count, elapsed ticks, four balances, both gross transfer counters, displacement and a corruption check. The grade count uniquely defines the supported sequence and the stock reconstructed from it. Rebuild all labels, curves and openings on load. An immutable retired source can continue to use its already measured hydraulic relationships. A new unsupported or missing chart cannot certify an edit. The host excludes unrelated grading from this catchment.

### Repeated population

[Scale samples](lakes/scale.csv) · One to 1,000 independent numerical copies of this same surveyed terrain. Every copy retains its own curves. Flowing copies receive successively different western additions in 0.5 m³ increments. The clustered run activates the first tenth of the array, rounded up. The spread run activates every tenth entry. Their final gross transfers agree at each count. Seven measured batches after warm-up. Times are median µs per 60 Hz world tick, including visiting every owner. No heap calls during ticking.

| Catchments | Pools | Dry | Wet and still | Clustered | Spread | All pairs flowing | All active bytes |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 3 | 0.002 | 0.002 | 3.51 | 3.49 | 3.44 | 20,072 |
| 10 | 30 | 0.020 | 0.020 | 3.47 | 3.47 | 36.37 | 200,720 |
| 100 | 300 | 0.213 | 0.213 | 36.50 | 37.20 | 384.35 | 2,007,200 |
| 1,000 | 3,000 | 2.717 | 2.775 | 384.53 | 387.80 | 4,014.30 | 20,072,000 |

The 1,000-copy run covers 12 ticks per batch. The 100-copy run covers 120, and smaller populations cover 1,000. These are numerical replicas with the same geometry and different mutable balances. They measure activity and memory layout, excluding independent terrain generation, world placement, lookup and residency costs. The playable landscape has three initialized lakes. Dry replicas still pay storage for already qualified shapes. Leave other terrain hollows uninitialized until needed.

## Scope and next checks

Equal prescribed air pressure and a discharge coefficient of 0.43 are inherited from WQ1. The vertical faces lie on a precomputed watershed. A narrowing or cut cannot move the ownership boundary. Changes that would split a settled side or wet an unassigned area require a new partition and an explicit transfer of existing inventories. The search supports a single-valued surface with no underground route. Trapped gases, jets, momentum, capillary effects, bed friction, sediment and mechanical work are outside this result.

The [earlier reach](../../game/terrain/terrain_current.cpp) retains momentum and can keep water in flight. To compare that behavior on sloping geometry, first define a finite wetted reach with its own volume, momentum and section on these same faces. Use the existing flow law as the zero-inertia comparison. The [SpatialLab guide](../../docs/research/SpatialLab.md) and read-only companion note `docs/ENVIRONMENTAL_WATER_VOLUMES.md` informed the separation of level and inventory. No companion implementation or result was imported.

## Reproduce

```powershell
cmake --build build-cpu --target lakes_tests lakes_bench
.\build-cpu\lakes_tests.exe
.\build-cpu\lakes_bench.exe
.\build-cpu\lakes_bench.exe --edits
.\build-cpu\lakes_bench.exe --profile
.\build-cpu\lakes_bench.exe --scale
```
