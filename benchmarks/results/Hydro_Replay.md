# Hydro replay at the Crown pass

[Hydro replay](../../tests/hydro_replay.cpp) passed on Windows x64 Release
for a generated wild seed 3701 survey and both saved Terrain captures.
The CTest invocation covers the generated control. The second command also
reads the two archived inputs.

```powershell
ctest --test-dir build-wqland -R '^hydro_replay$' --output-on-failure
.\build-wqland\hydro_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The experiment reads the current terrain facets around (472, 1044) m.
The highest point under a 12 × 13 m platform west of the pass sets the
deck at 113.0625 m. All 156 downward rays agree with the queried heights
and solid samples. The raised pass changes both the drop and the routed
pipe length. A temporary tank provides the warm water. The beam uses
its own standard charge. The survey remains byte-identical throughout.
There is no transfer from the Crown lake or persistence of this apparatus
inside the Terrain save.

## WATER-06 · Waterline and pressure

The S-07 tank has five successive metre layers with free areas of 20,
40, 80, 100 and 120 m². Filling the first two and half the third accounts
for 100 m³ of 40 °C water and a 2.5 m waterline. The 360 m³ capacity,
dry and excluded samples and gauge pressures agree with the independent
stepped section at 2,400 sample points. Bottom pressure is 24,525 Pa.

The fixture projects the accepted level into grid or triangle scene
geometry. A 96 × 40 CPU orthographic material ID image from the open
side matches every expected pixel, including 640 wet pixels. Top and
bottom rays at 120 cell centres reconstruct 100 m³. This covers headless
visibility. In-game water shading and Vulkan frame output remain untested.

## WATER-07 · Redirecting the pour

A 12 kg transfer from the tank feeds a 1.5 m release over an 8 × 8 tray
with 0.25 m pitch. After six release ticks the aim changes from the low
bed to a ledge 2 mm below the rim. The test reloads SPL1 with both
destinations still in flight, then predicts impacts from each packet's
age, gravity and the pre-step water level. The later stream first hits
the ledge at tick 26, ahead of the original stream at tick 34.

All 12 kg and 2,006,400 J land. The overflow owns 4.174015 kg and the bed
retains 7.825985 kg. For all 180 ticks the wet frontier gives exactly the
same checkpoint as a full sweep. It checks 5,385 tiles against 11,520.
The test also balances heat added to the bed and overflow at each tick.

## WATER-08 · A pond with a lower sump

The first 4 kg settles in four low squares. Lowering two by 5 cm drains
the other row completely into the sump. The trial saves at this quiet
point, restores the detailed field, requalifies it and transfers another
4 kg from the tank. All four squares refill. A final bed edit wets a
fifth square on the first detailed step. This is internal drainage.
External withdrawal through an outlet remains untested.

The sums of absolute mass corrections at those three rests are 8.590,
5.130 and 8.472 g. Exact per-tile floors, masses, energies and checkpoint
bytes match an always-detailed full sweep, including the first step after
each change. Lowering only one corner in a separate control leaves a
wet trace. The compact representation rejects that boundary without
changing the detailed checkpoint. A second feed into an occupied supply
also fails without changing either owner.

## WATER-09 · Head reversal ahead of the temperature front

The tank surrenders a final 12 kg, leaving 99,968 kg. The other regulated
end has 8 kg at 12 °C. A primed 16 mm bore rises to clear the surveyed
facets, runs 17 m across and descends to a port 0.25 m above the pass.
The test fixes the pressure bias from the post-withdrawal free surface
and port elevations. It restores the warm and cold segments before
reversal, retraces the displacement and then runs forward through the
temperature front. Times below are ticks at 60 Hz from the start of
each forward leg.

| Survey | Pass m | Head m | Bore kg | First reversal | First warm receipt on final leg |
|---|---:|---:|---:|---:|---:|
| Generated | 103.9375 | 11.3746 | 5.705052 | 114 | 287 |
| Grid and mesh | 107.9375 | 7.3746 | 4.900804 | 122 | 306 |

Discharge starts on tick one. The independent calculation uses an
effective area of 0.00008 m² and the square root of twice gravity times
head. Cumulative displacement predicts each mixed or uniform receipt.
After backing out, both end inventories and the cold prime recover.
The bore is counted once. A short collector rejects rupture, an adequate
one receives one warm boreful, and a repeat rupture fails. This trial
assumes regulated head and instantaneous pressure response.

## WATER-10 · A tipping beam

LeverLab's guided water kit starts at +0.03 rad. A shut control holds
that angle. Opening the connection tips the beam to +0.25 rad and
transfers the 4 kg moving charge left. Applying −40 N m at the axle
reverses flow and leaves the charge on the right at −0.25 rad. The
renderable vessel surfaces agree with the moving pins and column
volumes at the initial and two resting poses. Two checkpoint restarts
and refused oversized steps preserve an uninterrupted 480-step trace.

The test computes potential from world elevations of the guided loads
and liquid column centres, kinetic energy from the beam inertia and
vertical carriage speeds, and hydraulic loss by integrating the changing
head at fixed pins before each rotation. Axle work is 20 J. Stop losses
are 8.103169 J and hydraulic losses 18.093736 J. Mechanical energy falls
by 6.196905 J, closing within 10⁻⁷ J at every step. The prime contributes
to total liquid and sensible heat only. Moving hose inertia, sloshing
and conversion of mechanical losses into liquid heat remain outside
the guided model.
