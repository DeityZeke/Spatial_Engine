# A gate, a spill and a timber screen at Dry Fork

31 December 2026 · WATER-13 through WATER-16 · [Replay](../../tests/reach_replay.cpp) · [Captured surveys](Crown_Water.md)

**Closing the gate advanced reversal by 2.93 s on the surveyed grade. A separate overflow run delivered 12,792.45 kg once to the drained test tank.** A fresh seed 3701 and both archived clients passed. Both archives gave the values below and remained byte-identical after the trial.

The replay took nine consecutive 4 m row minima from [Dry Fork](../../examples/dry_fork.cpp). The first row was at (862, 97.75, 928) m and the last bed was 0.875 m lower. A straight 2 m wide channel ran along +Z. The engine sampled slabs in this frame at 1 m spacing. The adjacent level control used the first row's elevation throughout. The separate tank used the Crown pass at (472, 107.9375, 1044) m. The trial supplied its own liquid, walls and gates. It preserves the survey inventory and omits natural bank geometry, meanders and any automatic connection between the two sites.

## WATER-13 · Surge and reflection

The [36 m channel](Channel.md) started at rest. The first 4 m were 1.5 m higher than the remaining surface and at 30 °C against 12 °C downstream. The gate at 27 m either stayed open or shut at 2 s. The comparison used level and temperature at 18.5 m and signed discharge across the next face. Arrival required a 1 cm rise, thermal arrival a 0.01 °C increase and reversal a change through ±0.05 m³/s. Adverse flow required the downstream level to be at least 0.1 mm higher before the step.

| Bed | Gate | Arrival s | Thermal arrival s | Reversal s | Peak adverse flow m³/s |
|---|---|---:|---:|---:|---:|
| Level | Open | 2.317 | 3.483 | 11.167 | 3.495 |
| Level | Shut | 2.317 | 3.483 | 7.367 | 3.495 |
| Survey | Open | 2.133 | 3.867 | 9.583 | 3.946 |
| Survey | Shut | 2.133 | 3.867 | 6.650 | 3.945 |

Restart at 5 s preserved the reversal and all subsequent one-second checkpoints through 20 s. A closed gate retained the downstream inventory with zero gate discharge. Each step checked the reported impulse against the momentum change, plus total mass and heat. The impulse comes from the same solver.

## WATER-14 · Loaded raft

The [flotation control](Buoyancy.md) supplied the timber and one iron plate, weighing 2,300.78125 kg together. Grid and mesh versions used their respective solid representations. In a 6 × 4 × 3 m tank the load began 2.4 m above the floor. Filling with 72 m³ displaced 2.25 m³ over the rim. Pressing the load down 0.6 m raised total spill to 2.890625 m³. A dry duplicate landed on the bed with zero lift.

Each tick compared displaced volume with the direct submerged height times footprint of each box. Liquid plus displaced volume equalled area times depth. Lift agreed with displaced water weight. Restart after 0.4 s of ascent matched the uninterrupted records every second through 20 s. Final draft was 0.613542 m and lift 22,570.66 N. The tank has a vertical guide and instantaneous hydrostatic adjustment.

## WATER-15 · Settled pool and longer reach

The [finite basin](Basin_Channel.md) and a 12 m channel extension each supplied 24 m² of storage area. The first 36 m held 1.5 m deep water at 12 °C. Each tail started 0.25 m deep at 30 °C. The junction closed at 5 s while the reach was draining. At 6 s each tail received an 80 m³ warm fill limited to 66 m³ of total storage. Both branches restarted closed after the fill, then reopened at 9 s.

| Tail | First 1 cm change at 18.5 m, s | Return flow s | First 0.25 °C rise s | Fill spill kg | Gauge at 35 s, °C |
|---|---:|---:|---:|---:|---:|
| Settled basin | 2.883 | 9.017 | 19.183 | 34,446.10 | 12.088 |
| Resolved extension | 2.883 | 9.017 | 16.550 | 37,159.44 | 12.159 |

Both reversed on the first open step. The resolved tail carried the heat signal 2.63 s earlier. Its fill was distributed across twelve sections with excess removed explicitly at fill time. Only the basin has an ongoing overflow boundary. The replay checked signed terminal flux against changes in pool plus spill, complete mass and thermal inventories, and one-second checkpoint parity.

In a separate 10 s run, 3 m deep channel water flowed into a warm basin with 0.5 m³ of space left. A transfer routine credited only new overflow to the dry Crown tank. Calling it twice per tick and restoring both owners at 2 s left the tank with 12,792.45 kg at 12 °C and no secondary spill. The operator transfer assumes an initially empty sink with no competing inputs or withdrawals.

## WATER-16 · Timber catch and release

The [guided timber](Drift_Log.md) used the ordinary 600 kg/m³ preset. A second log ran without the screen. A separate channel in the survey frame received an opening reconstructed from the moving stock's projected wet area. Every section level and the screen discharge agreed with the local fixture every tick.

At 8 s the broadside timber immersed 0.124623 m³ by direct clipping. Lift matched its displaced water weight. Screen impulse reached 1,756.00 N·s. Signed discharge was −1.762 m³/s against −2.102 m³/s without the screen. Reloading the held log and lifting the screen let it travel another 5.145 m by 15 s. The free control ended at 16.416 m along the channel. The two released branches matched motion and water records every second.

An independent control clipped the rotated footprint against each intersected water column every tick. Polygon area, first transverse moment and polar second moment integrated immersed volume, linear drag and yaw torque over each section. It used the actual pre-step poses, piecewise-constant levels and velocities, including the prescribed drag and damping laws. The table gives the seven seconds after release and the same interval of the free control. Neither branch accumulated screen impulse in that interval.

| 8–15 s | Mean immersed volume m³ | Drag impulse N·s | Work on body J |
|---|---:|---:|---:|
| Released at 8 s | 0.126564 | −40.679 | −75.884 |
| Free throughout | 0.128832 | +217.228 | +263.286 |

Across all 900 ticks, the largest differences from the solver's 16 × 4 samples were 3.94 L of instantaneous immersed volume, 0.470 N·s of accumulated momentum and 0.433 J of accumulated work. Regression limits are 5 L, 0.75 N·s and 0.75 J. The independently integrated work over 15 s was 578.80 J for the released log and 780.74 J for the free log. The solver reported 578.77 J and 780.52 J respectively. On each branch the body momentum change matched sampled drag plus screen impulse. Work reconciled with the change in kinetic and gravitational energy plus losses, including 195.71 J at the screen.

**Coupling remains partial.** Only the aperture feeds back into the reach. The water has no immersed-volume correction or opposite drag impulse. The work check covers the body. The stock solver remains in its local frame and uses the same grid preset for both clients.

## Reproduction

Windows x64 Release, Clang 23.1.8. The solver step is 1/60 s. Absolute tolerances are 10⁻⁷ for mass, impulse and most scalar checks, 0.001 J for sensible heat and 0.001 N for final equilibrium lift.

```powershell
cmake --build build-sp-replay --target reach_replay_tests
ctest --test-dir build-sp-replay -R '^reach_replay$' --output-on-failure
.\build-sp-replay\reach_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
