# Terrain and sculpting scales

**Survey policy for both games · 29 December 2026.** Use **250 mm** for ordinary landscaping. Step down to **125 mm** and **62.5 mm** for smaller work. Use **7.8125 mm** for fine sculpting, craftsmanship and exceptional openings. These conventions apply to tools and authoring. The [engine's addressing contract](Spatial_Addressing_and_Query_Contracts.md#2-aligned-grid-ownership) and the [choice of everyday asset pitch](../examples/voxel_scale/README.md) remain independent.

The [Eastern Ranges](../benchmarks/results/Landscape.md) sample broad relief every 4 m. Elevations use a 62.5 mm increment. Faces interpolate continuously between samples. Ordinary grading drops a shared station 250 mm and affects six triangles. The pass tool applies a tapered 500 mm central drop, in multiples of 125 mm. These two tools have much larger footprints than their vertical steps.

## Regional scale

Use a nominal **one kilometre across** for a major biome territory in the 4 × 4 km reference world. Plan for sixteen dominant areas. Aim for roughly 900–1,100 m through their centres, with a mean near 1 km. Allow adjacent influences to overlap over roughly 100–200 m. This gives a typical total influence width near 1.1–1.2 km. Count each location once by dominant area. River corridors, coasts, mountain chains and small enclaves can have narrower crossings or span many territories.

Districts describe landscape changes over tens to hundreds of metres within or between these areas. Individual features range from metres to hundreds of metres. A district can contain many features. A geological formation can also cross districts. The template guides generation and places no constraints on paging, frame transforms, material resolution or how far a physical disturbance may travel.

The [three-seed survey](../benchmarks/results/Territories_CPU.md) measured 948–1,034 m equivalent widths (square root of dominant area) and 910–1,090 m central crossings at 10 m sampling. [Actual terrain coverage](../benchmarks/results/World.md) is measured separately from the plan. The legacy sites and the eastern hydraulic beds retain their original coordinates.


## Exact sizes

[TerrainScales](../examples/terrain_scales.hpp) gives widths in metres. One microvoxel in this table spans eight engine grid increments. The counts describe lengths along one axis.

| Designation | Exact width | Microvoxels per axis | Engine increments per axis | Constant |
|---|---:|---:|---:|---|
| Large terrain unit | 1 m | 128 | 1,024 | `large` |
| Half-metre terrain block | 500 mm | 64 | 512 | `half` |
| Standard terrain block | 250 mm | 32 | 256 | `standard` |
| Small terrain block | 125 mm | 16 | 128 | `small` |
| Fine terrain block | 62.5 mm | 8 | 64 | `fine` |
| Detail block | 31.25 mm | 4 | 32 | `detail` |
| Fine detail block | 15.625 mm | 2 | 16 | `fineDetail` |
| Microvoxel | 7.8125 mm | 1 | 8 | `microvoxel` |

## Choosing a tool

The three `ordinary` presets suit foundations, road grades, drainage channels and shallow work. Choose the working shape separately. A broad shovel may move several blocks of material. A trowel may cut a thin wedge inside one block. The more precise sizes remain available for joinery, carved stone, relief, fittings and small fractures. Follow the [art direction](../examples/VOXEL_ART_DIRECTION.md#sculpting-and-scale) for silhouettes and deliberate edges.

A full 250 mm cube represents **0.015625 m³**, or **15.625 L**. A triangular prism occupying half that cube in intact material represents **7.8125 L**. If part of the prism is already empty, only newly removed material enters stock. Sum the occupied volume of each material in m³ times its density in kg/m³ for mass in kg. Keep energy in joules and specific heat capacity in J/(kg·K). A count of standard blocks can help present an inventory without rounding away partial volumes.

## Representation and compatibility

- [Engine grid addresses](../src/spatial.hpp) retain the exact increment `2⁻¹⁰ m` or 0.9765625 mm. The survey's finest physical chisel uses `2⁻⁷ m` or 7.8125 mm. “8 mm” is shorthand for this tool width.
- The [outcrop](../examples/outcrop.hpp) keeps its original 500 mm laboratory tool and the full sequence of halvings through 7.8125 mm. Its historical `Outcrop::fine` names the serialized **microvoxel** step. `TerrainScales::fine` names the **62.5 mm** ordinary preset. Previous stroke coordinates, wedge flags, native asset dimensions and benchmark fixtures keep their original meanings.
- A [Strata chart](Spatial_Information_and_Representation.md#bounded-shaped-support-in-the-survey) can describe broad slopes and caves compactly. Retain local cuts only where needed. A standard block spans 32³ possible microvoxels, with no requirement to allocate those 32,768 positions.
- Geometry, material support, solver spacing, update frequency, activity, residency, observation, publication and display detail can vary independently under [master §5.5](Spatial_Engine_Design_v0.3.md#55-independent-resolution-and-accuracy-dimensions). Preserve the actual connectivity of thin barriers and apertures when deriving coarser representations. The [thin web test](../benchmarks/results/Space_CPU.md) shows how two cavities remain separate even though the measured region is 99.22% empty.
