# Spatial Engine — Modular Shared Botanical Geometry

## Botanical work paused after G1g

The owner considers the foliage sufficient for the current library. [G1g](../benchmarks/results/g1g/README.md) demonstrates hierarchical composition, direct reuse of authored parts, continuous fine branches, shared foliage assemblies, species and seed variation, and a dense mature crown. Keep both experimental and production trees available. Revisit bark continuity at major junctions, rendering and preparation cost, deformation and harvesting with later consumers. No production efficiency or physical integration claim follows from the pictures.

## G1g prepared shoots

[Controls](Asset_Library.md#crown-controls) · [Review](../benchmarks/results/g1g/README.md) · [Source and preparation](../game/content/branch.cpp) · [Intersection](../client/renderer/shaders/flora.glsl)

GARDEN3 revision 2 adds a 0/1 prepared flag and seven bounded integer settings, in the order listed under crown controls, ahead of the four revision 1 settings. The GARDEN2 payload retains the native sources. The loader validates the complete draft before replacement. Camera, current dial, bare view and fork suppression remain transient. GARDEN3 revision 1 keeps the previous generator. Earlier garden and production controls remain available.

The original field owns roots, trunks and carved limbs. For longer analytical boughs and twigs, sample a displaced centreline in five or two lengths. A bell-shaped displacement holds endpoints fixed. Transport the transverse axis by projection, vary the taper rate, keep matching end radii within a run and remap each fractional child socket. The overlap of inclined caps is visual. Small junctions still have visible facets. Two broadleaf or three pine assemblies grow from retained buds and inner fractions of their supporting axes. A separate stable thinning sequence selects stalks after generating the scaffolds. Changing the bud gap setting consumes the same random draws at omitted buds.

Each species and blade choice has three shared variants. The [outer bounds](../game/content/botanical.hpp) transform each shoot root box into the parent frame. A packed shoot retains its original source and direct hierarchy. The second query takes a shared, nonperiodic 32³ local image. Sample four quarter offsets through the mid-plane of each occupied Maker cell, including the raised layer, against its actual shape planes. Transform these and samples of the stem axes into the shoot. Each occupied cell stores one nearest plane with the production 16-bit facet encoding, a three-bit index into eight tinted colours, and an extra byte indicating sampled octants. The shader walks that local box and accepts a two-sided clipped plane or solid core. The mask approximates the extent of a plane. It cannot separate crossing blades or reproduce all thickness, cuts, finishes or fine paint. Direct and Y retain the native queries.

W exchanges the uploaded representation while retaining both derived forms on the CPU. Placement edits reuse definitions. Changes of recipe rebuild affected packets conservatively, and reloading the shelf invalidates the shoots. Bare view uses direct stems. The existing upload limits and failure behaviour apply. No per-frame bake, regional change, new simulation ownership or collision contract. Compare [bounded checks](../tests/branch.cpp) separately from visual quality.

## G1f continuous preview

[Graphical controls](Asset_Library.md#attached-grove) · [Visual evidence](../benchmarks/results/g1f/README.md) · [Shared packets](../game/content/branch.cpp) · [Woody selection](../game/vegetation/orchard.inl)

GARDEN3 revision 1 records study (0 specimen, 1 branch, 2 part), global part choice (0 recipe, 1 through 5 in shelf order), zero-based selection and isolation, followed by a complete GARDEN2 package with choice zero. The nested GARDEN1 records carry identities, seeds, placement, size and yaw. The five embedded MVX1 byte strings bind geometry and appearance. Invalid selections, versions, malformed sources and excess allocations fail before replacing the draft. Foliage, fork and outline visibility, camera, undo history and draw packets are transient. Preserve revision 1 reconstruction when changing the recipes. Earlier files keep their earlier renderers.

[Generator](../game/vegetation/forest.cpp) records parent indices and pine fractions while growing the reference paths. Root sockets still follow the earlier collar rule. A leader, root or substantial fork gets a field axis. A fork needs its parent in the field and a terminal radius of at least 1.92 field units. All other limbs are removed before packing and carving. Child starts are limited by the parent's socket radius. The large oak's upper taper is a Studio adjustment. Foliage ellipsoids guide shoot directions and spread. They supply no occupied geometry to this mode.

[Preparation](../game/content/botanical.hpp) walks sockets in source order and indexes the resulting bounds. Positive taper means an analytical section. Zero keeps the earlier pointed profile. Negative values −1 through −5 select a solid, −9 keeps the coordinate axis of a field limb and −10 through −18 select a shared shoot. A shoot has its own local +Z frame, two connected lengths, lateral stalks and native occurrences. The renderer saves one continuation when entering a shoot. Local IDs are scoped by planting, specimen and occurrence. They have no independent persistence or simulation clocks.

Maker X follows the occurrence, Z spans the blade and Y sets thickness. Socket (0, 0.5, width/2) lies at the base of the first layer. Anisotropic scale is deliberate. [Native rendering](../client/renderer/shaders/flora.glsl) transforms the ray, reuses the ordinary MVX plane clips, palette, paint overrides and finish fields, and maps normals by the inverse transpose. The centred, contiguous base-layer shelf contract still applies to permit the sheet comparison. A native occurrence preserves both layers within this contract. The direct view, sampled sheet, G1d analytical leaf and G1e spatially repeated fitted sprays remain distinct.

The field shares the forest shadow path. Fine parts are depth composited with sun, ambient and transmission terms. Their overlap at inclined joints, absence from the shadow pass and subpixel loss preclude a claim of exact optical or physical union. Keep the regional pack and game mechanics unchanged.

## G1e sculpted preview

[Studio controls](Asset_Library.md#botanical-shelf) · [Measurements](../benchmarks/results/g1e/README.md) · [Source and packet](../game/content/sculpted.cpp) · [Tree preparation](../game/vegetation/orchard.inl)

**Source.** GARDEN2 carries the tree outline selection (0 species default, 1 lobed, 2 serrate, 3 quill), five complete bounded MVX1 files encoded as hex in shelf order and the GARDEN1 planting list. Loading uses those copies even if the shelf changes. K explicitly reimports the current files. Unsupported versions, invalid profiles, malformed sources, duplicate roots and over-budget arrangements fail before replacing the current draft. F7 in production comparison saves the sculpted recipe. GARDEN1 saves the analytical control. Geometry and generator changes require version review. Structural indices are local to this reconstruction.

**Composition.** Oak 133, pine 169 and birch 206 reproduce production limb and crown envelopes at local scale. Other seeds perturb the production deterministic sequence. Each woody record retains its parent, fractional socket, actual endpoints and radii. Root collars retain an offset inside the trunk. A terminal spray record stores its centre and positive extents through the two corners encoded as start and end. Twig bundles carry transformed blade attachments and are prepared separately. Periodic detail is selected spatially inside the crown volume. Its fine twigs have no unique physical connection to a specific branch. Hazel 428 uses three smaller, displaced oak leaders under one planting ID.

**Preparation.** Each distinct species, seed and bare state gets a sparse field including bark relief. Each species and selected profile shares eight fitted spray patches across variants. A 40-byte woody instance references a block or the production library. Small stems and centres use the analytical hierarchy with folded, two-sided, zero-thickness display sheets clipped to the sampled widths. Bounds, appearance and occupancy remain separate. The new Studio reserve is 4,500,000 words in addition to G1d's 720,000. Twenty plantings remain the upper count. Byte limits can bind earlier. Crown caches live for the current draft. A cold change may block the editor.

**Scope.** These are visual recipes and private placement. No picking of individual leaves, authored physical bonds, authoritative mass, detachment, damage migration, growth or region-wide replacement. The longer research proposal below remains prospective.

## G1d implemented subset

The [garden register](Asset_Library.md#plant-recipes) and [illustrated experiment](../benchmarks/results/g1d/README.md) qualify a bounded Studio preview. The longer proposal below remains prospective.

[Generation and preparation](../game/content/botanical.hpp) use version **GARDEN1**. Each row stores positive planting ID, kind, seed, size percentage, yaw in degrees and local XYZ centimetres. One specimen contains parent-before-child sections, socket fractions along parent axes, oriented transverse vectors, half-widths, depth, end ratio and colour. The root frame is the specimen origin. Children grow from the corresponding point on their parent's axis. Part numbers are one-based construction order within this version, species and seed. Recipe changes may renumber branches. They are unsuitable for persistent damage without a migration rule. The file regenerates the hierarchy on demand. Changing the recipe code requires explicit version review.

[Preview](../client/renderer/shaders/flora.glsl) clips rays against octagonal tapered sections and pointed four-sided sections with a midrib at 40% length. These are local analytic solids. They introduce no native MVX template. They reuse the axial taper and paired-slope ideas at different dimensions. Needle groups and leafy tree sprays stand in for finer anatomy. Short plant petals and blades can be placed individually. The material axis follows the section. Whole plants support yaw and positive uniform scale. There is no botanical mirror operator or freehand parent editor.

A derived pre-order bounds index packs each unique kind and seed once per draft. A 32-byte placement record supplies the transform and ID. Up to 20 placements share a 720,000-word Studio budget. The grouping is a rendering and authoring convenience. There is no mechanical bond between neighbouring roots. [Checks](../tests/botanical.cpp) exercise parent reconstruction, prepared axes and bounds, seed reproducibility, sharing, size, overflow and rejection. This version rebuilds the bounded preview when edited. It does not replace the production forest, publish plants to other players or implement harvest, bending, fracture or detached inventory.

> G1c supplies a [small authoring control](Component_Library.md) with tapered stems, mirrored leaves and repeated flower heads. Stamps bake into native cells. Only whole placed definitions share runtime geometry. Use the [comparison with wildflowers](../benchmarks/results/g1c/README.md) when testing species silhouettes. Hierarchical sharing, attachment strength, growth and branch dynamics remain proposals.

> **G1b implementation note.** [The potted flower](../benchmarks/results/g1b/README.md) demonstrates a short faceted sweep, tapered ridge and cupped blade at 256 cells/m, with rotated and mirrored saved parts baked into one occupied definition. One connected sample establishes neither general junction continuity nor shared live plant structure, growth or species generation. Those remain proposals.

**Reference and architectural proposal · Revision 0.1 · 1 January 2027**  
**Reference game:** *A Simple Little World* — What will you make of it?  
**Status:** Proposed post-C3 research and development direction; not an implemented capability or a replacement for the canonical engine contracts.  
**Suggested repository location:** `docs/research/Modular_Shared_Botanical_Geometry.md`

## 1. Purpose

Develop vegetation from reusable, material-bearing shapes assembled into procedurally generated botanical structures, rather than treating every plant primarily as a monolithic sculpted model.

A tree is a trunk, branches, smaller branches, twigs, stalks and leaves connected through a hierarchy. A flower can be a stem with leaves and a flowering head, itself composed of smaller structures. A tuft of grass, a weed cluster or a flowering patch can be an arrangement of several independently rooted or genuinely connected plants. All can draw from a shared botanical geometry library.

The proposal aims to improve several things together:

- Visual variety and species-specific silhouettes without a large library of unique whole-plant assets.
- Fine, sculpted geometry with natural spacing, taper, curvature and negative space.
- Hierarchical motion, bending, detachment, fracture, felling and harvesting.
- Reuse of immutable geometry, local frames and prepared computational representations.
- Efficient rendering through batching, instancing, hierarchical rejection and retained aggregates where measured beneficial.
- Compact persistence: regenerate unchanged information; retain accepted individual changes.
- Practical botanical authoring tools that the owner and Codex can both use.

**The goal is not to simulate every leaf as a rigid body, nor to replace every existing plant asset with thousands of draw calls.** The structural definition, authoritative physical state and selected computational/presentation representation are separate responsibilities.

> Store the vocabulary of botanical shapes, the rules describing their arrangement, and the information that makes each specimen unique. Materialize only the detail required by the current physical or presentation task.

## 2. Relationship to the current engine

At the reviewed C3g checkpoint (`712293b558f74949df3b0ddf0da85fe294a4cfb5`), the forest generator already constructs tapered limbs, branches and foliage sprays before preparing shared sculpted specimens. The forest library is therefore already a form of geometry sharing. The proposal is to retain and exploit its finer structural relationships, not to claim that shared geometry is new to Spatial Engine.

The current harvesting implementation uses axial sections, approximate sampled support and cylindrical contacts. WQ11 established trees caught against other trees, grounded timber support, renewed movement when supports are removed, and persistent foliage groups. Its documented limits include planar timber motion, incomplete branch contacts, and leaf-parent accounting rather than independently mass-bearing botanical leaves.

The prepared forest package was measured at 38,604,116 bytes in C3. Its validated loading took 49.55 ms versus 1,423.83 ms for regeneration plus exact comparison in the documented local run. Retain that successful preparation strategy and the current renderer as controls. A modular library is a candidate improvement, not a proven speedup over those controls.

Do not interrupt C3 consolidation or replace the current Riverlands generation without deliberate approval. This proposal should guide subsequent vegetation work and relevant authoring-tool design.

## 3. Architectural model

Maintain the following distinguishable layers. These are responsibilities, not a requirement for six new libraries or universal abstractions.

| Layer | Responsibility | Example |
|---|---|---|
| Shared shape definition | Immutable local geometry and applicable derivable properties | Tapered limb, oak leaf, curved grass blade |
| Botanical recipe | Species or growth-form parameters, rules and permissible shape choices | Oak branching, pine whorls, flowering weed |
| Specimen structure | Stable generated arrangement of parts and attachment frames | One oak's trunk, branches and leaf-bearing twigs |
| Authoritative instance | World placement, material ownership and accepted changes | A damaged tree, cut stem or harvested flower |
| Computational views | Appropriate structural, collision, wind and material representations | Beam segments, aggregate leaf area, subtree bounds |
| Presentation views | Prepared geometry, instance batches, clusters and distant approximations | Near leaves, branch packet, distant crown |

The intended relationship is:

```text
Shared botanical shapes + growth recipe + seed
                        |
                Specimen structure
                        |
        World placement + accepted changes
                        |
                Authoritative state
                /        |         \
      Material/geometry  Physics    Presentation
          queries        owners       views
```

One authoritative source, multiple appropriate computational views. Use existing spatial domains, local frames, material operations, change journals and prepared representations before creating new facilities.

## 4. Shared botanical geometry library

### 4.1 A vocabulary, not a catalogue of entire plants

Begin with a modest vocabulary dictated by the specimens being developed. A shape family may offer a small number of sculpted variants rather than a single shape repeated everywhere.

| Family | Candidate reusable shapes |
|---|---|
| Woody structure | Root flare, straight limb, tapered limb, curved limb, branch collar, fork or junction |
| Small woody structure | Twig, short branch, bud-bearing tip, flexible shoot |
| Herbaceous structure | Straight or curved stem, segmented stem, leaf stalk (petiole), flower stalk, runner |
| Broad foliage | Narrow, oval, lanceolate, lobed and irregular leaves; folded and curved variants |
| Conifer foliage | Narrow needles, needle bundles and prepared sprays derived from their arrangement |
| Grass and sedge | Flat, curved, folded or tapering blades; seed stalks and seed heads |
| Flowers | Bud, petal, sepal, central disk, tubular flower, composite head or floret cluster |
| Other organs | Seed pod, fruit, cone, basal rosette and, where useful, underground bulb or storage organ |

A flower bud and an underground bulb are different structures. The editor and recipes should allow the relevant growth forms without assuming all flowering plants have bulbs or all weeds share the same morphology.

A shape may be authored using the current shaped-cell geometry, an existing supported mesh or analytical representation, or a compatible combination. Do not mandate a new asset format. Preserve full usable geometry independently of optional authoring history where practical, consistent with the project's blueprint direction.

### 4.2 Shape-local information

A reusable shape needs only information required by supported uses, such as:

- Stable shape identity and compatible revision.
- Local origin, bounds, geometry and material references.
- Optional named attachment locations or frames for useful connections.
- Applicable cross-sections, volume, surface or projected area, and centre of mass/inertia information that can be derived or prepared economically.
- Compatible rendering and collision representations where needed.

An attachment location may be a parameterized point along a limb rather than a stored socket for every possible branch. A branch junction may be generated or derived from neighboring shapes rather than represented by its own permanent object.

The shape library is immutable during normal physical advancement. Instance deformation and damage must not mutate the shared asset for every other plant.

### 4.3 Transform and variation

A small set of geometry can produce many different specimens using translation, orientation, axial rotation, scale, length-to-thickness ratios, selected curvature variants, and limited palette variation.

Use nonuniform scaling only where the shape provider, geometry queries and relevant physical calculations support it. For an affine transform, volume scales by the absolute determinant of the linear transform; mass must follow the accepted material density and effective volume. Normals and inertia must be transformed or recomputed correctly rather than treated as uniformly scaled quantities. Negative or degenerate scales, unsupported shears, disconnected joins and invalid cross-sections require explicit validation or rejection.

Avoid counting overlapping branch collars, junctions or leaf bases as duplicate material. Define ownership and union/subtraction or disjoint partition rules for the actual supported joins. Decorative relief may use a documented approximation, but rendering overlap cannot silently become additional physical stock.

## 5. Procedural specimens

### 5.1 Trees

A tree generator should establish a trunk and root arrangement, then place branches at suitable locations. Those branches may produce smaller branches, twigs and terminal foliage. Preserve species-specific growth characteristics rather than relying on uniformly random branching.

```text
Rooted specimen
  Trunk / leader
    Primary limb A
      Secondary limb A1
        Twig
          Leaf stalk -> leaf
          Leaf stalk -> leaf
      Secondary limb A2
    Primary limb B
      Twig group -> needles or leaves
    Trunk extension / fork
```

Useful recipe parameters include height, taper, diameter range, lean, curvature, branching height, branch spacing, angle and azimuth distributions, branching depth, bud placement, crown shape, leaf spacing, leaf dimensions and foliage porosity. Local environmental inputs may influence generation where supported, but live biological growth is not a prerequisite for modular geometry.

Examples:

- Oak: irregular spreading primary limbs, forks, varied angular secondary branches, open crown with visible woody structure.
- Pine: dominant leader, tiered or whorled branch arrangement, tapered crown and narrow needle geometry.
- Willow: curved spreading branches, hanging flexible shoots and narrow leaves.
- Birch: lighter slender branching, finer twigs and comparatively open crown.

Reuse the current bark detail and art direction. The first generator need not support every species; validate one broadleaf and one conifer before broadening the catalogue.

### 5.2 Flowers, weeds and herbaceous plants

The same concept is particularly promising for smaller vegetation. A flower is often a much simpler structural assembly than a tree and may be a useful early test of the geometry and batching architecture.

```text
Rooted flowering plant
  Basal leaves / rosette (optional)
  Stem A
    Leaf stalk -> leaf
    Branching stem
      Bud -> flower head
    Terminal flower head
      Central disk + petal ring
  Stem B
    Leaves
    Bud or seed head
```

A daisy-like head could use a shared central disk and one or a few petal shapes placed radially, with seeded petal count, orientation and curvature. A bell-shaped flower may instead use a prepared whole-flower shape where that is cheaper or visually superior. A weed may have a basal rosette, several branching stems or a single seed stalk. A sedge may have multiple narrow blades rising from the base, with separate seed stalks. These are growth recipes using the same small geometry vocabulary, not different rendering engines.

### 5.3 Patches, clumps and colonies

A patch is useful both as an authored content unit and as an economical spatial/presentation aggregate. It must not automatically imply a single physical owner.

```text
Patch placement + patch seed
  Specimen 0: rooted flowering stem
  Specimen 1: three-stem plant
  Specimen 2: grass tuft
  Specimen 3: small weed
  ...
```

A patch recipe may describe density, irregular spacing, species mixture, specimen scale, orientation, local terrain support and distribution. Derive each specimen's local placement from the patch when appropriate. Avoid grid-like repetition; preserve distinct plants, visible stems and useful negative space.

Distinguish three cases:

1. **Independent plants:** a patch groups unrelated rooted specimens for generation, discovery or rendering. Cutting one must not cut the others.
2. **Multi-stem plant:** stems share a real root or crown, so physical or material relationships may be meaningful.
3. **Connected colony:** runners, stolons or rhizomes represent real connections where modeled. Do not invent underground connectivity merely because plants are close together.

The same ground-cover mechanism can author grass tufts, mixed weeds, reed clusters, flower beds and scattered roadside plants. Individual petal and blade placements can often be derived from a retained arrangement rather than stored for each patch.

## 6. Identity, hierarchy and deterministic generation

A plant's unchanged structure should be reproducible from a stable specimen identity, compatible recipe/library revision, seed and placement. Retain the generated structure when doing so is more economical than deriving it repeatedly.

Use stable part identities based on meaningful parent/attachment relationships or persistent local IDs. Do not rely on transient vector offsets, render-list indices or traversal order for saved damage. Consider independent random substreams keyed by stable parent identity and growth role, so adding a leaf variant does not arbitrarily change unrelated branch choices. This is an approach to evaluate, not a prescribed hash or PRNG.

For a given compatible recipe and seed, the relevant generated geometry, material ownership and identities must be reproducible across supported loads. Version the recipe and shape definitions when changes alter historical physical meaning. Preserve old generation where required, or implement an explicit migration with evidence.

Typical sparse per-specimen changes could include missing branches, cut surfaces, altered attachments, persistent deformation, growth stage and detached material. Do not serialize every unchanged leaf, branch or derived transform if the information is reproducible.

When a branch becomes detached, retain its subtree identity and local geometry where practical. Assign the subtree to a new appropriate physical owner and transform its local frame into the accepted world pose. A branch with hundreds of leaves should not automatically require hundreds of new independent physical bodies.

## 7. Physical attachments, deformation and felling

### 7.1 Attachments

An attachment is not necessarily a freely rotating hinge. Branches and stems have material continuity, cross-section, bending and torsional resistance, and possible failure under load. The attachment frame describes the relationship; the selected physical model determines supported behaviour.

A rigid parent-relative transform may suffice for undisturbed material. An elastic beam, compliant connection, reduced segment chain or another existing compatible mechanics owner may represent an active structural portion. Begin with reduced, independently testable mechanisms rather than a full continuum elasticity solver.

For illustration, an ideal solid circular beam has second moment of area `I = π d⁴ / 64`, so its flexural rigidity `EI` is strongly dependent on diameter. Length, taper, material properties, attachment structure and load distribution also matter. Do not turn this observation into a universal branch-flexibility coefficient.

### 7.2 Wind

Separate inexpensive presentation-only motion from authoritative deformation:

- Leaf flutter and subtle wind sway may be derived in presentation when they do not affect physical obligations.
- Branch deformation affecting collision, stress, support, detachment or material transfer must use an appropriate authoritative representation.
- Aggregate foliage mass and aerodynamic area at twig, branch or crown level when supported. Refine the representation when individual interactions actually require it.

Wind load, shelter, crown porosity and mechanical response should derive from applicable geometry and material properties, within demonstrated model limits. Do not claim two-way regional atmosphere coupling merely from animated vegetation.

Physical activity and activation depend on forces, changes, support and deadlines, not the presence of a camera.

### 7.3 Felling and settling

Support two or more explicitly qualified representations or game fidelity options if useful:

- **Simplified:** detach the crown and use a reduced trunk body. Account for released wood and foliage as recoverable material, debris, litter or another explicit destination. Visual disappearance must not silently destroy physical stock.
- **Intermediate:** retain major branches as physical support/contact geometry, permit supported breakage and use grouped foliage. This is the proposed initial ordinary-play target, subject to cost and correctness evidence.
- **Detailed:** allow significant branches to bend, twist, fracture and transmit loads during three-dimensional motion and settlement.

The desired emergent sequence is crown contact, branch deflection, redistribution of support, possible fracture, trunk descent or roll, and settlement. The final orientation should arise from the actual supported contact and mass distribution rather than a scripted rotation. Removing a load-bearing limb should wake the assembly and allow renewed motion.

Current WQ11 planar contacts remain useful controls. Do not claim this three-dimensional outcome from a visual branch animation alone.

### 7.4 Smaller plants

The same relationship can support bending grass, disturbed flower stems, severed stalks, detached flower heads and grouped wind-driven leaves. Many small plants can use simpler physically meaningful representations than a tree, and some need no independent mechanical advancement until disturbed. A patch can retain aggregate aerodynamic or material information without requiring every blade to become a numerical owner.

If the game's eventual harvesting or trampling mechanics use these relationships, develop them through actual requirements; do not implement a complete plant biology or ecosystem simulation as part of this geometry proposal.

### 7.5 Conservation and physical thickness

Maintain material ownership and relevant mass, energy, momentum and outstanding obligations during supported attachment, detachment and representation transitions. When a moving assembly splits, derive appropriate inherited linear/angular motion and account for applicable impulses or losses. Numerical losses are not automatically heat or damage.

Use approximately 4 mm (1/256 m ≈ 3.90625 mm) as a **visual authoring guideline** for thin broad leaves, grass blades and similar elements, with thinner edges or needles where appropriate. It is not a universal geometry pitch, physical thickness or minimum resolution. A visually exaggerated leaf must not silently acquire the mass or stiffness of an equally thick dense solid. Represent effective material thickness, porosity or other applicable properties explicitly if geometry and physical material differ, and ensure the supported collision and query contract is clear.

## 8. Rendering, batching and spatial discovery

### 8.1 The opportunity

Shared shapes can be referenced by compact local transforms. Organize compatible occurrences into batches according to geometry, material, representation and relevant rendering requirements. Candidate strategies include:

- GPU raster instancing for suitable shapes or clusters.
- Packed shape instances and local-space intersection/traversal in the compute renderer.
- Shared branch or twig assemblies containing repeated shapes.
- Prepared merged or compact whole-specimen representations.
- Region/tile batches with hierarchical bounds.
- Retained coarse crown or ground-cover representations at distance.

These are alternatives and complementary views, not an instruction to replace the current world-column renderer. Evaluate the complete workload. Conventional rasterization, shaped-geometry traversal and hybrid paths remain legitimate where demonstrated beneficial.

### 8.2 Hierarchical batching

Batch at multiple useful scales. A leaf can be instanced individually, but many leaves can also form a prepared twig. A twig can belong to a reusable branch cluster. A whole tree can have a compiled representation for stationary or distant use. A small patch of vegetation can be grouped into a prepared tile view.

Hierarchy helps with discovery: reject a whole patch, tree or branch when its bounds cannot contribute. Do not blindly flatten and traverse every descendant at every step. Conversely, do not assume a deep hierarchy is always cheaper than a flat prepared packet; test both.

For animation or physical movement, prefer retaining local geometry and updating relevant parent transforms, deformation parameters or affected derived packets. Do not republish an entire tree's unchanged geometry because one limb bends. A detached branch should be able to reuse the same immutable shapes.

### 8.3 Representation selection

| View | Useful scope |
|---|---|
| Fine individual shapes | Close inspection, editing, cuts and localized damage |
| Branch/twig packets | Detailed plants, moderate deformation and grouped traversal |
| Prepared specimen | Ordinary unchanged vegetation and efficient whole-tree queries |
| Patch or crown aggregate | Dense ground cover, distant forests and coarse coverage |

These views derive from compatible structural information. Presentation distance and visibility cannot independently decide physical mass, collision, support or advancement. Physical representation changes require their own validity and conservation criteria. Distant active trees or plants remain physically active where obligations require it.

### 8.4 The cost risk

An instance reference is cheaper than a duplicate shape only when the complete representation and workload justify it. Millions of tiny instances can consume substantial transform storage, GPU bandwidth, traversal effort and preparation time. A compact shared whole-tree asset may be superior for many unchanged specimens.

Do not claim an improvement by comparing against fully duplicated per-leaf meshes: that is not the current forest baseline. Measure shared library storage, explicit and implicit instances, derived caches, indices, CPU preparation, uploads, GPU execution, complete frames and quality against the actual prepared forest and ground-cover paths.

## 9. Physical activity, publication and persistence

Use existing causal scheduling and sparse changes where suitable. An unchanged rooted plant need not receive an unconditional per-frame or per-tick numerical update. A supported resting branch should wake upon relevant support changes, loads, wind changes or other demonstrated physical events. Do not invent a sleep criterion merely to save CPU time.

Persist the information necessary to reproduce accepted state: recipe compatibility, specimen identity, placement, sparse changed attachments and any detached owners with their relevant geometry, motion, material and pending obligations. Prepared caches and presentation buffers should remain disposable where possible.

Publish stable identities, compatible shape/recipe references, affected transforms and state changes as required by the consumer. Share immutable data where safe; do not send whole vegetation fields or every fine leaf pose unnecessarily. Newly arriving observers must see the accepted current condition, including detached branches and removed foliage.

Test save/load through active deformation, felling, settlement and harvesting. Old Riverlands saves must not silently regenerate different physical trees underneath accepted cut histories. Use explicit version handling and retain historical controls.

## 10. Authoring and development tools

Integrate this direction with the C3h authoring principles. The editor and Codex should use the same validated authoring operations. Do not require a universal content format: compiled species recipes, typed definitions, prepared assets, editor-generated files and programmatic generation can coexist.

Develop only the tools needed for actual botanical content:

- **Shape inspection:** inspect local geometry, scale, attachment frames and applicable physical properties.
- **Specimen generator:** select a recipe and seed; preview, regenerate and inspect the resulting hierarchy with foliage hidden or shown.
- **Recipe authoring:** vary supported trunk, branch, stem, foliage and flower arrangement parameters; validate and save reusable definitions.
- **Patch authoring:** place and preview density, distribution, mixture and independent or connected specimen relationships.
- **Physical test fixture:** inspect wind response, load, support, cutting, detachment and felling with appropriate authorized controls.

Graphical tools should provide real visual feedback. Programmatic or CLI operations should share validation and be suitable for economical batch authoring. Keep authored initial conditions distinct from live world saves. Codex should actually author a second distinct specimen or patch through the tools after establishing the mechanism, with a content-only diff demonstrating reuse.

## 11. Proposed development sequence

This is a research and implementation sequence, not an instruction to start a new milestone during C3 or a commitment to new milestone IDs.

| Stage | Concrete result and decision gate |
|---|---|
| B0 — Baseline | Measure current prepared forest and ground-cover paths; preserve artwork, saves, relevant numerical controls and representative screenshots. |
| B1 — Shared geometry proof | Reuse a small shape vocabulary to produce a distinct broadleaf tree and a flower or grass/weed patch. Preserve stable attachments and independently check volumes/bounds. Compare prepared vs explicit instances. |
| B2 — Species and patch authoring | Produce an oak/conifer contrast and multiple herbaceous arrangements with the same mechanisms. Use graphical and programmatic tools. Validate a content-only variant. |
| B3 — Motion | Add inexpensive presentation sway plus one authoritative supported branch or stem deformation case. Compare against an independent reduced-beam or relevant existing mechanics control. |
| B4 — Detachment and felling | Demonstrate subtree detachment, support-aware three-dimensional settlement or a documented bounded subset, and material recovery. Retain planar felling as a comparator. |
| B5 — Scaling and integration | Measure dense vegetation, moving crowns, patch batching, near/far transitions, multiple active trees, observer independence, persistence and multiplayer. Select the best demonstrated views per workload. |

Do not demand that every plant be implemented before the first useful specimen is playable. Build upward first; expand sideways only as actual content or verification requires it.

## 12. Verification and performance acceptance

### Correctness

- Deterministic generation and stable identities across supported rebuilds, loads and independent implementations where applicable.
- Valid transforms, attachment continuity and occupied bounds; no accidental gaps or duplicate material at joined components.
- Independently checked volume, mass and inertia for representative transformed shapes and assemblies.
- Correct subtree detachment, inherited motion and material accounting; reject repeated harvest or invalid attachment changes.
- Branch/stem bending and contact checked against appropriate simple controls, with model limits documented.
- Equivalent accepted physical histories with and without observers, and through supported save/reload and multiplayer paths.
- Patch grouping does not create fictitious material connections or cause unrelated plants to change ownership.
- Presentation-only wind and LOD changes do not modify authoritative state.

### Visual acceptance

Compare silhouettes, spacing, crown porosity, bark and junction quality, leaf profiles, needle shape, flower heads, grass blades and patch irregularity. Use close, ordinary and distant views, moving and stationary cameras, lighting and shadows. Preserve the established atmosphere and the art direction: **pixelated, but not inherently blocky**. Prefer meaningful shape variation over obvious repeated foliage blocks.

### Performance experiments

Compare current whole-specimen sharing, explicit modular instances, hierarchical batches and prepared aggregates using equivalent or clearly identified quality. Include single specimen, dense forest, dense grass/flower patches, mixed vegetation, active wind, falling trees, detached branches, camera motion and distant coverage.

Measure preparation/startup, retained and peak memory, instance bytes and shared geometry bytes, allocations, CPU discovery and rendering preparation, uploads, GPU work, synchronization, complete frame intervals, physical advancement and publication. Report medians and relevant tails (P95/P99/max), keeping overlapping intervals separate. Measure costs of changed scenes independently from exact retained-image reuse. Record quality differences and all meaningful negative results.

Select representations by measured total cost and correctness, not instance count, primitive count or theoretical memory reduction alone. The existing prepared forest path remains a valid choice if it wins for a workload.

## 13. Non-goals and open decisions

This proposal does not require a universal plant ECS, a mandatory grammar language, a new renderer, a general soft-body engine, complete photosynthesis or root simulation, or independent physics for all leaves and petals.

The exact shape encoding, instance packing, attachment representation, generation algorithm, branch solver, batching strategy, LOD thresholds and physical fidelity defaults are open engineering decisions. Resolve them through bounded prototypes and matched evidence. The proposed intermediate felling fidelity and 4 mm visual thickness guideline are starting points, not final engine guarantees.

## 14. Repository references

Use current files when implementing. The following paths were inspected or discussed at the C3g review checkpoint and may change during consolidation:

- [`game/vegetation/forest.hpp`](https://github.com/DeityZeke/Spatial_Engine/blob/712293b/game/vegetation/forest.hpp) and [`forest.cpp`](https://github.com/DeityZeke/Spatial_Engine/blob/712293b/game/vegetation/forest.cpp) — shared specimens and procedural limb/spray generation.
- [`game/vegetation/harvest.hpp`](https://github.com/DeityZeke/Spatial_Engine/blob/712293b/game/vegetation/harvest.hpp), [`harvest.cpp`](https://github.com/DeityZeke/Spatial_Engine/blob/712293b/game/vegetation/harvest.cpp) and [`timber_contact.cpp`](https://github.com/DeityZeke/Spatial_Engine/blob/712293b/game/vegetation/timber_contact.cpp) — current timber ownership, reduced motion and support.
- [`benchmarks/results/Physical_Vegetation.md`](https://github.com/DeityZeke/Spatial_Engine/blob/712293b/benchmarks/results/Physical_Vegetation.md) — WQ11 contacts, foliage release, persistence and measured limitations.
- [`benchmarks/results/c3/README.md`](https://github.com/DeityZeke/Spatial_Engine/blob/712293b/benchmarks/results/c3/README.md) — prepared forest and renderer controls.
- [`game/README.md`](https://github.com/DeityZeke/Spatial_Engine/blob/712293b/game/README.md) and [`examples/VOXEL_ART_DIRECTION.md`](https://github.com/DeityZeke/Spatial_Engine/blob/712293b/examples/VOXEL_ART_DIRECTION.md) — content ownership and existing art direction.
- Consult the canonical spatial, interaction, material, environmental and verification contracts before choosing new mechanisms. Existing ground-cover, foliage, forest, support and rendering tests remain useful controls.

## 15. Guiding direction

A forest should not have to be a collection of unique, monolithic tree models, nor should a field have to be a collection of unrelated flat vegetation cards.

A tree, a flowering weed and a grass tuft can all be arrangements of shared botanical shapes. Their structure should remain available for real physical relationships, while their computational and presentation representations remain economical and appropriate to the task.

**Build the botanical vocabulary once. Arrange it into distinct plants and patches. Retain material ownership and structural relationships. Batch, prepare, derive and refine only where it is useful.**

This is a vegetation-specific application of Spatial Engine's broader principle: one authoritative source, multiple appropriate computational views.
