# Hexadecimal spatial addressing

**Explored in isolation · 2026-12-26.** [Standalone benchmark](../../benchmarks/spatial_prefix.cpp) · [Protocol](../../benchmarks/README.md#spatial-prefix-experiment) · [Results](../../benchmarks/results/README.md#spatial-prefix-experiment). Engine integration and format selection remain deferred. See [aligned grid ownership](../Spatial_Addressing_and_Query_Contracts.md#2-aligned-grid-ownership) and [reference frames](../Spatial_Addressing_and_Query_Contracts.md#3-reference-frames-and-conversion).

**SX1 · 30 December 2026.** [Address mathematics and measured alternatives](../../benchmarks/results/SX_Address.md) · [checked helpers](../../engine/spatial/address_prefix.hpp). Sign 0 maps M to M. Sign 1 maps M to −1−M, including M = 0 at cell −1. Every pair has a unique cell. Using 63 magnitude bits yields the entire signed 64-bit range. Using 64 plus a separate sign extends the range to [−2⁶⁴, 2⁶⁴) and requires a 65-bit unsigned separation across the extrema. Keep that wider form in the experiment and check conversion before calling a signed provider. The existing signed worlds, queries and save formats retain their previous limits.

## A readable binary address

Consider fixed-point integer addresses for aligned supports in units of 2⁻¹⁰ m (1/1,024 m, or 0.9765625 mm). A hexadecimal digit groups four binary bits. Shifting an increment one digit left multiplies its length by 16. The underlying integer has the same value and storage cost in either notation.

| Address increment | Physical length |
| --- | ---: |
| `0x1` | 0.9765625 mm |
| `0x8` | 7.8125 mm (nominal 8 mm voxel) |
| `0x10` | 15.625 mm |
| `0x40` | 62.5 mm |
| `0x100` | 0.25 m |
| `0x200` | 0.5 m |
| `0x400` | 1 m |
| `0x1000` | 4 m |
| `0x4000` | 16 m |
| `0x10000` | 64 m |
| `0x100000` | 1,024 m |
| `0x1000000` | 16.384 km |

For the nonnegative coordinate `0x02A7B4C8` in an origin-aligned frame, clearing eight low bits gives `0x02A7B400`, the lower boundary of its 0.25 m interval. Clearing sixteen gives `0x02A70000`, the lower boundary of its 64 m interval. Keep every intermediate binary level. A four-bit display group might also suit an index. It imposes no branching factor.

## Direction and inherited prefixes

Deferred extensions, 2026-12-26. Compare three independent directional flags, one per axis, with signed integer indexing. Separate flags could preserve unsigned magnitude and identify eight octants. Count those bits in the complete representation. For cell ownership, a negative-direction magnitude zero could identify the interval [−1, 0) and positive-direction zero [0, 1) in address units. In general a negative magnitude index m maps to signed cell −m−1. Both share the same boundary point at the origin. Check floor, origin crossings, half-open boundaries and overflow at the largest magnitude.

Investigate 64-bit world, 48-bit domain, 32-bit regional and 16-bit local coordinates per axis, plus smaller sufficient offsets. A parent could supply common upper bits for aligned descendants at the existing 1/1,024 m increment. Compare sparse compressed radix paths, skipped levels and occupancy masks. Preserve arbitrary branching and sparse absence. Independently moving or rotated frames still require explicit transforms.

[R11g oxygen storage](../../benchmarks/results/README.md#independent-oxygen-storage) motivates testing shared addressing overhead. Its measurements establish no coordinate format. R11h changes no spatial addresses.

## Scope of the first experiment

Signed world indices provide the control. Each aligned parent supplies the upper bits of each axis. The leaf stores only 48, 32, 16 or 8 low bits. Masking operates on binary indices. Negative cells use mathematical floor, so the neighbours across zero are −1 and 0. The packed index tests all five widths and the independent static count test uses compressed paths with one, two or four bits per axis per branch. Hexadecimal display imposes no tree shape.

The measurements support investigating per-allocation selection. Directory and slack costs dominated widely separated points. Consider retaining a direct record until shared prefixes pay for their metadata. Keep separate octant flags, intermediate inherited widths inside a dynamic multilevel index, production geometry, [simulation authority](Simulation_Fidelity.md#when-a-summary-can-advance-the-world), procedural generation and changes of frame for future comparisons.

## Candidates and checks

- Compare spatial keys, parent lookup, local offsets, sparse directories, cache keys, serialization, procedural generation and debugging against existing dyadic keys and other packing schemes. Benchmark lookup, insertion, locality, memory, persistence and conversion with representative distributions.
- Keep domain, frame, support extent or per-axis levels and stable object identity separate. Compare signed 32-bit and 64-bit axes with region plus local offsets. Preserve mathematical floor at negative coordinates, half-open ownership, checked overflow and explicit exact, rounded or conservative conversions.
- Retain arbitrary per-axis dyadic resolution, moving local frames and finer point precision where needed. A nominal millimetre unit for an aligned support sets no query tolerance or physical simulation scale.
- Avoid allocating empty subdivisions or requiring a 4,096-child 3D radix tree. Preserve distinct implicit, absent and unavailable states. Choose representation, residency, property resolution, advancement cadence and physical authority independently.

A shared addressing convention could locate information at many scales while each provider retains its own storage and simulation resolution.
