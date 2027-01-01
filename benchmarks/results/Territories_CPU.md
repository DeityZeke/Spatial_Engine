# Western territories and the 4 km reference plan

30 December 2026 · WQ4 · [Terrain scales](../../docs/Terrain_Scales.md) · [Regional associations](../../docs/research/Regional_Associations.md#regional-trials) · [Formations](../../docs/research/Formation_Coverage.md#western-survey) · [Generator](../../game/generation/territories.cpp) · [Sampling and persistence](../../game/generation/geology.cpp) · [Tests](../../tests/territories.cpp) · [Measurements](../territories.cpp)

**All 16 km² have a deterministic regional plan.** The western extension contributes 5.963136 km² of new procedural terrain in the existing metre-cell provider. Together with the eastern 2.359296 km² of triangulated beds, the two regional recipes cover **8.322432 km², or 52.0152%** of the survey. This figure measures the footprint subject to those recipes, including their transition zones. The other 7.677568 km² retain prior providers including the edited Red Basin and the original caves.

## Follow the plan

In either fresh **Terrain** client open the map with **Backtick** and pick a western view with **1** through **9**. **Shift + Page Up** visits Ice Gate. Use **,** and **.** to cycle the views there.

The table gives the nominal order of the territory centres. North means decreasing Z here. Horizontal travel to the east increases X. The four westernmost entries and the west sides of their neighbours affect the new physical terrain. Elsewhere, the plan describes the intended geographical context. Existing eastern landmarks, the hydrographic controls and the original terrain keep their established geometry.

| Z band, km | Western margin | West interior | East interior | Eastern margin |
|---|---|---|---|---|
| −2 to −1 | Ice Gate | High Fells | Upper Vale | Stoneback |
| −1 to 0 | Folded Hills | Oak Downs | Headwaters | Rain Shadow |
| 0 to 1 | Great Bend | Low Meadow | Ochre Country | Eastern Peaks |
| 1 to 2 | Lime Country | Green Shelf | Lake District | Prairie |

A pair of continuous displacement fields bends the template along X and Z. Each mixes two wavelengths with a maximum displacement of 110 m. The local half-width of a transition ranges from 51 to 101 m along the corresponding axis. A terrace or cave can run across these lines. A dominant label identifies one territory at a location. Separate interpolation weights blend the regional influences. Their overlapping footprints contribute to the occupied area once.

The plan uses fixed tendencies for warmth and moisture, interpolated across neighbouring territories with local variation. These values are diagnostic. The profile weights directly blend landforms. Climate, actual vegetation and time-dependent moisture need separate physical evidence. The [SpatialLab comparison guide](../../docs/research/SpatialLab.md) led to the sibling's read-only `docs/ED.0.md` study, which distinguishes prescribed terrain from transported weather. No sibling code or data is required.

### Recognizable width and transitions

[All 48 territories](territories/plan.csv). Sample every 10 m at the centre of each probe square. Count each dominant ID separately. Compute connected area by an independent four-neighbour search. Each territory has exactly one component in this sample. Width here means the square root of that connected area. A centre cross follows each axis through the nearest sampled line to its nominal centre. The transition count includes a square once if either axis mixes two neighbours.

| Seed | Equivalent width range, m | Average width, m | Centre X crossings, m | Centre Z crossings, m | Transition km² |
|---|---:|---:|---:|---:|---:|
| 3701 | 979–1,028 | 999.92 | 910–1,090 | 930–1,070 | 3.3853 |
| 7793 | 979–1,023 | 999.93 | 930–1,070 | 940–1,060 | 3.4970 |
| 9187 | 948–1,034 | 999.87 | 920–1,080 | 920–1,080 | 3.4480 |

The raw rows also report mean crossing lengths counting every occupied scan line, including lines that only graze the edge. These range from 841 to 1,006 m. The 900 m target holds for the central crossings and equivalent widths in these seeds. Narrower edge crossings occur. The 10 m sample cannot exclude smaller isolated patches or establish how a player will recognize the territory.

## What changes across seeds

The western version uses a nonzero unsigned region seed, independently mixed for boundaries, alpine relief, rock bedding, river course, karst, deposits and climate. The original key stays at 3701. The western support is X [−2,000, −500) across the full Z span, excluding a 192 m square centred on (−880, 16) around the older moving reach. Elevations fade to the original relief in the last 180 m on the eastern side and for 124 m outside that square. A physical column contains one selected material per occupied metre. Excavation and restoration operate on the same supports.

[Ground samples](territories/ground.csv). Probe 372,696 actual cell centres per seed, four metres apart, across the western support. The second column counts changes to the top boundary before cutting voids against the original GEO1 recipe. The next four comparisons use the same positions in WQ4 seed 3701. The last column counts copper samples at a fixed elevation.

| Seed | Top changed vs GEO1 | Top changed vs 3701 | Mean absolute relief change, m | Surface material changed | Territory changed | Copper at −40 m |
|---|---:|---:|---:|---:|---:|---:|
| 3701 | 368,295 | 0 | 0 | 0 | 0 | 3,197 |
| 7793 | 368,228 | 345,937 | 22.27 | 84,363 | 26,727 | 3,625 |
| 9187 | 368,136 | 342,867 | 20.98 | 79,645 | 26,719 | 4,281 |

The measured fraction of western columns changing dominant territory was about 7.2%. The rounded top changed in 92.8% and 92.0% of samples relative to the first seed. The fixed association template preserves broad direction while allowing local elevation, bedrock exposure and resources to vary considerably. The reported surface material is the sample just below the uncut top. It can be air at a skylight. The copper count is a horizontal slice.

- **1 · Ice Gate.** A winding broad glacial trough passes between steep ridges. Pairs of gravel accumulations hug the margins. A broken terminal arc crosses the lower end.
- **2 · Folded Hills.** An asymmetric, weathered profile follows a tilted geological coordinate. A perturbation of the same coordinate continues into the underlying rock bands. The profile gives a cuesta-like silhouette. Detailed time-dependent erosion remains untested.
- **3–4 · Great Bend and Old Channel.** A low alluvial landscape has a dry wandering incision and raised banks. A buried bend leaves a crescent of exposed clay, tapering at either end. In the initial play study inherited caves punctured the new sediment. The final recipe retains at least eight metres of cover above inherited voids in the western interior. The [regression](../../tests/territories.cpp) samples the dry plain for intact cover. Dry Fork carries the live eastern water separately.
- **5–9 · Doline Field and Limestone Gate.** Short-range relief over a limestone cap creates irregular, clay-floored sinkholes. A meandering passage pierces a larger outcrop and widens into a chamber. Opposing floor and roof projections include a pillar. A shaft opens directly to the sky. The seed changes location, curvature, floor, ceiling and mineral projections. The basic topology of two entrances and a chamber is intentional. There is no simulated dissolution.

## Test the underground route

[Gallery survey](territories/passage.csv). Centre a 91 × 160 m observation window on a line through the north approach. Count positions at Y = 94 m that contain air. Report covered positions separately by looking upward for a roof. At each covered position measure the contiguous air interval containing that sample. The figure excludes the exterior, isolated voids at other elevations and both ends of the passage. The widest span counts open samples on one scan line and may include gaps between them.

| Seed | North reference X, Z, m | Covered area m² | Open to sky m² | Covered air m³ | Widest scan m |
|---|---|---:|---:|---:|---:|
| 3701 | −1,425, 1,439 | 4,987 | 754 | 89,177 | 57 |
| 7793 | −1,398, 1,466 | 4,315 | 511 | 72,725 | 48 |
| 9187 | −1,515, 1,374 | 4,844 | 721 | 83,580 | 53 |

A separate [walkability test](../../tests/territories.cpp) extracts the floor from actual material queries across an 85 × 236 m strip. A candidate needs three open cells above a solid surface, and adjacent floors may differ by at most one metre. A flood across four-neighbour contacts crossed the entire strip in all three seeds. It also found both roofed and sky-exposed areas near the centre. The test removes a cubic metre of limestone from the floor, checks mass and sensible heat, reloads and returns the parcel. A further 64 seeds check the nine initial camera positions only. The route test models point-sized ground support. Full player clearance, gas transport, flooding and structural failure under excavation require further trials.

## Cost, locality and persistence

[Seven timed samples](territories/cost.csv) after one warm-up. Windows Release, Ryzen 7 7800X3D, one CPU thread. Each survey samples 250,000 columns on an 8 m lattice including a surface material lookup and checksum. The second workload fills a single 128 × 128 × 192 m window at the same coordinates in every run, including the elevation output. This compares physical generation and filling. It excludes renderer allocation, the full 4 m atlas and device publication.

| Region seed | Median survey ms | Median window ms | Empty owner B | Empty save B |
|---|---:|---:|---:|---:|
| 0, original | 87.19 | 9.31 | 104 | 36 |
| 3701 | 116.72 | 12.04 | 104 | 40 |
| 7793 | 117.65 | 11.94 | 104 | 40 |
| 9187 | 117.34 | 13.08 | 104 | 40 |

An evaluated column uses 144 B on this build. The immutable template is shared in the program. There is no persistent western station array or allocation per territory. The measured window reuses caller buffers of 3,145,728 B and 65,536 B for materials and elevations. Local queries generate the covered positions directly. The existing game page cache decides when to publish them. An empty GEO1 record retains its original bytes. Recipe 2 adds a four-byte region seed before the revision. Restoration regenerates each edited address, checks the original material and replays the parcel. A column tagged with a different regional seed yields unknown when supplied to another owner.

The [controls](../../tests/territories.cpp) compare a full window against a reversed partition, direct samples and freshly restored columns. They also reject invalid versions, verify legacy round trips and check that the earlier reach keeps exactly the original material samples. Reproducibility claims cover this build. The profiles use floating-point functions and have no cross-toolchain bit-identity guarantee.

## Reproduce

```powershell
cmake --build build-engine --target geology_tests territories_tests territories_bench
.\build-engine\geology_tests.exe
.\build-engine\territories_tests.exe
.\build-engine\territories_bench.exe
.\build-engine\territories_bench.exe --ground
.\build-engine\territories_bench.exe --passage
.\build-engine\territories_bench.exe --cost
```
