# Woodland clearing

A first playable Windows experiment for both game consumers. Open [Microvoxel](../microvoxel/Play.cmd) or [Traditional 3D](../traditional_3d/Play.cmd) from Explorer. Both use the same controls, simulation and input script. The grid cabin has a stepped roof. The triangle cabin has planar roof slopes. Trees and the stream use shared analytical boxes in both.

![Woodland clearing with the cabin open and fireplace lit](clearing.png)

## Try the cabin

1. Hold W until the door prompt appears. Press E and continue forward. Step clear of the threshold, turn to face the empty doorway and press E to close it.
2. Press C to block the flue and F to light the fire. Watch smoke accumulate for about 25 seconds. Press C again. Leave the door and window closed for a moment and watch the low intake supply air to the chimney.
3. Open the door with O. Tap `]` twice for a half-open window, then B to reverse the wind. Watch the signs of the door and window readings. Compare with calm conditions using G. Extinguish the fire and watch smoke clear.
4. Press Home to return outside. Use N for night and L to compare the lantern on and off. Press R to start rain. Look down into the bucket on the right. Walk farther right to the near bank of the stream.

| Input | Effect |
|---|---|
| WASD, left drag or arrow keys | Move, look |
| E | Interact with the indicated doorway, window opening, hearth, flue or lantern within 3.8 m |
| O / V | Slide door / toggle side window. Move clear of the doorway to close it. |
| `[` / `]` | Slide the window shut / open in quarter steps |
| B | Reverse the wind direction |
| F / C / L | Toggle fire / chimney damper / lantern |
| R / G / N | Toggle rain / wind / daylight |
| P / H | Pause simulation while walking / toggle overlay |
| Home / F12 / Esc | Return to starting viewpoint / save PPM beside executable / quit |

The shortcuts work remotely for experiments. E works through the empty space of an opening or on its trim. The bucket collects rain passively.

## Reading the draft

The HUD shows sash travel and measured clear area. The frame and grid rounding affect the area. Each signed reading in m³/s is the net flow at that opening. Positive means air enters the cabin. Negative means air leaves. **Air** counts all incoming air, including simultaneous inflow below and outflow above in a single opening. **Smoke** is a relative amount in the whole room.

## Scope

The [scene](scene.cpp) supplies four known passages to the [shared engine](../../src/README.md). A clear ray must pass through the full depth of a passage. The window pane blocks air even though it transmits light. The shaft runs through the roof and contains a physical damper. Its outlet elevation and the wall orientations are authored. The door and window each have lower and upper measurement bands.

The [clearing model](clearing.cpp) uses fixed 1/60 s steps. Wind pressure and buoyancy drive balanced exchange with one 75 m³ room. Flue outflow captures a fraction of newly emitted smoke before it mixes. Remaining smoke and heat leave with replacement airflow. Fire power, plume entrainment and the hot gas column are game approximations. Haze follows the visible path inside the room. The ceiling gradient, flames, chimney plume and moving stream are visual effects. The model cannot discover arbitrary passages, resolve separate smoke layers, or simulate local eddies, fire spread, breathing injury, tree shelter or downstream water flow yet.

Rain is a prescribed external supply at 1 mm/s for demonstration. A 0.125 m² collector receives 0.125 L/s and fills its 12 L capacity in 96 simulation seconds. Overflow accumulates separately. The water surface is a visual fill indicator. The demo has no persistence, multiplayer or editable terrain.

The [Vulkan compute renderer](../../src/preview.cpp) traces a temporary hierarchy over the display geometry into a 1024 × 576 buffer. Windows presents the readback and adds the HUD. The lighting and collision proxies are local to this demonstration. Device readback, full rebuilds when visible state changes and the fixed view size are experimental choices. The presentation shader does not decide gameplay hits.

See [test instructions](../../tests/README.md) for scripted playthroughs and [build instructions](../../README.md#build-and-play) for a clean checkout.
