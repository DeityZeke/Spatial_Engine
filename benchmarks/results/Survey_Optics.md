# Looking at the same fire from two places

**VIEW-08 and VIEW-09** · [Desktop check](../../client/presentation/survey_optics.inl) · [Damper and ventilation controls](Smoke_Replay.md)

The test advances an ordinary shelter at the Red Basin station on the saved WQ7 survey. A stationary cabin checkpoint takes the state into the local frame of each client's clearing renderer. Each view compares the cabin record before and after drawing, including airborne smoke and pending emissions. Temporary test shelters have no writeback to Terrain. These images show the clearing set, with its earlier trees.

| Observer | Immediately after moving the iron | Two minutes later |
|---|---|---|
| Front | ![Iron glows on the rack](wq7/forge-iron1.jpg) | ![Cool iron](wq7/forge-cool1.jpg) |
| Side | ![Side view, same hot piece](wq7/forge-iron2.jpg) | ![Cool rack from the side](wq7/forge-cool2.jpg) |

The iron heated for 210 s with an open door and window. Extinguishing and moving the iron to the rack preserved its emitted colour. Temperature fell from 894.27 to 382.47 °C in Microvoxel and 894.28 to 382.48 °C in Traditional 3D. Front and side views lost strong red in 110,993 and 62,560 pixels respectively in the first client, 111,184 and 62,862 in the second. This counts red falling by more than 50 levels at pixels originally at least 61 levels above green. It includes indirect changes in the scene. It is a visibility check, not a calibration of temperature from colour.

| Open | Closed | Reopened |
|---|---|---|
| ![First pulse](wq7/forge-first.jpg) | ![Drifting gap](wq7/forge-pause.jpg) | ![Second pulse](wq7/forge-second.jpg) |

After 31 s with the damper shut, opening, closing and opening for 1.5 s each left young and old chimney parcels, none between 1.75 and 2.75 s. Close the damper and open both door and window. After 2 s the door drew 4.18 / 4.16 m³/s inward and the window discharged 4.35 / 4.33 m³/s.

| Door trail visible | Same instant, trails hidden |
|---|---|
| ![Inflow](wq7/forge-inflow.jpg) | ![No trail](wq7/forge-hidden.jpg) |

Toggling the display altered the blue channel by at least five levels in 2,341 / 2,338 pixels. Both source and displayed records remained byte-identical with either visibility setting. All 18 original 1920 × 1080 Vulkan frames were captured on a single RTX 4070 Ti SUPER. The smaller previews above are from Microvoxel.

```powershell
./build/microvoxel.exe --survey-optics build/wq7final/Terrain/grid.srv build/glow-grid
./build/traditional_3d.exe --survey-optics build/wq7final/Terrain/mesh.srv build/glow-mesh
```
