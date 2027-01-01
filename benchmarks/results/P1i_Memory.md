# P1i · Embedded memory and first-use rendering costs

31 December 2026 · P1 baseline `6e98bf1` · Windows x64 Release · Ryzen 7 7800X3D · RTX 4070 Ti SUPER, driver 32.0.16.2124

**The embedded client used 4.26 MiB more working set and 5.66 MiB more private memory than ordinary Terrain on a warm run.** The [earlier wet-site comparison](P1_Sessions.md#uncapped-wet-site-comparison) saw a 228–237 MiB difference. A fresh shader reproduced a 231.60 MiB swing between two launches of the *same* embedded executable. Ordinary Terrain also showed a large first-use cost without any host.

This supports measuring shader warm-up separately before changing world ownership. Keep the independent simulation and display copies. These results precede P1i changes to sessions and transport. They give a baseline for those changes.

## Warm wet site

One client process at a time, Microvoxel, 1920 × 1080, uncapped, immediate presentation, seed 3701. Each capture showed a filled river site with one cubic metre removed. Values are MiB. Retained means the final sample before requesting the screenshot, about 11 seconds after launching. The peak column reads the process high-water mark to that point, including startup. TCP excludes its dedicated server process.

| Mode | Retained working set | Retained private | Peak working set |
| --- | ---: | ---: | ---: |
| [Terrain](p1i_memory/base-microvoxel-terrain.csv) | 149.00 | 304.40 | 182.16 |
| [Embedded](p1i_memory/base-microvoxel-embedded.csv) | 153.26 | 310.06 | 185.38 |
| [Local TCP](p1i_memory/base-microvoxel-connect.csv) | 148.88 | 300.81 | 182.89 |

A separate renderer-free diagnostic built the atlas and forest packet, prepared the view, filled the site, opened the sill and ran 250 iterations. The plain client stepped the world directly. The embedded client consumed snapshots from the live host. Working set at the end was 58.1 and 66.1 MiB respectively. Stopping the host brought the embedded process down to 59.8 MiB. This was a cross-check with a temporary probe. It omits graphics, presentation and controls and has different timing from the GUI.

## First use and repeated launches

The production shaders stayed untouched. Separate copies of the [Terrain kernel](../../client/renderer/shaders/terrain.comp) changed only the green channel of the bright reticle to obtain new pipeline inputs. Each series reused the same compiled shader file and launched a fresh process each time. The first embedded launch received the visit and edit commands together after a startup stall. It rejected the stale edit and remained dry. Its peak is useful for startup only. All other captures showed the wet site and opened sill.

| Client and launch | Retained working set | Retained private | Peak working set |
| --- | ---: | ---: | ---: |
| [Microvoxel embedded 1, dry](p1i_memory/first-microvoxel-embedded.csv) | 361.93 | 509.11 | 526.98 |
| [Microvoxel embedded 2](p1i_memory/repeat-microvoxel-embedded.csv) | 385.02 | 536.25 | 386.89 |
| [Microvoxel embedded 3](p1i_memory/third-microvoxel-embedded.csv) | 153.42 | 309.20 | 231.65 |
| [Microvoxel embedded 4](p1i_memory/fourth-microvoxel-embedded.csv) | 153.50 | 309.27 | 231.81 |
| [Traditional 3D Terrain 1](p1i_memory/first-traditional_3d-terrain.csv) | 436.38 | 583.08 | 524.57 |
| [Traditional 3D Terrain 2](p1i_memory/second-traditional_3d-terrain.csv) | 143.88 | 299.90 | 178.05 |
| [Traditional 3D Terrain 3](p1i_memory/third-traditional_3d-terrain.csv) | 143.93 | 296.79 | 178.07 |

Before any visit input, embedded launches 2 and 3 already differed by 231.66 MiB working set. Standalone Terrain retained an additional 292.50 MiB on launch 1 relative to launch 2. The timing and dependence on pipeline input are consistent with driver compilation or caching. Process counters cannot identify the exact allocator or reconstruct the cache state in the original P1 run. The experiment does not measure VRAM, long-term growth or the cost of additional players.

## Reproduction

1. Build `microvoxel`, `traditional_3d` and `spatial_server` in Release. Copy the three executables plus `terrain.spv` and `shared.spv` into a fresh directory under the build tree. Set `SPATIAL_SAVE_DIR` to that directory, `SPATIAL_FPS=0` and `SPATIAL_PRESENT=immediate`. Run one game at a time. Keep the output directory and driver settings fixed throughout.
2. Measure `microvoxel.exe --embedded`, `--terrain`, then `--connect 38597` with the stock shaders. For the last case first start the isolated local `spatial_server.exe --port 38597 --allow-admin`. Confirm its listener is ready. Exit the dedicated process when the TCP run finishes.
3. Start a stopwatch immediately before launching each game. Refresh its Windows process object at about 100 ms intervals. Record `WorkingSet64`, `PeakWorkingSet64`, `PrivateMemorySize64`, `PeakPagedMemorySize64` divided by 1,048,576 and its thread count. The CSV column `peakpage_MiB` is Windows peak paged memory. Read the last `cut` row for the table. Events record requested input, so also inspect the captured HUD to check acceptance.
4. For a new shader series, from the repository root put the path of that **isolated directory** in `$probe` and set `$glsl` to the glslang executable used by the build. Use a different small variation on later trials to avoid reusing these inputs.

```powershell
$source = Get-Content -Raw -LiteralPath client/renderer/shaders/terrain.comp
$kernel = Join-Path $probe 'reticle.comp'
$source.Replace('vec3(1.,.96,.755)', 'vec3(1.,.96613,.755)') |
    Set-Content -Path $kernel -Encoding Ascii
& $glsl -V -Os -DSHARED_SURVEY=1 "-I$pwd/games/clearing" $kernel -o "$probe/shared.spv"
$source.Replace('vec3(1.,.96,.755)', 'vec3(1.,.96134,.755)') |
    Set-Content -Path $kernel -Encoding Ascii
& $glsl -V -Os "-I$pwd/games/clearing" $kernel -o "$probe/terrain.spv"
```

5. Repeat Microvoxel embedded four times and Traditional 3D `--terrain` three times. The recorded Microvoxel runs showed the window around 5.1 s, requested the river view at 6.5 s (**3** in sessions, **7** in Terrain), **F** at 7.4 s, **X** at 8.1 s, **F12** at 11 s and **Esc** at 12 s. Traditional 3D allowed longer startup, showing the window at 15 s and requesting those actions at 16, 16.9, 17.6, 20.5 and 21.5 s. If startup is slow, wait for the visit and fill acknowledgements before sending dependent actions and record the actual elapsed times.

For future comparisons, keep the first launch, then repeat until two launches show comparable retained usage. Report the first-use peak separately. The second launch here still showed most of the extra memory.
