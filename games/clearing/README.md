# Woodland clearing

A first playable Windows experiment for both game consumers. Open [Microvoxel](../microvoxel/Play.cmd) or [Traditional 3D](../traditional_3d/Play.cmd) from Explorer. Both use the same controls, simulation and input script. The grid cabin has a stepped roof. The triangle cabin has planar roof slopes. Trees and the stream use shared analytical boxes in both.

![Woodland clearing with the cabin open and fireplace lit](clearing.png)

## Try the cabin

1. Hold W until the door prompt appears. Press E and continue forward. Once inside, press O to close the door. Look down at the hearth with the mouse or arrow keys.
2. Press C to block the flue and F to light the fire. Watch smoke accumulate for about 25 seconds. Open the flue and press O and V for cross-ventilation. Compare with calm conditions using G. Extinguish the fire and watch the smoke clear.
3. Press Home to return outside. Use N for night and L to compare the lantern on and off. Press R to start rain. Look down into the bucket on the right. Walk farther right to the near bank of the stream.

| Input | Effect |
|---|---|
| WASD, left drag or arrow keys | Move, look |
| E | Interact with the indicated door, window frame, hearth, flue or lantern within 3.8 m |
| O / V | Slide door / toggle side window. Move clear of the doorway to close it. |
| F / C / L | Toggle fire / chimney damper / lantern |
| R / G / N | Toggle rain / wind / daylight |
| P / H | Pause simulation while walking / toggle overlay |
| Home / F12 / Esc | Return to starting viewpoint / save PPM beside executable / quit |

The letter shortcuts work remotely for experiments. In an open aperture aim at the frame or the displaced panel. The bucket prompt identifies a passive collector. The HUD shows the cabin's temperature and volumetric air exchange, relative smoke quantity and captured litres.

## Scope

The [clearing model](clearing.cpp) uses fixed 1/60 s steps. A single mixed air volume loses heat and smoke through balanced exchange. Wind, open area and an approximate buoyancy term affect that rate. Fire injects heat and a tracer. These are intentionally exaggerated game inputs. The upper smoke layer, flames, chimney plume and moving stream are visual approximations. Openings use explicit states. The model cannot infer a flue from arbitrary construction or simulate local eddies, fire spread, breathing injury, tree shelter or downstream water flow yet.

Rain is a prescribed external supply at 1 mm/s for demonstration. A 0.125 m² collector receives 0.125 L/s and fills its 12 L capacity in 96 simulation seconds. Overflow accumulates separately. The water surface is a visual fill indicator. The demo has no persistence, multiplayer or editable terrain.

The [Vulkan compute renderer](../../src/preview.cpp) traces a temporary hierarchy over the display geometry into a 1024 × 576 buffer. Windows presents the readback and adds the HUD. The lighting and collision proxies are local to this demonstration. Device readback, full rebuilds when visible state changes and the fixed view size are experimental choices. The presentation shader does not decide gameplay hits.

See [test instructions](../../tests/README.md) for scripted playthroughs and [build instructions](../../README.md#build-and-play) for a clean checkout.
