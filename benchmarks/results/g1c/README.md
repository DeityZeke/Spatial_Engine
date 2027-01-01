# G1c · A table on the workshop porch

1 January 2027 · A Simple Little World · Spatial Engine **0.1.8:0** · Campaign 01 owner review

[Open Studio.cmd](../../../Studio.cmd), press **PgDn → V**, then **H** to hide labels. Press **C** twice for the tabletop. Try **J** for the wick, **L** for dusk and **F2** to compare materials. **O** restores the example. [Placement controls](../../../game/gameplay/Authored_scene.md#room-studio) · [Maker instructions](../../../docs/Make_Voxel_Object.md#profiles-and-material-detail)

![Independent porch placements in the Riverlands workshop](world/daylight.png)

## A. Shared material variation

The previous shader cheaply modulated integer RGB from cell coordinates and workshop material kind. The fixed gallery and Maker also had a generic cell pattern. Those controls remain. The [field contract](../../../docs/Material_Appearance.md) defines generation, settings, coordinates, filtering and storage. New assets opt in. My initial choices are plane grain on the two-tone wood sample, a volume on stone to avoid directional streaks, and lower contrast glaze on turned ware. The filtered vase and hybrid remain useful comparisons. No global replacement.

Each row shows the same geometry, sunlight and camera within each column. The board replaces the flowers temporarily. Oak and walnut share one tile and one local frame. Click a view to inspect the full capture. F2 overrides the mode, keeping authored family, intensity and repeat where present. Legacy objects get automatic family, 24% and 256 mm for field comparisons.

| F2 | Porch | Two paints on one field |
| --- | --- | --- |
| 0 · Authored | [![Authored porch](world/look-0.png)](world/look-0.png) | [![Authored wood](world/grain-0.png)](world/grain-0.png) |
| 1 · Uniform | [![Uniform porch](world/look-1.png)](world/look-1.png) | [![Uniform wood](world/grain-1.png)](world/grain-1.png) |
| 2 · Original | [![Original porch](world/look-2.png)](world/look-2.png) | [![Original wood](world/grain-2.png)](world/grain-2.png) |
| 3 · Shared plane | [![Shared plane porch](world/look-3.png)](world/look-3.png) | [![Shared plane wood](world/grain-3.png)](world/grain-3.png) |
| 4 · Shared volume | [![Shared volume porch](world/look-4.png)](world/look-4.png) | [![Shared volume wood](world/grain-4.png)](world/grain-4.png) |
| 5 · Hybrid | [![Hybrid porch](world/look-5.png)](world/look-5.png) | [![Hybrid wood](world/grain-5.png)](world/grain-5.png) |
| 6 · 16 mm | [![16 mm porch](world/look-6.png)](world/look-6.png) | [![16 mm wood](world/grain-6.png)](world/grain-6.png) |
| 7 · Filtered | [![Filtered porch](world/look-7.png)](world/look-7.png) | [![Filtered wood](world/grain-7.png)](world/grain-7.png) |
| 8 · 2 mm | [![2 mm porch](world/look-8.png)](world/look-8.png) | [![2 mm wood](world/grain-8.png)](world/grain-8.png) |

The coarse setting produces visible square steps. The 2 mm option often reaches the native plane limit. The volume loses some of the directional character of the wood. The automatic slot choice can be wrong on custom palettes. The [Maker board](maker/grain-1.png) and [coarse view](maker/grain-4.png) preserve the broad pattern, with different exposure and pixel footprints. Display agreement is visual. CPU tests cover rotations and translation, negative positions and repeat, neutral tile means, fade, strength, invalid metadata and bit-identical panel pixels at 128 and 256 cells/m across multiple chunk boundaries, including a recessed plane. Cuts use the surviving local coordinates. Mirrored parts acquire destination coordinates. [Previous transforms](previous.txt) cover oriented shape and finish, without a claim of inherited texture phase.

| Live ground | K · two bands from one shared plane |
| --- | --- |
| ![Original ground](world/field.png) | ![Ground tile](world/tile.png) |

Replacing the 42 mm and 180 mm fleck inputs leaves broader weathering and cover in place. The exposed soil between the daisies shows longer directional bands. Keep the existing default. We have no evidence of better frame cost or equivalent distant quality.

## B. Costs

Release, Windows, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, Vulkan at 1920 × 1080, FIFO, 60 Hz application setting. [Run summary](summary.csv) · [original changed frames](frames/look-2.csv) · [driver](../../../tests/RoomStudy.ps1). Each condition used eight 350 ms orbit inputs. The driver recentres between modes. Counts exclude reused scenes from timings. Input duration matches, exact frame paths can differ. One pass per condition, no attribution of the whole compute interval to sampling. Frame intervals include pacing and can overlap GPU work.

| View | Changed / all | GPU ms median / p95 | Interval ms median / p95 |
| --- | ---: | ---: | ---: |
| Authored | 167 / 168 | 10.13 / 11.13 | 17.06 / 17.76 |
| Uniform | 167 / 170 | 10.17 / 10.70 | 17.09 / 17.69 |
| Original | 165 / 168 | 10.16 / 10.59 | 17.05 / 17.96 |
| Plane | 165 / 168 | 10.18 / 10.61 | 17.05 / 17.80 |
| Volume | 168 / 169 | 10.17 / 10.76 | 17.00 / 17.59 |
| Hybrid | 168 / 169 | 10.15 / 10.46 | 16.99 / 17.56 |
| Coarse | 168 / 169 | 10.21 / 10.76 | 17.00 / 17.72 |
| Filtered | 166 / 168 | 10.14 / 10.60 | 16.98 / 17.63 |
| Fine | 166 / 169 | 10.15 / 10.66 | 16.97 / 17.76 |
| Dusk, off | 165 / 169 | 10.14 / 10.41 | 16.97 / 17.76 |
| Dusk, lit | 169 / 169 | 10.21 / 10.79 | 16.96 / 17.70 |
| Ground, original | 166 / 169 | 5.03 / 5.20 | 17.00 / 17.74 |
| Ground, tile | 167 / 168 | 5.24 / 7.90 | 17.00 / 17.78 |

The object median spread is under 0.08 ms. It gives no reliable speed ranking. The authored GPU p99 reached 16.11 ms and the longest uniform interval was 32.59 ms. The ground comparison got worse in this run. Lit and dark peak working sets differed by only 12 KiB. This short run cannot establish a long-term leak bound.

* [Startup](upload.txt) took 22.09 ms to generate the bank, 0.035 ms to write it to mapped memory. This excludes device completion. The first instrumented version accidentally initialized on offset lookup. Moving that lookup to a compile-time size exposed the real preparation cost. Five 16 KiB planes and five 32 KiB volumes occupy 245,760 bytes each on CPU and GPU, 491,520 combined. All conditions retain the bank including off. The staging vector also reserves its space temporarily. Authored GPU data totals 34,069,028 bytes including the bank, both catalogues and the 2,012-byte placement packet. Only 24 bytes need writing on a wick-only change. Tracked Vulkan allocation was 133,961,536 bytes throughout. Highest sampled working set and private commit were 252,403,712 and 421,093,376 bytes.
* [CPU samples](organic.txt), 21 trials. Bowl construction and comparison took 0.216 ms median, 0.419 p95. Seed 83 cutting and comparison took 10.27 / 10.43 ms, 294 allocation requests and 5,085,534 requested bytes. A mirrored, turned corolla stamp took 3.7 / 4.1 µs with one 11,536-byte request. Requested bytes measure allocation traffic.
* A new 640 × 480 Maker canvas including drawing precomputed sides took 1.05 ms uniform, 1.03 original, 4.15 plane, 4.24 volume, 4.88 hybrid, 4.34 coarse, 9.68 filtered and 4.17 fine at median. All requested 3,686,400 bytes in three allocations. Original cell variation is prepared with the sides, outside that loop. Filtering has a real CPU cost. [Local edits](edits.csv) on 197,171 faces took about 1.2 ms for paint or the 240-word brush versus about 8.7 ms for full rebuilding. These are operation measurements, excluding desktop input and presentation.

## C. Vessel geometry

| Previous stepped bowl | Revised flared bowl |
| --- | --- |
| ![Old bore](world/original.png) | ![Inclined inside and outside](world/vessel.png) |
| ![Radius pairs and stamp preview](maker/turned-profile.png) | ![Side elevation](maker/turned-side.png) |
| ![Selective bore finish](maker/lip.png) | ![Reopened bowl](maker/turned-reopened.png) |
| ![Shoulder and neck](maker/urn-high.png) | ![Striped vase in place](world/vase.png) |

The old inner ledges are gone. The new wall has a straight rising section, a narrow foot and a vertical glazed lip. It remains visibly faceted, especially at the wide rim. Editable consecutive radius pairs use the existing oriented clips including 2:2:1 planes. The straight runs and fixed stations bound the vocabulary. It is a polygonal sweep with one-cell maximum radial change per course. The same operation shapes the vase shoulder, returning neck and candle holder.

[Controls](controls.txt) compare the cell volumes to independent section area integration. For the bowl the area in square cells at radius r is four times **r² − (r − 5)² / 2 − 1**. Integrating the quadratic exactly across each linear course gives 8,496 exterior, 5,642 open cavity and 2,854 retained cell volumes across 3,980 occupied cells. Centre depth reaches the two-cell floor. Eight pairs of lateral rays check both slopes. A walking box misses the foot void, strikes the flare and clears the top. This says nothing about liquid retention or general vessel dynamics.

## D. Botanical and rock assets

| Parts and placement | In context |
| --- | --- |
| ![Taper stem](maker/shoot-reopened.png) | ![Rising paired wedges](maker/sprig-high.png) |
| ![Eight petals](maker/radial.png) | ![Raised edges](maker/corolla-high.png) |
| ![Daisy](maker/daisy-reopened.png) | ![Pink variant](maker/aster-high.png) |
| ![Planting the second bloom](maker/meadow-bloom.png) | ![Paired planting](world/garden.png) |
| ![Potted specimen](world/plant.png) | ![Existing flowers](world/field.png) |

The 219 mm shoot bends in one plane and narrows at the tip. A thin inclined leaf bridges two levels with complementary ramps. The eight-blade head has an explicit hub and raised edges. Pink and white pots share the same silhouette. The bed repeats them with offsets and a different base. Each saved model gave one connected component by probing common faces. Strength, branch joints and independent motion remain untested. The wildflowers have more varied pitch, head orientation and ground contact. The regular rosettes, stepped tips, paired vertical heads and exposed soil disk still read as arranged specimens.

| Seed 117 | Seed 83 | Seed 39 |
| --- | --- | --- |
| ![Slate](maker/slate-high.png) | ![Granite](maker/granite-high.png) | ![Pebble](maker/pebble-high.png) |

![Two rocks framing the flowers](world/rock.png)

The [rock brush](maker/granite-cuts.png) uses ordinary corner cuts. Early refinement of the footprint blocked later crossing cuts and left boxy crowns. Keeping diagonal interfaces allowed native corner ramps and steeper asymmetric cuts. A failed trial retries shallower depths. Seed 83 reproduces the saved geometry and 84 changes the same blank. Slate and granite stay sharp. The pebble uses a selected finish. All three share the mineral volume. These are small stones on the patio, with room for improved placement in soil.

## E. Wick and lighting

| Wax and wick | Inactive | Active |
| --- | --- | --- |
| ![Solid candle](maker/wax-side.png) | ![Wick only](world/wick.png) | ![Light on nearby surfaces](world/fire-1.png) |
| ![Daylight](world/daylit.png) | ![Dark with no light](world/unlit.png) | ![Dark and lit](world/dusk.png) |

| Frame 1 | Frame 2 | Frame 3 | Frame 4 |
| --- | --- | --- | --- |
| ![First](world/fire-1.png) | ![Second](world/fire-2.png) | ![Third](world/fire-3.png) | ![Fourth](world/fire-4.png) |

[Moved 5 cm with the selected camera following](world/moved.png). The projected tip leans and changes height. Its base follows the top of the dark wick, 37 cells above local zero. The view uses the hearth's advected noise at candle scale. A flickering warm contribution falls off with distance and surface angle within 0.7 m. The bowl interior, mug and wood brighten together. The host has no additional occupied material. The original one-piece patio retains its decorative control.

This preview lights the first wax placement only. The billboard can flatten from above. It has no shadow test from the wick to each receiver, lights only the MVX objects and has no melting, thermal transfer, ignition or fuel accounting. Dusk tints the ordinary daytime scene. No indoor or regional night lighting result is implied.

## F. Graphical tools and library

[Maker replay](replay.txt) used [desktop controls](../../../tests/OrganicMaker.ps1) to start blank, preview dimensions, paint courses, save and reopen from other angles. All thirteen outputs matched packaged bytes. The new operations respond to stepped vessel walls, overly regular blocks and rigid stems. Compare the selected lip with the untouched shoulders. Changing radii means editing the brush and stamping again. A draggable profile curve, arbitrary radial transforms, per-part appearance frames and selective smoothing on inclined walls remain open. The editor rejects a form intersecting occupied cells. Switch to Box to paint or erase. The approved mug, seat, stove, previous bowls and default physical placements remain available.

[Room Studio](../../../client/session/room_studio.hpp) solves a separate problem. The earlier patio baked the candle, seats, pottery and wood together. Here the trestle and earlier bowl are registered independently. The new author can duplicate a stool, turn a mug, seat an object on a table, replace the bowl and move the candle. Sharing applies to placed definitions. Each composed flower is still a baked MVX object. Wax uses a ceramic proxy, wick and soil use timber, and mineral samples use ceramic. White petals in the potted specimen share the ivory ceramic slot. These choices enable the existing bounded material tests without establishing new substances.

## G. Place and entry

| Assembly | Checked from above |
| --- | --- |
| ![Room controls](world/placed.png) | ![Separate placements](world/elevated.png) |
| ![Two seats](world/chairs.png) | ![At the table](world/table.png) |
| ![Working door and test approach](world/landing.png) | ![Two treads and ramp](world/threshold.png) |

[The saved example](../../../game/content/objects/porch.plan) places a trestle, two instances of one seat, bowl, candle, mug, two rocks, a two-flower bed, a single pot and the vase. The first view is at 1.55 m above the pad. The clear top probes at 0.703125 m. [Graphical reconstruction](verifyroom.txt) starts empty, duplicates the second seat, saves all eleven rows, clears and reloads. The profiling sequence uses the same positions. The final driver also checks the exact IDs after resetting the new draft. A conservative clearance check can reject a useful tight arrangement. Every accepted edit reprojects at most 16 references. No unrelated MVX needs recompiling.

The [entry replay](entry.txt) drops the existing occupied landing into place in a separate private test. Two treads and the slope share a top. The teal doorway, porch and wildflowers are useful scale references. The stairs and porch furniture have yet to be tested together as a walkable route. No player traversal guarantee follows from the camera approach.

## H. Verification

* [253 Release](final-tests.txt), [119 engine](engine-tests.txt), [15 focused Debug](debug-tests.txt) passed. Added tests cover [organic geometry and appearance](../../../tests/organic.inl), [independent edits, duplicate definitions, seven rejected drafts and physical stock](physical.txt). Testing off-centre pivots exposed a round-trip discrepancy. Both paths now reconstruct horizontal bounds from the stored pivot. [Previous shape checks](previous.txt) retain finishes and picking.
* [Seven import paths](formats.txt) gave 38,444 cells and the same occupancy hash. [Fitted stove replay](stove.txt) reproduced its native bytes using the packaged Maker. [A 37th definition](library.txt) succeeded with a complete binding and failed with a missing slot. The limit is 40 registered definitions. Existing orders and the six-placement physical limit remain.
* [Older saves](history.txt), [embedded](embedded.txt), [listen](listen.txt), [dedicated](dedicated.txt), [Studio galleries](studio.txt), [workshop](Workshop-gui.txt) and [traditional mill](RiverMills-gui.txt) exercised the original physical paths. One paired mill replay saw a stale guest gate request after a host load change. The driver now waits for the same revision before acting and checks host visibility of the gate. Server rejection remains in force. [Size deck](SizeComparison-gui.txt) recorded 49 display changes for 16 raw changes over each 49-interval pass.
* [Profiling replay](gallery.txt) and [final composition replay](verifyroom.txt) exercise a private editor. No dynamic support, unbounded layout, cross-machine draft replication or perpetual frame budget is verified.

## I. Campaign decision

**Ready for visual feedback on the porch and tools. Campaign 01 stays open.** Reusable shaping, actual vessel occupancy, shared surface controls, graphically made components, a light study and independent layout are demonstrated. Review especially the width of the bowl lip, grain strength, simplified flower heads and seating scale. The supplied interior goal is incomplete. The immediate work is to furnish one working interior corner, take planting off the slab, check support and clearance along the actual doorway and inspect the transition to the path. There is no demonstrated need for a new general shape family yet. Revisit an inclined finishing tool if the owner finds the facets distracting. Leave movement to Campaign 02, species hierarchy to the vegetation work, and simulated flame, fluid containment and broad rendering changes to their own consumers. No automatic advancement.

## J. Repository

Local `c3/consolidation` from `36e961b`, implementation `f7f055b`, followed by this evidence checkpoint. Version **0.1.8:0**. [Full archive check](snapshot.txt) passed. [Authoring](../../../docs/Make_Voxel_Object.md), [appearance](../../../docs/Material_Appearance.md), [campaign status](../../../docs/todo/Outstanding_Work.md), [research](../../../docs/research/Comparative_Research_Register.md) and [memory](../../../PROJECT_MEMORY/README.md) record the scope. Current runnable output is `build-unified`. The disposable build and raw captures were recycled after retaining the selected results. Preserve the frozen snapshot, saves, older controls and read-only sibling. Local commits only. The working tree was clean after the two local checkpoints. Check `git status -sb` for subsequent work.
