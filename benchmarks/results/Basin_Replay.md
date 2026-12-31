# Stone Gates and Red Basin replay

31 December 2026 · [World check](../../tests/basin_replay.cpp) · [Stone Gates](Gorge.md) · [Crossing](Red_Basin.md) · [Shaped cuts](Seam.md) · [East Mesa](Fit.md) · [Tower](Tower.md)

**Both Crown saves reproduced the same edited Stone Gates and Red Basin as a fresh survey.** The test restored each client, crossed the chart boundaries, cut both districts, restarted inside the new opening, retired the basin and returned. The edited regional records and the 1,064,312-byte CPU projection agreed exactly across the three runs. After repair each run recovered its original projected geometry. The underlying geology and eastern terrain records, including Crown water and earthworks, stayed byte-identical to their own inputs.

| Starting state, seed 3701 | Bytes | Crown pass | Edited records and projection | Repair |
|---|---:|---|---|---|
| Generated WQ7 control | 2,060 | Natural | Reference | Passed |
| Microvoxel save | 29,520 | Raised | Matched | Passed |
| Traditional 3D save | 29,520 | Raised | Matched | Passed |

## LAND-05 · Carry a cut across the district boundary

The Stone Gates arch has two walking levels at X −96 m, Z 569 m. The follower settled 2.4 m above each selected surface, including beneath the roof. The test lowered the floor at Z 562 m, walked across Z 608 m and saved half a metre inside Red Basin. After restart the newly exposed space still read as air. The cut remained accessible while the neighbouring district was absent.

All 104 shared stations agreed with the mean of four surrounding geological relief samples. In each of the 103 spans the test interpolated four heights. It checked solid below and air above at the exact boundary and 10⁻⁷ m on either side. The height probes used a 0.1 mm clearance. This checks occupancy across a join where the owners can assign different materials.

## LAND-06 and LAND-07 · Two owners and a shaped wall

The test lowered a floor station half a metre on each side of the Z 672 m boundary. Each edit preserved its neighbour's record. With both edits awaiting publication the district refused retirement. The test copied each emitted range into a separate buffer and checked the resulting image against a full admission on restart.

The shared wall cut was 2 m deep, 2.5 m wide and 3.5 m high with two 1 m chamfers. The centre lay 0.5 m into the second region. A 1 in 4 slope put the low lip at 0.4375 m. Independent trapezoid integrals and the two measured free-space partitions agreed.

| Quantity | Verified result |
|---|---:|
| Rock removed on side A | 4.3125 m³ |
| Rock removed on side B | 11.1875 m³ |
| Total stock from the wall | 15.5 m³ |
| Common opening | 6.5 m² |
| Common opening below Y 1 m | 0.75 m² |

Each material's remaining volume plus stock recovered its original share of the two boxes. The test also probed 41 lateral positions on three slices through the web, on either side of the inclined floor and roof. The lower passage remained walkable before and after excavation. Restoring the wall failed safely with the walker inside and again with a lantern left behind. It succeeded after both were clear.

The separate dry depression at X −96 m, Z 709 m held **59.6322169309 m³** to the first spill and **59.9447169309 m³** after a cut. A flood from the seed failed to reach the rim below the reported threshold and reached it when tied vertices entered. Integrating the submerged tips and full prisms of the connected triangles confirmed both volumes. Undo recovered the earlier capacity. These are geometric capacities.

## LAND-09 and LAND-11 · Fitted ground and the tower joint

The replay cut East Mesa at X −70.9404296875 m and the tower at X −82.5 m. It compared 945 triangles touching displaced X stations and 68 triangles where the two slopes exchange dominance. At each centroid it reconstructed both planes from the original vertex values and their differences, then queried the higher surface and probed immediately above and below it. Checks ran before editing, after both cuts and after readmission. Each 625 mm floor cut credited the projected area of its incident triangles times depth divided by three.

An independent [BasinRead](../../examples/basin_site.hpp) snapshot tested both admission orders, then retired the regions one at a time. The loaded side reported the edited space. The absent side reported unknown material and unavailable capacity. A two-region graph withheld the common opening until both sides were available. Combining pre-cut and post-cut records failed generation validation. Measurements captured together stayed valid after both sides retired. The playable host retires the district as a pair.

## Separate provider trials on the same survey

The live district protects its perimeter stations. A 4 × 2 m roofless strip extracted from both sides of the survey exercised the provider's unlocked joined edge. Each owner recovered 0.15625 m³ from the common station. Their projected boundary rows disagreed after the first edit and agreed after the second. Both edits survived independent provider reloads.

The live recipe uses horizontal beds. A second trial copied the surveyed geometry and gave the interfaces gradients of 0.125 in X and 0.03125 in Z, preserving their elevations at the wall centre. The same cut recovered 3.11072068 m³ of limestone, compared with 3.109375 m³ in the playable world. The entire cut still measured 15.5 m³. After reloading each provider, changes in independently partitioned material volumes matched its passage receipt. The tilted tower cut credited 365.85914 kg and matched the change in retained material.

These trials extend the evidence for inclined materials on surveyed shapes. Deploying inclined beds and editable tile assemblies in the persistent game remains open for LAND-08, LAND-10 and LAND-12. The checks cover selected cases of F-03 and F-08. They leave concurrent publication, GPU rendering and wet passage physics outside the result.

## Reproduction

Windows x64 Release, LLVM MinGW Clang 23.1.8. CTest ran the generated control in 0.68 s. The additional invocation used the two local WQ7 saves from the raised [Crown experiment](Crown_Water.md). Numerical comparisons use an absolute tolerance of 10⁻⁸ in the reported units, relaxed to 10⁻⁷ m³ for differences of whole-region retained volumes.

```powershell
cmake --build build-wqland --target basin_replay_tests
ctest --test-dir build-wqland -R '^basin_replay$' --output-on-failure
.\build-wqland\basin_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
