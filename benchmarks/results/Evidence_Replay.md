# SP-11 · Saved water and wind observations

[Replay](../../tests/evidence_replay.cpp) · [Local contract](../../engine/spatial/evidence.hpp) · [Earlier controls](SX1.md)

The bounded headless reader runs on a fresh wild survey and the two paused [Crown saves](WQ7_Replay.md). All three produced the following results. The game retains its immediate physical edits and its existing provider caches. The reader uses two optional observations with the same geological journal. It does not cache changing liquid levels or wind speeds.

| Event | Water bed reader | Dry gully reader |
|---|---|---|
| Open the channel | 8 of 272 floors changed. Old ticket refused | Same view retained. Pending work still valid |
| Excavate the vent | Same bed snapshot returned | Occupancy changed. Old ticket refused |
| Return blocked by the lantern | No geological revision | Open observation retained |
| Remove lantern and return roof | Same bed snapshot returned | Closed again. Retained reader still sees old opening |
| Reload at the same revision | Rebuild on the new lineage | Reject outstanding publication |
| Miss 66 changes with 32 retained | No reuse despite identical final beds | No pending claim |

The reader checks every certified liquid floor against the current geological surface and the air solver's velocity availability against the vent material. Its dependency includes entire affected bed columns and the gully's perimeter and sky. These checks cover a resident, serialized host. A missing atmospheric response is not a closed vent. A caller that releases it must invalidate the corresponding observation.

Run `evidence_replay_tests` alone or add the paths to the two Crown records. No per-tick gain is inferred from this correctness test.
