# Lithium Voxel Engine

[Upstream repository](https://github.com/BerkZerker/Lithium-Voxel-Engine) · [reviewed revision](https://github.com/BerkZerker/Lithium-Voxel-Engine/tree/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394) · [attribution register](../../THIRD_PARTY.md)

This optional Rust reference provides comparison candidates for Spatial Engine. No code was imported and no upstream benchmark was reproduced. Keep the [master v0.3](../Spatial_Engine_Design_v0.3.md) and the C++20 implementation as the starting point. Preserve independent representations for properties and geometry, observation-independent simulation and coordinated ownership of memory and work.

## Findings from the pinned revision

- Compare the [world model](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/docs/systems/world-model.md) with [brick.rs](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-core/src/brick.rs). Explicit 8³ bricks have material bytes and occupancy bits. A stale occupancy bit can make data invisible to a skipping traversal. Test the invariant against direct enumeration after every edit, refinement and collapse. Separate unavailable coverage from known empty space even when both lack a resident payload.
- The [journal](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-core/src/journal.rs) distinguishes level-zero content edits from streaming insertions. For Spatial Engine, replay the same edits with different load orders and cameras. Check stable object and property identities through compaction, and invalidate affected neighbours independently of visibility.
- Read [simulation mathematics](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/docs/systems/simulation-math.md) alongside [tick.rs](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-sim/src/tick.rs) and [exec.rs](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-sim/src/exec.rs). Compare serial preparation, parallel reads and ordered application with a serial oracle. Exercise one and eight workers, permute completion order and compare state digests and transfer ledgers. Inject a late failure. Ordered writes alone cannot guarantee rollback.
- Compare [heat mathematics](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/docs/systems/heat-math.md), [heat storage](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-sim/src/heat/mod.rs) and [reaction rules](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/crates/lithium-sim/src/rules/reactions.rs). Test local activation against a full scan for a moving front, cooled regions and isolated relighting. The current two-layer air model needs oxygen and energy accounting even when no one observes the room.

## Further comparisons

Start with the [system guides and mathematical specifications](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/docs/systems/README.md). For each experiment inspect the matching implementation, test cases, rejected alternatives and known limitations at the same revision.

| Topic | Candidate and falsifying workload |
|---|---|
| Sparse storage | Compare uniform, empty and explicit regions, occupancy masks and hierarchical traversal with direct queries. Churn sparse cuts until fragmented, then refill. Vary property resolution separately and measure automatic refinement and compaction cost. |
| Publication | Use dirty sets and dependency-ordered GPU uploads. Reorder, delay or omit a parent page while editing children. Check that a reader sees a compatible revision or an explicit fallback. |
| Hydrology | Compare settled bodies, flow columns and falling streams against a small volume ledger. Dam and reopen a river, fill a cave, split and join basins. Count suspended and settled inventory. |
| Destruction | Remove a load-bearing connection, detach an object, move it, then settle it. Check structural connectivity, material loss, duplicate ownership and stale contacts across geometry providers. |
| Persistence | Inspect [editing](https://github.com/BerkZerker/Lithium-Voxel-Engine/blob/d7be93226c0ab41b2a8d9d14a1e7b06d7b3b1394/docs/systems/editing.md). Change generator version, replay versioned commands, then introduce duplicate and late multiplayer corrections. Compare authoritative state after reconciliation. |
| Presentation | Compare direct voxel ray tracing and cached lighting with mesh and mixed scenes. Capture traversal steps, cache age, stale shadows, dirty bytes, upload stalls and post-edit frame tails. |

Voxel-only geometry, camera-dependent simulation residency, fixed-point world generation and fixed-capacity pools are upstream choices. Evaluate the [whole workload](../Verification_and_Benchmarking.md#external-comparison-candidates) at our finer pitches before adopting any technique. Record external numbers with upstream hardware, revision and method separately from local measurements.
