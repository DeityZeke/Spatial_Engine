# C3i · Reproduction and raw results

1 January 2027 · Windows x64 · Ryzen 7 7800X3D · RTX 4070 Ti SUPER · Release · Spatial Engine 0.1.5:0 · [Consolidation report](../../../docs/Consolidation_Report.md#c3i)

## Checks

| Run | Result and boundary |
| --- | --- |
| [Release](final-tests.txt) | 248/248 with game and server |
| [Engine only](engine-tests.txt) | 119/119 with SPATIAL_CLEARING and SPATIAL_PREVIEW disabled |
| [Debug](debug-tests.txt) | 9/9 focused checks with the Vulkan client disabled |
| [Frozen archives](snapshot.txt) | Full manifest verification including the supplement |
| [Maker](maker/README.md) | Real Win32 brush, save and reopen operations. [Seven import formats](maker/formats.csv) match for the common fixture. |
| [Mutable owner](scene/README.md) | Sparse versus complete detachment, accounting, paired stoves, allocation rejection and restart |
| [Session](materials.txt) | Same-revision race, interrupted handoff, paused step, rejected records, observation and combined play. A fresh non-Studio authority resumed both deliveries, both falls and the working mill. |
| [World extents](extents/README.md) | Generic geology and the current application limits |

The initial network test still expected four rejections after the new material mismatch was added. Both counters now check all five bad peers. The session test reads the joining player's first publication before issuing a visit. A restart check caught an overly strict assumption about workshop records. An unchanged workshop can omit its record. Restore reconstructs it and requires an available foundation for the material scene.

## Visible play

The [driver](../../../tests/RiverMills.ps1) controls visible release windows using ordinary mouse, menu and key input. [Workshop path](../../../tests/WorkshopObjects.ps1) and [Studio path](../../../tests/ObjectStudio.ps1) collect F12 readbacks and receipts. The pictures here are half-size presentations of those readbacks. Testing and visual inspection were performed by Codex. Owner usability review remains open.

| Route | Receipts | Inspected evidence |
| --- | --- | --- |
| Embedded grid | [Player](world/embedded.txt) | [Before](world/original.png), [edited](world/cut.png), [sibling](world/item-602.png), [rack](world/rack.png), [settled](world/settled.png), [mug](world/item-603.png), [cut mug](world/mugCut.png), [flower](world/item-604.png) |
| Listen, traditional | [Host](world/listen-owner.txt), [guest](world/listen-guest.txt), [return](world/listen-returning.txt) | Depart with the host holding the parcel, reconnect to the live world and check both players after reload. |
| Dedicated grid | [Host process](world/server.txt), [operator](world/dedicated-owner.txt), [guest](world/dedicated-guest.txt), [return](world/dedicated-returning.txt) | [Rejoined during carriage](world/rejoined.png), [second generation](world/restored.png). One reload reported 404.658 ms. |
| Studio | [Trace](world/studio.txt), [draft](world/draft.plan) | [Move and rotate](world/studio-adjusted.png), [reload duplicate](world/studio-duplicate.png), [cut #605](world/studio-cut.png), [refuse overlap or overhang](world/studio-refused.png), [turn stove](world/studio-stove.png), [cut iron](world/studio-stoveCut.png) |

[Mill regression](RiverMills-gui.txt) exercised listen and traditional rendering, a returning player, delivery and reload. [Workshop regression](Workshop-gui.txt) covered harvesting, construction, sawing, combustion, water and restart. [Calibration and motion](SizeComparison-gui.txt) covered the historical display and both directions of walking. Raw confirmations moved on 34 of 98 steady intervals and the displayed camera moved on all 98.

## Costs and limits

Two short 1080p sweeps turned the camera in the same directions with the workshop, nearby forest and terrain visible. The [original](world/original.csv) and [cut](world/cut.csv) files include the initial sample. The statistics below use rows with scene_reused equal to zero. Nearest ranks in ms are P50 / P95 / P99 / max. A draw and present CPU interval may overlap GPU work.

| Case | Redraws | GPU compute | Frame interval | Draw and present |
| --- | ---: | --- | --- | --- |
| Original | 168/169 | 9.04 / 10.11 / 10.48 / 10.56 | 17.05 / 17.44 / 17.83 / 18.31 | 1.36 / 1.65 / 1.90 / 1.97 |
| One cut | 170/171 | 9.11 / 10.13 / 10.67 / 10.94 | 16.92 / 17.48 / 17.61 / 17.65 | 1.27 / 1.53 / 1.65 / 1.66 |

Maximum working set across these passes was 594,567,168 bytes. The second sweep was warm. No timing difference here isolates the cost of one deletion. The 5–8 ms typical combined GPU target remains open. The calibration platform and overlapping mills have different traversal and shading costs.

The [two-player control](materials.txt) runs 360 ticks per case, publishing and applying every third tick. Median / P99 complete intervals were 0.2 / 1.5 µs at rest and 1.4 / 3.6 µs with one gate open and a second drop early in the interval. The independently exercised [mill, range and tap](combined.txt) interval measured 32.7 / 74.9 µs over 120 ticks. Median tick, publication and client application cost 29.6, 2.7 and 0.6 µs respectively. A 294.877 ms reload spent 286.297 ms on terrain. These are local in-process costs. They exclude TCP transport, draw time and player input. Publication tails, network traffic under high churn and long combined activity need further tests.

## Repeat

Build with the repository [tool setup](../../../Build.ps1), CMake Release and Ninja. Use a separate build directory for each configuration. Run each desktop case serially on an interactive Windows desktop. These checks create isolated save and capture directories under the supplied build.

```powershell
ctest --test-dir build-i --output-on-failure -j6
.\build-i\material_scene_tests.exe --profile
.\build-i\material_session_tests.exe
.\build-i\mill_session_tests.exe
.\tests\RiverMills.ps1 -Build build-i -Objects -Profile
.\tests\RiverMills.ps1 -Build build-i -Objects -Mode Studio
.\tests\RiverMills.ps1 -Build build-i -Objects -Mode Listen -Traditional
.\tests\RiverMills.ps1 -Build build-i -Objects -Mode Dedicated
.\tests\RiverMills.ps1 -Build build-i -Mode Listen -Traditional
.\tests\Workshop.ps1 -Build build-i -Mode Embedded
.\tests\SizeComparison.ps1 -Build build-i -Objects -Motion
```

The [maker](maker/README.md), [scene](scene/README.md) and [extent](extents/README.md) records give the other commands and workload definitions. Test directories are disposable. Keep the installed content, historical evidence, personal saves and recovery archives.
