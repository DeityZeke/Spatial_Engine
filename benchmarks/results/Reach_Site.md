# Three natural terraces on seed 3701

I2c · 28 December 2026 · after `1038e82` · [Geology](../../game/generation/geology.cpp) · [Terrace probe](../../game/terrain/terrain_boundary.cpp) · [Earlier twin pools](Twin_Pools.md)

The selected site has **3 m of relief between the original floors**. A ridge separates the upper hollow from a pair of smaller hollows on a shared shelf. Emptying the upper terrace into the smaller hollow can raise it above the natural divide and fill the third hollow. This page records the dry geological survey. A terrace's one-layer capacity describes its first spill, regardless of how much water the player actually supplies.

## Reproduce the selection

1. Use an unedited `Geology(4000,384,3701)`. Query `surface(x,z)` at integer positions in the half-open square [−2000, 2000)². The offline search sampled all 16 million columns. Only the chosen local window is needed to repeat the checks below.
2. Search equal-height, face-connected flats of 12–160 m² with no lower neighbour. From their edges, look along a cardinal direction up to 24 m for a cut through high ground to a lower shelf. Allow a shelf up to 3 m below the upper floor. Flood the shelf and the hollows below it separately. Look for two distinct low components separated by a single sill cell. Reject any candidate whose wet area would run off the local map.
3. Confirm the three positions with `Terrace::inspect` and compare all interior cells. Each returned `closed`. In the 16 × 17 m rectangle below, every column was solid from y = 41 through the cell immediately under the reported surface. The lowest beds on the perimeter are at 47 m. Containment at higher heads needs its own check.

| Terrace | Probe (x, z) | Floor | First lip | Lip cells | Area | Interior (inclusive) |
|---|---|---:|---:|---:|---:|---|
| Upper | (−881, 16) | 48 m | 49 m | 17 | 19 m² | x = −884…−880 at z = 13…15, x = −883…−880 at z = 16 |
| Lower | (−881, 25) | 45 m | 46 m | 7 | 3 m² | (−880, 24), (−881, 25), (−880, 25) |
| Third | (−883, 25) | 45 m | 46 m | 14 | 10 m² | x = −887…−883 at z = 24…25 |

## Dry map

Columns run west to east from x = −892 through −877. Rows increase southward in +z. Each character covers 1 m². `A` marks 45 m, `.` marks 46 m and digits give metres above 46 m. The marker above the map identifies x = −881.

```text
               v
12  4444333233333344
13  4444333322222344
14  4443333322222344
15  3443333322222344
16  4444333332222344
17  4444333333333344
18  4444433333333444
19  4444433333344444
20  4444333333333344
21  4333322222333333
22  3222211111111223
23  2111.........112
24  1....AAAAA..A.12
25  1....AAAAA.AA.11
26  211...........11
27  222111...1111111
28  3332211112222211
```

## Excavation checks

On the centre line x = −881 from z = 17 through 24, the generated bed elevations are **49, 49, 50, 49, 49, 47, 46, 46 m**. A dry search probe lowered them to 48, 48, 47, 47, 47, 46, 46, 46 m by transferring ten 1 m³ parcels through `Geology::dig`. The upper terrace then had a path to lower ground. A possible branch from z = 21 west through (−882, 21), (−883, 21) and (−883, 22) down to 46 m took six more parcels. These are geometry probes, independent of the playable cut sequence.

At the divide, a separate removal of (−882, 45, 25) joined the two low terraces below the original spill height. The probe at (−881, 25) went from 3 to **14 m²** including the excavated cell. Returning the same parcel restored 3 m². Leaving the sill intact allows natural overflow at 46 m. Above that height the surrounding **36 m² shelf** can also get wet, so plugging a single gap alone cannot guarantee isolation at every water level.
