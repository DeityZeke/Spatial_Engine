# Two burns over the Crown pass

[Burn replay](../../tests/burn_replay.cpp) passed on Windows x64 Release
for a generated wild survey and both archived Terrain inputs, seed 3701.
CTest covers the generated control. The executable accepts the two extra
archives in one run.

```powershell
ctest --test-dir build-wqland -R '^burn_replay$' --output-on-failure
.\build-wqland\burn_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The probe locates the accepted pass at (472, 1044) m. The solid to air
transition is at 103.9375 m on the generated survey and 107.9375 m on
both archived earthworks. The trial places an 8 × 8 m temporary deck at
the highest surveyed point in the footprint, 110.25 m in all three cases.
It checks 256 downward rays against surface heights and material queries
and orients local X towards the lower of the two opposing edges.
All runs have the same local inputs and results. The field extends 4 m
above the deck. The deck supplies a level floor, with prescribed exterior
conditions. Hillside flow, forest drag, liquid exchange and persistent
world air were outside this trial. Terrain checkpoints remained unchanged.

## AIR-01 · Opening one side

Twenty timber slabs form four walls and a roof around 8 m³ of air.
A 7.5 g wood charge burns at a nominal 1.25 g/s in still air. Through
the first 2 s the sealed side passes zero volume and the field exports
zero soot. The test rejects overlapping panels without changing the saved
field, restores it, then parks all four west panels. Two 1 m high cuts
through the opening measure the next 6 s of transfer. Both modes give net
inflow below and net outflow above. Each signed volume matches the solved
face rates times the 50 ms step.

| Carrier | Intake m³ | Exhaust m³ | Net heat through opening to exterior of box J |
|---|---:|---:|---:|
| Fixed 0.5 m | 0.429295 | 0.441903 | 3,322.46 |
| Predictive adaptive | 0.410204 | 0.423161 | 3,320.35 |

These are internal cuts. Only 1.88 × 10⁻⁹ and 2.39 × 10⁻⁷ g of soot
respectively escaped the outer field by 8 s. The check requires positive
escape and makes no relative accuracy claim for these small amounts.

## FIRE-09 · Dry charges in the open field

The panel-free test applies a 0.6 m/s wind along local X. Each mode burns
3 g at 1 g/s starting at 0 s and another 3 g at 2 g/s starting at 6 s.
All runs reach zero remaining fuel at 3 s and 7.5 s, following the full
rates throughout. Each charge releases 50,400 J. The fuel recipe allocates
30,240 J to air, 15,120 J to radiation and 5,040 J to material. Only the
air share enters this field. Each burn consumes 3.732 g of oxygen and
produces 6.3 mg of soot. The test independently computes the expected
charge balance each tick, sums the observed boundary heat, and checks
stored plus exported soot and the gas residuals. It does not calibrate
the prescribed wood yields or test oxygen-limited combustion.

## AIR-02, AIR-06 and AIR-07 · Arrival and recovery

The stationary burner stays at local (1.25, 0.25, 3.25) m. The moving
case shifts it 3 m downwind 0.35 s into each burn. On the first move the
predictive field refines the coarse destination and the next metre
downwind in one tick, while that neighbour still has less than
10⁻⁷ g/m³ soot. The fixed control uses 2,048 half-metre carrier cells.
Series uses IndependentAir with separate smoke support and series mixing.

At x = 6.25 m and y = 0.75 m the test integrates an 8 m optical path
parallel to Z. It checks the product of transmissions against summed
optical depth using 8.7 m²/g. Arrival is the first depth above 10⁻⁵.
The same soot-bearing sample at z = 3.25 m visits both 0.5 m and coarser
tracer cells. Removing the soot source leaves the series carrier inventory
identical each tick. At a resolved 0.5 to 1 m interface a separate
one-step probe compares the measured mixing term with the temperature
difference across 1.5 half-metre transfers in series.

| Burner | Field | Arrival s | Peak depth | Depth integral s | Heat at 7.5 s J | Soot at 7.5 s mg | Cool s | Coarse s |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Stationary | Fixed | 2.90 | 0.010614 | 0.10865 | 59,666 | 12.454 | 15.55 | — |
| Stationary | Predictive | 2.40 | 0.010637 | 0.10992 | 59,116 | 12.382 | 16.20 | 15.55 |
| Stationary | Series | 2.45 | 0.010543 | 0.10988 | 58,901 | 12.280 | 16.65 | 16.05 |
| Moving | Fixed | 1.20 | 0.013915 | 0.12248 | 49,339 | 10.332 | 11.70 | — |
| Moving | Predictive | 1.00 | 0.013955 | 0.12456 | 49,123 | 10.307 | 12.05 | 12.55 |
| Moving | Series | 1.00 | 0.014144 | 0.12765 | 49,163 | 10.262 | 12.25 | 12.55 |

Cool and coarse times start at second exhaustion. Cool requires both
retained energy and soot below 5% of total input. Coarse records the
first return to 256 carrier cells for predictive, or the first loss of
half-metre cells in both series partitions. Residual tails differ
substantially. At 26 s the moving case retains 148, 395 and 410 J and
0.0254, 0.0753 and 0.0822 mg of soot in table order.

Local regression limits allow 0.50 s arrival difference, 1.50 s cooling
difference, 5% for optical peak and integral and 3% for both retained
amounts at 7.5 s. The late comparison allows 2% of the total dose.
These limits describe this fixture. They establish neither general
plume accuracy nor suitability of the series closure at larger scales.
