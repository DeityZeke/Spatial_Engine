# G4 · Owned shavings from a curved cut

28 December 2026 · after `1038e82` · [Oak gallery](Sculpting_G3.md) · [Ownership and save code](../../game/gameplay/yard.cpp) · [Player actions](../../client/presentation/yard_view.inl) · [Checks](../../tests/sculpt_oak.cpp)

## Try it

Launch [Tree in Microvoxel](../../games/microvoxel/README.md) or [Tree in Traditional 3D](../../games/traditional_3d/README.md). On a fresh oak press **4 T V** to cut a wide vertical cove. **Y** takes 375 g out of loose shavings and forms a packet. **Z** now refuses to fill the hole. Close and reopen the same client. **4** shows the saved cove and packet. **Y Z** unpacks the wood and returns the shavings to the original tree. **9** selects a different tree with its own balance. The HUD reports retained mass, loose mass, loose sensible heat, packet status and accepted revision.

## Ownership

The cut is the existing G3 intersection of half spaces. A partial cut contributes the difference between the original and remaining clipped solid. Recutting sums the current missing support once. A repeated identical cutter at the same centre gives no further stock or revision. Pressing **X** twice can advance through wood because the new ray hit can be deeper.

Each placement has one receipt keyed by the source fingerprint and yard ID in the client's save directory. It uses the engine's [Inventory](../../engine/materials/transfer.hpp) for retained timber and loose shavings. The [clearing timber](../../game/gameplay/timber.hpp) properties give 384 kg/m³, 1,500 J/(kg K) and a fixed 12 °C relative to a 0 °C heat reference. The eight visible colours describe one illustrative timber material. This experiment accepts no other substance. Distinct materials or independently heated shavings would need separate accounting.

The optional 250 × 125 × 31.25 mm packet is an immutable [MaterialAssembly](../../engine/materials/transfer.hpp) in its own local frame. It contains exactly 0.0009765625 m³ at the original bulk density, 0.375 kg, 562.5 J/K and 6,750 J sensible heat. Forming it debits the pool. It has a placement-local identity derived from placement and the accepting revision. Subsequent cuts leave its identity intact. Unpacking retires the packet and credits only that placement's pool. Earlier immutable handles remain valid as snapshots. The box describes the packed material only. It has no world pose, rendering, motion, heating, combustion or independent consumer in this trial.

**Z** makes a complete return from the tree's own unmodified pool. The program preserves the original shape by construction and assumes a reversible return without work. It rejects a missing share while a packet is held out. This is a laboratory return rule. The experiment does not model binding a pile of shavings back into living wood. It does not export stock to the terrain or cabin.

## Publication and saves

The yard stages changes to geometry and affected surface pages. Before publication the store checks the previous revision and geometry, verifies monotonic removal or an allowed return, validates the new geometry and packet capacity, then replaces one file. Only a successful replacement publishes the balance. Page eviction can discard display state while the accepted receipt survives. The owner is single-writer. No cross-file transaction, crash-durable power-loss proof or recovery after a graphics-device failure is claimed.

The version 3 oak envelope adds 32 bytes to the previous geometry save. It stores a format tag binding this timber policy, accepted revision, packet ID or zero, loose volume and checksum. Restart validates the enclosed source, placement, masks and planes. It recomputes the removed quantity and verifies the loose volume after subtracting any packet. Prior masks and G3 clipped cuts remain readable. On first load the missing timber of an old cut belongs to that placement as loose stock at revision 1. Repeated loads do not add it twice. The next accepted change writes version 3. Returning all wood leaves an empty geometry record with the new revision. The G2 tree, arch and stove retain their existing formats.

## CPU results

Use `cmake --build build --target sculpt_oak_tests` and `ctest --test-dir build -C Release -R "^sculpt_oak$" -V`. Three runs of the test on Windows x64 used the project LLVM MinGW compiler with C++20, `-O3 -DNDEBUG -static`, a separately compiled yard and the local Release libraries. Timing included other host activity. All three runs produced the same quantities.

| Step | Accepted result |
|---|---|
| Initial oak | 0.5921857399 m³ and 227.3993241 kg |
| 12-cell scoop from +Z, x = 0.005 m and y = 0.63 m | 0.001952967961 m³, 0.7499396971 kg loose, 33,512 B save |
| Pack, restart, then overlap with a 12-cell cove offset 40 mm in X | 0.005858647703 m³ removed, 1.874720718 kg loose and 0.375 kg packed. 1,022 partial cells became fully removed |
| Unpack, add a separate small cut, return and restart | Entire original inventory recovered. Empty stock and no packet at revision 6 |

The independently extracted oriented triangle volumes for the single and overlapping cuts differed from the volume integrated over edited cells by less than 0.000000001 m³. Comparisons to the ideal brush still show the [G3 tangent approximation](Sculpting_G3.md). The inventory follows the actual retained shape. The checks require source plus loose plus packed volume, mass, heat capacity and sensible energy to agree with initial values within `1e-12 × (1 + |initial|)` in their respective units.

| Trial | Measure initial source once, ms | Scoop transfer including save, ms |
|---|---:|---:|
| 1 | 424.57 | 10.87 |
| 2 | 459.82 | 19.08 |
| 3 | 417.43 | 11.85 |

Source measurement runs once per oak store across all placements, after authoring. The transfer timer starts with an already formed cut. It includes validation, cumulative volume integration, receipt construction and file replacement. It excludes aiming, brush work, HUD calculation, mesh updates and rendering. A large edit history can increase this cost. These measurements expose a startup cost and a reason to investigate cached per-block volume totals.

The tests also reject insufficient stock, stale revisions, a mismatched prior cut, unintended growth, an exhausted overlay budget, a blocked temporary path and a corrupted record. They check old mask and plane imports, the identity of the outstanding packet, a second placement, repeated edits, a snapshot held through unpacking and reload after full return.
