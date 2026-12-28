# Foundation experiment

This record preserves the first comparison and its temporary implementation choices. For later display and readback paths see the [renderer tests](../../tests/README.md#renderer-foundation) and [GPU research](../research/GPU_Rendering.md).

Proposed for Windows development on 2026-12-22, scoped to ADR-001 through ADR-005, ADR-010 and ADR-026. Use C++20 with CMake, Ninja and LLVM-MinGW. Keep the CPU tests portable and the Vulkan preview optional. Pin development tools per user in Build.ps1. The renderer may trade latency for a simple synchronous readback while it is an inspection tool.

Start with checked signed level −10 grid boundaries within ±2⁴⁰ cells per axis. Exercise disjoint homogeneous cuboids and independent triangles using direct CPU ray tests against the shared opening oracle. Compare snapshots by value before choosing a publication mechanism. Use one exact 10 m cube edit and a small dense oracle as controls. Time no kernels until the fixture passes. No production storage selection, range guarantee or performance budget follows from this experiment.

Treat the clearing as a shared integration scene in games. Keep its rules separate from independently callable spatial and exchange routines. Compare the two host geometries under identical commands and fixed time, including controls with observation disabled. Revisit these choices on representation divergence, burst costs or unbounded fragmentation.
