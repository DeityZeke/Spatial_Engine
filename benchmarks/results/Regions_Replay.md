# Regional replay, coarse fallback and arch wind

30 December 2026 · WQ6 · [Results](Regions.md) · [Checks](../../tests/watershed_replay.cpp) · [View and wind trials](../../tests/region_views.cpp)

## Client saves

Start fresh Terrain on the default profile and seed. Pause with **P**, visit with **J**, open **F**, advance **O** eight times, then press **F5**. Run `watershed_replay_tests.exe` with the paths of the resulting grid.srv and mesh.srv, in that order. CTest runs internal SRVA and SRVB cases.

The test aligns pre-pause dry ticks, restores each save and compares its reserialization. It checks the spring against an independently advanced resident control. It cuts the pass wet, rejects duplicate cuts and obstructed repairs, publishes the bed, then takes one observer west and releases the decoded terrain cache. After 7,203 ticks it resumes between sweeps, returns east, checks the restored projection, repairs the pass and advances another 7,200 ticks. The eastern records agree byte for byte. Recovery also clears previously projected water.

| Source | Save bytes | Final reserve m³ | Result |
|---|---:|---:|---|
| SRVA contiguous control | 4,512 | 1,620 | Match |
| SRVB internal | 4,516 | 1,620 | Match |
| Microvoxel SRVB | 4,516 | 1,620 | Match |
| Traditional 3D SRVB | 4,516 | 1,620 | Match |

SRVB adds the frozen shaping profile ID. The geometry seed, ordered grading edits, original terrain stamp, water inventories, supply and six-tick phase support reconstruction. Packed wet records keep their original triangle IDs regardless of page addresses. The suspension mask shares the operating flags word. Work queues and previous step statistics are transient. [Wet state after loading](regions/grid-resumeFinal6.jpg).

The two Vulkan clients also ran the atlas, mountain tour, water advance, wet cut, recovery and reload. Traditional 3D ran alternative seeds and presets, then loaded the saved default. The counts after load now come from the wet inventory. The seam counter appears after the next sweep.

## RW-54 · Retained presentation window

The CPU trial visits six locations including single-axis motion, diagonal motion, reversal, a jump and return. A 256 m square uses 64 slots of 32 m each. The 4 m samples wrap by absolute tile address modulo eight. The full address must match before display. After only three tiles have been prepared, missing slots use the published 16 m lattice. Every point is checked against the appropriate source during partial and full coverage. All this happens without changing physical records.

| Work | Full window | Reuse |
|---|---:|---:|
| Tiles prepared over the path | 384 | 230 |
| Fine samples prepared | 24,576 | 14,720 |

The tile array occupied 33,280 bytes. An additional 25 cm cut on a coarse sample survived explicit tile invalidation, fallback, retirement and fine refresh. This measures preparation work only. Fallback still has the complete station packet. The trial does not yet track off-lattice edits in coarse summaries, automatically invalidate from the journal, switch GPU representations or handle volumetric horizons. See the [research references](../../docs/research/Comparative_Research_Register.md#terrain-generator-and-far-view).

## Independent dry wind

The existing [TerrainAir](../../game/terrain/terrain_air.cpp) solver sampled a 36 × 20 × 44 m window at the generated north arch. A 6 m/s horizontal drive was held for 35 s, saved, restored and reversed for 35 s. Only sky-qualified boundary faces can exchange air. The cutoff into the deeper cave is closed. Sampling left both the atmosphere and geology checkpoints unchanged. All sampled velocities reversed within 10⁻⁸ m/s.

| Seed | Covered air probes at Y 94.5 m | Peak speed there m/s | Peak across sampled air m/s |
|---|---:|---:|---:|
| 3701 | 53 | 2.050 | 7.215 |
| 7793 | 73 | 1.762 | 7.016 |
| 9187 | 56 | 1.754 | 6.518 |

The largest unit projection residual was below 4.84 × 10⁻¹³ m³/s. This headless result demonstrates local wind under overhead rock. It leaves the two portals, side gallery and shaft as a coupled pressure test for later. There is no live water or heat coupling here.
