# Replaying a cut through two pools

I2b · 28 December 2026 · [World driver](../../client/diagnostics/terrain_study.inl) · [300 observations](2026-12-28-twin-pools-tour.csv) · [Hydraulic controls](Twin_Pools.md)

**All 300 observed world states matched their unrendered counterparts byte for byte.** Both clients produced the same water checksums at the 60 ticks they observed in common. This checks independence from two presentation schedules. The separate [bed and flow tests](../../tests/twin_pools.cpp) address physical behaviour.

| Microvoxel · deeper landing | Traditional 3D · same landing |
|---|---|
| ![Water in flight](twin-pools/arrival.jpg) | ![Matching terrace and water](twin-pools/mesh.jpg) |

## One history, two observers

Each executable creates two surveys on the same seed. **O X J F X** deepens the landing, meters 6,000 kg into the north pool and cuts the divide. Both surveys advance 720 fixed steps at 60 Hz.

| Tick | Intervention |
|---:|---|
| 30 | With 244.417 kg airborne, the observed client pauses, opens the ledger and saves a wet snapshot in memory. Recover the water, restore from the snapshot, require identical bytes, resume. The control keeps its original state. |
| 180–240 | Leave the close view for the high camera and return. The control has no display or view cache. |
| 300 | Return the block to the first cut. The deeper landing remains. |
| 360 | Excavate the second pass. |
| 480 | Top up the south pool and withdraw up to 3,000 kg from the north. |
| 600 | Require a negative transfer rate at the divide. |
| 720 | Compare the final state after another two seconds. |

After each timed draw compare the complete GEO1 and WTR2 images against the corresponding control. The CSV retains the water checksum. Gallery captures are additional draws outside the timing series. [Survey tests](../../tests/terrain_view.cpp) also exercise the reticle, pause, site conflicts, dry and wet restores and recovery. A camera change can evict display data without suspending the water owner.

| Client | Observer interval | Draws | Upload B | GPU ms p50 / p95 / p99 / max | Draw through retire ms p50 / p95 / p99 / max |
|---|---:|---:|---:|---|---|
| Microvoxel | 4 ticks | 180 | 6,866,944 | 1.078 / 1.298 / 1.404 / 1.420 | 6.801 / 13.933 / 21.039 / 21.258 |
| Traditional 3D | 6 ticks | 120 | 6,236,160 | 1.077 / 1.299 / 1.458 / 1.539 | 6.769 / 20.328 / 20.670 / 27.191 |

One Windows Release pass at 1920 × 1080, nearest ranks. Draw and retire includes host and presentation waits. Physics, snapshot comparisons and image exports lie outside that interval. Run `build\microvoxel.exe --twin-pools-study` and `build\traditional_3d.exe --twin-pools-study` separately. Outputs land in `build/pools-grid` and `build/pools-mesh`. The combined file adds the client column to each water.csv.

## Removing a hydraulic region

The [owner](../../game/terrain/terrain_water.cpp) can separately unload the water, arrival rates and destination-owned packets for either side into a checked LAK1 payload. It retains the bed stencil and empty slots. Removing both releases dynamic rate and packet storage. This operation is separate from the camera test. A missing side suspends the connected patch. Advancing, global balance, snapshots, metering and edits must wait. The remaining side can still be inspected.

The test removes both halves in both orders during the fall, then tries both reload orders. Damaged, stale and duplicate returns fail. The owner validates the slot, geology revision, tick and payload identity before committing, restoring packet order on the last return. All four combinations match uninterrupted state immediately and after another 720 steps. The payload checksum detects accidental changes. Regional return requires its original live owner. Durable restart uses the complete survey image.

In the [headless runs](2026-12-28-twin-pools.csv) the deep landing and reload cases matched at all six checkpoints. The two payloads totalled 7,080 B. Median unload and return took 17.7 and 25.7 µs respectively. No asynchronous transport across a missing receiver, background catch-up or distributed persistence was exercised.
