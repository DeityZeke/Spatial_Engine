# One survey sequence on two Vulkan devices

**VIEW-15** · [AMD results](wq7/pace-amd.csv) · [NVIDIA results](wq7/pace-nv.csv) · [Study](../../client/diagnostics/pacing_study.inl) · [Earlier presentation policies](Terrain_Pacing.md)

On 31 December 2026 the Windows Release build ran the same Microvoxel survey route twice per view on two display adapters in the same machine. Both used the same desktop and monitor, 1920 × 1080, FIFO with three images and the host limit of 60 frames/s. The Radeon is the integrated GPU. The figures below are from pass two. The loop includes a limiter and fence wait. The GPU column times the main pipeline.

| Site | Radeon loop fps | GPU ms | RTX 4070 Ti SUPER loop fps | GPU ms |
|---|---:|---:|---:|---:|
| Ridge | 5.90 | 168.34 | 58.83 | 6.91 |
| Entrance | 5.41 | 183.42 | 59.12 | 8.76 |
| Chamber | 3.47 | 286.50 | 58.98 | 9.54 |
| Cascade | 6.81 | 145.11 | 58.79 | 5.82 |
| Open roof | 8.71 | 113.17 | 58.94 | 4.83 |

Each of the 26 rows per adapter advanced exactly 75 ticks (1.25 simulated seconds). Every frame went through presentation. The Radeon caught up by as many as 18 ticks at once, the RTX by two. Both repetitions and both devices produced water checksums 2393603351 in the cascade and 1193496853 under the open roof. The host also compares the water bytes between passes on each device. Other rows have zero in that column because they have no such check. This is evidence for bounded time and water advancement across the two drivers. It does not establish pixel identity, other channel equality or scanout latency.

**The integrated GPU is too slow for this route at full resolution.** Both runs use the earlier western survey path of `--pacing-study`. They do not time the new eastern forest. The trials are short, with only six submitted frames in the second Radeon chamber pass. Do not extrapolate tail latencies or sustainable world budgets from them.

## Reproduce on this host

The process-level loader filter selects an installed driver without changing system settings. Use a fresh PowerShell window in the repository root. Check the printed adapter name before comparing results. Windows reported Radeon 32.0.21042.62 and NVIDIA 32.0.16.2124.

```powershell
$env:SPATIAL_FPS = '60'
$env:SPATIAL_PRESENT = 'fifo'
foreach ($driver in 'amd-vulkan64.json', 'nv-vk64.json') {
    $env:VK_LOADER_DRIVERS_SELECT = $driver
    .\build\microvoxel.exe --pacing-study
    if ($LASTEXITCODE) { throw $driver }
    Copy-Item build/terrain-pace-grid-fifo-60.csv "build/$driver.csv"
}
Remove-Item Env:VK_LOADER_DRIVERS_SELECT
$a = Import-Csv build/amd-vulkan64.json.csv
$b = Import-Csv build/nv-vk64.json.csv
if ($a.Count -ne 26 -or $b.Count -ne 26) { throw 'Incomplete route' }
foreach ($i in 0..25) {
    foreach ($row in $a[$i], $b[$i]) {
        if ($row.ticks -ne 75 -or $row.frames -ne $row.frames_with_wsi) { throw $i }
    }
    if ($a[$i].scene -ne $b[$i].scene -or $a[$i].pass -ne $b[$i].pass -or
        $a[$i].water_check -ne $b[$i].water_check) { throw $i }
}
```
