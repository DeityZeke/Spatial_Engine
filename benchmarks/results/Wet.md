# Shaped water in Red Basin

29 December 2026 · WQ1 following GEO2k · [Controls](../../games/clearing/README.md#terrain) · [Hydraulics and cost](Wet_CPU.md) · [World replay](Wet_Replay.md) · [Terrain sizes](../../docs/Terrain_Scales.md)

**Close the lower outlet and the upper one can run backwards.** The same repair displaces 62.5 L into each side when the lower opening is fully submerged. The narrow shaft rises farther than the wide room. No rule requests a reversal. The new levels drive it.

## Try the experiment

Start a fresh survey in either [Microvoxel](../../games/microvoxel/Terrain.cmd) or [Traditional 3D](../../games/traditional_3d/Terrain.cmd). Press **Page Down** to dig the [dry control](Space.md). Press **P** to pause, **F** to move 5,000 L from the tank into the room and **X** to cut the upper wedge. Press **N** for one step or **P** to run. The shaft is on the left.

| Room filled behind the intact wall | Five seconds into transfer |
|---|---|
| ![Room at 1.25 m and isolated dry shaft](wet/grid-filled.jpg) | ![Upper wedge feeding a shallow pool on the left](wet/grid-flowK.jpg) |

**C** looks out from the room. Return with **C**, pause and use **T** to look across the aperture. **Y X** cuts away the remaining triangle. **T** returns to the shaft view. Press **O** to make a separate lower outlet. The chevrons indicate direction at the current head. The liquid colour is clipped to the occupied side of each measured level in free space. The display has no simulated jets or independently moving particles.

![Looking from inside the room through the triangular opening](wet/grid-perspective.jpg)

| Partial opening before widening | Same water after widening |
|---|---|
| ![Wedge and sloping sill](wet/grid-sideK.jpg) | ![Widened rectangular throat](wet/mesh-enlarged.jpg) |

| Lower outlet added while paused | All three cuts restored from that state |
|---|---|
| ![Two openings and a lower sill](wet/mesh-lowK.jpg) | ![Solid wall separating the remaining pools](wet/mesh-separated.jpg) |

For the reversal, let both openings run until **Settled**. Press **P** then **R**. The shaft rises from 1.139 m to 1.306 m while the room rises to 1.154 m. The initial discharge becomes **−94.55 L/s**. Resume to send 52.083 L back through the upper opening. Press **R** twice more to return the wedge and seal the wall. **K** returns both pools to the tank and keeps the excavation.

| Equal levels before repair | The same water after plugging the lower opening |
|---|---|
| ![Both sides at rest](wet/mesh-equalWet.jpg) | ![Higher shaft feeding the room, with 125 L displaced](wet/mesh-reversed.jpg) |

### A repair that cannot fit

In a fresh chamber press **P F X F** to fill the room right into its half of the wedge. Press **R**. Placing the missing rock would displace 31.25 L from an already full room. Both inventories and the wall remain unchanged. Use **[** to drain the room and try again. As another control, leave the room full and press **U** twice while paused. Even with a higher surface in the shaft, the full room accepts no discharge. Drain some room water to start reverse flow.

| Rock return refused | Both sides full |
|---|---|
| ![The wall remains open and the HUD explains the rejected repair](wet/grid-blockedK.jpg) | ![Zero accepted flow despite unequal levels](wet/grid-saturated.jpg) |

## Why the measurements matter

The [shared geometry query](../../docs/Spatial_Addressing_and_Query_Contracts.md#submerged-connectivity) supplies clipped free parts, their actual common faces and the relation between height and storage. [ChamberWater](../../examples/chamber_water.cpp) owns finite liquid and certifies a specific pair of control volumes. Its wall bisector assigns each side a share of the opening. A dry connectivity test alone cannot tell how much liquid a particular pool can hold. An opening exactly at the surface has zero wet area.

The [model](../../docs/Environmental_and_Resource_Systems.md#water-through-a-shaped-wall) reuses the settled basin connectivity principle, the existing liquid parcel and hydraulic transfer law. G2 provides a comparison for the pressure integral. Measured polygon widths replace prescribed V-notch dimensions. At matched **1.25 m** depth the wedge exposes 0.03125 m² and passes 15.872 L/s. The rectangle exposes 0.125 m² and passes 79.361 L/s. The extra width is deepest where head is greatest. Holding the **mass** at 5,000 kg instead gives 15.569 and 75.781 L/s because the larger opening stores more water.

- [57,000 comparisons](../../tests/reachable.cpp) check retained volumes against direct clips in oblique cuts at 500, 62.5 and 7.8125 mm. The test bounds error by one billionth of the full free volume and inverse error by 0.1 nm in those fixtures. It also checks the survey curves at 513 elevations per opening state.
- [Fine controls](../../tests/space_flow.cpp) cut real 250, 62.5 and 7.8125 mm webs. The smallest wedge and box pass 0.484 and 2.422 mL/s initially at half aperture height. A closed web passes zero. These are continuity checks of the formula at small scales. Capillarity and viscosity could dominate an actual small opening.
- Over four seconds of ideal free discharge, halving the time step from 15 through 120 Hz reduced the depth error roughly fourfold per halving. At 60 Hz the rectangle differed by 1.22 µm and the wedge by 0.335 µm from their analytic curves.
- [Fifteen one-hour runs](Wet_CPU.md#one-simulated-hour-per-configuration) bound the measured mass and thermal drift. [Wet repairs](Wet_CPU.md#closing-a-wet-wall) include a refused overfill. The [world test](Wet_Replay.md) adds two real saves, seven full snapshots, interrupted residency and repeated repairs.

## Frame measurements

Vulkan, RTX 4070 Ti SUPER, 1920 × 1080, FIFO. [Microvoxel at a 60 FPS cap](wet/wet-basin-pace-grid-fifo-60.csv) and [Traditional 3D at 120](wet/wet-basin-pace-mesh-fifo-120.csv) each render the same excavated wedge. The room uses the same elevated camera in dry and wet passes. The sections use the same shaft slice. Each row averages two warm runs of 75 fixed ticks per client including normal frame pacing. P95 is the mean of two run percentiles. GPU values are pipeline timestamp intervals. Compare dry with wet **within** a column. The caps differ.

| Scene | Grid FPS | Grid p95 ms | Grid GPU ms | Mesh FPS | Mesh p95 ms | Mesh GPU ms |
|---|---:|---:|---:|---:|---:|---:|
| Dry section | 58.8 | 17.55 | 0.209 | 113.7 | 9.23 | 0.176 |
| Wet section | 58.9 | 17.56 | 0.274 | 113.7 | 9.23 | 0.231 |
| Wet section with HUD | 58.8 | 17.62 | 0.661 | 113.8 | 9.19 | 0.428 |
| Dry room | 58.9 | 17.57 | 10.884 | 93.0 | 11.42 | 9.805 |
| Wet room | 58.8 | 17.61 | 10.778 | 91.1 | 12.22 | 9.805 |

The mesh room fell short of 120 FPS even dry. The small differences in room GPU cost do not establish a speedup. The wet section added roughly 0.06 ms before enabling the HUD. Each run restored its wet snapshot before measuring. Both passes and both clients agreed on water checksums 1561725305, 2589926029 and 2571228450 for the three successive wet views. These are different intervals of one run. The CPU timings in [Wet_CPU](Wet_CPU.md) isolate geometry, advancement and staging. The frame trace includes other host work. Cold starts in the interactive test took 27.20 and 27.09 s, including 26.39 and 26.35 s creating the terrain compute pipeline. A later warm launch took about 0.7 s. Startup remains a separate issue.

```powershell
$env:SPATIAL_WET_STUDY='1'
$env:SPATIAL_STARTUP='1'
$env:SPATIAL_FPS='60'
.\build\microvoxel.exe --basin-study
$env:SPATIAL_FPS='120'
.\build\traditional_3d.exe --basin-study
```

## Decision

Keep the public curves and aperture law as a trial for two independently settled pools with known support. The [read-only comparison](../../docs/research/Comparative_Research_Register.md#experiment-status) informed the inventory boundary. Existing surface water, atmosphere and isolated controls remain available. The 2.5 m collar failed qualification, the accepted shaft stops at 2.25 m, and the chamber assumes equal air pressure even when sealed. It can hold water under a roof without simulating the trapped air. A wet repair still stages the full district and can refuse an edit that a more general solver could redistribute. The survey camera can enter water without swimming or buoyancy.

Next test a sloped pair with actual low routes, isolated pockets and a changing pinch point. Retain the current twin pools as a comparison. General pool discovery, air pressure coupling and river migration remain open.
