# Third-party attribution register

## Research only

R2 and R3 read the owner's [stove](examples/Cast_iron_stove.mvx) and the MVX1 wall in [Field Lab v0.13](docs/research/Microvoxel_Field_Lab_v0.13.html) for the optional study. [Source hashes](docs/research/README.md#microvoxel-field-lab-v013) identify both inputs. R4 reads only the same owner-supplied stove in the yard and stores changes separately. R3 also decodes the archived `faceCache12` wall as data for the indexed control. The native reader and plane tracer implement the file conventions independently. The [WebGL comparison](benchmarks/Compare-FieldLab.ps1) temporarily changes startup, view and sampling settings for the pinned archive in the build tree. No JavaScript is linked to the games. Preserve the original files and verify redistribution terms before shipping the assets.

The [renderer source review](docs/research/GPU_Rendering.md#renderer-source-review) records specific paths, revisions, terms and limitations for UltraSim, Vercidium, Finding Fortune, binary greedy meshing, Lithium, Niagara, meshoptimizer and Vulkan Memory Allocator. PlanetSmith remains a lead without a verified source release. R1 imports no code or dependency. The owner-supplied [Field Lab and stove](docs/research/README.md#castle-wall-baseline) are local benchmark inputs. Their redistribution rights are unverified.

| Source | Provenance | Local use |
|---|---|---|
| [Lithium Voxel Engine](https://github.com/BerkZerker/Lithium-Voxel-Engine/tree/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394) | Sam Berkebile, 2026. Revision `d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394`. [LICENSE](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/LICENSE) (Apache 2.0) and [NOTICE](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/NOTICE). | [Research notes and source paths](docs/research/Lithium.md). No source, shader, asset or package incorporated. The environmental module derives from Spatial Engine's own clearing and foundation code. |
| Sibling Spatial Engine checkout | Owner-provided read-only reference, including Heat Room. | Prior experiment ideas recorded in [project memory](PROJECT_MEMORY/README.md#optional-read-only-reference). No build or runtime dependency. |

Lithium's NOTICE identifies AMD FidelityFX shader ports with MIT terms in `crates/lithium-render/shaders/fsr1.wgsl` and Silkscreen and Chakra Petch under SIL OFL 1.1 in `crates/lithium-content/pack/fonts/`. Check the actual files and embedded components before any reuse. The repository license alone cannot establish those terms.

## External tools and platform dependencies

[Build.ps1](Build.ps1) pins archives and hashes for LLVM-MinGW 20261215, CMake 4.5.2, Ninja 1.13.2, glslang 16.7.0 and Vulkan-Headers 1.4.321. These are fetched outside the source tree. Windows previews use OS libraries and the installed Vulkan loader and driver. Check toolchain runtime and library distribution terms, including static linkage, when packaging binaries. The headless engine needs only the platform C++20 toolchain and standard library to compile its sources.

## Adaptations and distributed components

No Lithium adaptation in this revision. For each future incorporation, add a record here with the original repository, immutable commit, source paths, local destinations, classification (independent concept, adaptation or dependency), authors, exact license, required notices and their local distribution paths. Mark translations and modifications in the affected files. Link verification results and note outstanding distribution work. Follow the [reuse workflow](AGENTS.md#external-implementation-reuse).
