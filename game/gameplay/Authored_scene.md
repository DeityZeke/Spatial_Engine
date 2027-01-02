# Place and inspect authored MVX objects

## Catalogue and working geometry

[MaterialScene](material_scene.cpp) registers 71 definitions. Each entry retains a filename, measured bounds, focus, size, recipe, volume accounting and pin information. A filename index resolves authored plans. The runtime index remains the ordered manifest position. Append new definitions and preserve earlier filenames, bytes, bindings and densities. Persistent checkpoints validate the complete pinned prefix and all referenced indices. Reordering or replacing registered definitions needs a separate migration.

| Concern | Bound and owner |
| --- | --- |
| Available definitions | MATERIALS1, 4 MiB manifest, up to 65,535 rows. Registration reads and measures every source sequentially and releases temporary cells. Startup work still scales with source content. |
| Loaded cells | Physical owners, client preparation and temporary probes acquire shared immutable geometry by index. A cache of weak references permits release after the final consumer. Reload checks the admitted source pin again. |
| Active geometry | Up to 4,096 chunks across distinct definitions in a plan. Repeated placements share one source. A single definition must fit. |
| Placed and active objects | A room holds 16 display poses. A workshop has up to six independent physical owners. Unplaced definitions own no stock. |
| Published instances | The workshop interest and material view rules remain unchanged. No catalogue bytes ride on the poses. |
| Prepared and rendered | The client prepares native images only for distinct definitions in the current display set. Changing the set can require repacking. Fixed Vulkan capacity covers the largest eligible set of up to 6 or 16 definitions, subject to the chunk limit and per-file overhead. All submitted poses participate in ray tests. There is no new per-object visibility culling. |

[Household Studio](../../docs/Asset_Library.md#household-studio) uses the existing room layout and a private inspection camera. [Linen plan](../content/objects/linen.plan) exercises native material-bearing pieces. The game assigns cloth 260 kg/m³ as an initial stock value. Wicker uses plant stock. Static forms have no textile deformation or item functionality. [Tests and resource measurements](../../benchmarks/results/g1i/README.md)

## Geological materials

The [quarry plan](../content/objects/quarry.plan) places five unscaled assets on the existing supports. Like other native placements, cuts debit measured occupied volume. [Stone Studio](../../docs/Asset_Library.md#stone-studio) uses a separate local display and never issues physical claims. Geological definitions use these game densities in kg/m³. They are starting values for authored stock. Weathering, strength, fracture mechanics, loose grains and distribution remain open.

| Material key | Density | Material key | Density |
| --- | ---: | --- | ---: |
| granite | 2700 | basalt | 2950 |
| limestone | 2450 | sandstone | 2250 |
| slate | 2750 | obsidian | 2400 |
| marble | 2680 | quartz | 2650 |
| shale | 2480 | iron_ore | 4100 |
| clay | 1850 | sand | 1580 |

In [materials.txt](../content/objects/materials.txt), two accent paints can bind to the same stock. Moss uses plant, a stripe in redbed uses sand and a seam in mudrock uses clay. Pail and pickaxe use existing timber, iron and brass. Reordering a registered file breaks earlier pins.

The catalogue pin retains the first five material codes and reserves 5 for unused slots. New material codes start at 6 in the pin. When either receipt contains cloth, MAT3 writes two 18-element volume vectors. Mineral receipts without cloth use MAT2 with 17 entries each. Otherwise MAT1 retains five entries per vector. The reader validates all three formats against reconstructed removals, requiring omitted amounts to be zero. A new installation can read the [previous MAT1 record](../../tests/fixtures/shared/g1g.mat). Previous builds cannot open MAT3 or a new catalogue pin. The outer session and network versions stay unchanged. Peers must match catalogues.

## Room Studio

**S** opens the [attached grove](../../docs/Asset_Library.md#attached-grove) with a [shelf, bottle and hammer](../content/objects/canopy.plan). Use I, left bracket and right bracket in furniture mode to place them. The 16-piece room limit and ordinary live capacity are unchanged. The catalogue now has 71 entries including the [dish](../content/objects/dish.mvx) on /. A [private acceptance check](../../tests/WorkshopLibrary.ps1) registers 10,000 and rejects a missing binding on the final row.

**P** opens the [G1e orchard](../../docs/Asset_Library.md#orchard-additions) in furniture mode. The [pottery layout](../content/objects/pottery.plan) has 16 independent placements. **Z/X** select precise and hand-shaped jars, **M** sets a bench and **U** a cultivator. Plant mode uses those keys for size, comparison and isolation. **B** switches modes. Save each draft before loading a sample.

**G** opens the [G1d workshop garden](../../docs/Asset_Library.md). **B** switches between plant and object editing. In the room use **Q/W/E/Y** for chair, crate, mallet and caddy. The two drafts have independent save files.

Open [Studio.cmd](../../Studio.cmd), press **Page Down** and then **V**. **O** loads the [porch](../content/objects/porch.plan). **V** returns to Object Studio. **H** hides labels. **C** cycles overview, overhead, tabletop, selection and ground views. Hold **A/D** to orbit. **F2** compares [surface modes](../../docs/Material_Appearance.md), **K** compares two terrain bands, **J** toggles the first wax candle and **L** switches the ambient colour study. These are local preview controls. The light follows the wick at local height 37/128 m and affects nearby authored surfaces. It consumes no fuel. The flame has no occupied cells.

**Tab** selects an instance. Arrows move it 5 cm, **F** switches to 1 cm, **R** turns it, and **Delete** removes it. **Home** starts a new placement at centre, **Insert** copies to a new cursor. Move clear before placing. **1–9** and **0** place a favourite or replace the selection. **+/−** browses the library, **Enter** applies the choice. For a table object, start at centre, move above the clear area, then press **T** before placing. Remove dependent pieces first. **N** clears the temporary draft. **F7/F8** save and reopen `Studio/porch.room`. Use **O** to recover the packaged example.

[ROOM1](room_layout.hpp) records up to 16 rows with ID, catalogue filename, X/Z centimetres from the pad centre, quarter turn and support ID (zero for floor). Each edit rechecks the small draft, reusing immutable definitions. The protected pad, ceiling, 2 mm box separation, earlier floor trestle, inset and nine downward surface probes bound supported placements. Conservative boxes reject some valid interlocks. This is a private composition preview. There is no live inventory, body motion, multiplayer publication or general support solver. The physical workshop below remains separate. Opening a draft resets the wick. Camera, light and comparison overrides are transient.

## Working objects at the Riverlands workshop

In a fresh standard Riverlands world, press **Page Up** to visit the first workshop piece. **Page Down** cycles through the [installed plan](../content/objects/workshop.plan). The two stools initially share their geometry. Each has a different ID, orientation, inventory and cut history.

1. Aim at the first stool and press **Delete**. Check the cut count and the parcel mass. Visit the second stool and check its untouched surface and starting mass.
2. Press **5** to return to the yard, then **Home** to deposit the parcel. The rack holds the actual recovered materials. It cannot supply the saw’s uncut beam input.
3. Return to the edited piece. Press **P** to pause, **End** to retract its plinth and **N** to step the fall. Resume with **P**. A host can use **F5** and **F9** to save and restore the moving piece.
4. A parcel held at disconnection or restoration waits at its source. Visit and aim at that piece, then use **Insert** to claim it. One pending parcel is allowed across the workshop. If a cut makes the aim ray miss, revisit the piece to target remaining material.

### Placement and material bindings

The [G1b gallery](../../benchmarks/results/g1b/README.md) uses **B** in Object Studio. G1c appends twelve rows to those 24 in the same order, including the freestanding trestle and previous bowl under parts/. The default plan is unchanged. G1d adds seven more definitions for 43 total. G1e adds four for 47 total. A private test admits a 48th. Sanding is display metadata carried by the matching asset. Local cuts remain per-instance geometry edits. The dark stone sample uses ceramic for physical accounting and the table candle is decorative. Neither introduces a material class or heat source.

Open [Studio.cmd](../../Studio.cmd) and press **Page Down** in the mill editor. [Object Studio](../../client/session/object_studio.hpp) edits a separate draft. **Tab** selects a piece. Use the arrow keys to choose and change the asset, X, Z or yaw. **Insert** duplicates the definition with a new ID and **Delete** removes a draft placement. **F7** saves the draft under `Studio/workshop.plan`. **F8** reopens it. **Enter** replaces the private test world with a fresh preview. Use **F6** to play or return to the draft. In play the same keys act on real material, so duplicating a template cannot duplicate recovered stock.

Use **G** in the editor to [compare the two generations](../../docs/Application_Lifecycle.md#object-studio) or visit the arch and components. The default plan uses the modular pieces. The preserved static bay and older saves keep their own placements.

The [shared API](material_scene.hpp) provides `MaterialScene::defaults`, `validate`, `readPlan` and `savePlan`. Each WORKSHOP1 row gives an ID from 1 to 999999, a registered filename, X, Z and zero through three positive Y quarter turns. The [validator](material_scene.cpp) accepts one to six pieces on the protected workshop pad. Coordinates are metres relative to (−210, 75.25, −275). Bounds must fit X 2.90–4.45 and Z −4.70 to −0.85 with a top at most 2.75 m above the pad. Each piece has its own approach lane along X and needs at least 20 mm clearance in Z. The editor moves in 50 mm increments. Turn the stove 90° or 270° to fit the bay.

To add a full MVX1 definition, save it alongside [materials.txt](../content/objects/materials.txt) using a plain filename. Append a definition before the optional FOCUS1 section and increase the MATERIALS1 count. Keep older rows in order. FOCUS1 gives a count and optional per-file XYZ fractions within the placed bounds for camera targeting. It has no material effect. Each row gives the filename, the number of bindings and pairs of palette index and physical material key. Every used nonzero slot needs an explicit binding. See [catalogue and working geometry](#catalogue-and-working-geometry) for admission and active budgets. Restart both peers with the same reviewed content. Archive the previous content set first since changing any registered definition changes the compatibility check.

| Physical key | Density in kg/m³ | Scope |
|---|---:|---|
| timber | 384 | Existing [timber contract](timber.hpp) |
| iron | 7200 | Game recipe for cast iron |
| brass | 8500 | Game recipe for trim |
| ceramic | 2350 | Fired ceramic including inert red stove inserts |
| plant | 600 | Fixed decorative plant stock |

These are game inputs. Appearance variation, material names and RGB values cannot grant stock. Volume uses the actual native plane-clipped cell fraction times the cube of pitch. Each ID receives its initial supply once at admission. Source ID and ordered removed regions identify delivered stock. The last region of the pending source belongs to the carried or waiting parcel. All earlier parcels belong to the workshop rack. The rack is an inventory with no separate granular geometry, thermal simulation, crafting or combustion recipe.

### Physical limits and restart

A cut removes occupied whole cells in one aligned 8 × 8 × 8 region of definition space. Its extent is 62.5 mm at 128 cells/m or 31.25 mm at 256 cells/m. Each instance admits eight unique cuts. Empty regions, cuts during flight and removal of the last contact at the original base are refused. The selected pose, native shape and removal list determine both the aim ray and the authority’s movement segment check. The protected release column stays clear during motion.

The retractable plinth starts 0.65 m above the pad. The [upright plane contact solver](../../engine/simulation/motion/rigid_body.cpp) uses a box with the remaining mass and occupied base height for vertical motion only. The guide prevents rotation and horizontal travel. Inelastic contact settles after 22 active 60 Hz steps. It accounts for impact loss separately from material. No further solver steps run at rest. This case assumes the remaining piece stays together, including after a cut changes its connectivity. It does not solve tipping, fracture, strength or arbitrary support.

SRV1 v6 stores a MAT1, MAT2 or MAT3 record with the material catalog fingerprint, admitted transforms, per-instance removal regions, release order, active steps, mass, impact loss, pending source and inventory. Restoration checks the actual removed quantities and replays the bounded fall before accepting the replacement. The installed draft supplies new worlds only. Earlier saves lack these grants and keep their original inventories. For all three formats, an earlier fingerprint must match a complete ordered prefix of the installed catalogue and include every referenced index. Filename, native bytes, slot binding and density participate. Wire 9 still checks both full catalogues. [Additional definition check](../../tests/WorkshopLibrary.ps1) · [Older checkpoint](../../tests/shared_history.cpp). A nearby observer receives poses and removal keys and uses its matching local native definitions.

See the [material tests](../../tests/material_scene.cpp), [participant tests](../../tests/material_session.cpp) and [timing evidence](../../benchmarks/results/c3i/scene/README.md).

## Static comparison platform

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

[ConvexSpace](../../engine/geometry/space_query.hpp) measures each cut template once per orientation. Comparison volumes are geometric cubic metres by definition-local palette index, including partial cells. This static calibration fixture grants no stock and accepts no damage. Its plan and files remain separate from the workshop.

[SRV1 versions 5 and 6](../../server/application/shared_world.cpp) pin the ordered comparison placements and exact referenced MVX bytes by a 64-bit content check after the physical clock. A mismatched check fails before replacing the running world. Earlier records lack this pin and see the currently installed static bay. Direct v1/v2 historical round trips retain their prior envelopes. Ordinary v3 and v4 loads migrate on save. The v3 workshop control can still exercise its old writer. [Wire 9](../../network/session/session_net.cpp) retains this check at admission and in state messages. The trusted loopback application requires matching local content and provides no download or authentication.

## Evidence

The [scene test](../../tests/authored_scene.cpp) checks analytical wedge hits and misses, a turned cut that a full-cell collision test would wrongly block, separated supports, material volumes, changed definitions, malformed plans and repeated stoves. The [session test](../../tests/shared_session.cpp) checks each installed approach and walking clearance, rejected selections, forged but resealed content revisions, a reconstructed v4 envelope and TCP admission including mismatching content.

For the [headless Release sample](../../benchmarks/results/c3h-II/scene.csv), run `authored_scene_tests.exe --profile`. The reference stove and a pair of differently oriented copies each retained 8,142,848 bytes of cell words. Their instance and camera records used 128 and 256 bytes respectively. The shipped five retained 9,650,176 bytes of cell words and 640 bytes of instance and camera records. These counts exclude allocated container overhead, palettes, shared templates, scratch storage and rendering.

The shipped plan measured 13.50 ms median over 32 file admissions. Across 8192 angular probes the median was 0.2 µs and P99 was 1.5 µs. Across 8192 body tests straddling the front of each piece the median was 0.1 µs and P99 was 26.8 µs. The camera sweeps encounter different silhouettes and hit rates. These measurements do not isolate graphics, network cost or storage device latency.
