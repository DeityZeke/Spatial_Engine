# High Tarns through window changes

30 December 2026 · VIEW-02 · [Desktop replay](../../tests/SurveyResize.ps1) · [All 16 observations](Survey_Resize.csv) · [Survey controls](../../games/clearing/README.md#terrain)

**Every fixed 1920 × 1080 capture and every paused save matched byte for byte across both games.** After six manual ticks all four processes produced the same changed save. This checks the effect of presentation on one live survey restored from a common checkpoint.

## Workload and controls

Seed 3701, wild terrain, HUD hidden. The first Microvoxel process single-stepped to pause, opened the Reed Hollow spring, advanced 120 simulated seconds and saved the High Tarns viewpoint. Each client then loaded that same SRVB record with **F9** in two fresh processes. Both paths use Vulkan terrain computation. The fixed-size control reads back to a CPU bitmap and presents with GDI. The GPU run requires [direct Vulkan presentation](../../client/renderer/vulkan/presentation.inl) and resizes the window. Each process also moved to Reed Hollow, required a different image and reloaded High Tarns before advancing six ticks.

| Presentation and phase | Client pixels | Visible viewport | Mean absolute RGB channel error |
|---|---:|---:|---:|
| Fixed bitmap control, before and after reload | 1920 × 1080 | 1920 × 1080 | 0 |
| Direct, initial | 1920 × 1080 | 1920 × 1080 | 0 |
| Direct, maximized | 2560 × 1377 | 2448 × 1377 | 4.630 |
| Direct, tall | 804 × 701 | 804 × 452 | 3.719 |
| Direct, wide, restored and reloaded | 1144 × 441 | 784 × 441 | 2.837 |

The two clients gave identical rows. The direct run confirmed minimization, waited 300 ms and restored the wide window. **F12** reads the full image before display scaling. To check the actual presentation, the test samples a 9 × 5 grid of desktop pixels inside the viewport and compares them to nearest source pixels. It rejects a blank or unreadable sample, mean absolute channel error over 12 on the 0–255 scale, or a nonblack bar sample. The tolerance allows bilinear scaling. All 60 sampled bar pixels were black. An initial probe using the window's GDI surface returned stale pixels after maximizing. The final probe uses desktop coordinates inside the client.

The run produced a 3,380-byte paused record and a 3,400-byte stepped record. All six-tick records had SHA-256 `F2F2C816203D4A240D2EB2BBF049B69FF01805C9E9841EA0364ADF813D8EB034`. Startup ticks before the first pause can vary between runs. Comparisons use the shared checkpoint created in each run.

## Repeat

From the repository root with both Windows Release clients and `terrain.spv` built, keep the desktop unobstructed and avoid game input. Each invocation places executable copies, saves, frames and `frames.csv` under a fresh directory inside the selected build.

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tests\SurveyResize.ps1 -Build .\build
```

Measured on a 2560 × 1440 Windows desktop with the WQ7 tree boundary update (`5827f0d`), executable builds at 23:55 local time. The check covers stable frames after settling, one paused save and a bounded continuation. It does not cover transient flicker, continuous play while resizing, device loss, arbitrary monitors or other hardware.
