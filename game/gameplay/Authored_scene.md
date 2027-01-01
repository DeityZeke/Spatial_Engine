# Place and inspect authored MVX objects

Open [Play.cmd](../../Play.cmd), enter Riverlands and press **0** for Size comparison. **O** advances to the next object. Aim at a surface to read the instance ID, file, palette label and total occupied volume of that palette entry in that object. Use the mouse to look and WASD to walk. The first stride from a worktop close-up starts on the clear front apron. Press **0** again to return.

The [installed plan](../content/objects/scene.txt) contains five instances of four definitions. Stools 501 and 505 share one cell map and face different directions. The mug and flower use the worktop. The stove stands on the floor. An instance ID belongs to this bay and persists through a reload of a matching plan.

## Author a draft

Save a full-object MVX1 from [Make Voxel Object](../../docs/Make_Voxel_Object.md) beside the intended plan. The [placement command](../../tools/place_object.cpp) accepts degrees. The saved text stores quarter turns. Run these commands in a development checkout with the executable built. The first command validates the current content. The next two create and inspect a separate draft using the same stool geometry.

```powershell
.\build-unified\place_object.exe --read game/content/objects/scene.txt
.\build-unified\place_object.exe --read game/content/objects/scene.txt --clone 501 506 6.9 -3 90 --save game/content/objects/draft.txt
.\build-unified\place_object.exe --read game/content/objects/draft.txt
```

Use `--add 507 my_object.mvx 5 -4 0` to place a different definition. Use `--move 507 6 -4 180` or `--remove 507` to revise a draft. A plan needs at least one instance. Include `--save` last to publish it. A failed validation leaves the destination unchanged.

To play a reviewed draft, use an isolated development copy and publish to `game/content/objects/scene.txt` in that copy. Keep earlier plans and matching MVX files for existing worlds. Restart the game and server with the same definition files and start a new world. The installed definitions load once per process. The local checkout takes precedence when launched from its root. A packaged copy uses `objects/scene.txt` and adjacent MVX files beside the executable. The runtime consumes native MVX without Blender.

## Placement limits

- An OBJECTS1 row holds ID, filename, X, Z and yaw. IDs range from 1 to 999999. Use a plain filename up to 80 ASCII characters with letters, digits, hyphens or underscores before `.mvx`. The plan admits 1–12 instances and 4096 chunks across distinct filenames. Each MVX is limited to 64 MiB on disk. The stricter [asset reader](../content/authored.cpp) checks shape, orientation, palette, scale and record structure.
- X and Z are the horizontal centre of occupied bounds in metres relative to the platform origin at world (4096, 0, 0). Positive yaw rotates +Z toward +X. The floor is at Y = −0.9 m. The bay spans X from 3.1 to 7.5, Z from −5.5 to 5.5 and ends at Y = 2 m. A centre above the counter at X from 3.5 to 6.5 and Z from 1 to 2.25 places the piece on top at Y = 0. The entire footprint must fit.
- The [admission operation](authored_scene.cpp) rejects touching or overlapping instance bounds, worktop conflicts and layouts without a checked approach. This conservative placement rule may reject interlocking shapes. The bottom of the occupied bounds rests on the selected plane. This checks fit and height only. Stability, support strength and disconnected parts are outside this test.

## Physical participation and persistence

The server uses the accepted frame and cell map for collision and checked inspection approaches. The client uses the same [query](authored_scene.hpp) for its aim label. A ray traverses populated and empty cells within the candidate bounds, clipping against the native rotated planes. The HUD reaches six metres. The counters and calibration samples limit the ray. Small decorative trim, counter legs and other players are outside the CPU occlusion test. A walker has a half-width of 0.25 m. The counter footprint is reserved. Authored cells block positive overlap with the body at the proposed step, with empty portions of cut cells passable.

[ConvexSpace](../../engine/geometry/space_query.hpp) measures each cut template once per orientation. Volumes are geometric cubic metres by definition-local palette index, including partial cells. Appearance variation leaves the material index unchanged. There is no inferred mass, working machinery, combustion, damage, runtime removal or transferable stock. Placed geometry stays fixed. A separate ID and pose per stool establishes shared definition reuse. Mutable detachment and live editing remain open.

[SRV1 version 5](../../server/application/shared_world.cpp) pins the ordered placements and exact referenced MVX bytes by a 64-bit content check. It stores that check after the physical clock. A mismatched check fails before replacing the running world. The earlier records lack this pin and see the currently installed static bay. Direct v1/v2 historical round trips retain their prior envelopes. Ordinary v3 and v4 loads migrate on save. The v3 workshop control can still exercise its old writer. [Wire 8](../../network/session/session_net.cpp) checks the same value at admission and in state messages. The trusted loopback application requires matching local content and provides no download or authentication.

## Evidence

The [scene test](../../tests/authored_scene.cpp) checks analytical wedge hits and misses, a turned cut that a full-cell collision test would wrongly block, separated supports, material volumes, changed definitions, malformed plans and repeated stoves. The [session test](../../tests/shared_session.cpp) checks each installed approach and walking clearance, rejected selections, forged but resealed content revisions, a reconstructed v4 envelope and TCP admission including mismatching content.

For the [headless Release sample](../../benchmarks/results/c3h-II/scene.csv), run `authored_scene_tests.exe --profile`. The reference stove and a pair of differently oriented copies each retained 8,142,848 bytes of cell words. Their instance and camera records used 128 and 256 bytes respectively. The shipped five retained 9,650,176 bytes of cell words and 640 bytes of instance and camera records. These counts exclude allocated container overhead, palettes, shared templates, scratch storage and rendering.

The shipped plan measured 13.50 ms median over 32 file admissions. Across 8192 angular probes the median was 0.2 µs and P99 was 1.5 µs. Across 8192 body tests straddling the front of each piece the median was 0.1 µs and P99 was 26.8 µs. The camera sweeps encounter different silhouettes and hit rates. These measurements do not isolate graphics, network cost or storage device latency.
