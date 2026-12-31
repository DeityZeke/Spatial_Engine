# One survey, two inclined cuts

31 December 2026 · [Integrated replay](../../tests/shaped_cut.cpp) · [Outcrop controls](Outcrop_Replay.md) · [Oriented facets](../../examples/sculpt.hpp) · [Chamber water](../../examples/chamber_water.hpp)

The trial restores a live survey, cuts the exposed outcrop and retains that cut while opening a water channel in the same V7 district. Both excavations use the survey's existing chisel, material receipts, surface projection and checkpoint. The first receipt survives the preparation of the chamber, a wet edit, reload during flow and reversal of the wet edit.

## GEO-12 · Exposed landmark

The crosshair at the outcrop landmark selected the half-metre cube starting at (−106, −4.5625, 629) m. An inclined stroke recovered **71.28126279 kg**. The measured solid–air interface inside the tool bounds changed from 0.2876135526 to 0.3429279517 m². The neighbouring face patch to the east retained its original vertices, material labels and area.

The replay triangulates the measured solid pieces by material and feeds their oriented faces to the G1 signed-volume integral in a local frame. The volume differences, converted with the geological material properties, agree with the recovered volume, mass and energy in each bed. The first stroke changed 48 B of the packed survey projection. An independent decoder applies its box and incline words to the uncut chart at 8,192 probes per half-metre test cube. Every probe agrees with the client's material query.

Restart preserved the projected words, interface vertices, material labels and recovered inventory. Returning the parcel on a separate branch reproduced the pristine surface and projection and left no stock. The main branch kept the excavation for the flow experiment.

## GEO-11 · Slope, contact and finite spill

The chamber begins sealed with 5,000 kg of water in the room and 4,000 kg in reserve. Two branches cut the same half-metre socket in the separating wall. The incline exposes 0.35355339 m² of sloping rock. The survey reports a triangular opening of 0.125 m², of which 0.03125 m² lies below the inspection stage. The corresponding rectangular opening measures 0.25 and 0.125 m².

Rays against the reconstructed interfaces hit at the same distance as the survey crosshair and the analytical slope. In the ordinary 3D view, the observer moved from the room into the cut. At four probe positions the movement command reached one engine pitch short of the inclined face and rejected a two-pitch move across it. The exposed landmark passed the same contact test before and after restart. These are tests of the survey's point movement and picking policy.

| Opening | New stock (kg) | Receiver after 2 s (kg) | Independent estimate (kg) |
|---|---:|---:|---:|
| Sealed | 0 | 0 | 0 |
| Inclined | 103.125 | 29.98207434 | 29.98207566 |
| Rectangular | 206.25 | 135.9234345 | 135.9234902 |

The receiving level stayed below the sill during the measured interval. With upstream head h above the sill, the reference uses the 4 m² room and a 0.25 m channel length on each side of the wall's centre. Water in the upstream channel adds h²/8 m³ for the incline or h/8 m³ for the rectangle. Integrating the width of each horizontal strip against the square root of its local head gives 4h⁵ᐟ²/15 for the incline and h³ᐟ²/3 for the rectangle. Multiplication by 0.43√(2 × 9.81) gives discharge in m³/s. The independent mass balance uses 600 Hz midpoint steps. It shares the prescribed hydraulic constants with the live 60 Hz solver.

The full survey saved after 37 ticks and resumed through tick 120. Both open branches reproduced the uninterrupted checkpoint byte for byte and retained the exposed landmark. The measured stock, fluid mass and sensible heat agreed through reload. Returning the socket parcel restored the original wall and packed projection. The receiving pool then held its mass for a further 60 ticks.

## Reproduction and limits

Build Release `shaped_cut_tests` with clearing enabled. CTest generates a seed 3701 survey. The additional run used LLVM MinGW Release and both 29,520 B Vulkan captures. All three inputs gave the same reported measurements.

```powershell
./build-wqwater/shaped_cut_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```

The evidence covers the V7 survey landmark, its 45° cutter and the finite vented chamber. G1 contributes oriented-facet measurement. The G1 procedural hill, G2 arch and G3 oak retain their separate providers. This replay does not mount them in Terrain, measure rigid-body impacts, run the GPU shader or establish flow over arbitrary sculpted surfaces.
