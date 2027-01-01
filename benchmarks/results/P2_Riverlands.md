# P2 · What changes when the camera stops?

31 December 2026 · [Route](../../client/diagnostics/riverlands_study.inl) · [Comparison script](../../scripts/compare_riverlands.ps1) · [Terrain CPU study](P2_Admission.md) · [Primary source review](../../docs/research/GPU_Rendering.md#p2-source-review)

**An unchanged canopy frame fell from about 9.8 ms to 0.49 ms in both clients. A flight through the same forest still takes about 11 ms.** Reuse helps a stationary observer looking at an unchanged scene. Moving water, falling trees, camera motion and changed light still require rendering. No physics, save, scheduling or network authority changed.

![Lake, alpine ridge, marsh, open grass, forest, roots, leaves, dark and lit cave, flight, oak, falling tree, pool and breach](p2/route.jpg)

The montage shows 15 of the 20 Microvoxel captures. All comparisons used the original 1920 × 1080 PPMs. The [capture hashes](p2/captures.csv) record the common result per client and pose.

## What was measured

Windows Release, NVIDIA GeForce RTX 4070 Ti SUPER, seed 3701, immediate presentation, three swapchain images, uncapped. Both clients use the terrain compute path. These are two presentations of one simulation, not a raster versus compute comparison. One run per configuration in the table. Keep the long frames when estimating what players encounter.

| Median wall time in ms | Microvoxel original → P2 | Traditional 3D original → P2 |
|---|---:|---:|
| Stationary canopy | 9.81 → 0.48 | 9.86 → 0.49 |
| Stationary leaves | 9.45 → 0.50 | 10.17 → 0.48 |
| Stationary lit cave | 5.90 → 0.48 | 5.99 → 0.49 |
| Pan across lake | 8.48 → 9.48 | 9.37 → 8.83 |
| Pan across canopy | 9.87 → 9.48 | 10.00 → 10.12 |
| Pan through leaves | 8.99 → 9.53 | 8.96 → 9.15 |
| Fly 192 m | 10.64 → 10.96 | 11.02 → 10.95 |
| Falling oak | 8.86 → 9.40 | 9.65 → 9.11 |
| Release water | 2.42 → 2.41 | 2.48 → 2.49 |

P2 flight p95 was 13.91 / 13.96 ms, versus 13.71 / 14.45 originally. Forcing the P2 renderer to redraw every frame gave 10.94 / 10.63 ms median flight times. The small differences vary with scene and run. A miss writes one extra image. Neither moving performance nor sustained 100+ fps under load is established. Some phases regressed, notably the Microvoxel lake pan. All figures are host elapsed or timestamp intervals, not monitor latency.

The first frame at a new location includes preparation. For instance, the canopy transition took 37.33 → 23.29 ms and 39.61 → 24.47 ms. The table excludes the first four frames **of each phase** and uses nearest-rank percentiles. The raw files include every transition. Frame time begins after the scripted input and message pump and ends at GPU retirement, including any fixed step, CPU projection, submission, overlay publication and presentation call. It excludes manual scene setup, the cut commands themselves, file output, extra photo draws and final serialization. GPU compute, transfer tail and CPU waits overlap. Do not add them to wall time.

| Client | Original renderer plus route | P2 redraw control | P2 default |
|---|---|---|---|
| Microvoxel | [grid-base](p2/grid-base.csv) | [grid-redraw](p2/grid-redraw.csv) | [grid](p2/grid.csv) |
| Traditional 3D | [mesh-base](p2/mesh-base.csv) | [mesh-redraw](p2/mesh-redraw.csv) | [mesh](p2/mesh.csv) |

Original means the pre-P2 renderer at `ca60deb` with the route harness from `e0956ad`. Redraw keeps the new preparation, shading and shader code but disables image retention. Frame indices, camera columns and effective present mode matched for every pair. All six runs produced a 13,904-byte checkpoint with checksum 2933454798. For each client, all 20 P2 captures matched both the original and the forced redraw byte for byte. These are sampled pictures and a final state checksum. They do not prove equivalence for every possible frame.

## Ownership and invalidation

The [terrain frame key](../../client/renderer/vulkan/terrain_frame.hpp) checks all 128 bytes of the normalized camera and all active 48-byte marker records in order. Uploading any word ranges invalidates the scene. A new device starts cold. A recorded miss becomes eligible only after [queue submission](../../client/renderer/vulkan/presentation.inl). The single in-flight fence and a compute memory barrier order subsequent reads. Only direct terrain and shared terrain allocate the second packed colour plane. The HUD is applied afresh on each frame. The tracked Vulkan buffer total rose from 91,106,032 to 99,400,432 bytes, exactly **7.91 MiB** extra. This excludes swapchain images, driver caches, CPU scratch and other process allocations.

- Each client reused 297 of 816 draws. Each of eleven 28-frame holds had one miss and 27 hits. The route holds physics still for these segments. The five turns, flight, fall and spill each advanced one fixed step per draw and had zero hits. The fall deliberately rebinds its stand once after the cuts. A live edit can take a narrower path.
- [Pacing checks](../../tests/pacing.cpp) cover abandoned recordings, invalidation, pose, lighting, active marker order and count, capacity and unused marker storage. The [shader](../../client/renderer/shaders/terrain.comp) takes the uniform replay branch before any workgroup barrier. Shadow probes stop once the relevant contribution is zero.
- In separate live embedded runs both clients recorded 600/600 hits in a stationary profiler window, with the HUD active. Both displayed the advancing spill after minimize and restore and cleared it on recovery. In the two-client local TCP run, participants saw excavation, restoration, owner reload, leaf release, a cut and moving log, a paused return, a breach, recovery and departure. These were interaction checks, separate from the deterministic route.

## Startup and discarded trials

[Startup records](p2/startup.csv) include CPU atlas preparation, camera window, Vulkan device and pipeline, first draw and retirement. With the driver pipeline already warm, time through the first retired frame went from **4.62 to 2.68 s** in Microvoxel and **4.65 to 2.61 s** in Traditional 3D. Uncached pipeline creation alone took over six seconds in exploratory runs. The first draw is still blocking.

1. [CPU admission](P2_Admission.md) retains the coarse atlas and the tagged sliding ring. Cold work uses at most four lanes. Ordinary strip admission stayed serial and measured 27 µs slower.
2. [Tree construction](../../game/vegetation/forest_detail.inl) interleaves bark bricks across those lanes. Workers read a frozen envelope and produce only changed tiles. The caller assigns offsets in brick and cell order. The [four initial samples](p2/forest.csv) used a small timed construction of the production library with output written after timing. Median of the two central values fell from 2,579 to 1,344 ms. Both dumps contained 38,603,400 identical bytes. [Forest tests](../../tests/forest.cpp) compare serial qualification against the production library and check the bark offsets. Temporary worker scratch and staged tiles increase peak working storage. This study did not isolate peak RAM.
3. In a preliminary shader sweep, adding fine tree occupancy rejection changed six of 20 captures and increased flight GPU median from 9.20 to 9.67 ms. A 4 KiB conservative maximum-height table on top of that improved alpine from 5.98 to 5.77 ms but slowed grass from 6.78 to 7.43 ms. Both variants were removed. The isolated zero-light shortcut matched all 20 pictures, with flight at 9.18 ms. This early sweep inadvertently had both cave stops lit. The archived suite explicitly changes the torch.

## Repeat the test

Use a Release build with Vulkan. Run these commands from a disposable build directory with no existing `route-grid` or `redraw-grid` output. The game overwrites its own named captures. Repeat with `traditional_3d.exe` and `route-mesh`.

```powershell
$env:SPATIAL_REGION_SEED='3701'
$env:SPATIAL_PRESENT='immediate'
$env:SPATIAL_FPS='0'
$env:SPATIAL_STARTUP='1'
$env:SPATIAL_ROUTE_PHOTOS='1'
$env:SPATIAL_RETAIN='0'
.\microvoxel.exe --riverlands-study
Rename-Item -LiteralPath route-grid -NewName redraw-grid
$env:SPATIAL_RETAIN=$null
.\microvoxel.exe --riverlands-study
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File ..\scripts\compare_riverlands.ps1 redraw-grid route-grid -Photos
cmake --build . --target terrain_view_bench
.\terrain_view_bench.exe --forest
.\terrain_view_bench.exe --riverlands
```

The next comparison should target motion. Measure bounded arrivals with coarse coverage during fast turns, retain lighting only where all blockers remain valid and compare the existing indexed visibility path with the full compute scene. Keep the same cameras and changed-world cases. Treat a reused still as its own workload.
