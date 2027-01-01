# Terrain refinement and the dry basin

28 December 2026 · I1e–i following `0bc24fe`. [Play](../../games/clearing/README.md#terrain) · [Initial terrain](Terrain.md) · [Geology](Geology.md) · [Compact storage](Terrain_Storage.md) · [Publication and activation](Observation.md)

## Evidence

[Boundary and volume probes](2026-12-28-terrain-boundary.csv) · [Page workloads](2026-12-28-terrain-paging.csv) · [Vulkan camera tour](2026-12-28-terrain-tour.csv)

**Use the revised terrain window in both survey clients.** On a 3.8 km traverse following the surface, keeping overlapping vertical slabs saved 51.1 MB of publication and reduced the 95th percentile of preparation from 8.99 to 5.07 ms. At ground level the hillside now follows the generator's continuous relief. The sharpest discrepancy with physical cells was 5.16 m vertically on a cliff. Keep all inventory, contact and water queries on GEO1.

[Before and after gallery](Terrain_Views.md) · [Play and controls](../../games/clearing/README.md#terrain) · [Decisions](../../docs/research/Comparative_Research_Register.md#experiment-status) · [Integration plan](../../docs/todo/Consolidation_and_Integration_Plan.md) · [Project handoff](../../PROJECT_MEMORY/README.md)

| Former hillside | Same position now |
|---|---|
| ![Former grass](terrain/original-grass.jpg) | ![Refined grass](terrain/refined-grass.jpg) |

## What changed on screen

The [former approach](Terrain.md) reconstructed both the wall of a hole and the slope above it from rounded metre occupancy. Smoothing the first difference left alternating flats and risers. The grass test then coloured them differently. Near 48 m that geometry and its normals gave way to a separate relief view with no cave. Elevation bands, local shadows and differently filtered colours made the change particularly easy to see looking downhill.

The [shader](../../client/renderer/shaders/terrain.comp) now consumes the continuous centre sample that [Geology](../../game/generation/geology.cpp) used before rounding. Within a page it interpolates those heights while looking up edited and carved occupancy separately below the cap. Surface normals use height differences and cut walls use density differences. The same world coordinates drive slope cover, the clay and gravel mix, rock grain and ore. Projected pixel size filters the meadow scales. Haze, the warm sun and the cool sky remain. Grass is surface colour. This experiment adds no living vegetation.

- Blend from metre samples to the 4 m atlas over 20–53 m. Each coarse sample supplies a height, a cover code and one upper generated air interval. Blend openings over 36–53 m. The ground approach now reveals the cliff entrance in the distance. An atlas with a single interval can merge or lose small passages. Distant shafts can look like dark dots. Edits still fade out.
- Use **8** and **9** for the hillside and bed. **B** separates base colour, normals, classification, occlusion, direct light, distance weights, pixel footprint, depth difference and material. **M** shows cell faces nearby. Camera clearance and the 14 m dig ray use actual cells in either view. If an admissible eye would start inside reconstructed terrain, the renderer uses nearby cells. This fallback can itself change the picture.
- Use **2** and **3** to inspect the entrance and underground. Some angular seams, rounded shelves and dark distance haze remain. View **4** before and after **X X**. **5** samples an exact section. Visual filtering does not establish where occupied rock begins. The shader has a bounded step count and can miss thin features. No worst-case silhouette or temporal aliasing bound was established.

## Physical boundaries

[Caps and one-layer terraces](../../game/terrain/terrain_boundary.hpp) ask two separate questions. Can two facets represent a partial solid on each square with a tractable volume? Can the current authoritative cells already support a meaningful water test?

**Cap experiment.** Split a square along a fixed diagonal using shared corner heights. Integrate the thickness within each vertical slab by clipping the two affine triangles. [Tests](../../tests/terrain_boundary.cpp) check flat, wedge and saddle cases, sums of slab volumes, numerical quadrature, shared edges and 40,000 vertical first hits through the existing Scene triangle path. The [probe](../terrain_boundary.cpp) samples five 16 × 16 patches at 8 × 8 points per square. It compares both a possible physical cap and the near display's centre-lattice interpolation with the corresponding uncarved GEO1 tops. Each comparison uses its own aligned squares. The display columns measure a CPU reconstruction of the height function, excluding cavities, lighting, ray stepping, float rounding and coarse blending.

| Patch | Display mean / max absolute height difference, m | Cap mean / max, m | Cap minus GEO1, m³ | Sum of absolute column differences, m³ | Partial slabs |
|---|---:|---:|---:|---:|---:|
| Grass | 0.268 / 0.841 | 0.264 / 0.830 | −0.51 | 64.18 | 380 |
| Rock | 0.312 / 1.436 | 0.322 / 1.591 | +2.48 | 65.49 | 524 |
| Dry bed | 0.281 / 0.648 | 0.282 / 0.669 | +15.98 | 72.01 | 280 |
| Scarp | 0.692 / 5.165 | 0.718 / 5.313 | +0.28 | 74.58 | 1,112 |
| Terrace | 0.280 / 0.762 | 0.279 / 0.759 | +3.54 | 69.53 | 334 |

The scarp's small net change hides large opposing local errors. Even a visually preferable cap would change which material can be removed. Retain the cap as a numerical control. A future physical version must clip caves and edits, derive material, mass, heat capacity and water space from the clipped support, test rays, clearance, reactions and return identity, and version or explicitly migrate the generator and saves. The 311–359 µs patch pass includes node construction, cap creation, integration and sampling. The 55–59 µs interpolation pass reuses the nodes. These stages have different work. Their times cannot select a renderer.

**Dry experiment.** On seed 3701 press **7**. Starting from (−211, −16), `Terrace::inspect` searches face-connected free cells horizontally at y = 52. It returns the terrain revision, 12 one-metre boxes and candidate lip cells at 53 m. Missing coverage, a ceiling over a traversed opening, no supported lip or exhausted discovery budget cannot certify the basin. The default budget is 1,024 floor cells. The 16 × 16 display mask is clipped to this demonstration site and updates only on a revision change or new visit without cached evidence. The probe took 23–68 µs including the first invocation.

[SettledBasin](Settled_Basin.md) holds 9 m³ at 52.75 m. Offering 13,500 kg to the closed layer leaves 1,500 kg outside. Removing (−206, 52, −15) transfers 1,350 kg of soil and finds an 11-cell route to a drop. The same path returns after restore, then **R** restores the closed footprint. The capacity control is an independent test. No water transfers when a player cuts the rim today.

**Ready for a bounded I2a.** The first layer, its lip, stock transfer and path to lower support are known. The full spill elevation of arbitrary basins, a downstream capacity curve, a timed discharge and conservation across transit and restart remain open. Recheck the terrain revision and receiver before committing a cut. Use the [next checks](../../docs/todo/Consolidation_and_Integration_Plan.md#integration-order) for settling, transfer, failure, closure and replay with and without readers. Do not use the coarse atlas or the coloured mask for any of these decisions.

## Vertical reuse

**Hypothesis.** A vertical shift should only republish the newly admitted material. Keep the same 128 × 192 × 128 window, four-bit codes and 256 horizontal slots in both paths. The [control](../terrain_view.cpp) refreshes all vertical material every 64 m. The [default](../../game/terrain/terrain.cpp) addresses six 32 m slabs by absolute height modulo 192, recentres with a deadband and merges neighbouring dirty ranges. Both keep one additional float height per horizontal sample. A single material edit sends a 1,024-byte slab, down from [6,144 bytes in I1d](2026-12-28-terrain-view.csv).

Three passes per policy, alternating the first policy. The table gives the median of each pass statistic, using nearest ranks within each pass. MB here is decimal. Timing includes the operation in the driver, including any requested movement, terrain queries, edit or restore. It excludes upload counting, checks and GPU work. Full and slabs refer to the two policies on the **new** format.

| Workload | Moves | Upload MB full / slabs | Mean µs full / slabs | p95 µs full / slabs | p99 µs full / slabs |
|---|---:|---:|---:|---:|---:|
| Unchanged | 1,000 | 0 / 0 | 0.40 / 0.40 | 0.4 / 0.5 | 0.4 / 0.7 |
| Level, 8 m stride | 475 | 48.64 / 48.64 | 636 / 625 | 730 / 755 | 762 / 966 |
| Surface return | 475 | 112.05 / 60.93 | 1,335 / 1,019 | 8,988 / 5,068 | 10,000 / 5,561 |
| Disjoint | 48 | 78.58 / 77.79 | 10,502 / 10,493 | 11,596 / 11,645 | 12,173 / 11,888 |
| Diagonal | 96 | 15.98 / 11.90 | 787 / 858 | 6,351 / 4,287 | 10,360 / 10,361 |
| Descent and return | 180 | 22.09 / 8.19 | 705 / 514 | 8,535 / 4,767 | 10,642 / 4,966 |
| Reverse across y = 32 | 80 | 124.26 / 0 | 9,885 / 0.38 | 10,930 / 0.4 | 13,891 / 0.5 |
| Cut and replace | 100 | 0.102 / 0.102 | 21.1 / 20.6 | 25.1 / 21.7 | 28.1 / 23.6 |
| Restore and refill | 32 | 52.43 / 52.43 | 9,635 / 10,213 | 9,910 / 13,443 | 9,998 / 13,704 |

Surface preparation used 484 ms total versus 634 ms. More individual slots changed, 19,120 versus 17,920, with fewer bytes each. Reversing by 20 cm around an old seam is intentionally adversarial. Diagonal mean, level tails and restore illustrate why bandwidth savings alone cannot predict speed. Large jumps still pay for a full window. The disjoint row includes its first position after the ground traverse. Matching physical samples at three offsets per step gave the same checksums in all six runs. [Upload tests](../../tests/terrain_view.cpp) replay ranges into a separate buffer, compare with fresh windows, query signed edges and ensure stale material becomes unavailable before refresh.

## Device cost and reproduction

Windows x64, Ryzen 7 7800X3D, LLVM MinGW Release, RTX 4070 Ti SUPER, FIFO, three swap images, 1920 × 1080. Use the [build guide](../../README.md#build-and-play) and a configured Vulkan build. From the repository root run

```powershell
cmake --build build --target terrain_boundary_bench terrain_view_bench microvoxel traditional_3d
.\build\terrain_boundary_bench.exe
.\build\terrain_view_bench.exe
.\build\microvoxel.exe --terrain-study
.\build\traditional_3d.exe --terrain-study
```

The [tour](../../client/diagnostics/terrain_study.inl) writes PPM frames and `tour.csv` to `survey-grid` or `survey-mesh` beside the executable. Copy each output before another run. To repeat the original survey in a separate baseline tree at `0bc24fe`, add only this include above `benchmarkRenderer` and the `survey` flag, terrain selection and early tour call in [windows.cpp](../../client/application/windows.cpp). Keep the old buffer sizes, terrain implementation and shader. The archived trace prefixes renderer and client. The original run took only the inbound edge captures. The final run also took three on return.

Each run has 21 poses with one first draw and six held draws, then 241 flight draws. Same positions and order across all four traces. At 74 m, approach by 0.6 m per frame to 2 m and return. The high 1 km sight line is a scripted benchmark pose. The harness retires work after every draw. Captures use separate draws excluded from the CSV. CPU wall time includes drawing, uploads, presentation and waiting for retirement. GPU timestamp differences cover compute. Neither measure is an uncapped gameplay frame interval.

| Route | Client | GPU mean, ms old → new | GPU p50 / p95 / p99 / worst, ms old | GPU p50 / p95 / p99 / worst, ms new | Wall mean / p95, ms old → new |
|---|---|---:|---:|---:|---:|
| Held | Microvoxel | 3.76 → 2.19 | 2.65 / 11.08 / 12.53 / 12.69 | 1.79 / 5.50 / 6.04 / 6.07 | 8.04 / 20.85 → 6.93 / 23.11 |
| Held | Traditional | 4.08 → 3.10 | 2.56 / 11.89 / 13.01 / 14.01 | 2.31 / 7.41 / 8.68 / 9.13 | 8.05 / 22.48 → 6.97 / 20.82 |
| Flight | Microvoxel | 3.50 → 1.43 | 2.83 / 10.80 / 12.94 / 14.37 | 1.50 / 1.63 / 1.63 / 1.63 | 7.76 / 12.11 → 6.62 / 7.05 |
| Flight | Traditional | 3.05 → 2.15 | 2.83 / 6.64 / 7.30 / 7.33 | 1.62 / 5.88 / 6.98 / 9.32 | 6.99 / 7.97 → 6.95 / 13.30 |

GPU costs varied across poses and sequential runs. Microvoxel chamber median increased from 1.83 to 5.51 ms. The first-draw wall maxima reached 45.73 ms in Microvoxel and 14.86 ms in Traditional. Each flight published 3,075,328 B versus 6,291,456 B before. One run per client and revision, uncontrolled clocks and extra captures disallow a general speed claim.

Vulkan tracked allocations increased from 31,311,296 to 35,384,896 B. The fixed 4 km atlas grew from 4,008,004 to 8,016,008 B. Generating it took about 320 ms versus 186 ms in the earlier study. The near device window grew from 1,572,864 to 1,638,400 B plus a 64 B inspection mask. The CPU owner, reserved undo and tile storage track 1,742,952 B empty, excluding atlas, scratch, optional inspection, driver and allocator overhead. A 64 km render atlas is outside this experiment. The [larger logical extents](Geology.md) use procedural queries.

## Consolidation decisions

| Question | Matched result and disposition |
|---|---|
| Which material representation? | [R-C1](Terrain_Storage.md) retains four-bit pages with independent masks for repeated queries. Repacking counted planes under churn was expensive. Keep the small direct representation for this renderer. |
| Which keys and stock owner? | [R-C2 and I1h](Terrain_Storage.md) retained 8,192 clustered removals in 142,720 B with prefixes versus 206,976 B signed and 8,266,344 B with intact assemblies. Scattered edits favoured signed. Keep compact receipts experimental until physically changed pieces can leave and rejoin stock safely. GEO1 and SRV1 remain unchanged. |
| Which surface stream? | [R-C3](Terrain_Storage.md) reduced the aligned stove subset from 166,968 faces to 24,272 greedy rectangles with exact directed coverage. Retain as a CPU candidate. The editable slice directory alone used 4.58 MB. Shaped faces and GPU drawing remain unmeasured. |
| Which activity policy? | [C2](Observation.md#c2-follow-through) passed multiple wake causes and retirement during motion. Reject reserving every potential fall. Its early timing gain failed to repeat. |
| Which publication policy? | [C3](Observation.md) at 64 co-located readers took 11.97 µs versus 28.42 µs for shared dirty sources. Dirty sources won for disjoint views, 53.12 versus 63.77 µs, and recovered more cheaply after a gap. Keep both as serial controls. No network or world scheduler change. |

The [source audit](../../docs/research/Consolidation_Review.md) separates reviewed duplication from changes in this build. The terrain path now reuses generated columns during page fills and publishes only changed spans. Discovery, motion scheduling, water rebasing, allocation, shared save publication and GPU retirement still need integrated workloads. The read-only [companion index](../../docs/research/SpatialLab.md) guided checks of terrain presentation and observer semantics. These trials use local implementations. The [research register](../../docs/research/Comparative_Research_Register.md#source-recovery) distinguishes recovered external evidence from the missing profile companions and unidentified video.

## Verification

- **Release CTest.** Vulkan 83 → 86, CPU clearing 83 → 86 and engine-only 63 → 66, all passing before and after. New targets are `terrain_boundary`, `terrain_storage` and `observation`. Extended `activation` and `terrain_view`. [Checks and commands](../../tests/README.md#refinement-and-publication) include focused sanitizer scope in the linked reports.
- **Repeatability.** A separate build of the boundary driver, geology and cap sources with the same compiler at `-O0 -ffp-contract=off` matched the nine printed non-timing fields on all five patches. The storage suite matched its twelve non-timing fields for 520 rows across three runs. The observation trial compared each applied state to its direct control. No independent platform or compiler family was tested.
- **Play and inspection.** Both Windows clients ran at 1920 × 1080. Live input covered movement, diagnostics, cave entry, two cuts, section, returning material, loading existing two-cut SRV1 saves and the dry route. Both showed 6.60 t of copper in stock at 5.5 m to the next hit. The first rim reload hid the mask. Loading near the basin now restores cells view and the route. The three return frames matched their inbound PPM bytes in each refined client. [Gallery](Terrain_Views.md) records the visual inspection separately. Earlier laboratories retain their regression coverage. This pass focused live play on Terrain.
- **Tracking.** [Matrix](../../docs/Capability_Progress.md) · [Inventory](../../docs/Capability_Inventory.md) · [Overview](../../docs/Progress_Tracker.md) · [Acceptance](../../docs/Implementation_Status.md). The [checker](../../scripts/check_docs.ps1) validates links and consistency. Four behaviours are live in this site. None has passed all its planned shared-world tests.
- **Documentation validation.** Running `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\scripts\check_docs.ps1` checked 86 Markdown files, 7,336 local links, 64 acceptance IDs, 151 preservation IDs and 50 research records on this checkout. External URLs and the truth of individual claims require separate review.
