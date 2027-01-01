# GEO2e · What causes the teeth on the split mesa?

29 December 2026 · [Headless benchmark](../mesa.cpp) · [Measurements](fit/mesa.csv) · [Geography](Geography.md)

One measured cause is **joining two slopes too early**. On [the foreground tower](geography/gfMesa.jpg), a gentle skirt meets a steep wall. The [recipe](../../examples/red_basin.hpp) takes the higher of those two surfaces at each station. A triangle whose corners land on different slopes bridges their intersection with a single plane. The excess height changes as the intersection crosses successive triangles.

The two slopes meet continuously. Their derivatives can differ at the join. A numerical control keeps both heights at each station, interpolates each slope on the same triangle, then takes the higher result at the query point. That puts the break back inside the triangle. It keeps the pitch, diagonal and rounding precision unchanged.

## First-hit measurements

Maximum absolute vertical error along the authored **2.25 m** contour, in metres. The last column gives the largest absolute shift in Z of the playable chart's first contact along that contour.

| Face | Pitch | Current | Reverse diagonal | Separate slopes | Current Z shift |
| --- | ---: | ---: | ---: | ---: | ---: |
| West | 1 m | 1.171 | 0.771 | 0.523 | 0.629 |
| East | 1 m | 1.018 | 1.539 | 0.294 | 0.393 |
| West | ⅓ m | 0.415 | 0.202 | 0.042 | 0.195 |
| East | ⅓ m | 0.319 | 0.609 | 0.024 | 0.123 |
| Broad mesa | ⅓ m | 0.025 | 0.022 | — | 0.024 |

Reversing every diagonal helps the west face and hurts the east face. On the west face at ⅓ m, the vertical error spans **0.397 m**. Its successive rises and falls total **2.746 m** over the transect. Keeping the slopes separate reduces that range to **0.041 m** and total variation to **0.289 m**. At 4 m elevation, farther up the same wall, the current maximum error is already just **0.029 m**.

The error also moves the visible boundaries of inclined rock layers. Following the first above-zero limestone interface on the ⅓ m chart gives a maximum Z shift of **0.149 m** on the west face and **0.027 m** on the east face. The horizontal controls already show the ripple independent of any material boundary.

## Method and limits

The [Geography recipe](../../examples/formation.hpp) is **4**, first variant, initial dip. All transects are on the negative-Z owner. For 257 equally spaced X values per transect, scan Z from −13 to −6 m at 1/64 m spacing, require one resolved rising crossing of the author function, then bisect it. Probe the west face at X from 4 to 5.75 m, east from 6.75 to 8.5 m and the main mesa from −5 to −2 m. The three probe planes are Y = 2.25 m, Y = 4 m and Y = 2.45 + 0.125X + 0.0625Z m.

Each row compares 257 downward [Strata](../../game/terrain/strata.cpp) rays and 257 rays along the probe plane in increasing Z. Columns cross-check first hits. The tower control verifies both component formulas against the actual recipe at the crossing and all participating triangle corners. All candidates round heights to 1/1024 m. The CSV reports RMS, maximum absolute error, range and total variation of signed residuals in metres. The flipped and separate-slope columns evaluate heights only. Empty cells indicate that the two-slope control does not apply to the broad mesa.

Build with `cmake --build build --target mesa_bench` and run `.\build\mesa_bench.exe` to emit the CSV. This probes selected contours of one specimen. It leaves the playable geometry unchanged. The next comparison should retain extra planes only where slopes cross, then check neighbouring edges, clipping, edits, material volumes, storage and GPU cost before adopting that representation.
