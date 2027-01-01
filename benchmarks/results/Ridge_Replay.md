# I2c · One water history with two observers

28 December 2026 · [Flow and budgets](Ridge.md) · [Combined trace](2026-12-28-ridge-tour.csv) · [Client script](../../client/diagnostics/terrain_study.inl) · [Play](../../games/clearing/README.md#terrain)

Run `build\microvoxel.exe --reach-study` and `build\traditional_3d.exe --reach-study` separately after a Release build. Each writes a CSV and PPMs under `ridge-grid` or `ridge-mesh` by the executable. The combined file adds the client name. The images here are scaled client captures.

| Before | After |
|---|---|
| **Z F** · Fill the upper depression ![Initial fill](ridge/filled.jpg) | **Space** · Dig the main channel ![Open at 4 seconds](ridge/open.jpg) |
| **K** · Look up at the falling sheet ![Restart during flight](ridge/fall.jpg) | **Z Tab** · Raise a barrier at 4 s ![Backwater at 5.5 seconds](ridge/closed.jpg) |
| **Tab** again at 6 s, **O** at 16 s · Watch the natural sill ![Overtopping](ridge/overflow.jpg) | **X** at 19.5 s · Remove the sill ![Lowered sill](ridge/notch.jpg) |
| **R** at 21 s, **Z V** · Restore the sill and add another route ![Bypass](ridge/bypass.jpg) | **I** · Inspect the ledger in a separate live run ![Survey telemetry](ridge/ledger.jpg) |

## What the replay checks

Both clients run 24 simulated seconds at 60 Hz, with a separate uninterrupted owner receiving the same physical commands. They reload the complete terrain snapshot with water in flight at 1.5 s, visit a remote viewpoint from 7 to 9 s and return. Only the client changes views and restarts. On every logged draw the script requires **byte equality** of both GEO1 and WTR3 against that uninterrupted owner. This checks presentation independence and continuation using the same physical model. The [headless checks](../../tests/reach.cpp) separately exercise face rates, reversal, displacement, stale commands, corrupt records, residence, a second exit and longer runs.

The Microvoxel observer draws every six steps and Traditional 3D every nine. All 240 and 160 samples passed. The 80 common times agree on the water checksum and all printed inventories and rates. The last sample has approximately 4,085 kg above, 140 kg falling, 7,483 kg in the reach, 1,571 kg below and 5,721 kg west. The remaining 13,000 kg is in reserve. The branch here opens much later than the benchmark's divert case.

| Windows x64, 1920 × 1080, RTX 4070 Ti SUPER | GPU compute p50 / p95, ms | Draw through retirement p50 / p95, ms | Total uploaded B |
|---|---:|---:|---:|
| Microvoxel | 1.847 / 2.526 | 6.423 / 7.087 | 5,257,728 |
| Traditional 3D | 2.189 / 2.867 | 6.258 / 12.247 | 4,648,448 |

Single tours, nearest-rank samples. Both reported 35,396,160 tracked device bytes at the end. Capture draws, HUD, advancing the two owners and comparing their saves are outside these timings. View changes can upload as much as 1,647,104 B on one recorded frame. A different sample schedule changes totals. These numbers do not rank the clients or predict paced gameplay.

Also exercised both clients via keyboard including the dig, dam, diversion, save/load and balance views. The higher overview exposes the narrow trench and the landing camera shows the drop. After correcting the **0** shortcut, tested **Z F Space**, **T 0 F** and **T J F X** in each client. The hillside received its own 12 m³ fill and the twin pools exchanged water. A second run of all six tours passed. Every cascade observation retained the same time, viewpoint, water checksum, inventories and rates. One physical patch remains resident even when view pages are evicted. This does not exercise independent asynchronous loading of hydraulic owners, multiple simultaneous watersheds or shaped shorelines.
