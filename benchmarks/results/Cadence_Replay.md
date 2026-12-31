# Draft through a windbreak at Crown Pass

[Cadence replay](../../tests/cadence_replay.cpp) passed in Windows x64
Release on the generated wild survey for seed 3701 and both saved Terrain
sites. CTest covers generation. The executable also accepts the archive pair.

```powershell
ctest --test-dir build-wqland -R '^cadence_replay$' --output-on-failure
.\build-wqland\cadence_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

Downward survey rays and material samples locate the ground at (472, 1044)
and the shoulder at (468, 1048) m. The shoulder is at 110.25 m. Raising
the pass from 103.9375 to 107.9375 m reduces the required windbreak
height. Rounding the rise to half metres and leaving one air row above
the screen gives 3.5 m on generated ground and 2.5 m in both archives.
The temporary 4 m wide screen has grid or mesh panels matching the client.
The opening query confirms a closed face or a 62.5 mm by 500 mm slot.

These are local headless trials in a 6 × 4 × 6 m volume. The survey sets
the screen height. The remaining geometry, burner, wind and inputs belong
to the test. The Terrain snapshots are byte-identical after each trial.
No client saves contain the temporary rig or its atmospheric history.

## AIR-18 and AIR-19

For 28 steps of 50 ms the transport test introduces 0.01 g of soot in
still air, starts a 0.35 m/s wind, then reverses it and introduces another
0.01 g and a −60 J pulse on the far side. Indexed, lookup and event
transfers agree across all 1,152 cells and on exports. From each unmixed
transport step a separate six-face sum reconstructs local heat and soot
receipts, counting gross mixing once per face. It uses the screen
dimensions directly with diffusivities of 0.02 and 0.04 m²/s and the
respective 0.001 K and 0.000001 g/m³ deadbands. This checks mixing
independently while sharing the engine's carried inventory.

The sealed control has zero normal flow at the probe in both directions.
With the slot open, the two wind samples give +0.081016 and −0.081020 m³/s
on the generated site and +0.070928 and −0.070933 m³/s on each raised site.

Eight exhausted charges leave equal oxygen deficits in a cubic metre.
Moving the burners away permits one exact merge. Returning a refuelled
burner splits that block. It then moves across the screen to the adjacent
block. Every oxygen fraction, total deficit and fuel receipt agrees with
fixed storage to 1e−12 over 40 steps. Both use 0.00237508 kg of fuel.
Minimum oxygen fractions reach 0.201814 and 0.201760 respectively.
This covers zero-tolerance grouping. Approximate merges remain untested
at these sites.

## STEP-08 and STEP-09

After 12 closed ticks and the first accepted open tick, a paused pressure
checkpoint rejects the old panels and restores with the opening. Two
Walker sight lines sample soot through the slot and against the wall.
The observations differ and leave both checkpoints unchanged. The first
resumed flux matches uninterrupted execution exactly at 0.079954 m³/s
on generated ground and 0.069786 m³/s in each archive. Pressure histories
match for six more advances including that first one.

With ignition at 37 ms, the first appointment with at least 0.00001 g
of soot in the half-metre cell beyond the slot varies by rate.

| Site | 20 Hz | 12 Hz | 10 Hz |
| --- | ---: | ---: | ---: |
| Generated | 200 ms | 250 ms | 200 ms |
| Grid and mesh archives | 200 ms | 250 ms | 300 ms |

All rates consume 0.00245375 kg by 2 s, matching 1.25 g/s over the
lit interval. Every appointment closes energy, soot and missing oxygen
against sources and exports within 1e−6 J, 1e−10 g and 1e−11 m³.
The arrival samples are discrete. They give no substep crossing estimate.

## STEP-10 and STEP-11

A weak plume reaches a previously empty neighbour in the next metre
block. The sparse phase reports three cross-block transfers. Lighting
144 distributed charges in the same volume fills all 1,152 cells and
produces 15 dense indexed fallback steps. The hybrid and always-indexed
physical checkpoints agree after all 24 advances.

The draft comparison reverses wind immediately after a held step.
The next advance reports wind invalidation, performs a fresh projection
and reverses slot flow. Across 40 steps the 200 ms policy holds movement
29 times. A second 200 ms policy with a 0.2 K guard triggers 36 drift
refreshes and matches eager flux throughout the sampled plane.

| Site | Peak held error across plane (m³/s) | Peak held error at slot (m³/s) | Eager / held / guarded (µs per advance) |
| --- | ---: | ---: | ---: |
| Generated | 0.000408 | 0.000408 | 289 / 254 / 292 |
| Grid archive | 0.000683 | 0.000404 | 244 / 202 / 245 |
| Mesh archive | 0.000683 | 0.000404 | 202 / 152 / 197 |

Times average one interleaved run of complete combustion advances,
excluding external checks and survey loading. The two archives give
the same physical results with visibly different timings. These short
samples establish neither a reliable speedup nor a general draft bound.
