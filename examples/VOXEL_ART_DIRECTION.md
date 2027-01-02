# A Simple Little World — Voxel Art Direction & Asset Authoring Standard

[G1f reference branch](../benchmarks/results/g1f/README.md) · Inspect the bare fork against both sky and terrain. Retain continuous taper, real stalk attachments, raised midribs and negative space between leaves. Compare the complete part against its sheet with E. Judge broad crowns from the stand and inspect close tips separately. Keep deliberate facets visible and use the original carved bark and regional trees as controls.

[G1e comparison](../benchmarks/results/g1e/README.md) · Preserve the mature branching pattern, root flare, carved crevices, fine sprays, gaps and backlit colour of the existing forest. Check a twig at hand distance and its crown against the sky. Inspect pottery at quarter turns. A deliberately asymmetric rim and a regular faceted turn should be reproducible choices.

[G1d workshop garden](../docs/Asset_Library.md) · Compare the oak's spreading forks, pine's tapering tiers and birch's light trunk with the current forest. Inspect both the bare framework and the full crown. Keep grounded plant bases, inclined heads, distinct silhouettes and deliberate negative space. Test material axes on posts, rails and hardware. Treat a repeated plant patch as a placement arrangement until a physical connection is established.

[G1c comparisons](../benchmarks/results/g1c/README.md) show the distinction between geometric detail and material detail. Shape the silhouette and cavity first. Use coherent facets and purposeful slopes for smoothness. Preserve thin joins, negative space and deliberate hard edges. Compare new flowers beside live Riverlands vegetation. Share [grayscale fields](../docs/Material_Appearance.md) across colours and objects. Check neutral, daylight, grazing and darker views before judging intensity. Model wax and wick as solids and attach animated light separately.

**Project:** Spatial Engine · **Audience:** Codex, procedural asset generators, model authors  
**Status:** Working creative direction · **Reference:** `Cast_iron_stove.mvx`

## 1. Read this first

When asked to create or improve a game object, produce a **recognizable, finely sculpted object made from real microvoxels**, not a collection of oversized rectangular boxes. Preserve the project's existing color palette, material variation, lighting and atmosphere. The goal is to expand the geometric language, not replace the renderer or reinvent the art style.

> Sculpted geometry, deliberately low-resolution material character, and rich environmental presentation. Smoothness is a choice, not an upgrade over sharpness.

The voxel grid is the construction medium, not the intended silhouette. Think of a traditional stylized 3D model reconstructed from tiny physical building blocks, with intentional hard corners, bevels, flat slopes, facets and curves. It should retain the slight pixelated quality of a low-resolution material (roughly a 128×128 texture across a one-metre surface), without needing conventional image textures.

**Default behavior:** Unless the user explicitly requests placeholders, collision proxies, blockout geometry or intentionally rectangular objects, attempt production-style geometry. Do not present a cuboid blockout as a finished model. If the first pass reads as stacked boxes, revise the geometry before calling it complete.

## 2. Established constraints

- Use the existing engine/editor voxel and shape systems. The reference file's exact voxel size is **0.0078125 m (1/128 m, approximately 8 mm)**. Read the actual target asset format and scale; do not hard-code an approximation where exact values exist.
- Objects are constructed from physical material-bearing cells, including supported partial/edge shapes. Geometry is authoritative; rendering meshes are derived representations.
- Preserve existing material colors, subtle intra-material variation, lighting and atmosphere. Use the current material definitions and palette conventions before inventing replacements.
- Do not require conventional UV mapping, image textures or normal maps to make an object recognizable. Color variation and actual relief provide surface character.
- Keep existing simulation, editing, serialization, shape/orientation conventions, mesh optimizations and material identities intact. Do not silently add a new format, shape ID, physics system or rendering dependency just to make one asset.
- New curves, spherical/partial-sphere shapes and procedural appearance methods are possible extensions, not assumed implemented. Verify repository support first. Where unsupported, sculpt the form with existing shapes and microvoxels; disclose limitations.

A one-metre surface at the reference resolution spans 128 cells. A 25 cm mug spans 32 cells, a 50 cm chair seat spans 64, and a two-metre doorway spans 256. Detail should scale with physical size, not a separate texture resolution per object.

## 3. What good looks like — supplied cast iron stove

![Cast iron stove reference: three-quarter, front, side and top occupancy views](cast_iron_stove_reference.png)

**Use `Cast_iron_stove.mvx` as a positive reference, not as an exact template for every object.** Load it in the existing editor or runtime and inspect it from several angles when possible. The image above is a reconstruction of the file's actual occupied cells and palette, not concept art or an in-engine screenshot. It treats partial cells as full cubes, so the final engine appearance may have smoother edges and different shading.

### What the reference demonstrates

| Feature visible in the supplied model | Lesson for other assets |
| --- | --- |
| A largely rectangular main body with an overhanging top | A simple main volume can be appropriate; develop the whole form rather than banning rectangles. |
| Angled, projecting feet with clearance under the body | Supports need a deliberate silhouette, attachment and negative space. |
| Arched door with layered raised trim and contrasting inner border | Shape details as actual relief; vary profile, depth and material together. |
| Paired narrow orange openings inside a chamfered frame | Break up a large face with recognizable functional elements, recesses and framing rather than a flat painted symbol. |
| Top grate, surrounding border and visible orange material underneath | Use holes, slots, ribs and layered components to communicate function. |
| Narrow upright flue with flared transitions, collars and a shaped upper end | Vary cross-section along a component; avoid a single straight rectangular extrusion by default. |
| Restrained dark iron, brass highlights and warm ember colors | Use a coherent main material, modest accents and clustered variation. Avoid rainbow palettes or arbitrary speckle. |
| Flat planes beside angled transitions and curved door outlines | Preserve a mixture of hard, beveled and curved edges; uniform rounding is not the goal. |

The stove is still recognizably a box-bodied appliance. It succeeds because the body is only one component, and because its edges, attachments, openings, profiles and materials describe the intended object. Do not interpret the instruction as a requirement to turn every object into a sphere or add ornament where it does not belong.

### Verified reference metadata and occupied-cell observations

- MVX1, metadata version 1; name `Cast iron stove`; mode `full`.
- Voxel size `0.0078125` m; chunk size 16; 497 stored chunks.
- Shape library `microvoxel-studio-v2`; orientation library `cube-rotations-bfs-xyz-v1`.
- Decoded occupied-cell bounds: 216 × 239 × 98 cells (approximately 1.69 × 1.87 × 0.77 m), assuming the inferred X-fastest, then Y, then Z local cell indexing. These are occupied-grid bounds, not exact partial-shape surface bounds.
- The [shared reader](../game/content/authored.cpp) finds 843,241 occupied cells. Of these, 9,332 use partial templates. The actual template IDs present are 0, 2, 3 and 8. Each word uses the low 12 bits for the palette index, bits 12–19 for the template and the upper bits for rotation. Empty cells are zero.
- Palette: 16 non-empty entries in four groups below. These are palette entries, not necessarily 16 distinct physical materials.

| Palette group | Colors in the file |
| --- | --- |
| Cast iron | `#2c2e31` `#313337` `#36383c` `#3c3f43` |
| Raised iron and soot | `#414449` `#474a4f` `#4d5055` · soot `#18191b` |
| Brass | `#7d6229` `#94752f` `#a98838` |
| Ember | `#3a0d06` `#7a1907` `#b52d08` `#e2550d` `#ff8a1e` |

These counts and colors describe this asset, not mandatory complexity budgets, palette requirements or proof of working hinges, hollow combustion chambers, airflow, heat or emissive rendering. Those features must be implemented and verified independently if requested.

### Editing full MVX1 objects

Use [Make Voxel Object](../docs/Make_Voxel_Object.md) to design from scratch or reopen a supported asset. Work on a copy of the stove. The [round-trip checks](../benchmarks/results/c3h-II/voxel/README.md) cover no-op preservation, a localized edit and the earlier 360 template and orientation pairs. A mesh import initially rasterizes full cells. Partial cells can be authored deliberately afterward.

For a continuous round outline, try [modular sections](../docs/Make_Voxel_Object.md#modular-profiles). Compare their flats with the fitted control at equal pitch. Check both the dark and lit sides under [Riverlands light](../benchmarks/results/g1a/README.md). Inspect joints with Cell lines and then turn it off to judge the silhouette. Reuse the saved leg, grip or thin botanical [parts](../docs/Component_Library.md) before drawing another. The 600 oriented variants come from 25 templates. A new size or tint needs no new template.

Choose the flats that carry the silhouette. Try cutting a corner, then shaving one or both ends of that new flat. Keep asymmetry where useful. Match lower and upper footprints before trimming a rim. Begin with flat faces. Sand only the chosen side run, compare at playing distance and restore flat around fittings, fractures and joins. Keep the approved mug as the control. [Compare the variants](../benchmarks/results/g1b/README.md).

The [shape registry](../engine/geometry/cell_shapes.hpp) clips a unit cell with planes. Each row describes the template **before** rotation, with local Y pointing up.

| ID | Form | Example use |
|---|---|---|
| 0 | Cube | Main stock and flat panels |
| 1 | Lower half slab | Thin facing or lip |
| 2 | Wedge rising along +X | Diagonal supports and rim transitions |
| 3 | Two slopes rising together along +X and +Z | Corners of a tapered foot |
| 4 | Bevel along Z | Clipped upper edge |
| 5 | Five-plane rounded edge | Softer rails or a curved vessel rim |
| 6 | Sixteen-plane rounded corner | A convex transition between rails |
| 7 | Low ramp rising to half height | Shallow surface detail |
| 8 | Diagonal cut across the positive XYZ corner | Small facets on a handle or foot |
| 9–14 | Slabs of 1, 2, 3, 5, 6 and 7 eighths of full height, respectively | Sheet stock, petals, lips and shims |

The round templates have deliberate planar facets. Sculpt concave forms by leaving space or removing material. Rotate each template with the 24 proper cube orientations in [the inspection registry](../game/presentation/inspection.cpp). A quarter turn changes the occupied part of the cell. Assembly placement has its own transform.

**Choose the silhouette first.** Use [fitted profiles](../docs/Make_Voxel_Object.md#fitted-profiles) for a round seat, vessel, grip arc, bent stalk or thin petal. These choose different native templates along the edge. Use the original repeating brush for deliberate relief and regular patterns. To build a diagonal brace, use a continuous 1:1 slope and check that each load-bearing side contacts the adjoining part across a face. A visible tip or edge touching another component may leave the pieces disconnected. Check both sides of a hollow wall and inspect the opening from above. Preserve a crisp profile where a leg or pin meets the softer seat.

The [G1 comparison objects](../benchmarks/results/c3i/maker/README.md) retain the earlier pitches. They use fitted geometry for the silhouettes while preserving the square stool legs, deliberate surface colour, open grip and plant pot. One convex template cannot retain two disconnected fragments or two different material regions in the same cell. Check silhouette, radial error and occupied volume independently. Increasing every dimension's storage resolution is expensive and may still leave conspicuous steps.

One definition has one storage pitch, either **1/128 m** or **1/256 m**. A larger brush writes multiple cells at this pitch. Editing increments control alignment independently. Use about **4 mm** as a starting thickness for readable paper, grass blades, cloth, leaves and petals. A half slab at 128 cells per metre and one full cell at 256 both have a thickness of 3.90625 mm. Reduce thickness for a taper, reinforce seams and veins where helpful, then inspect at play distance. Exaggerating visual thickness alone gives no basis for assigning mass, stiffness or permeability. Document the effective thickness or physical model when those properties matter.

The editor admits the compact full-object MVX1 dialect with zero pivot and Euler angles, 16³ chunks, the v2 shape library, printable plain names and up to 24 nonempty palette entries. It preserves existing palette slots. New objects add oak, walnut, two ceramic appearances and four botanical colours to the stove swatches. Palette labels alone assign no density or combustion properties.

The optional variation setting modulates RGB brightness in object-local cell coordinates by up to 6.25% while retaining palette IDs. Disable it for a flat finish. Original files without this setting keep their previous palette colours on opening. Check that metal seams and material boundaries stay readable with variation both on and off.

## 4. Geometry: sculpt the form, not the bounding box

Start with the intended physical object: What is its purpose? What does its silhouette look like? How is it assembled? Which surfaces need to be flat, which edges need relief, and which spaces must be empty?

### Shape vocabulary

| Treatment | Use when | Avoid |
| --- | --- | --- |
| Hard 90° corner | Cut beams, squared masonry, crisp panels, structural joins, intentionally sharp rims | Automatically rounding every edge |
| Flat bevel / chamfer | Cut timber, cast fittings, panel edges, tool blades, reflected edge highlights | Making bevels so large that the object looks inflated |
| Planar slope / wedge | Roof pitches, ramps, tapered feet, transitions, terrain | Simulating an available compatible slope only with oversized stair steps |
| Faceted curve | Rough stone, hand-worked wood, octagonal posts, stylized metal | Random angular changes unrelated to the form |
| Rounded / compound curve | Pottery, handles, arch crowns, worn rails, organic shapes, round pipe profiles | Forcing a curve onto a naturally sharp part |
| Concave curve / recess | Grooves, bowls, carvings, sockets, inner corners | Painting the recess onto a flat face instead |

Use supported edge voxels and orientations to refine transitions where useful, in the spirit of RollerCoaster Tycoon's compatible terrain slope shapes. Use ordinary microvoxels for broad flat surfaces. Curved or spherical partial shapes may be used when genuinely available. A fine staircase, intentionally faceted polygonal profile or supported wedge may be preferable to an unsupported curve.

Separate geometric shape from shading. Flat facets, smoothed normals and crisp normal boundaries can coexist. Do not use smooth normals as a substitute for meaningful geometry, and do not smooth across intentionally hard corners or unrelated components.

### Construction methods

These are suggested generator techniques, not new engine requirements:

- Define 2D profiles and extrude only where an object actually has a constant cross-section. An arched opening, chamfered plate or sculpted bracket is already more expressive than a box.
- Loft between cross-sections to create tapered legs, flared collars, bottle necks, bulging barrels and curving supports.
- Use radial or rotational profiles for pottery, wheels, knobs, pipes and lathe-like forms. A cylinder need not be a square column.
- Sweep a cross-section along a path for handles, railings, pipes and curved trim.
- Add and subtract volumes for hollows, sockets, openings, panel recesses, cavities and seams. Preserve real negative space where required by the model.
- Build distinct physical components where it makes sense: frame, panels, legs, hinges, handles, bands, fasteners, trim. Add compatible edge shapes at the transitions.
- Generate large forms before fine decoration. Avoid surface noise, unrelated greebles, gratuitous bevels and sub-voxel details the current engine cannot represent.

If writing procedural generators, favor reusable geometric helpers with explicit units, dimensions, material selection, orientation and fill/subtract semantics. A box helper is useful; a generator made exclusively of box primitives is often insufficient. Inspect existing utilities before adding duplicates.

## 5. Detail hierarchy

1. **Primary form:** overall silhouette, proportions, stance and major masses. The object should be recognizable as a solid monochrome silhouette at gameplay distance.
2. **Secondary form:** functional components, openings, sections, tapers, arches, inset panels, rim thickness and joints. These should carry most of the identity without relying on color.
3. **Tertiary form:** selective seams, trim, hardware, surface relief, bevels, worn edges and fine carvings. These reward closer inspection without overwhelming primary forms.
4. **Material character:** controlled shades, grain or mottling where appropriate, selective accent colors and physically meaningful state changes.

Do not start by filling the bounding box and then try to rescue it with a palette. Work from the silhouette inward. A simple silhouette is fine if appropriate; a generic silhouette with painted-on function is not.

## 6. Material and color direction

Preserve the existing renderer's aesthetic. Build with the material system, not an unrelated texture pipeline.

- Choose a small coherent palette for the object's actual materials. Subtle shades of oak should still read as oak; use clustered or directional variation where it suits the material. Metal, wood, rock, soil and fabric need not share the same variation pattern.
- Use contrast to communicate physical structure: raised iron trim slightly lighter, cavities dark, brass fittings localized, warm embers confined to heat-related regions. Do not bake all lighting into the material palette; let the engine light the object.
- Avoid overwhelming high-frequency random variation. Prefer deterministic, repeatable patterns and subtle grouping so remeshing does not change an object's appearance.
- Natural color variation and material identity are conceptually different. Do not create a new physical material definition for every shade solely for appearance if the existing system allows separation. Preserve explicitly authored paint, stains or decoration.
- Where supported, resolve natural shade variation in material/object-space shading or existing appearance data so compatible coplanar faces can merge. Do not require shader changes in an ordinary asset task. If the current format uses palette entries for shades, respect it and report any observed meshing cost rather than rewriting the format.
- Maintain the same coarse material character across slopes, curved shapes and smooth-shaded geometry. Avoid conventional high-resolution photoreal textures and unnecessary smoothing of pixel-scale color variation. Filter at distance where existing rendering supports it to reduce shimmer.

## 7. Examples: what to avoid and what to attempt

| Object | Avoid as the finished asset | Preferred construction |
| --- | --- | --- |
| Wooden chair | Four straight rectangular legs and two flat slabs | Shaped seat, tapered or turned legs, defined joinery, curved or chamfered backrest, gaps between slats; retain flat structural faces. |
| Barrel | A square crate or straight polygonal tube with painted bands | Bulging radial stave profile, narrower ends, hoop geometry, inset lid and rim; deliberately faceted if appropriate. |
| Mug or jug | Solid cuboid with a handle painted on the side | Hollow vessel with varied radius, actual rim and wall thickness, curved handle opening and a stable foot. |
| Tree | Square pole with cuboid foliage | Tapered branching trunk, roots, asymmetrical canopy clusters and material variation. |
| Stone wall | One flat rectangular mass with noisy stone colors | Irregular stone silhouettes, staggered joints, selected chipped/chamfered edges, plausible flat bedding surfaces. |
| Cottage | Rectangular shell with a second rectangular roof | Pitched roof, overhangs, rafters, actual window and door openings, varied timber/masonry profiles and trim. |
| Gothic window | Black rectangle and a painted arch | Real pointed arch or tracery, recessed frame, openings, hard masonry faces and carved bevels. |
| Windmill | Box tower and four slabs crossing at the front | Appropriate tower profile, roof shape, tapered spars, defined hub, blade framing and coherent attachments; functional components if requested. |
| Stove | Rectangular box with orange pixels and a square pipe | Use the supplied model's approach: shaped feet, door relief, arch, frame, grate, flue transitions, material accents. |
| Plain crate or beam | Arbitrary rounding and decorations to satisfy a non-cuboid rule | Keep the genuinely rectangular main form; model appropriate boards, joints, handles, rim or selective edge treatment where meaningful. |

## 8. Preserve engine efficiency and physical semantics

Fine voxel construction is not a conventional fixed polygon-count asset pipeline. Raw exposed face count may be high; face culling and greedy meshing can reduce it dramatically where surfaces are compatible. Do not make the object cuboid solely to reduce the raw face count.

- Keep compatible large flat surfaces mergeable. Respect chunk boundaries, material/render state, normals, face coverage, orientation and any other actual merge-key constraints.
- Do not emit independent full cube meshes for every occupied cell if the normal engine mesher already handles the data. Use its established path.
- Compatible coplanar slopes or continuous edge strips may offer future merging opportunities; do not assume existing support. Use actual engine benchmarks before claiming improvements.
- Partial shapes must use valid orientations and join cleanly with neighboring shapes; verify seams and absence of visible cracks, overlaps, internal surface artifacts or invalid face culling.
- Keep actual occupancy and geometry meaningful for collision, construction, material volume and simulation wherever the engine supports them. Preserve holes that must transmit light, air or water; do not assume a visual recess is a functional passage.
- Preserve component anchors, pivot, physical material identity and relevant blueprint relationships. If the asset is meant to move or be disassembled, use the existing component system rather than faking it visually.
- Do not infer the presence of working simulation features solely from the visual asset. If requested functionality is not implemented, identify the gap.

## 9. Recommended Codex workflow

For each non-placeholder object:

1. Inspect the repository's existing asset authoring APIs, sample assets, exact voxel scale, material palette, shape library and orientation mapping. Read local `AGENTS.md` instructions. Load the supplied stove as a style reference when accessible.
2. Decide the intended dimensions, purpose, component structure, silhouette, voids and edge treatments. Identify what should remain sharp and what should be sloped, faceted or rounded.
3. Construct the primary and secondary geometry with supported primitives, profiles, subtractive operations and edge shapes. Add tertiary relief and material variation only after the form works. When testing authoring, build through the visible editor, save, reopen and inspect the result. If an operation is missing, extend the shared path and finish the object through it. Preserve screenshots of the intermediate form as well as the finished work.
4. Export using the established serializer. Round-trip through the existing loader/editor; validate scale, pivot, palette, shape IDs and component metadata.
5. Render or inspect at front, side, top and three-quarter angles. Inspect close-up and at normal gameplay distance, preferably with existing lighting. Check that a new model remains recognizable even with a neutral material or silhouette view. If possible, compare against the supplied stove in the same environment.
6. Correct generic box-like silhouettes, oversized details, fake openings, accidental seams, unsupported shapes, inconsistent scale and unnecessary noise. Retain intentionally simple and sharp components.
7. Run available tests and report changes, file paths, validation results, limitations and unverified functionality. Report measured voxel counts or mesh statistics only if actually collected.

If there is no native preview available, produce clearly labeled orthographic occupancy views or another valid diagnostic if feasible. Do not claim an in-engine visual inspection occurred when it did not. A generated render of a hypothetical asset is not proof of actual model quality.

## 10. Definition of done / acceptance checklist

For finished assets, check the applicable items before declaring completion:

- [ ] Shape and proportions identify the object without relying entirely on color.
- [ ] Main form is not an arbitrary cuboid proxy. Rectangular parts are retained where physically or aesthetically appropriate.
- [ ] Functional components and relevant negative space are represented with actual geometry.
- [ ] Edge treatments are intentional: hard where needed, beveled/sloped/faceted/rounded where useful and supported.
- [ ] Detail is distributed by primary, secondary and tertiary importance; no gratuitous ornaments or noise.
- [ ] Material palette and voxel-scale color character fit the existing game world.
- [ ] Scale, voxel data, palette, shape/orientation metadata and export format are valid.
- [ ] Render mesh uses existing optimization paths and does not introduce needless per-cell draw calls.
- [ ] Model has been inspected from multiple angles, or the lack of preview is explicitly reported.
- [ ] Any requested functional behavior is tested separately; visual likeness alone is not treated as simulation correctness.

Do not impose a mandatory number of bevels, a non-cubic voxel percentage, a triangle target or a fixed palette size across all assets. Such metrics may assist diagnosis, but are not substitutes for silhouette, material and function. A plain beam can be correct; a cuboid approximation of a ceramic jug is not.

## 11. Broader atmosphere (context, not an asset-level mandate)

The intended world combines rural charm, natural wilderness, mystery and occasional Gothic darkness. References include Kakariko Village in *Ocarina of Time*, the Meadows and Black Forest in *Valheim*, Channelwood in *MYST*, the melancholy acoustic atmosphere of *Diablo*, and spooky architecture in *Conker's Bad Fur Day* and *RuneScape*. Borrow their atmospheric qualities rather than copying specific assets, music or textures.

Keep the current colors and atmosphere as the baseline. The same material and geometric vocabulary should support welcoming villages, old machinery, deep forests and abandoned haunted estates. Dark does not require gore. Sound and understated, melodic, sample-based music can reinforce place and physical activity, but are separate from model geometry tasks.

### Sculpting and scale

The owner points to the craftsmanship of community builds in **EverQuest Next Landmark**. Aim for finely sculpted, editable geometry with deliberately pixelated material detail. Compare a characteristic profile at hand distance and across the clearing. Preserve intermediate shapes such as the ledges in a cliff, the spread of a root and the shoulder of an arch at both distances.

- For [terrain and sculpting](../docs/Terrain_Scales.md), start ordinary landscaping at **250 mm**, refine through **125 mm** to **62.5 mm**, and reserve finer work for features such as carved trim, narrow drains and fractures. Carry slopes and deliberate facets across tool boundaries so the shape reads continuously.
- The survey's finest physical sculpting pitch is **7.8125 mm**, eight engine addressing increments per cell. “8 mm” is shorthand. The everyday game asset pitch remains open. Vary the material pattern's scale separately.
- Keep a uniform interior compact. Spend samples where the surface turns, the material changes or a player makes a cut. Inspect deliberately sharp seams alongside slopes, partial cells, bevels and curved approximations. Distinguish the supported shape templates from any experimental reconstruction.
- Give granite fractures and irregular weathered planes, sandstone bedding, limestone cavities, sand a continuous fall, and worked stone a flat bearing face. Let wood taper and branch. These cues belong to art direction. Physical identity and inventory come from the applicable material owner.

The [G1 comparison](../benchmarks/results/Sculpting.md) exercises a separate procedural boundary candidate. Its plates are geometry studies. The engine's existing MVX authoring and inspection conventions still apply to production assets.

The [G2 tree close-ups](../benchmarks/results/Sculpting_G2.md) show the owner's preferred approach for organic transitions. Keep the warm palette and readable pixels. Give a root flare, fork, sawn rim or concave knot actual depth by fitting slopes across neighbouring voxels and rounding shoulders. Inspect a grazing silhouette, the material view and the shape underneath a cut. Compare a continuous ramp and a quarter-pipe bend with the staircase they replace. The tree uses a generated in-memory plane table alongside native shapes. It does not extend the MVX file registry.

The [oak comparison](../benchmarks/results/Sculpting_G3.md) extends the same principle into the wood. Keep a deliberate bevel on a sawn edge, turn several facets through a rounded shoulder and use a sequence of angled cells to describe a concave channel. Check the result in the normals view and from the side. The curve should remain visible after a new cut. Growth bands can retain their pixel edges.

### Owner's reference collection

Use these original files as visual references only. Borrow relationships among shape, colour, light and scale. Develop original subjects and layouts. Lighting should eventually respond to the surroundings as conditions change.

| View | What to study |
|---|---|
| [Sunlit woodland](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_00_21%20PM.png) | Separate silhouettes with depth, warm shafts and cool occluded foliage. |
| [Hillside settlement](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_00_31%20PM.png) | Give individual steps worn edges. Preserve load-bearing faces and plausible joints. |
| [Coastal longhouse](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_00_35%20PM.png) | Keep the distant roof clear against the sky. Use foreground grass to frame the view. |
| [Treetop dwellings](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_00_59%20PM.png) | Contrast vertical trunks with suspended spans, crafted joints and mist. |
| [Ornate interior](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_01_06%20PM.png) | Use carved reveals, recessed openings and pools of local light to frame a brighter view. |
| [Foggy wetland](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_01_09%20PM.png) | Follow the transition from trunk to root to water. Reserve edge highlights for wet surfaces. |
| [Autumn banks](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_01_15%20PM.png) | Break up the shoreline with faceted rocks. Change reflections and foliage with the environment. |
| [Columnar mountain](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_01_18%20PM.png) | Use coherent geological repetition where appropriate, such as basalt columns with irregular heights. |
| [Island panorama](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_01_22%20PM.png) | Preserve memorable landforms, silhouettes and regional colours across distance. |
| [Torchlit masonry](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_21_31%20PM.png) | Let small chips and bevels catch warm light against cool, simple planes. |
| [Stone passage](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_21_36%20PM.png) | Shape voussoirs, arches and pillars. Carry real clearance through their openings. |
| [Desert settlement](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_21_39%20PM.png) | Build a local palette from the surrounding geology. Give sandstone both beds and worn edges. |
| [Volcanic landmark](../docs/references/ChatGPT%20Image%20Dec%2028,%202026,%2005_21_43%20PM.png) | Preserve a distinctive skyline and readable intermediate ridges, even in haze. |

## 12. Repository guidance

The [game asset instructions](../AGENTS.md#game-asset-authoring) point to this guide, the [cast iron stove](Cast_iron_stove.mvx) and its [reference sheet](cast_iron_stove_reference.png). Keep a requested rough blockout clearly labelled. Task-specific requirements and the repository instructions take priority.
