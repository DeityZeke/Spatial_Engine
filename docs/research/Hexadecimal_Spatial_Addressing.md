# Hexadecimal spatial addressing

**Deferred research candidate · 2026-12-26.** Revisit during spatial storage research or engine consolidation. No coordinate format, implementation or migration is selected. See [aligned grid ownership](../Spatial_Addressing_and_Query_Contracts.md#2-aligned-grid-ownership) and [reference frames](../Spatial_Addressing_and_Query_Contracts.md#3-reference-frames-and-conversion).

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

## Candidates and checks

- Compare spatial keys, parent lookup, local offsets, sparse directories, cache keys, serialization, procedural generation and debugging against existing dyadic keys and other packing schemes. Benchmark lookup, insertion, locality, memory, persistence and conversion with representative distributions.
- Keep domain, frame, support extent or per-axis levels and stable object identity separate. Compare signed 32-bit and 64-bit axes with region plus local offsets. Preserve mathematical floor at negative coordinates, half-open ownership, checked overflow and explicit exact, rounded or conservative conversions.
- Retain arbitrary per-axis dyadic resolution, moving local frames and finer point precision where needed. A nominal millimetre unit for an aligned support sets no query tolerance or physical simulation scale.
- Avoid allocating empty subdivisions or requiring a 4,096-child 3D radix tree. Preserve distinct implicit, absent and unavailable states. Choose representation, residency, property resolution, advancement cadence and physical authority independently.

A shared addressing convention could locate information at many scales while each provider retains its own storage and simulation resolution.
