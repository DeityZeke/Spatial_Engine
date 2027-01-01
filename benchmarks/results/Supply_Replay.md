# Heated cargo across a saved survey

31 December 2026 · SP-02, SP-03, SP-04 · [Headless replay](../../tests/supply_replay.cpp) · [Rigid domains](../../engine/spatial/domains.cpp) · [Change history](../../engine/spatial/changes.cpp) · [Tree placement](Stand_Replay.md)

**The crate retained its pose and heat across detachment, a second move and reload.** The fresh wild survey and both saved WQ7 clients passed. The two 29,520-byte client saves contain the same world state. The trial uses shared services from a headless application. It adds no new gameplay or persistent survey format.

## Route and ownership

The trial resolves the Ice Gate and Great Bend survey targets against the restored terrain. They are 2,056.89 m apart in three dimensions, in habitats 1 and 4 at seed 3701. A remote panel sits at Cone Karst in habitat 3. At each stop a downward provider ray confirms the highest solid metre cell. A one-tick probe finds solid below its upper face and air on the face. These are discrete transfers between sampled endpoints. Clearance along a continuous route and stability of the supports are outside this check.

The crate is a child of a yawed carrier with a second rotation and a fractional offset. Independent trigonometry predicts an off-centre ray origin and the crate origin. World, carrier-relative and crate-local queries hit the closed lid 1.25 m below the probe. After detachment a separate carrier-frame ray hits the right rail at 1.5 m. The original local geometry pointer survives. A second transfer turns and moves just the detached crate to a berth twelve columns east. Opening the lid exposes the heated floor at 1.875 m. Rays through each side rail hit their own part at 1.375 m. Distance and point tolerances are 10⁻⁹ m.

## Heating and sleep

The test carries a 0.125 m³ wood panel with density 500 kg/m³ and specific heat 1,000 J/(kg K). A ten-second, 62.5 kW input adds 625 kJ. The analytical temperature rises from 20 to 30 °C. The material assembly follows each resolved crate pose. World sampling loses the departure point and finds the hot panel at arrival. The change journal invalidates both ends on the pose channel while the temperature revision stays fixed.

At the last berth, 33 one-second inputs of 10 W each raise the stored energy to 625,330 J. A remote observer checks pose and temperature changes against the centre of the Cone Karst panel. It skips all 33 updates and matches the energy and temperature of a separately advanced, insulated control. A cursor retained across the 32-entry history now requires a fresh observation, even at the remote site. The insulated control checks invalidation and scheduling only. It does not establish safe sleeping under external flux.

## Publication and recovery

The restored eastern stand supplies all 2,691 tree positions and yaw angles. Each tree uses a shared 0.2 × 2 × 0.2 m trunk box for the placement workload. The trial does not assign collision to the rendered foliage. The carrier, crate and stationary panel bring the total to 2,694 records.

| Operation | Measured work and independent check |
|---|---|
| Move the parent, then detach | Both hierarchy updates use full resolution. Departure and arrival queries remain valid on their own retained snapshots. |
| Move one detached crate | One 15-record leaf and eight branches rebuilt. Comparing every record address confirms 2,679 shared records. The old reader hits only the previous berth and the new one only the new berth. A stale update is rejected. |
| Remove the lid | One local page rebuilt, three occupied pages reused and two branches rebuilt. The retained reader still sees the lid while the newer reader sees the floor. |
| Release readers | Weak references to the previous placement snapshot and closed geometry root expire on release. This checks object lifetimes, without estimating allocator or process memory. |
| Reload | A 29,992-byte material checkpoint embeds each original survey as application data. A damaged copy fails. The valid record re-encodes byte for byte and restores the panel pose and heat. Prior history needs refresh. All tree origins match on regeneration, with rays tested at the first and last trunks. |

The test checkpoint represents a fixed delivery stage with the crate detached and the lid open. The carrier, remote panel and lid state follow that fixture. Only the cargo material and survey use persisted records. The crate obstacle assembly and heat assembly have separate snapshots. This single-threaded trial supplies the resolved pose to both and checks their agreement. It does not test atomic multi-owner publication, arbitrary stage recovery or concurrent reader races.

## Reproduction

Windows x64 Release, LLVM MinGW Clang 23.1.8. The generated CTest case passed in 0.44 s. The extra invocation uses the local [Crown survey](Crown_Water.md) captures.

```powershell
cmake --build build-sp-replay --target supply_replay_tests
ctest --test-dir build-sp-replay -R '^supply_replay$' --output-on-failure
.\build-sp-replay\supply_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
