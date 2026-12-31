# GPU terrain surface accounting

31 December 2026 · SP-13 · [Host and scalar control](../surface_masks.cpp) · [Compute shader](../surface_masks.comp) · [SX1 evidence](SX_Bits.md)

**The GPU consumed the masks before readback and matched the scalar control on every page.** A real one-metre cut exposed four additional square metres. Outdated occupancy and outdated emptiness both withheld all area estimates until the changed page arrived.

## Workload

The fresh seed 3701 control and both [WQ7 Crown survey](Crown_Water.md) captures produced the same results. The two client saves represent one shared starting state. A downward survey pick finds soil at (−1, 62, 189). A 32³ metre-cell window places this parcel at the positive corner of a 4³ page. The 40³ source includes a one-page halo on every side. These windows use the GEO1 owner, outside shaped and eastern terrain.

The host encodes known, possible, full and four material planes with [SX1](../sx_bits.hpp). Each of 512 active workgroups reads its page and six neighbours. Fourteen lanes build empty, solid and selected-solid masks as pairs of 32-bit words. A workgroup barrier makes those masks available to all 64 lanes. Each lane examines six directed faces, including crossings into neighbouring pages. A second shared-memory reduction produces four integers per page. No intermediate mask reaches the CPU.

The independent scalar loop walks uncompressed provider cells. Full solid facing known air contributes one square metre. An uncertain directed face remains unresolved if the source could contain solid and the neighbour could permit exposure. Faces adjacent to missing coverage cannot certify exposed area. The fourth output sums one plus six times the page-local cell index plus the direction index for each certified face. This extra check is sensitive to misplaced faces but can have collisions. All four values are compared per page before summing.

| Observation | Certified m² | Soil m² | Unresolved directed faces | Face sum |
|---|---:|---:|---:|---:|
| Original surface | 1,453 | 1,322 | 0 | 274,454 |
| Stale solid after cutting | 0 | 0 | 196,608 | 0 |
| Patched cut | 1,457 | 1,326 | 0 | 275,548 |
| Repeat without upload | 1,457 | 1,326 | 0 | 275,548 |
| Stale hole after return | 0 | 0 | 196,608 | 0 |
| Patched return | 1,453 | 1,322 | 0 | 274,454 |
| Injected unknown and partial cells | 1,451 | 1,320 | 12 | 273,708 |
| Western world boundary | 1,079 | 0 | 620 | 202,859 |

The cut removes one top face and exposes four sides and a floor. The edited survey survives a byte-exact reload before the return. A four-byte revision request makes the entire window stale. Publishing the changed 56-byte page and four-byte matching revision restores exact evidence. The host verifies all other page words stayed identical. The last two trials replace the full input. The final window begins at −2000 m with real unavailable cells in its western halo.

## Limits and reproduction

The 56,016-byte source buffer stays resident between uploads. Derived masks persist only through their consumer in the same dispatch. The shader writes and the host inspects 8,192 bytes of summaries. The unchanged preview harness dispatches 240 × 135 groups, with surplus groups exiting uniformly, waits for the queue, and reports its full 8,294,400-byte mapped output buffer as readback. This is a correctness result. No transfer saving or frame-time improvement was measured. The test uses checked 32-bit revisions, one writer, unit cells and one device. It does not resolve partial geometry or alter either game renderer.

Windows x64 Release, LLVM MinGW Clang 23.1.8, NVIDIA GeForce RTX 4070 Ti SUPER. Build with the Windows preview enabled. Keep the generated shader beside the executable. The second run reads two local survey captures.

```powershell
cmake --build build-sp-replay --target surface_masks
.\build-sp-replay\surface_masks.exe
.\build-sp-replay\surface_masks.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
