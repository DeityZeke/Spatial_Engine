# A damaged stove on saved terrain

31 December 2026 · [Replay](../../tests/stove_replay.cpp) · [Cast iron asset](../../examples/Cast_iron_stove.mvx) · [Traversal controls](SX_Ray.md) · [Yard](../../games/clearing/README.md)

`stove_replay_tests` accepts optional paths to [Crown survey saves](WQ7_Replay.md). A fresh survey and the Microvoxel and Traditional 3D captures produced the same counts. This is a headless observation trial combining existing yard pages with a saved terrain branch. The stove population is a reproducible fixture, with each base above a three-metre square of accepted ground. No game world gains a new building or persistent stove inventory.

## Known and unavailable

At the actual ore camera an exact grid face and a coincident box compete for the same copper hit. The lower ID wins. Hiding a metre in front preserves the known distance but marks the result incomplete. Withholding a cell behind leaves it complete. These GEO-01 probes exercise the signed terrain and scene queries separately. They do not add incomplete results to the crosshair API.

## GEO-08 and VIEW-05

Of 100 placements sharing a 4,094,360-byte packed library, a radius-12 cut changes placement 45. Its sole private native allocation takes 12,072 bytes. A 6,212-byte damage record becomes 6,252 bytes with the local binding and checksum. The wrong host checkpoint is refused. After leaving, eviction releases all private bytes. Reloading the saved host and local record reproduces the same allocation size, the deeper pick and all 99 untouched neighbours. These are CPU allocation records for native display. They exclude graphics driver allocations and asynchronous retirement.

## SP-12

The cut reduces occupied source cells from 843,241 to 839,772. Test a 256 × 256 parallel ray image through the edited model, with eight rays meeting missing cells immediately on entry. The ordered grid walk, 16³ block directory and ranked mask traversal each return 23,531 known hits, eight unknown and 41,997 clear lanes. All known distances agree with the Yard's independent native plane reader within 0.0001 cell. Of the available lanes, 382 change depth versus the original stove. Each ranked 4 × 4 packet also agrees exactly with its individual rays. This uses the native whole-cell gouge. The supplemental clip lists of curved cuts would require another decoder.
