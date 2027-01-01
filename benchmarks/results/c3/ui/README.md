# C3 desktop lifecycle

On 31 December 2026, the Windows Release client ran on a GeForce RTX 4070 Ti SUPER with Vulkan FIFO presentation. [Menu.ps1](../../../../tests/Menu.ps1) sent input to its windows and waited for client events. The full grid run and the smaller traditional geometry run each used a new directory for preferences, saves and captures. Both exited with code 0. See the [controls and reproduction commands](../../../../docs/Application_Lifecycle.md).

| Route | Observation |
|---|---|
| [Title](title.png) and [settings](settings.png) | Clicking Settings opened the correct page. Changing 60 to 90 fps wrote the client preference. The game reported a cap of 90 on entry. |
| [Connection form](connect.png) | Clicking Port accepted keyboard input. [Zero](invalid-port.png) stayed on the form. A loopback port held without a listener reached [session failure](failure.png) and returned to the menu. |
| [Private session](pause.png) | Loading an empty slot failed. Dig, restore and save succeeded. The physical step held steady across at least three server ticks with the menu open. |
| [Browser](browser.png) and [search](search.png) | Typing HYD03 found the shared and local trials. [SND03](sound-guide.png) showed the 180 s limit for the pan experiment. From the waterwheel, the browser reached Oak. Keys 3 and 4 reached the river and overlook. |
| [Grid events](desktop-events.txt) | The server accepted 137 visits and 296 trial operations. Each site ran and reset. Another 22 inputs exercised controls at 19 sites, including the heated panel transfer and packing oak shavings. The client completed all eight diagnostics, including [coverage masks](coverage.png), and opened 42 local comparisons. F12 wrote 180 frames at 1920 × 1080. |
| Return and restart | Returning from local comparisons restored the retained world. F9 loaded generation 2. Returning to the title and starting again produced a fresh generation 1. |
| Failure probes | Cancelling startup returned to the title. A four-byte invalid checkpoint and a missing shader each reached the error menu and allowed a graceful exit. The invalid file kept its original digest. |
| [Traditional geometry events](traditional-events.txt) | Repeated the basic flow through one station and one local heat scene. Saved and restored the mesh slot. The full catalogue and failure probes ran on grid only. |

A [repeat from the 28 runtime files](portable.txt) passed all 137 visits, 296 trial operations, eight diagnostics, 42 local comparisons and failure probes. The game produced 180 captures. The replay used a clean directory containing the two executable files, 23 shaders, forest.asl, the stove and the field lab reference. The search images are from that run.

Visual checks found eight stands obscured by foliage in the first 108 sites. After moving those locations we expanded the desktop check to all 137 sites and found three more with partially obscured dials. We used nearby tree positions and ground heights from the development world to choose new sites within 29 m of each original location. The [follow-up run](recheck-events.txt) showed clear dials at Crossing excavations, Retained peg crossings and Tap and receiver. It also exercised the waterwheel, forge and revised shavings readout. The `shared_stations`, `replay_station` and `geometry_sites` tests passed after the coordinate edits. Other world seeds and camera poses can still obscure the stand.

At Oak and shavings the first scoop removed 1.9530 L. Packing the 375 g packet left 0.3749 kg of loose wood. The [geometry tests](../../../../tests/geometry_sites.cpp) checked the summed mass, refusal to restore the packed wood, successful unpacking and restoration, and refusal to restore twice. The display now reads the validated inventory after each edit. It previously reintegrated clipped cells on every sample.

During a later run the test returned to the title after capturing Connect. The harness now explicitly selects Connect again before submitting, so a changed hover selection cannot redirect that step. Both profiles passed on repeat.

The event files retain selected lifecycle, first-frame, receipt, search and capture lines from standard output. The application can consume several receipts between displayed frames. The checks use command outcomes and rendered frames, with separate numerical tests for physical correctness. The menu captures use the client area of the game window. The [waterwheel image](wheel.png) is a half-size copy of an F12 frame.
