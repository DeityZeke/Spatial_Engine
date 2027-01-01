# Habitat and Crown Massif replay

30 December 2026 · [Integrated test](../../tests/habitat_replay.cpp) · [WQ5](Watershed.md) · [WQ6](Regions.md) · [WQ7](WQ7_Landforms.md)

**All eight saved games retained their generation rules.** On seed 3701, the microvoxel and traditional clients agreed on the western relief samples, every eastern base station, accepted heights and both available sets of map labels. The only difference in accepted station heights from a fresh world of the same version was the WQ7 earthwork. Both clients restored a 4 m rise at X 472 m, Z 1,044 m. It left the sampled labels unchanged.

| Source | Record and terrain profile | Bytes per client | Local patches | Major patches |
|---|---|---:|---:|---:|
| WQ4 | SRV9, sixteen territories | 1,668 | 16 | — |
| WQ5 | SRVA, organic terrain | 4,512 | 692 | — |
| WQ6 | SRVB 2, incised | 4,516 | 709 | 28 |
| WQ7 | SRVB 4, wild | 29,520 | 699 | 37 |

Each game reproduced its own input bytes exactly. The comparison between clients uses decoded terrain data so that camera and clock differences can survive. The other two seeds below use generated checkpoints. CTest exercises all six configurations per seed without external files.

## LAND-21 · Western relief and fragmentation

The test visits the cone field, retires the eastern landscape and reads the retained overview in reverse order. It samples the same 500 × 500 pixel centres as the [survey](../../client/presentation/survey_map.inl), at 8 m spacing. For SRV9 it counts the crossed territory boundaries along each warped axis. For later versions it recomputes warmth and moisture from the sampled surface height and resolves competing habitat rules in increasing priority. These controls share the noise primitive with the generator. All local labels agreed, and climate values and western blend weights agreed within 10⁻¹².

| Seed | WQ4 territories | WQ5 habitats | WQ6 local / major | WQ7 local / major | High limestone groups, WQ4 / WQ5 | WQ5 eastern labels changed by using the actual sheet |
|---|---:|---:|---:|---:|---:|---:|
| 3701 | 16 | 692 | 709 / 28 | 699 / 37 | 0 / 4 | 14,818 |
| 7793 | 17 | 588 | 603 / 23 | 602 / 29 | 0 / 5 | 14,339 |
| 9187 | 16 | 577 | 590 / 30 | 578 / 35 | 0 / 6 | 14,799 |

Counts are four-connected patches of equal labels. Seed 7793 has sixteen legacy labels in seventeen patches at this sampling interval. The [earlier 10 m survey](Watershed.md) found sixteen patches. Resolution matters for thin connections. The last column compares the 36,864 eastern samples with the same classifier using underlying relief. The major layer uses independent 125 m binning and the production biome classifier. All WQ6 counts matched the [earlier census](regions/relief.csv).

The western transition covered 13,232 partially weighted samples in WQ4 and 16,711 in later recipes. In that transition each corresponding metre column agreed with relief at its centre. At the cone field all 5,850 probes found limestone six cells beneath the surface, checking both the geology column and the client's material query. High groups count connected samples above 146 m on a 4 m grid in a 300 × 312 m window. They measure separation at this threshold, with neighbouring peaks sometimes joined. Habitat colours describe potential conditions. This test stops at CPU map inputs and classification.

## LAND-22 · Profile range and protected sites

The reference starts from the connected, unshaped landscape. On a 97 × 97 grid it chooses the largest positive squared drop per squared distance, then walks the entire downhill route from every source to count contributing stations. The [generator](../../examples/uplift.cpp) propagates accumulated area in descending height order. The reference applies incision and four-neighbour smoothing, expands the change to the 4 m lattice using area weights, then checks quantized height, cover and province exactly. The two methods share the seed noise, starting relief and edge taper.

| Profile | Rise in m | Passes | Incision / smoothing | Changed Crown heights for 3701 / 7793 / 9187 | Highest sampled m in the same order |
|---|---:|---:|---:|---|---|
| Authored | 0 | 0 | 0 / 0 | 0 / 0 / 0 | 445.5625 / 445.5625 / 445.5625 |
| Uplift | 98 | 0 | 0 / 0 | 39,536 / 39,558 / 39,402 | 455.375 / 433.9375 / 465 |
| Incised | 98 | 14 | 0.090 / 0.072 | 40,003 / 39,940 / 40,002 | 394.6875 / 369.375 / 390.6875 |
| Rugged and wild | 132 | 12 | 0.062 / 0.042 | 39,673 / 39,691 / 39,848 | 442.375 / 418.6875 / 443.75 |

Changed heights use X ≤ 812 m. Maxima use X 368–808 m and Z 448–1,852 m. The reference checked every base station through WQ6. For wild it checked the Crown belt through X 812 m and 7,010 stations around Dry Fork, High Tarns and Reed Hollow. The [landform checks](WQ7_Landforms.md) cover the new eastern terrain. The audit concerns initial generation on one sheet.

All 148,225 stations and accepted heights survived retirement and return in every case. Attempts to grade selected protected sites left the physical checkpoint unchanged. A separate 250 mm cut survived publication and restart. Undo restored the earlier eastern checkpoint, including any pre-existing earthwork. Invalid SRVB profiles with renewed checksums, out-of-range habitat coordinates and a nonfinite height were rejected. These checks contribute to F-08 and F-10. [Water replay](Regions_Replay.md) and [Crown water](Crown_Water.md) address separate transport requirements.

## Reproduction

Windows x64 Release, LLVM MinGW Clang 23.1.8. The generated CTest run took 10.77 s. The additional run used the local capture directories below. Each optional pair is grid followed by mesh, starting with WQ7 and continuing backwards. The archived files are local run artifacts. The WQ7 pair requires the seed 3701 raised pass described above.

```powershell
cmake --build build-wqland --target habitat_replay_tests
ctest --test-dir build-wqland -R '^habitat_replay$' --output-on-failure
.\build-wqland\habitat_replay_tests.exe `
  build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv `
  build/w6Final/Terrain/grid.srv build/w6Final/Terrain/mesh.srv `
  build/w5Review/Terrain/grid.srv build/w5Review/Terrain/mesh.srv `
  build/deltaReview/Terrain/grid.srv build/deltaReview/Terrain/mesh.srv
```
