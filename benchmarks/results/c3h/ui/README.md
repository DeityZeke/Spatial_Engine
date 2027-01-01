# Riverlands mills on the Windows desktop

On 1 January 2027, [RiverMills.ps1](../../../../tests/RiverMills.ps1) exercised the visible Release game through Win32 input, published command receipts and F12 captures. Each run used a fresh save directory. Images below are 960 × 540 reductions of the 1920 × 1080 game frames. The runs used the same Vulkan terrain and installation shaders with both game profiles.

## Play a mill

1. Open **F10 → Riverlands → Watermill** or press **F1**. Mill 401 starts with 1,600 L upstream and 200 L in the receiver. **F2** cycles to [mill 402](second.png), which has a larger wheel, more water, a different heading and a heavier load. Bracket keys also select the first and next sites.
2. Face the wheel from the arrival point. Press **X** to change the gate command. Watch the lift, discharge, water in transit, rotor speed and work. **C** applies or releases the brake. **L** switches the independent shaft load. **V** connects or releases the gate rack. Connecting the rack removes the independent load. A travel stop can prevent engagement.
3. In an administrator session, press **P** to pause. **N** advances one world step. **F11** advances 60 world steps while paused. Use **F5** to save and **F9** to load. **H** hides the display for a [clear view](wheel.png). Use WASD, E/Q and mouse drag to [inspect the bearings and drive](oblique.png).
4. Close the gate and wait for the race to clear. Press **T** to take 250 mL from the receiver. Press **9** to visit the workshop cistern and **G** to [deliver the water](delivery.png). A player leaving with the flask returns it to the mill [for collection](waiting.png). A subsequent pickup of that flask leaves the receiver volume unchanged.

## Edit an installation

Launch [Studio.cmd](../../../../Studio.cmd) or pass `--studio`. Only this private test host accepts preview commands. Edits use the [same plan operations](../../../../game/gameplay/river_mill_author.cpp) as batch authoring. Each accepted preview creates a fresh test world and resets its physical state. Wait for the placement result before editing again.

- Use **Tab** to select another site, **Delete** to remove it, and **Insert** to duplicate the remaining site on a separate surveyed footprint. The panel [refuses to remove the last site](refused.png). This workflow supports one or two installations.
- Click a field's **−** or **+** button to adjust it. The up and down arrows select a field, and left and right change its value. X and Z use whole metres. The footing height follows the local terrain. Rotation uses quarter turns.
- **F7** saves the definition to `Studio/river-mills.aslw` under the save root. **F8** loads it. **Enter** restarts a preview. **F6** switches between editing and gameplay. F7 in gameplay remains the sound toggle. Gameplay checkpoints use the separate `Studio/test.srv` file.

The [Studio run](Studio.txt) selected and removed mill 402, rejected removal of the last site, and duplicated mill 401 as 403. A mouse click changed its radius from 0.74 to 0.75 m. The operator rotated it 90° and moved it one metre east. After saving this [two-site definition](studio.mills), deleting the new site, loading and selecting it again, the [reloaded editor](reloaded.png) showed the same identity, radius, position and heading. [Test mode](test.png) delivered 29.156 J after 85 active ticks. The studio file preserves initial conditions. The play checkpoint carries physical state.

## Shared play checks

| Run | Observed result |
|---|---|
| [Embedded, grid](Embedded.txt) | With the rack connected, independent load activation failed. After disconnecting the rack and restoring the load, 60 steps with the gate opening gave 74.611 L in transit, 5.297 rad/s and 9.279 J of work. The brake reduced speed to 2.550 rad/s over the next 60 steps. |
| [Listen host, traditional](Listen.txt) | The [guest](guest.png) opened the gate and both clients saw the same paused work, rotation and water in transit. The guest could collect water. A competing pickup failed. On guest exit the host recovered that flask without a second debit. |
| [Dedicated service, grid](Dedicated.txt) | Two loopback clients repeated the transfer. The host disconnected the gate drive from the shaft before operating the independent load. A returning guest saw the changed shaft angle before reload. Both clients saw the [restored site](restored.png) and the 4.250 kg cistern after reload. |

All three routes rejected collection with water in transit and refused a second delivery. They saved while the race contained water, advanced the world, loaded and compared all logged mill fields at capture precision. Both paired runs rejected guest advances and saves. Each text file groups log excerpts by process. `radius` is in mm, `yaw` in degrees, `angle` in mrad, `speed` in mrad/s and `work` in mJ. Suffix G denotes grams. When `visible=0` the detailed mill fields are placeholders. The cistern is read separately at the workshop.

## Frame study

The embedded grid run on a GeForce RTX 4070 Ti SUPER used Vulkan FIFO and the 60 Hz application cap. The [per-frame extract](frames.csv) retains every sample. The stopped and working sweeps started at the mill 401 bookmark with eight alternating 350 ms arrow holds. The working sweep opened the gate. Statistics use nearest-rank percentiles over rows with `scene_reused=0`.

| Sweep | Redraws / frames | GPU compute median / p95 | Frame interval median / p95 | Peak working set |
|---|---|---|---|---|
| Stopped | 169 / 171 | 7.84 / 9.71 ms | 17.06 / 17.52 ms | 219,234,304 B |
| Working | 170 / 172 | 8.00 / 9.09 ms | 17.06 / 17.55 ms | 219,279,360 B |

These short sweeps measure the full terrain view at one site. Camera timing and vegetation coverage vary with frame delivery. The data cannot isolate a mill-only rendering cost or support a general speed claim. The [size comparison motion check](../../../../tests/SizeComparison.ps1) also passed after the rendering changes. Each walking direction had 17 raw position changes and 49 displayed changes in 49 sampled intervals, with mean speeds of 2.414 and 2.405 m/s.

The [client projection](../../../../client/session/workshop_view.hpp) groups the [same local parts](../../../../game/gameplay/river_mill_parts.cpp) used for contact by fixed, rotor, output and gate motion. The [shader](../../../../client/renderer/shaders/mill.glsl) transforms rays into each published pose. Tank surfaces and side gauges use the current volumes. Race strips show a 16-bin occupancy mask and downstream flow. These strips have illustrative thickness and do not define water volume or collisions. The renderer selects the nearer installation in a distant overlap. This check covers the two widely separated sites, one desktop GPU and loopback networking.

## Repeat

Run serially from the repository root on an interactive Windows desktop. Use a build containing the matching game, service, shaders, forest data and `riverlands.mills`. These checks used `build-hui`. Omit `-Build` on the mill script to use `build-unified`.

```powershell
.\tests\RiverMills.ps1 -Build build-hui -Mode Embedded
.\tests\RiverMills.ps1 -Build build-hui -Mode Listen -Traditional
.\tests\RiverMills.ps1 -Build build-hui -Mode Dedicated
.\tests\RiverMills.ps1 -Build build-hui -Mode Studio
.\tests\RiverMills.ps1 -Build build-hui -Profile
.\tests\SizeComparison.ps1 -Build build-hui -Motion
```
