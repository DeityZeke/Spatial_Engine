# G3 · Paying for the oak pages in use

28 December 2026 · [Source and population study](Sculpt_Population.md) · [G4 ownership](Oak_Stock.md) · [Earlier fixed budget](Sculpting_G3.md) · [Device trace](2026-12-28-oak-device.csv) · [Rejected mapped copy](2026-12-28-oak-mapped.csv)

The [yard](../../client/presentation/yard_view.inl) keeps the immutable oak source and sizes its editable tail in MiB increments. Direct traversal begins with 1 MiB of tail and can grow for additional private pages. Mesh publication reserves enough for the common indexed surface and resident changes. Returning to direct mode drops unused mesh capacity. High-water marks and holes in the page layout count toward required space. The old 96 MiB limit remains the ceiling.

| Single edited placement | Live tail data, B | Tail reserve, MiB | Actual buffer allocation, B | Tracked renderer total, B |
|---|---:|---:|---:|---:|
| Fixed, direct | 702,032 | 96 | 107,712,032 | 177,679,248 |
| Adaptive, direct | 702,032 | 1 | 8,097,312 | 78,064,528 |
| Adaptive, greedy mesh | 66,090,944 | 64 | 74,157,600 | 144,124,816 |

The direct case saves **95 MiB**. The clean and single-cove direct cases fit the same allocation. The GPU still holds the 7,048,728 B source. Allocation sizes include Vulkan rounding. Renderer totals exclude driver memory, CPU ownership and temporary overlap while two buffers live.

## Where the time went

The [Vulkan publisher](../../client/renderer/vulkan/preview.cpp) stages a replacement, waits for safe reuse, copies the required prefix, then accepts the store callback before publishing the new binding. It retires the previous allocation after success. The first version copied through a mapped CPU pointer. Reading the device buffer that way dominated switching. The selected implementation uses a GPU buffer copy with synchronization. Both versions relocate 7,048,728 B per switch in this sequence.

| Publication, ms | Microvoxel to mesh / to direct | Traditional 3D to mesh / to direct |
|---|---:|---:|
| Fixed reservation | 22.849 / 0.243 | 22.854 / 0.243 |
| Adaptive with mapped read | 568.250 / 176.093 | 419.803 / 177.166 |
| Adaptive with device copy | 116.165 / 26.319 | 116.200 / 26.061 |

One switch each way, Windows x64 Release, RTX 4070 Ti SUPER. The timer starts after generating the replacement pages. It includes synchronization and any store transaction during publication. It excludes mesh generation, drawing and subsequent presentation. The selected approach reduces steady memory, with a visible switch hitch and transient old plus new allocations. The fixed control remains useful for frequent switching. No claim of uninterrupted frame delivery or recovery from device loss.

## Reproduce and inspect

Launch [Tree](../../games/clearing/README.md#sculpted-objects) for each client with an isolated `SPATIAL_SAVE_DIR`. Run once with `SPATIAL_YARD_FIXED=1` and once with it unset in a fresh slot. Try **4 T H**, **V**, **B**, **B**, **H**, **Y**, **Z**. Capture the fixed and adaptive cove in the corresponding paths with **F12**. Use the executable's `Oak pages` output for the counters. The mapped comparison is a historical intermediate implementation. Each fixed versus adaptive pair matched pixel for pixel at 1920 × 1080 within its render mode.

| Held out | Returned |
|---|---|
| **Y** packs 375 g. **Z** refuses an incomplete return. ![Pending packet](ridge/packed.jpg) | Restart, **4 Y Z** to unpack and return. ![Original restored](ridge/returned.jpg) |

Both clients retained the packet on restart. Cutting a neighbouring tree left the original intact. Two cove overlays also exercised tail growth from 1 to 2 MiB and subsequent release. This is a nine-tree yard with independent edits. The [1,000-edit CPU stress test](Sculpt_Population.md) does not demonstrate 1,000 simultaneous rendered trees. The [shavings receipt](Oak_Stock.md) belongs to the placement and cannot yet supply a terrain construction.
