# Shared material appearance

## G1i fabric

Choose **Fabric** explicitly for the [new static textile brushes](Make_Voxel_Object.md#fabric-and-wicker). Family 6 combines crossing periodic thread patterns and fine grain. It adds one 49,152-byte pair of grayscale fields, bringing the shared bank to 294,912 bytes. The first five families keep their IDs and offsets within the bank. Use matching shaders and client. The new family can appear on any paint. Cloth stock uses the [physical catalogue](../game/gameplay/Authored_scene.md#catalogue-and-working-geometry) independently.

Compare [authored](../benchmarks/results/g1i/linen.png), [uniform](../benchmarks/results/g1i/linen-uniform.png) and [original](../benchmarks/results/g1i/linen-legacy.png) from the same camera. The ridges and contrasting borders remain present with detail disabled.

## G1h stone palette

[New stone](Make_Voxel_Object.md#make-a-stone) sets the shared mineral field with per-paint settings. Sedimentary paints use directional variation, granite uses stronger fine variation, marble and quartz have vein accents and obsidian has low contrast. Moss and its tips use foliage variation and bind to plant stock. Basalt defaults to columns and slate to layered plates. Painted bands and the fracture profile survive switching off detail. Physical identity follows [explicit slots](../game/gameplay/Authored_scene.md#geological-materials).

In [Stone Studio](Asset_Library.md#stone-studio), the client packs the quarter turn into the low two bits of the positive display scale. A plain turn still means native size. Inverse transformation of both ray origin and direction preserves the world hit distance. The shared field samples object-local metres at the displayed size. Paint placement and cell pitch scale with the object. Scaling does not synthesize finer cuts or new strata.

## G1g branch surface

[Prepared and direct views](Modular_Shared_Botanical_Geometry.md#g1g-prepared-shoots) keep the existing sculpted trunk. On the analytical secondary wood, the shared wood field gains warped longitudinal grooves in section coordinates. Pigment and shading normal vary with section radius and projected footprint. They fade toward fine twigs and distance. The pattern restarts at a section joint. Uniform and original detail comparisons bypass the extra groove pass. The prepared foliage uses a small baked palette. Use direct or the single native part for paint and finish checks.

## G1f attached parts

[Native botanical occurrences](Modular_Shared_Botanical_Geometry.md#g1f-continuous-preview) keep the Maker palette, appearance and per-paint orientation in the original component coordinates. Species and shoot tints modulate the palette in assemblies. Y shows the original colours. F2 cycles overrides including uniform colour. Selective finish uses the native marked-face normal before the occurrence transform. The supplied parts use flat facets. The comparison sheet has one colour and loses the local ridge and painted detail. Fine geometry uses ambient fill and sun with two-sided transmission on blades. Only the carved field participates in forest shadows. [Images](../benchmarks/results/g1f/README.md)

## G1e botanical appearance

[Prepared crowns](Modular_Shared_Botanical_Geometry.md#g1e-sculpted-preview) reuse the production bark carving, birch markings, foliage tints, ambient fill, transmission, haze and shadow traversal. Colour noise follows the placement frame in metres. F2 Uniform removes bark and blade colour variation while preserving relief and light. F2's other shared sampling styles apply to the small plants and ordinary objects. Petals and blades inherit plant colours with local variation and a simplified two-sided sun response. They have no separate shadow pass. The shelf supplies geometry, independently of paint. [Visual controls](../benchmarks/results/g1e/README.md)

## Per-paint mapping in G1d

A shared base field can now have a `paints1` array of 24 unsigned field settings in paint order 1–24. Zero inherits the base. Nonzero entries require an existing palette slot, the same version 1 validation and a shared base. Legacy files emit no array. See [Maker controls](Make_Voxel_Object.md) and [mixed components](Asset_Library.md). The recipe changes presentation only. Registered bytes still participate in compatibility checks. A 25-word table including the unused empty slot precedes each GPU inspection image. The selected paint resolves family, intensity, repeat and axis. An F2 comparison can override its sampling style. The original and uniform paths bypass the table.

The chair and hammer handle use vertical walnut grain and separate metal settings. MVX mapping follows the installed object's pose, including cuts. A baked stamp loses its source frame. When one slot covers perpendicular boards they still share one axis. The [botanical sampler](../client/renderer/shaders/flora.glsl) instead projects metres along each rotated section, across its local width and through its depth. Bark and foliage share existing families. Uniform size changes physical extent while repeat stays in metres. Segment phase restarts at each socket. This gives local alignment without continuity across joints. F2 Original uses procedural noise for analytical plants because they have no old MVX cells. The previous G1c comparison below still describes the original object-wide controls.

[Maker](Make_Voxel_Object.md#profiles-and-material-detail) · [Room Studio](../game/gameplay/Authored_scene.md#room-studio) · [G1c comparison](../benchmarks/results/g1c/README.md)

## What changes the surface

| Input | Owner and effect |
| --- | --- |
| Cell pitch and shape | The MVX object defines occupied planes, volume, boundary and physical scale. |
| Physical material | The game binds each used paint slot explicitly in [materials.txt](../game/content/objects/materials.txt). A different texture never grants inventory. |
| Base colour | The palette supplies the unlit RGB. Two colours can use the same grayscale samples. |
| Appearance family and strength | One object setting chooses a shared tile or infers one by paint slot. The percentage multiplies the signed variation. |
| Pattern scale | Repeat spans 128, 256 or 512 mm in material coordinates. |
| Detail | The physical sampling grid, native sample spacing and projected pixel footprint jointly limit visible resolution. A finer grid cannot recover frequencies absent from the tile. |
| Selective finish | Optional face records adjust a shading normal on the chosen surface. A cut exposing an unrelated face does not inherit that polish. |
| Lighting | The view uses its own lights, shadows and display conversion after colour variation. |

## Version 1

[CPU implementation](../game/content/appearance.hpp) and [Vulkan sampler](../client/renderer/shaders/appearance.glsl) use the same six families in order. By paint assigns wood to slots 17 and 18, mineral to 6, ceramic to 19 and 20, foliage to 21 and above, and metal elsewhere. These are artistic defaults for the standard palette. Repaint or choose an explicit family for unusual palettes. A field override affects the entire object, even pot and bloom in one assembly.

MVX1 may carry a nonzero unsigned `field1` header value. Low four bits select the mode, bits 4–7 select automatic (0) or a family (1–6), bits 8–15 hold strength 0–80, bits 16–17 encode the repeat exponent 0–2 and bits 18–19 select X, Y or Z (0–2). Higher bits must be clear. Invalid fields fail admission. Without a field the previous variation flag selects the original cell shader or uniform colour. Turning variation off bypasses the field. Older readers may reject the extension. A changed registered file still requires matching content on every peer. Field selection changes no inspection words, shape, cuts or collision bounds.

Each family occupies 12,288 words with four linear 8-bit samples per word, low byte first. A periodic harmonic pattern with hashed grit is centred around code 128 at initialization. One 128 × 128 plane precedes one 32 × 32 × 32 volume. A process shares the CPU bank. The shared scene reserves one copy in the existing Vulkan word buffer before the object table. Instance records refer to a setting, never a private image. Asset files carry no map bytes. This experiment assumes the same generator on both ends. Cross-library transcendental rounding has no bitwise guarantee.

Take the local hit in metres including its chunk origin. Y and Z swap the indicated axis with X. The plane uses (x, y + 0.75 z) so that top and end faces keep a continuous phase. It can stretch or streak along the projection direction. Volume sampling uses all three coordinates. Movement and quarter turns preserve the object's frame. Newly exposed cuts sample the remaining solid at the new point. A stamp baked into another object, including a mirrored stamp, uses the destination field and phase. It has no independent source mapping. Adjacent instances can restart patterns. There is no joined-board UV system.

| F2 | Display |
| --- | --- |
| 0 | Authored setting |
| 1, 2 | Uniform, original procedural |
| 3, 4 | Shared plane or volume sampled on a 4 mm grid |
| 5 | Hybrid with 80% tile and 20% broad local sine |
| 6, 8 | Crisp 16 mm or 2 mm grid |
| 7 | Native bilinear plane or trilinear volume |

Modes 5–8 use volumes for mineral and planes otherwise. Crisp sampling takes the grid midpoint then the containing texel with periodic wrap, including negative coordinates. Filtered sampling interpolates around texel centres. Contribution falls linearly to zero between one and two projected sample widths using the larger of grid spacing and native pitch. Maker estimates the footprint from orthographic zoom and incidence. Runtime approximates it from distance and incidence. There are no mip chains. For signed sample (byte − 128) / 128, multiply display RGB by the square root of one plus sample times strength fraction times fade. This approximates gamma two. Highlights can clip. It does not imply full linear-light rendering or pixel identity between views.

Keep original content on its authored path. Use planes for the test boards, volume for the cut stones and compare filtered glaze on the vase. The [measurements](../benchmarks/results/g1c/README.md) cover a complete scene, with no isolated GPU sampler attribution. Studio's separate K experiment replaces two ground detail terms with world-aligned foliage samples. It leaves other terrain bands and geological classification in place. Neither study changes the production terrain default.
