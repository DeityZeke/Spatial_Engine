# WQ11 · Shader optimization outside Terrain

31 December 2026 · `8caf496` · [Run script](../shader_audit.ps1) · [Frame measurements](shader_audit/timings.csv) · [Pipeline timings](shader_audit/startup.csv) · [Capture checks](shader_audit/captures.csv)

**Keep the current compiler settings for both shaders.** The [WQ10 Terrain gain](Felling.md#renderer-measurements) did not carry over to the village replay or asset inspection. Adding glslang `-Os` increased median GPU time by 3.9–6.8% across the six village views. Inspection improved only on the distant view of one stove and wall, by less than 0.002 ms per client. This experiment changed no defaults.

## Village replay

Each cell gives **control / optimized**, in milliseconds. GPU time covers the compute dispatch. Total time runs from publication through simulation, drawing, presentation and retirement. The [replay](../../client/application/windows.cpp) moves the street camera, changes openings, runs the heated range and switches the tank controls.

| Client and view | GPU p50 | GPU p95 | Total p50 | Total p95 |
| --- | ---: | ---: | ---: | ---: |
| Microvoxel street | 1.870 / 1.997 | 2.142 / 2.286 | 4.247 / 4.341 | 4.635 / 4.793 |
| Microvoxel range | 3.529 / 3.682 | 3.535 / 3.686 | 5.756 / 5.937 | 5.969 / 6.133 |
| Microvoxel tank | 3.320 / 3.511 | 3.373 / 3.565 | 5.345 / 5.563 | 5.598 / 5.803 |
| Traditional 3D street | 2.454 / 2.585 | 2.671 / 2.832 | 4.865 / 4.964 | 5.085 / 5.333 |
| Traditional 3D range | 6.576 / 6.833 | 6.633 / 6.892 | 8.931 / 9.164 | 9.282 / 9.604 |
| Traditional 3D tank | 5.633 / 5.921 | 6.103 / 6.409 | 7.887 / 8.177 | 8.474 / 8.854 |

The [woodland shader](../../client/renderer/shaders/woodland.comp) took longer with `-Os` in all 24 paired comparisons of GPU p50. Total p50 increased by 2.0–4.1% across the six views.

## Asset inspection

Both clients exercise the same [native inspection kernel](../../client/renderer/shaders/inspection.comp) on authored stove and wall cells and generated shapes. Total time includes drawing and retirement. The host publishes poses before the timed frames. The last three rows count pairs of stove and wall instances.

| View | Microvoxel GPU p50 | Traditional 3D GPU p50 | Microvoxel total p50 | Traditional 3D total p50 |
| --- | ---: | ---: | ---: | ---: |
| Stove | 0.469 / 0.477 | 0.469 / 0.477 | 1.639 / 1.643 | 1.635 / 1.644 |
| Wall | 0.477 / 0.484 | 0.477 / 0.483 | 1.642 / 1.653 | 1.643 / 1.650 |
| Detail | 1.463 / 1.495 | 1.463 / 1.495 | 2.719 / 2.741 | 2.683 / 2.771 |
| Gallery | 0.262 / 0.270 | 0.262 / 0.269 | 1.419 / 1.425 | 1.420 / 1.425 |
| Curves | 0.271 / 0.275 | 0.271 / 0.275 | 1.428 / 1.431 | 1.439 / 1.433 |
| One pair | 0.208 / 0.206 | 0.207 / 0.206 | 1.363 / 1.363 | 1.371 / 1.363 |
| Four pairs | 0.358 / 0.358 | 0.357 / 0.358 | 1.515 / 1.524 | 1.520 / 1.515 |
| Twelve pairs | 0.837 / 0.844 | 0.837 / 0.844 | 1.997 / 2.008 | 1.998 / 2.007 |

With unrounded values, GPU p50 increased in 14 of 16 views. Changes in total time were small and varied with the view. The raster and modular variants use separate compiler definitions and remain untested here.

## Startup and output

The [Vulkan timer](../../client/renderer/vulkan/preview.cpp) measures the host call to `vkCreateComputePipelines`. The first pair of processes for each client is shown separately. Subsequent calls used fresh processes too. Driver caches were left intact. Previous runs may have warmed the woodland control. The first measurements cannot establish a cold compilation penalty.

| Shader and client | SPIR-V bytes | First pipeline ms | Median repeat ms |
| --- | ---: | ---: | ---: |
| Woodland, Microvoxel | 186,304 / 284,604 | 2.61 / 1,002.68 | 2.81 / 2.77 |
| Woodland, Traditional 3D | 186,304 / 284,604 | 2.67 / 1,064.90 | 2.01 / 2.85 |
| Inspection, Microvoxel | 43,684 / 60,232 | 168.19 / 168.91 | 0.41 / 0.56 |
| Inspection, Traditional 3D | 43,684 / 60,232 | 166.77 / 163.23 | 0.50 / 0.71 |

Each of **26 full-resolution captures** had the same SHA-256 digest across five control and five optimized runs, including four coverage and normal masks. Independent byte comparisons against the first file in each set confirmed zero differing RGB pixels in 53,913,600 positions across the 26 matched views. All six serialized village checkpoints also matched within each client. These are bounded [F-08 and F-09](../../docs/Verification_and_Benchmarking.md) observations. They leave unobserved ticks, other camera paths, headless equivalence and other drivers open.

I inspected the [village frames](shader_audit/woodland.png) and [asset views](shader_audit/inspection.png) with Microvoxel on the left and Traditional 3D on the right. Both clients show the opening, firelight, tank and outdoor scene. The stove close-up retained its grate, trim and relief. The magenta mask background marks uncovered pixels. The sheets show reduced optimized frames. The comparisons used original PPM files.

## Reproduce

Windows 10 Pro 19045, Ryzen 7 7800X3D, RTX 4070 Ti SUPER, driver 32.0.16.2124, LLVM MinGW Clang 23.1.8 Release and glslang 16.7.0. Vulkan used immediate presentation with three images and 64-bit timestamps at 1920 × 1080. The host reported zero readback bytes for every measured frame.

After a complete Windows Release build, run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File benchmarks/shader_audit.ps1`. The script uses the existing Ninja link inputs and copies the clients' dependencies into `build/w11-shader`. It redirects the startup timer's filename filter in a private copy of the renderer. The executable stays identical across settings within each client. The control uses `-V` and matches the ordinary build's SPIR-V hash. The candidate adds `-Os`. The script stops on changed captures, missing measurements or unexpected presentation. Use `-SummarizeOnly` to check the existing runs again.

For each workload, Microvoxel ran an initial AB pair followed by ABBA and BAAB. Traditional 3D reversed that order. A denotes the control. Each adjacent pair contains both settings. Tables use the median of four per-run statistics after the initial pair. The client drops 20 warm-up frames before 120 measured frames per `--renderer-bench` scene, and 10 before 60 per `--asset-check` view. Percentiles use nearest ranks within each run. Captures occur separately after measurement. Immediate presentation and serial retirement limit how these timings apply to ordinary paced play.
