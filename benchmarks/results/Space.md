# GEO2k · A chamber behind a sand wall

29 December 2026 · [Play](../../games/clearing/README.md#terrain) · [CPU measurements](Space_CPU.md) · [Persistent world check](Space_Replay.md) · [Geometry contract](../../docs/Spatial_Addressing_and_Query_Contracts.md#edited-space-queries)

**A half-metre wedge opens an air path while leaving 4,000 L of room below the sill.** At the same test depth the square opening presents four times the area of the inclined opening. The line and blue shading are dry measurements. Each void is shaded independently, including the shaft before the wall opens. These views show no liquid transfer or air motion.

## From the shaft to the room

Launch either Terrain client and press **Page Down**. The [fixture](../../examples/chamber.hpp) digs the room on the right and a shaft on the left using ordinary outcrop cuts. The narrow shaft extends above the top of the frame. Press **X** to cut through the wall. This slice crosses the incline 125 mm from its low end.

| Sealed | Wedge |
|---|---|
| ![Room and shaft separated by the sand wall](space/grid-sealed.jpg) | ![Cut entering the chamber above the floor](space/grid-wedge.jpg) |

## Look along the opening

Press **T** to face the wall in section. Lower the test depth from 1.25 m to 1 m with four presses of **[**. The triangle still connects the spaces. At the sill, no area lies below the line.

| 1.25 m above the floor | At the 1 m sill |
|---|---|
| ![The line cuts a small triangle](space/grid-angled.jpg) | ![The line touches the tip](space/grid-atsill.jpg) |

Raise the level again with **]** four times. **C** takes you into the chamber. The dark inclined face in the opening is the remaining half of the block. **T** returns to the aperture. Press **Y X** to square it off. **R** twice takes you back through the wedge to solid rock.

| Inside the Microvoxel chamber | Traditional 3D after enlargement |
|---|---|
| ![Inclined wall opening viewed in 3D](space/grid-walk.jpg) | ![Rectangular area below the test line](space/mesh-box.jpg) |

The tool stays pinned in this experiment so you can compare precisely the same footprint even after a centre ray would pass through the wall. **Delete** resumes normal outcrop aiming. The survey reads the accepted excavation union. Independently carved openings inside the measurement boxes also affect it.

## Client inspection

Played both Windows Vulkan clients at 1920 × 1080 with isolated saves. Checked the initial seal, both sections and tool shapes, four depth steps down and up, 3D movement, reopening the saved box and undoing after reload. Returned to the original outcrop view. Moved the section floor clear of the controls and labelled the dry test, then repeated the sequence. The [replay](Space_Replay.md) compares the saved district with an uninterrupted owner.

The first Microvoxel launch here took about 25.2 s in compute pipeline creation. A repeated launch reached the first frame in about 0.67 s. Pipeline startup remains a separate issue. The chamber overlay uses the existing section material query. The measurements and route search run on the CPU. No new GPU contact accuracy claim is made.
