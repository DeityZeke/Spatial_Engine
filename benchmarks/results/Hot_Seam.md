# Hot copper seam and retained readers

31 December 2026 · [Integrated replay](../../tests/hot_seam.cpp) · [Transfer service](../../engine/materials/transfer.cpp) · [Fragment controls](../../tests/fragments.cpp) · [Publication controls](../../tests/population.cpp)

**All three providers recovered the original cubic metre of copper ore, with every joule accounted for.** The generated box control and the grid and mesh [Crown saves](Crown_Water.md) picked the same Terrain ore cell at (0, 53, 54) on seed 3701. The test held one reader through a beam edit, stored three detached pieces with the survey, reloaded them, reassembled the ore and returned it to its original location.

## MAT-01 · Heat and excavation

The trial took density and heat capacity from the selected ore. It placed a local MaterialAssembly at the actual cell origin and supplied 11.55 MJ to the lower-X half before excavation. All 4,096 cell centres on a 16³ lattice agreed with the intact world. The control used 3,300 kg/m³ and 700 J/(kg K) with conduction disabled for this prescribed pulse. One half reached 22 °C and the other stayed at 12 °C.

The Terrain cut exposed air and credited 3,300 kg, 2.31 MJ/K and 27.72 MJ at the geological reference temperature. That receipt stayed frozen. The assembly subdivided this same parcel and tracked its additional 11.55 MJ. Counting both inventories as separate stock would double the mass. The test placed the excavated Terrain checkpoint in the material checkpoint's application field.

| Step | Detached ID | Volume at separation, m³ | Mass, kg | Excess heat, J |
|---|---:|---:|---:|---:|
| Cut a beam from owner 41 | 42 | 0.0625 | 206.25 | 721,875 |
| Cut a slab from owner 41 | 43 | 0.5 | 1,650 | 5,775,000 |
| Separate the hot end of beam 42 | 44 | 0.015625 | 51.5625 | 360,937.5 |

The last row divides the first. At every audited stage the dense oracle assigned exactly one owner per sample, checked local and transformed world queries and independently summed mass, capacity, volume and excess energy by owner. The absolute comparison tolerance was 10⁻⁶ in the respective units.

## MAT-02 · Store, reload and return

The three pieces moved 2, 4 and 6 m along X in the material experiment. The combined checkpoint reproduced its bytes on restore. Each piece returned to the original pose before joining, in order 43, 42, 44. The remaining identities and their dense support assignments survived every join. Retired IDs disappeared and attempts to reuse them failed. The root recovered one fragment covering the full cube.

A prescribed bath received the full 11.55 MJ before the ambient Terrain stock returned to the seam. The original ore, stock mass and energy were restored. The eastern checkpoint, including the Crown state, stayed byte-identical. This is a headless, single-writer handoff. The thermal field and storage poses live in the test's combined record. Ordinary survey saves retain the original geological stock representation.

## MAT-03 · Rejected transactions

The trial rejected a placement overlapping the slab, a fourth domain under a three-domain limit, a one-byte staging limit, a cut through already detached support, an obsolete placement revision and a duplicate ID. A workshop-level revision guard also refused an otherwise valid cut proposed on revision 3. The same cut succeeded against revision 4 on a separate copy. The placement revision check belongs to the engine. The extra cut guard belongs to this test's caller.

After each rejection the current and retained checkpoints matched their respective prior bytes. The test checked their dense owners again and verified that current scene and heat-array addresses, placement snapshot and outstanding allocation payload had stayed unchanged.

## MAT-04 · Retention and release

The held revision-3 reader initially shared the thermal arrays of all three owners. The beam edit published revision 4 with a new beam field. The untouched slab retained its scene storage, thermal data and indexed geometry. After a further placement the old reader still saw the earlier beam. Releasing that reader expired the weak reference to its placement snapshot.

| Run | Snapshot copy bytes | Bytes released with reader | Combined checkpoint bytes |
|---|---:|---:|---:|
| Generated boxes | 8,128 | 9,984 | 7,228 |
| Saved grid | 35,588 | 37,444 | 34,688 |
| Saved mesh | 39,812 | 42,868 | 34,688 |

Each copy made 18 ordinary C++ allocations. The beam edit made 59 and reported 512 bytes of staging capacity. The test counted requested payload in this single-threaded process, including copied application bytes and excluding allocator overhead. Final release also reclaimed the earlier publication's unshared data. The weak reference itself survived the measurement.

## RUN-01 · Continuous control

Keep the pre-restore assembly alive. Place and join each detached piece in both histories and then cool the reconstructed material. The full encoded bytes, including clock and survey attachment, agree after each of the three joins and the cooling step in grid, mesh and box controls. The comparison ends before the terrain return.

## Reproduction

Windows x64 Release, LLVM MinGW Clang 23.1.8. CTest ran all three providers against generated terrain in 0.98 s. The second command after the build used the two local client captures.

```powershell
cmake --build build-wqland --target hot_seam_tests
ctest --test-dir build-wqland -R '^hot_seam$' --output-on-failure
.\build-wqland\hot_seam_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
