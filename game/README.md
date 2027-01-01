# Authoring A Simple Little World

[Play](../docs/Application_Lifecycle.md) · [Shared laboratory guide](laboratories/README.md) · [Migration register](../docs/C3_Migration.md) · [Historical controls](../games/README.md)

## Shared authoring

Use existing validated operations for new content whether you are working by hand or using Codex. For a missing capability, identify its owner, extend the smallest relevant mechanism, test it, expose it through the shared tool and return to authoring the requested content with that operation. Use the CLI for repetition. Inspect visual changes in the editor and play them in the game. Provide authorized setup or stepping for important slow or rare events while preserving the actual physical path.

[MillPlan](gameplay/river_mill_author.cpp) validates identity, support, stand clearance, transforms and mechanical settings for both [Studio](../Studio.cmd) and [mill_author](../tools/mill_author.cpp). Use [the recipe](gameplay/River_mill.md) to vary a placement or load. The [content diff](content/riverlands.mills) for the second site requires no solver changes. Test with [the same participant commands](../tests/mill_session.cpp) and [the Windows play check](../tests/RiverMills.ps1). Authoring initializes independent test instances. Accepted live stock belongs to a saved generation.

Use [Make Voxel Object](../docs/Make_Voxel_Object.md) for new editable material cells and mesh conversion. An exported MVX retains occupancy and palette data independently of its source mesh. Model import does not confer physics or gameplay permissions. Verify the asset's dimensions and palette before using it in another definition.

[The placement guide](gameplay/Authored_scene.md) covers the OBJECTS1 plan, stable instance identities and shape-aware queries. Use the [desktop regression](../tests/MakerDesktop.ps1) to exercise visible editing and inspect the results through the game. Keep definition files with the world version that uses them. The two stools share immutable occupancy. Independent poses do not entitle players to new timber.

## Installed example

Follow [the workshop](../docs/Shared_Riverlands.md#river-workshop) from [input](../client/session/shared_play.hpp) through [host validation](../server/application/shared_world.cpp) to [parcel and timber claims](gameplay/river_workshop.cpp) and the [range owner](gameplay/River_hearth.md). Placement and the native stove consume one recovered beam in sequence. One accepted aperture controls the air, the traversable gap and the published surfaces. The client derives shapes from committed masks. It cannot spend published stock or advance the fire. Use [the common-world test](../tests/river_workshop.cpp) and [desktop route](../tests/Workshop.ps1) for the next connection.

## Start with a playable change

Pick one action in Riverlands or a bounded fixture. Name the owners of geometry, material, time and saved identity. Write down legal inputs, supported scale, units, conservation or work checks, boundary conditions, expected refusal and an independent control before implementation. Run the action through the ordinary command path. Test headless, then play it with the overlay hidden and in a second client. Measure the complete workload before promoting a reusable part to the engine.

## Content and policy

- Author regional generation in [game/generation](generation/geology.cpp), survey and geology coupling in [terrain](terrain/terrain.cpp), vegetation in [vegetation](vegetation/forest.cpp) and ordinary interactions in [gameplay](gameplay/clearing.cpp). The game chooses names, recipes, bundles, levels, controls and consequences. Engine owners provide transferable operations and checked state. Leave pure presentation in the client or the game presentation adapters.
- For a reusable compiled recipe compare the [two suspensions](content/suspensions.hpp) and their [fixture](laboratories/stations.cpp). Vary dimensions and density at the definition. Derive mass and inertia in the physical model. Add a test with an independently calculated expectation and a refusal for incompatible loaded content. A new material label alone cannot change the laws. There is no universal material catalogue or general script interpreter.
- For art, follow [voxel direction](../examples/VOXEL_ART_DIRECTION.md) and verify the [stove](../examples/Cast_iron_stove.mvx) from multiple views in `Play.cmd --assets`. Distinguish authored cells from derived surfaces and analytical geometry. Respect existing palette, hard edges, negative space and stock identity. Keep source files available when shipping a derived cache.
- The [stove packer](../cmake/stove_asset.cmake) embeds the original MVX bytes so the dedicated process can run the same [geometry probes](laboratories/geometry_sites.cpp) without the graphical asset browser. A change to the source model requires rebuilding both ends and checking the [probes](../tests/geometry_sites.cpp).
- Native Windows Release Ninja builds use [prepare_forest](../tools/prepare_forest.cpp) to run the original generator and package the species reports and words in forest.asl. [The reader](content/forest_pack.cpp) checks build-bound SHA-256, size, header, dimensions, offsets, seed and count before use. Changing code or content regenerates the file on build. Use the matching executable. Missing, truncated, stale or altered data takes the original generation path. Other builds retain runtime generation. This package is disposable. It never holds harvested state, tree instances or a save.

## Add a shared station

1. Choose a unique stable Trial ID and a free address at least 24 m from all other observation centres in [stations.hpp](laboratories/stations.hpp) or the included replay tables. Check local ground and sight lines. Supply the section, title, capability IDs, keys and accurate hints. Never reuse a released ID.
2. Instantiate the actual owner in [stations.cpp](laboratories/stations.cpp) or a bounded deterministic [replay adapter](laboratories/replay_station.cpp). Keep material stores local unless a tested transaction explicitly joins owners. Declare dimensions, gravity, supplies, boundaries, interval, horizon and reset. Use typed inputs and reject inapplicable operations. No string execution or save paths from clients.
3. Provide measured channels and units, and restore from a validated checkpoint or bounded action record before publishing. Check split versus uninterrupted advancement and reject malformed or incompatible versions. Changing the accepted recipe needs a reader/version decision. Derive any custom [diagram](../client/ui/station_view.hpp) solely from that frame.
4. Add an observation to the [browser guide](../client/ui/station_guide.hpp). Extend [station tests](../tests/shared_stations.cpp) and [replay controls](../tests/replay_station.cpp). Exercise guest denial, operator exit, free flight, reset with pending work, continued unobserved evolution, save and reconnect. Run [desktop tests](../tests/Menu.ps1) and inspect the new location. Regenerate the [register](../scripts/c3_register.ps1), then update guarantees and evidence in the owning documents.
