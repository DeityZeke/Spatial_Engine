# Riverlands workshop range

[RiverWorkshop](river_workshop.cpp) owns the incoming timber receipt, site, access checks and command revision. [RiverHearth](river_hearth.cpp) owns the installed [cabin](clearing.cpp), [cut pattern](timber.cpp), [iron range](hearth.cpp) and [water kit](water_kit.cpp). One accepted beam feeds this site. There is no starter charge, spare rack, repeat delivery, station reset or replay horizon.

## Play

| Location | Controls | What to watch |
|---|---|---|
| 5, workshop yard | After recovering enough timber, press J once to deposit the beam. Use J again for each saw, split, take and load operation. | The beam shortens. A billet on the block becomes four quarters. Taking clears one bench position and loading fills a firebox position. |
| 6, range | I toggles ignition. K closes or opens the flue. M moves the sash. O toggles the door when clear. | Compare shaft flow, power, oxygen and temperature. A closed flue can leave ignition selected with zero burn. Open it again to restore draft. |
| 9, cistern | T moves the teal cup between the inside shelf and tap. Z opens or closes the gate. Move the filled cup back inside with T. | Open over an empty shelf for a miss. Leave the cup in place to see the finite capacity and overflow. |
| 6, range | F decants from the inside cup to the pan. U adds one of four measured 250 g doses from the existing range supply. | An empty cup, an absent cup or a full pan refuses decanting. Any excess stays in the cup. The dose control requires room for a whole dose. |

The beam is 0.75 × 0.125 × 0.125 m at 384 kg/m³. Three 1.5 kg billets yield twelve 375 g quarters and 75.6 MJ of chemical energy. Each bit in the bench, hand and fire masks denotes its original quarter. The first available piece moves first. Only the leading live charge can be partially consumed. Its full box remains until exhausted. The held quarter occupies one shared preparation slot. Ash and gaseous products follow the native 1% and 99% mass split and are derived from consumed wood. The smoke model tracks tracer separately.

At **5 J** a second recovered beam can wait on the rack during cutting or combustion. Another J after all twelve quarters are spent admits it to the saw. The stove retains heat, oxygen demand, emissions and time. Each complete beam adds 4.5 kg to the cumulative consumed mass. WRK2 retains a count against each original tree, plus the active and pending identities. RRH2 binds retired mass and quarter-litre imports to native cabin accounting. The [extended workshop run](../../tests/river_workshop.cpp) exercises a second ignition after a full burn. Longer repeated firing histories need separate thermal qualification.

The header starts at 4 kg. The open gate drains by head to a residual 0.6103515625 kg below the outlet. The cup holds about 0.916 kg. The straight stream indicates the current discharge path. The native tap tests interception and deposits or misses within the same step. Sill runoff has a separate finite travelling inventory. The pan accepts at most about 1.236 kg. Its cumulative exported mass includes surface evaporation as well as boiling. The header, four doses and ambient humidity are distinct initial or boundary supplies. The terrain reserve stays separate. Each [mill](River_mill.md) can supply a 250 mL flask of water at 12 °C. G at the cistern transfers the whole flask only when the existing tank has space. The tank cavity holds 6.103515625 kg. The shared reader checks imported mass against both mill debits and any outstanding flasks.

## Physical and persistence boundaries

- Before the first ignition, dose or gate opening, the installation holds its initial thermodynamic state. Geometry and cutting actions still commit immediately. Once activated the host advances it at 60 Hz through extinction, cooling, drainage and plume dispersion even without an observer. There is no automatic return to sleep.
- The host measures the aperture and firebox geometry from the grid cabin. The local obstacle field uses the same selected shell, range, trestle, hardware and received timber as the client. The demonstration lot's ground, trees and decorative sawdust are excluded. The fuel-free inlet suppresses the native uncut recipe until the authenticated deposit. Water levels and stream boxes are separate display geometry. The second cup can collect runoff in the model but has no separate published water level.
- This is a single two-layer shelter with a local outdoor parcel field, prescribed exterior composition, wind and dry weather. Shaft flow is positive inward in m³/s. Smoke is the residual tracer in the room, outdoor parcels and pending releases. The visible exhaust is an indicator of combustion and flow. The stove uses the historical range geometry with one of eight intake notches open. A wider inlet exceeded the moisture model's 100 °C room limit during an extended closed-cabin trial. The selected opening passed the sustained tests below. Those tests cover specific operating histories.
- Accepted edits stage a candidate, including any new collision geometry. Ordinary steps use the native transactional heat, air and water update. Near a possible quarter retirement the wrapper stages the step with its geometry change. Structural geometry is shared between edits. No step serializes accepted input history.
- RRH1 stores the delivery and activity flags, active tick count and checked native [cabin record](cabin_save.cpp). The native state includes pending plume work, cloud timing, solid inventories, water in transit, missed and overflow balances, and the pan's transferred water. Restore checks the fixed installation, ordered fuel inventory, cold state, hydraulic limits, clock, oxygen, burn heat and tracer balances. It rebuilds spatial indices and rebinds plume obstacles. The surrounding workshop record checks the source receipt. A local historical cabin save alone cannot establish a Riverlands timber receipt.

## Evidence

[Focused checks](../../tests/river_hearth.cpp) exercise MAT-06, HEAT-04, FIRE-01/02/05 and WATER-05 within the [capability inventory](../../docs/Capability_Inventory.md). They also cover a fixed range configuration, pan evaporation, cup capture and overflow. The checks compare a separate native cabin for 240 steps across window edits, integrate the gravity outlet independently, measure box volumes, reject forged and truncated records and compare byte-identical continuation after one branch is restored and observed. The normal test exhausts one quarter. The optional endurance run exhausts the entire beam dry and again with one dose.

```powershell
cmake --build build-c3g-fire --target river_hearth_tests -j 4
ctest --test-dir build-c3g-fire -R '^river_hearth$' --output-on-failure
.\build-c3g-fire\river_hearth_tests.exe --endurance
.\build-c3g-fire\river_hearth_tests.exe --profile
```

Release, headless LLVM MinGW Clang 23.1.8, Ryzen 7 7800X3D, 2027-01-01. The endurance test samples every 300 ticks after the first tick. Each row gives the first observed exhaustion and peak sampled mean temperature with door and window closed.

| Load | Exhausted by tick | Peak room °C | Water exported |
|---|---:|---:|---:|
| One quarter | 52,501 | 35.82 | 0 kg |
| Full beam | 488,701 | 71.47 | 0 kg |
| Full beam and one dose | 489,301 | 70.80 | 0.25 kg |

The owner profile uses 21 timed batches per path. Advancement uses 128 steps per batch from an active state after 511 steps. The wet path also opens the tap above a cup and charges the pan. The three advancement paths finish with identical checkpoint bytes. The extra copy made little difference here. Serializing before every step more than doubled cost. These local timings exclude networking, the surrounding authority, terrain and rendering.

| Path | Dry median µs | Wet median µs |
|---|---:|---:|
| Advance | 31.88 | 31.84 |
| Additional owner copy then advance | 31.83 | 32.13 |
| Checkpoint then advance | 74.25 | 74.42 |
| Read instruments | 3.28 | 3.26 |
| Reconstruct static geometry | 1,579 | 1,409 |
| Reconstruct water overlay | 0.053 | 0.116 |
| Save, 11,156 bytes | 42.12 | 42.09 |
| Restore with validation and indices | 4,660 | 4,333 |
