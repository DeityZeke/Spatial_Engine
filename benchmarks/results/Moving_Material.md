# M3e · Moving material, cuts and support

27 December 2026, following 1811309. [Motion](../../engine/simulation/motion/moving_material.cpp) · [Batch publication](../../engine/materials/transfer.cpp) · [Bar fixture](../../examples/moving_fixture.cpp) · [Independent tests](../../tests/moving_material.cpp) · [Benchmark](../moving_material.cpp) · [Eight recorded histories](2026-12-27-moving-material.csv)

**A cut redirects no momentum by itself.** The ends of a turning bar already have different velocities before separation. Each piece continues moving with the velocity of its own centre at the cut. At zero spin both pieces stay together.

## Play

Open [Impact Lab](../../games/clearing/README.md#impact-lab), press **0** and use **P** to run. Press **B** to split the bar at the geometric midpoint, then resume. **X** removes the upper platform. Try reversing that order and cutting during the fall. **T** slows time and **.** steps while paused. **K** cycles the initial yaw rate through +0.8, 0 and −0.8 rad/s. **R** rebuilds the selected trial. **F5 / F9** save and restore.

The 1.25 m bar comprises 1.1875 m of timber and 62.5 mm of iron at one end. The common section is 187.5 mm high and 250 mm wide. Density is 600 and 7,850 kg/m³ respectively. Total mass is 56.396484375 kg. The iron shifts the centre of mass toward the tip. At 0.8 rad/s the initial rotational energy is 3.054763 J. The smooth upper surface sits 750 mm above the catch floor. Withdrawing it converts 414.937 J of potential energy to impact loss. The turning bar keeps spinning.

## One material owner

[MaterialAssembly](../../engine/materials/transfer.hpp) supplies stock, domain IDs, placed geometry, immutable query snapshots, temperature and edit history. [MovingMaterial](../../engine/simulation/motion/moving_material.hpp) retains the centre velocity and yaw rate of each part together with one accepted tick count. Linear and angular momenta follow from [compound mass](../../engine/simulation/motion/compound_mass.hpp). Rebuild the mass, local centre, tensor, contact envelope and support evidence as needed. Retaining velocities directly avoids a round trip through differently rounded momenta that could make two adjacent pieces drift apart during a shared fall.

- The broad query bounds the full footprint at any yaw plus translational excursion over the step. A placed solid must cover the whole swept footprint and give an unambiguous horizontal top face. [Body3](../../engine/simulation/motion/rigid_body.cpp) advances the centre in free flight or against that plane. A temporary box matches the mass and height for the normal solve. Rotation about world Y uses the compound moment of inertia, independently of this translation control. External loads can supply a force, a moment about Y, an impulse and a yaw impulse.
- A moving frame reuses its local geometry, regions and heat state. [placeBatch](../../engine/materials/transfer.cpp) accepts proposed poses at one expected revision. It checks all changed pairs at the proposed placements, stages the root and participant journals, then publishes one new shared snapshot. This allows two adjacent pieces to translate together even when publishing the leading move alone would intersect the other. Existing single-piece placement rules still apply to the older API.
- For a cut, stage the ordinary material edit, derive both centres and inertias and assign each new centre velocity `v + ω × (cᵢ − c)` and the old yaw rate. Validate linear momentum, angular momentum including orbital terms, and kinetic energy before acceptance. Material volume and heat move with the original fragment ownership. The edit stages the complete bounded assembly. An ordinary step stages the motion records and changed poses.
- A stationary, unforced, supported part retains a reaction. A change of acceleration or step length, a load, missing history or a relevant terrain edit invalidates the evidence. A candidate with unknown geometry rejects the step. The exterior support owner must supply matching snapshots and journals.
- MOV1 in a [material checkpoint](../../engine/persistence/checkpoint.cpp) stores each ID, linear velocity and yaw rate. Restore rebuilds derived properties and rechecks support on first use. The application owns the external stand. MFX1 checks the bar’s saved state against a bounded replay of the spin preset and intervention ticks. The client embeds that record in IMP5.

## Verification

The [tests](../../tests/moving_material.cpp) compare free flight with a parabola and rotation about the analytical centre across grid, mesh and box providers. An asymmetric mixed-density prism checks the off-diagonal tensor and an applied torque. Split tests compare mass, stored heat, centre velocities, kinetic energy and total momentum about the origin. Other cases check retained snapshots, local geometry reuse, duplicate and stale placement edits, insufficient staging budget, unavailable support, upward lift-off, unrelated terrain edits, a removed platform, direct restart during motion and a cut near a quarter turn. These checks contribute to F-14, F-16, S-01 and S-24 within this bounded fixture.

Testing exposed two precision issues. An exact Y-axis rotation can round its axial component one unit in the last place away from unity. Admission now checks the axial direction, and newly integrated poses preserve the vertical axis exactly. A zero-spin split falling under gravity exposed the velocity round trip described above. The three spin settings with every split tick or no split and four platform histories subsequently completed 1,812 local replay checks.

## Measurements

Windows x64, Ryzen 7 7800X3D, single-threaded LLVM MinGW C++20 Release, direct compiler build with the repository libraries. Run the CMake version from the repository root.

```powershell
cmake --build build --target moving_material_tests moving_material_bench
ctest --test-dir build -R "^moving_material$" --output-on-failure
.\build\moving_material_bench.exe
```

Each history runs 150 ticks at 60 Hz. One warm-up precedes 60 measured repeats. Times in microseconds cover stepping, including movement publication. Setup, cuts, withdrawal, audit, save and load are measured separately or outside the step. Tails pool all measured ticks in one history. “After X” is the mean first advance following removal. The two split cases before removal or without removal cut at tick 15, the airborne cut at 42 and the landed cut at 70. Withdrawal, when present, occurs at tick 30.

| History | Solved / reused part ticks | Mean | p95 | p99 | Worst | Cut | After X |
|---|---:|---:|---:|---:|---:|---:|---:|
| Rest | 1 / 149 | 0.120 | 0.2 | 0.2 | 5.7 | — | — |
| Spin | 150 / 0 | 2.904 | 3.2 | 4.1 | 6.8 | — | — |
| Wake and drop | 26 / 124 | 0.394 | 2.0 | 2.4 | 4.5 | — | 1.37 |
| Spinning drop | 150 / 0 | 2.791 | 3.0 | 3.2 | 11.0 | — | 2.83 |
| Split at rest, drop | 53 / 232 | 0.792 | 4.4 | 5.7 | 9.2 | 5.25 | 2.88 |
| Split while spinning | 285 / 0 | 6.134 | 7.2 | 9.8 | 31.0 | 7.36 | — |
| Split in flight | 258 / 0 | 5.390 | 7.1 | 8.6 | 106.9 | 12.24 | 2.93 |
| Split after landing | 230 / 0 | 4.759 | 7.1 | 8.6 | 21.6 | 13.86 | 2.97 |

Maximum horizontal centre drift was below 10⁻¹⁴ m. The yaw momentum residual was below 7 × 10⁻¹⁴ kg m²/s and energy residual below 1.2 × 10⁻¹³ J. One airborne cut history included a 106.9 µs step. The CSV records setup, impact and direct MOV1 save and restore costs as well. MOV1 plus material used 724 bytes intact and 1,076 bytes after splitting. Tracked payload ranged from 1,776 to 27,424 bytes including the pose journals. This estimate excludes allocator and map overhead, temporary staging, shared placement trees, retained external snapshots, the stand and the renderer.

**Scope.** Upright prismatic fragments have common upper and lower planes. World Y must be a principal axis. There is no pitch, roll, tipping, lateral support friction, swept inter-fragment collision or transfer of impact heat. Conservative overlap checks can reject close rotated placements. The trials maintain separating paths. A caller must independently exclude inter-part tunnelling. Rejected edits or unsupported steps leave accepted motion and material unchanged. Larger populations, arbitrary rotating shapes and separate moving-body collisions remain open.
