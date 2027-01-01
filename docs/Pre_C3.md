# experimental_12_31_26

Frozen on 2026-12-31, local time in Guatemala, before consolidation. The source was a clean main at `0308be55123851307b8fa9cd5844f524575ade0f`, equal to origin/main. The local annotated tag `pre-c3-post-p2e` points to it. No staged, unstaged or ordinary untracked changes. Migration proceeds on c3/consolidation.

The local read-only archive lives in `snapshots/experimental_12_31_26/`. It stays outside Git distribution. Keep a separate backup of this folder when moving machines, particularly the extra evidence which is absent from the tag.

- **project.zip** contains all 2,678 tracked files, including hidden project configuration, Build.ps1, the launchers, CMake and cmake, src, games, examples, tests, benchmarks and results, scripts, docs, attribution and PROJECT_MEMORY. Extract to a new empty directory. The ZIP was created with Git line-ending conversion disabled. Every member was verified against the corresponding blob in the original Git tree.
- **baseline.log** records 229 of 229 Windows Release tests passing from the existing build in 69.01 s with six CTest workers. The documentation audit checked 260 files, 13,643 links, 114 experiments, 64 acceptance IDs and 232 preservation IDs. The inventory has 16 families, 232 locally checked, 36 Ready, 196 Trial, 63 Live, 169 Replay and 214 scoped world checks. The original performance controls are in benchmarks/results, including P1k_Burst, P2_Motion and P2_GPU_Visibility.
- **evidence.tar** and **trials.tar** hold additional ignored experiments from build and build-* directories. Their companion file lists enumerate the 9,558 and 15,481 paths checked against the archives. They preserve local source trials, patches, measurements, images, sound, save fixtures, tools and selected raw frames including P1 and P2. They are archival only. Inspect separately from the recovered build. Do not execute archived tools blindly.
- Excluded Git internals, snapshots, binaries, object files, caches, CMake intermediates, local browser profiles, credentials, external save directories and redundant generated output such as repeated uncatalogued PPM walkthroughs. No ordinary save slot was opened or overwritten for verification.

The old shared server reads SRV1 envelope version 1 with recipe 0x52563131 and uses wire protocol 3. Survey tags SRV1 through SRV9 and SRVA through SRVC refer to a different format. Cabin HOT revisions 2 through 12 and nested subsystem readers including WTR1 through WTR3 are retained in the frozen source. Use the individual laboratory readers for their original formats. A matching prefix alone is insufficient to identify an owner.

## Recovery

From the active root, run `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File scripts/verify_snapshot.ps1 -Full`. This checks SHA-256 including the large evidence archives. For offline recovery use the SHA256SUMS copy beside the archives. Restore project.zip with Windows tar.exe into an empty folder or use `git worktree add --detach ../Spatial_P2e_recovered pre-c3-post-p2e`. Never build inside snapshots. Extract the evidence separately only if needed.

In the restored root run `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File Build.ps1` on Windows x64 with Vulkan. It obtains pinned LLVM-MinGW, Ninja, CMake, glslang and Vulkan headers. CPU-only builds need C++20 and CMake 3.20 or later with SPATIAL_PREVIEW=OFF. Use a fresh SPATIAL_SAVE_DIR and an explicit disposable server --save path. Copy only the desired fixture. Consult the restored README and games/clearing guide for original controls and limits.

