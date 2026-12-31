# Reading the landscape in section

31 December 2026 · [Formation catalogue](../../docs/research/Formation_Coverage.md) · [Plate generator](../section_atlas.cpp) · [Playable route](WQ7.md)

The last 29 catalogue proposals now have explicit shapes to sample. These 16 specimens are independent authoring examples. They add no world placements or save data. The 102 variants found in playable Terrain keep their own counts.

The front face cuts a 256 m wide specimen at Z = 0. Depth recedes to Z = 128 m. Each plate has its own vertical scale. Blue marks ice, white marks snow, brown with a green surface marks peat, and yellow-white marks calcite. Gaps between solids show the material behind the cut. The terrain, layers and gaps come from the samples. Colour, shadows, perspective and apparent vegetation are illustrative. All plates use seed 3701.

## Uplift and eruption

| Eroded dome | Faulted basin |
|---|---|
| ![Exposed dome core](sections/dome.jpg) | ![Offset marker bed in a graben](sections/graben.jpg) |
| Erosion truncates the arched beds down to granite. | Follow the narrow shale band across four faults. Sediment partially fills the low block. |

| Two vents on an island | Composite cone |
|---|---|
| ![Two stacked shields](sections/island.jpg) | ![Incised cone and ash mantle](sections/cone.jpg) |
| Dry land connects across the saddle at 27 m and splits at 50 m. | Ravines expose a buried cone. The ash cover thins away from the vent. |

![Carbonate terraces](sections/springs.jpg)

Five mineral lips step down the slope. Measuring their added volume on metre columns gave 332,974 m³ on this seed. The independent vertical sampling interval was 0.25 m. No hot water is simulated. [Recipes](../../examples/uplift_beds.hpp) and [comparisons](../../tests/uplift_beds.cpp) include three seeds.

## Rock, passages and terraces

| Pedestal and debris | Bridge and alcove |
|---|---|
| ![Cap and embedded boulders](sections/pedestal.jpg) | ![Open neck and blind shelter](sections/bridge.jpg) |
| Sampled support occupies 329 m² of the 2,723 m² projected cap. The blocks on the right displace soil. | A line at 38 m reaches both sides through the west passage. The other recess ends in rock. |

| Underground canyon | Spring conduit |
|---|---|
| ![Mineral drape over an incised passage](sections/gorge.jpg) | ![Calcite lips and separate openings](sections/karst.jpg) |
| The channel cuts below two benches. The left wall carries a separate drape. | Three sampled sills descend from 42 to 36 to 30 m. Blocking the middle breaks the sampled path between the mouths. |

The [recipes](../../examples/hollow_beds.hpp) and [probes](../../tests/hollow_beds.cpp) check material displacement, section connectivity and geometric capacity. The dense plate sweep caught a lip extending outside its channel. Keep that regression alongside the metre samples. Mechanical stability and actual flow remain untested.

## Frozen ground

| Debris tongue | Ice-cored mound |
|---|---|
| ![Talus apron, lens and granite blocks](sections/talus.jpg) | ![Wedges, buried ice and collapse](sections/permafrost.jpg) |
| Debris extends past its ice lens. The blocks to the right have a different rock type from the underlying bed. | Narrow wedges follow polygon troughs. The central ice has a sediment cap. The scalloped hollow on the right has lost its core. |

![Valley glacier with open crevasses and basal cave](sections/glacier.jpg)

The cracks taper inside the glacier. At X = 30 m the basal opening extends from approximately 17.45 to 35.28 m. A probe at 29 m reaches the snout. A small seasonal patch lies beyond the cliff. [Frozen layers](../../examples/frozen_beds.hpp) and [controls](../../tests/frozen_beds.cpp) keep ice, snow and rock separate. This is static geometry without ice flow or melting.

## Wind and moisture

| Sheltered sand | Incised silt |
|---|---|
| ![Sand around fixed stems](sections/coppice.jpg) | ![Silt gullies over shale](sections/loess.jpg) |
| Prescribed stems replace sand at the centre. The longer slope lies downwind. | The ravines expose the former slope beneath a variable mantle. |

| Raised bog | Patterned fen |
|---|---|
| ![Raised peat over a concave floor](sections/bog.jpg) | ![Cross-slope peat ridges](sections/fen.jpg) |
| The lowest part of the gravel bed carries the highest peat surface. | A separate mineral seep descriptor accompanies the repeating wetland ridges. |

[Soft deposits](../../examples/soft_beds.hpp) and [sections](../../tests/soft_beds.cpp) separate material depth from surface shape. Water source is an authoring input. No ecosystem dynamics are inferred.

## Reproduce

```powershell
cmake --build build --target section_atlas soft_beds_tests frozen_beds_tests hollow_beds_tests uplift_beds_tests
ctest --test-dir build -R "^(soft|frozen|hollow|uplift)_beds$" --output-on-failure
.\build\section_atlas.exe build/sections 3701 0
```

The optional command writes 16 PPMs at 1920 × 1080. Supply a separate output directory to preserve another seed or section. Z may range from −128 to 120 m. The [column contract](../../examples/deposits.hpp) describes ascending disjoint half-open layers. It uses the shared geology noise. Its facies distinguish the deposits inside the authoring fixture only. Moving the profiles to editable world geometry requires material definitions, valid contacts and joins, persistent cuts and separate proof for each consumer.
