# Initial project direction

Accepted by the project owner on 2026-12-22 for this repository. These decisions narrow [master §25.1](../Spatial_Engine_Design_v0.3.md#251-major-design-decisions-still-open) for the custom engine and games. The [decision register](../Architecture_Decisions.md) tracks outstanding work. No performance results or production implementation are implied.

| Scope | Direction | Consequences and checks |
|---|---|---|
| ADR-001 · Platform | Windows first with Linux portability from day one | Keep OS, windowing, input and filesystem specifics behind narrow boundaries. Exercise portable builds on Linux when available. Record untested platforms. |
| ADR-001 · Language | C++20 initially, with C where useful | Keep reusable kernels and host boundaries explicit. Select the build system and any C ABI by need. Verify standalone use with F-01 and F-02. |
| ADR-001 · Presentation | Custom renderer with Vulkan as the primary graphics API | Isolate device state from authoritative world data. Support headless tools and servers. Verify F-08 and F-09 across presentation settings. No secondary backend selected. |
| ADR-026 · Benchmark host | Use the current development machine first | Record each run's actual build, hardware and settings. Measure independent scaling with F-36 and F-37. Define lower-end budgets later and test them on representative machines. |
| ADR-027 · Multiplayer | Plan for eventual server-authoritative play from the outset | Single-player can run the authority locally. Separate ordered player commands, authoritative commits and replicated views. Keep stable identities, time and ownership independent of camera and client. Check replay, retries and persistence with F-08 and F-10 through F-12 and S-24. |

The initial host has an AMD Ryzen 7 7800X3D, 32 GiB installed memory, NVIDIA GeForce RTX 4070 Ti SUPER with approximately 16 GiB VRAM, and Windows 10 Pro build 19045. This is the only available test machine at present. It establishes no minimum requirements. Reduced budgets on this machine can expose scaling problems but cannot qualify a low-end PC.

Revisit these choices if portability checks, profiling, integration experiments or the owner's goals change. Record alternatives and evidence here or in a superseding decision. Multiplayer protocol, tick rate, lockstep, rollback, exact performance targets and game voxel scale remain open.

**29 December 2026 clarification.** The [terrain and sculpting scale policy](../Terrain_Scales.md) establishes widths for survey tools in both games. The choice of everyday game asset pitch remains open.
