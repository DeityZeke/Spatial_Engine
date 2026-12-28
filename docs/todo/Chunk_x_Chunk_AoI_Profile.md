# Chunk × Chunk AoI
## Shared spatial observation, versioned publication and parallel state distribution

**Design specification — CxC.1**  
**Status** · A [serial headless comparison](../../benchmarks/results/Observation.md) tested shared selection and prepared transitions on 28 December 2026. Parallel distribution, transport and durable event recovery remain proposals.

**Date:** 2026-12-27  
**Companion architecture:** *Spatial_Publication_and_Distribution_Kernel_Proposal_v3.md*  
**Intended audience:** Kernel developers, network engineers, simulation developers, and Codex implementation agents.

**Review scope.** The named companion and `UltraSim_Packet_Producer_Audit_Codex_Task.md` are external leads absent from this checkout. Treat recalled figures as background until independently reproduced. This profile concerns publication to observers. The [activity plan](Consolidation_and_Integration_Plan.md#activity-and-observation) governs physical advancement even with no observers.

---

## 1. Executive summary

Chunk × Chunk (CxC) is an alternative area-of-interest (AoI) profile designed around a simple change in the unit of observation:

> Players do not individually observe the world. Spatial chunks observe other spatial chunks. Players subscribe to the observation history of their current chunk.

Each **source chunk** maintains a compact public projection of the entities it owns or tracks, along with a bounded history of immutable records describing changes to that state. Each **observer chunk** has a fixed, precomputed neighborhood of source chunks. It observes their committed version numbers at configurable rates and records those numbers in shared observer history. A player or other consumer needs only a compact reference to confirmed spatial knowledge in the common case: observer identity, observer generation, and optionally a separate local-chunk version for expedited ring-0 publication.

The observer stores references to source state, not copies of it. Source deltas and baselines can be reused by every observer sampling them. Consumers requiring the same transition between shared knowledge states receive the same prepared application representation. The packet producer should reuse encoded columns, coalesced ranges, compressed blocks and invariant framing as far as the transport permits.

This is not merely Dirty Chunk Push with a different name. Dirty Chunk Push ordinarily starts with a dirty source and routes its publication to interested recipients. CxC makes the spatial observer an explicit, independently scheduled, versioned intermediate resource. It uses that resource to align observation, knowledge tracking, recovery and packet preparation across subscribers.

The design has three complementary performance hypotheses:

1. **Work removal:** Share discovery, version selection, history resolution, encoding, compression and common framing by construction.
2. **Activity gating:** Scale ordinary processing with changed records, active observers, distinct publication transitions and actual recipients, not the configured size of the world.
3. **Parallel execution:** Use independent chunk ownership, immutable read generations, bounded asynchronous queues and worker-owned sessions to parallelize remaining work.

The goal is a publication pipeline that becomes producer- and consumer-bound: dirty simulation changes and actual network or presentation consumption are the principal costs, with minimal original computation in between.

CxC is a standalone profile. It can consume state from the existing UltraSim ECS, a managed data-oriented object/system (DOO/DOS) backend, or another simulation architecture. It does not require changing the simulation backend.

---

## 2. Architectural requirements and scope

### 2.1 Core requirements

- Spatially stationary shared observers; no mandatory per-player entity discovery or per-player AoI history database.
- Fixed or reusable source-neighborhood topology, precomputed distance bands, reverse observation relationships and adjacent observer transitions.
- Bounded entity membership, independent migration routing, compact SoA or equivalent purpose-built source storage.
- Dirty indices and pending-work counts at each stage. No ordinary capacity-wide scans or clears.
- Immutable, version-addressable source and observer history rings; safe concurrent reads, retirement and reclamation.
- Consumer confirmation represented by shared observer generations wherever feasible; a small bounded extension only where correctness requires it.
- Independent simulation, capture, observation, publication and transport schedules. Positive Hz means periodic; zero means event-driven; disabled is distinct.
- Early local/ring-0 and later surrounding publication lanes, with a one-window control.
- Coalescing of replaceable state; bounded catch-up via retained ranges or a complete current baseline.
- Single-build source records and compatible observer transitions; compact columnar wire formats, optional compression and reusable preframing.
- Independent logical per-session send/receive state, worker-partitioned group distribution and immediate asynchronous send.
- Explicit resource, queue, lifetime, freshness and security limits. No silent loss of required events or unauthorized visibility.
- Serial reference implementation and matched-semantics multithreaded evaluation.

### 2.2 Boundaries and non-goals

CxC determines **which spatially associated public state should be consumed, at which version, and how to reuse its preparation**. It is not the authority for movement, damage, inventory, physics, AI, or game-specific rules. It does not require an ECS, nor does it replace a physics broad phase, terrain occupancy tree or rendering visibility structure. Spatial source membership can be shared with such systems if their ownership and resolution contracts align.

The primary profile is shared public chunk relevance. Exact per-player line of sight, stealth, faction-specific information, spectator/admin permissions, owner-only inventory and other personalized state are separate explicit policies or overlays. The shared profile must never send secret state and rely on the receiving client to hide it.

This specification is focused on AoI. Asset streaming, renderer consumers, simulation LOD and DOO/DOS are related integrations, not prerequisites for proving this profile.

### 2.3 Terminology

| Term | Meaning |
|---|---|
| Source chunk (S) | Spatial unit maintaining public entity membership and committed source state. |
| Observer chunk (O) | Spatially stationary observation region, with a stable ordered list of source slots. |
| Profile | Shared topology, visibility, fidelity, cadence and lifecycle policy. |
| Source version | Identity of one committed source state. Increased on actual publishable change. |
| Source delta | Changes required to advance from a declared previous source version to a new one. |
| Source baseline | Complete selected public state and roster at a declared source version. |
| Observer generation | Immutable vector of selected source versions, in topology-slot order. |
| Transition | Difference between confirmed knowledge and desired target knowledge. |
| Cohort | Consumers with compatible confirmed/target state, visibility and representation. |
| Publication | Prepared immutable application representation of a transition. |
| Consumer cursor | Confirmed shared knowledge identity; not the entire session state. |
| Epoch | Lifetime/identity discriminator for reused source, observer, entity, topology or session handles. |
| Ring 0 | Observer's own local source chunk, usually highest priority. |
| PLOD | Publication LOD: temporal, numerical and semantic fidelity. |

A region may be both source and observer. Their records, schedules and ownership responsibilities remain distinct.

---

## 3. End-to-end architecture

```text
Authoritative simulation: ECS, DOO/DOS or other producer
    |
    |  report mutations / moves / lifecycle events
    v
Compact public projection + per-partition dirty accumulators
    |
    |  capture when due or triggered
    v
SOURCE CHUNKS: sealed source records + bounded source history
    |
    |  static source offsets, versions, pending band work
    v
OBSERVER CHUNKS: immutable selected-version vectors
    |
    |  compare confirmed -> target, acquire / retain / retire
    v
SHARED PREPARATION: coalesce, encode, compress, preframe
    |
    |  publication handle + compatible recipient cohort
    v
NetState session shards: dependency checks, session framing, crypto
    |
    v
Async Immediate Send: eligible datagrams, completion, backpressure
```

For a purely local consumer, the final steps can instead return a leased typed view or prepared instance resource. There is no need to serialize network bytes when no network consumer needs them.

Three storage levels must not be accidentally duplicated:

- **Source data:** the public entity records, including changed values.
- **Observation data:** a small array of references to versions of those records.
- **Consumer data:** a cursor identifying which shared observation has been applied.

The *same* source delta can appear in many observer transitions. The *same* observer transition can be distributed to many sessions. The underlying immutable bytes should be stored once for each compatible representation, not once per reference.

### 3.1 Comparison to existing profiles

| Property | Entity × Entity / Observer × Observer | Dirty Chunk Push | Proposed Chunk × Chunk |
|---|---|---|---|
| Primary relevance unit | Individual moving observer | Dirty source chunk and its subscribers | Fixed observer region/profile |
| Spatial selection | Per consumer, potentially indexed | Source-centric interest lookup | Precomputed neighborhood and band slots |
| Trigger | Per observer opportunity / entity change | Source becomes dirty | Independently scheduled or triggered observer capture |
| Knowledge | Typically recipient-specific | Implementation dependent | Shared version-vector generation in common path |
| Source encoding | May be reusable | Shared source records | Shared source records |
| Aggregate body | May build per recipient | May already aggregate per recipient/cohort | Deliberately common target and prepared cohort |
| Recovery | Profile-specific | Profile-specific | Resolve shared generations; bounded baseline fallback |
| Fan-out | Individual recipient | Per dirty-source obligations, potentially deduplicated | Per compatible observer transition; sharded group submission |

This comparison describes architectural models, not a claim that every historical implementation was naive. A mature Dirty Chunk Push implementation can share encoded data, aggregate recipient work, use cadence and cache bodies. The CxC experiment must isolate the additional benefit of stationary knowledge vectors, common observation targets and the deeper preparation boundary against such controls.

---

## 4. Spatial partitioning and topology

### 4.1 Addressing

Use a regular fixed-resolution publication grid for the initial profile. Do not lock publication granularity to the resolution of terrain, occupancy, simulation or render storage. Example: a horizontal 64 m cell with a separately configured vertical policy. Also test 16 m, 32 m and 128 m; optionally support true 3D cells where elevation, interiors or stacked worlds make horizontal cells insufficient. These dimensions are examples, not fixed decisions.

```text
CellX = floor((worldX - originX) / cellSizeX)
CellY = floor((worldY - originY) / cellSizeY)
CellZ = floor((worldZ - originZ) / cellSizeZ)  // when 3D is enabled

ChunkKey = (WorldOrInstanceId, CellX, CellY[, CellZ], Epoch)
ObserverKey = (ChunkKey, ProfileId, TopologyEpoch)
```

Use signed coordinates and correct floor behavior at negative boundaries. At startup validate bounds, address width, arithmetic overflow, maximum supported axes, topology and profile definitions. An arbitrary finite grid can map coordinates to a dense index; a sparse or very large world can allocate pages or use direct checked lookup. A regular grid resolves coordinates without a neighbor graph search.

Each chunk can be a source, an observer, both, or neither (unallocated). A player's **desired observer cell** follows authoritative position and policy. Administrative simulation ownership may use hysteresis, but that must not make actual spatial coverage or observer selection incorrect.

### 4.2 Precomputed observer neighborhoods

For the common shared profile, choose a fixed array of relative offsets, ordered by band and deterministic slot order. Example 5×5 horizontal Chebyshev neighborhood:

```text
 2 2 2 2 2
 2 1 1 1 2
 2 1 0 1 2
 2 1 1 1 2
 2 2 2 2 2
```

Ring 0 has one source; ring 1 has eight; ring 2 has sixteen. A 9×9 profile has 81 slots. A full 3D cube of radius two has 125 slots, so dimensionality matters. Circular/ellipsoidal, directional or vertically constrained profiles can use other deterministic static offset lists. A fixed observer profile is intentionally a coarse shared region, not an exact radius around every individual player.

Precompute at startup or profile activation:

- Ordered source offsets or dense references and contiguous bands.
- Reverse relationships (which observers may reference each source).
- Band deadlines/rate classes and staggered phase offsets.
- Neighbor transition slot maps, including diagonal moves and boundary cases.
- Optional permission/routing namespaces and profile compatibility.
- Default worker partitions and size bounds.

For an effectively unbounded world, share relative templates and instantiate live cell references only when active; do not build an enormous all-pairs table. The cost target is proportional to configured topology edges or reusable template size, not all chunks squared. Empty or out-of-world slots have explicit absent/empty semantics. Creating or retiring a source changes its identity/epoch or committed presence state; stale versions cannot alias a new source.

### 4.3 Chunk size, visibility and design trade-off

Smaller publication cells improve spatial priority and limit over-publication, but increase observer count, crossing frequency, topology metadata and baseline churn. Larger cells improve sharing, but coarsen relevance and can produce very large local bodies. Test cell size and profile radius independently.

Where exact visibility is required, keep the ordinary shared body authorized for every cohort member and use separate private/individual overlays or finer profile variants. A coarse shared profile may deliberately include a conservative spatial superset only when that is acceptable to the application. Do not compare it with exact individualized interest while claiming equal delivered work without accounting for extra records or omitted information.

### 4.4 Bounded configuration

Fixed topology bounds the number of source relationships per observer. It does **not** bound the number of entities in a cell or the size of a publication. Configure hard limits for resident entities, active cells, observer profiles, max neighborhood slots, per-cell records or overflow partitions, schema record length, history bytes/age/versions, prepared caches, recipients, in-flight transitions, receive/send queues and total pinned bytes.

Dense cell overflow must have explicit behavior: bounded pages, logical subpartitions with stable source identity, or admission/refusal. Never silently omit authoritative visible objects. An oversized logical publication may be segmented; never require it to fit one datagram. Capacity limits apply to retired-but-leased resources as well as discoverable ones.

---

## 5. Entity ownership and migration

A source chunk keeps compact membership indices. Authoritative entity data may reside in ECS components, DOO/DOS manager-owned SoA, or another producer. There is one authoritative owner for each field; the public projection is a derived representation, not a second gameplay authority.

```text
Parallel source/entity ownership
  -> outbound migration intents
  -> independent destination resolution by latest authoritative position
  -> group/scatter by destination
  -> destination inbound batches
  -> consistent membership commit
```

Each intent includes stable object handle/generation, expected source, membership generation, position or resolved destination, and commit sequence/watermark. Validate existence and staleness. If multiple intents affect an identity, deterministically resolve against authoritative final position. No source directly locks or mutates a neighboring source's registry. Workers can resolve destinations independently, then use worker-local buckets or count/prefix/scatter to commit destination batches. The source and destination update membership at a coherent boundary.

Support optional N-tick or distance-based hysteresis for administrative ownership. Keep actual position, publication membership and desired observer identity distinct when needed. For coverage-sensitive replication, migrate publication ownership immediately or represent boundary-crossing records in a way that preserves complete visibility; do not rely on a delayed owner's cell coordinates if an entity is outside its quantized range. Teleports and destruction bypass inappropriate hysteresis.

Crossing a boundary is neither an authoritative despawn nor a new identity. An observer retaining both cells should see a transfer, not a flicker or duplicate. An observer losing the object from scope should retire its visible contribution, not globally destroy it. Stable IDs and generations are mandatory.

### 5.1 Migration consistency across independent bands

This is one of the highest-risk correctness cases. A source may be due at ring 0 while a destination in a far band is not due, or vice versa. The observer cannot independently apply create/remove halves as if they were unrelated objects.

Recommended first control: commit migration transactions together, then select all affected membership/lifecycle records at a compatible cut; advance affected source slots as necessary (including a dependency-induced band exception). Stage logical transitions before applying visibility membership together. Preserve ordinary state cadence for unrelated fields only where the knowledge representation can describe that distinction. If the chosen source version includes all fields, advancing it necessarily makes those fields part of the target. Count the extra work.

A later optimization can separate a small reliable membership/lifecycle stream from replaceable transform histories, or use explicit transfer transactions and entity-presence ownership fences. Such a variant needs its own confirmed cursor/transaction semantics. Do not claim a version vector represents the result if its entries describe mutually inconsistent rosters. A cascade of migrations can enlarge the dependency closure; bound it, and fall back to a coherent newer shared snapshot or explicit recovery rather than unbounded reconciliation. Test duplicate, reordered and delayed migration halves, local-to-far and far-to-local moves, rapid re-entry and destruction during transfer.

---

## 6. Source chunk records and dirty capture

### 6.1 Current state and schema groups

Maintain compact hot/cold public state. A specialized manager may report changes directly while updating authoritative columns. An ECS adapter may expose committed component spans or emit change batches. Do not require an additional full traversal just to rediscover reported changes.

```text
Hot:     StableId[] | X[] | Y[] | Z[] | Heading[] | MovementState[]
Warm:    Health[] | Animation[] | ActivityFlags[]
Cold:    EquipmentDefinition[] | AppearanceDefinition[] | Metadata[]
Control: SlotGeneration[] | Membership[] | DirtyMask[]
Pending: TransformDirtyRows[] | EquipmentDirtyRows[] | ...
```

Stable entity handles must survive dense-row compaction and migration; use generation-checked mappings or explicit remapping at the ownership boundary. The hot transform path should not touch equipment or appearance data unless those groups changed.

| Group | Record examples | Coalescing |
|---|---|---|
| Identity and membership | Entity ID/generation, type, spawn/despawn/transfer | Explicit lifecycle semantics |
| Transform | Position, orientation, optional velocity | Latest absolute value per entity |
| State | Movement mode, stance, animation/activity flags | Latest persistent value |
| Attributes | Public health, effects, resource values | Latest per field/key |
| Equipment | Slot and definition ID, explicit clear | Latest per slot |
| Appearance | Model, template, color/variation overrides | Latest definition/version |
| Metadata | Public name/title/faction | Latest per key |
| Events | Required action/effect messages | Ordered or policy-specific, not blindly coalesced |

Register schema descriptors at startup: fixed or bounded variable sizes, type/version, identity/key semantics, encoder and decoder, comparison/quantization, visibility, baseline and coalescing policy. Opaque application data is allowed; the kernel does not need to know what a sword is. Shared definitions are immutable/versioned and available to receivers before dependent records apply.

### 6.2 Deduplicated dirty tracking

Under exclusive owner access:

```text
ReportChange(row, groupMask, finalValue):
    update canonical public value
    old = DirtyMask[row]
    DirtyMask[row] = old OR groupMask
    if old == 0:
        append row to DirtyRows
        if source was not pending:
            register source once
```

Repeated mutations before capture update the same state and mask. An entity moved ten times between captures should normally produce one latest transform. Compare the final canonical encoded value against the previously published value where worthwhile (a sub-quantization change or change restored before capture may require no delta). Transient required events are recorded separately.

Each stage uses a compact pending index list/count. A due capture checks count; if zero, skip its ordinary loop. Same pattern for active observer work and preparation. For multithreading, use partition-local accumulators and a safe generation handoff; detach/freeze the processing batch while new changes enter the next generation. Reset only consumed state. A swapped dirty list alone does not freeze the underlying mutable field values: capture a coherent committed state cut, use immutable staging, or explicit ownership/sequencing. Avoid lost dirty flags and lost wakeups when an entity changes again during consumption.

Newly dirty and outstanding work are not equivalent. A far observer must retain pending changes until its own deadline even if the source's new-dirty count is now zero. New subscriptions, missing history, migration, recovery and control timers may require work without mutations. Prefer partition counts over globally contended atomics; never clear a source's version difference on behalf of another observer.

### 6.3 Public projection, delta and baseline

A source has:

1. Mutable current projection or access to coherent producer data.
2. A latest sealed source descriptor and immutable bounded delta history.
3. A complete baseline representation at an exact committed version, built lazily or cached.
4. Optional prepared representations for compatible range/profile/encoding requests.

```text
SourceRecordHeader:
    source identity / epoch
    fromVersion, toVersion
    capture timestamp / simulation watermark
    membership generation
    schema ID / version, section count, byte length

Sections:
    lifecycle / roster changes
    transform columns or typed records
    changed state, attributes, equipment, appearance
    optional events under explicit delivery contract
```

Commit only after encoding is complete. Publish a new source version when publishable state actually changes; a clean scheduled capture need not increment it. A source version is not a simulation tick or transport packet number. Keep the descriptor and payload immutable after publication. An exact baseline must not be constructed from mutable values newer than its claimed version.

Unobserved sources may maintain only current state and membership if no replay, persistence or observation contract requires history. On first demand capture a consistent baseline, establish a history fence, and retain subsequent changes. Do not accumulate an unbounded dirty queue for inactive subscribers. Source demand includes *other* active observers, not just players inside the source itself.

### 6.4 Bounded source history ring

Use a power-of-two descriptor ring per active source:

```text
HistorySlot = { epoch, version, captureTime, handle, offset, length, flags }
slotIndex = version & (capacity - 1)
```

A lookup validates full version and identity. Use 64-bit internal sequence/version counters; compact wire forms may be benchmarked with explicit epochs. Initial candidate: 128 entries (not a mandatory value), plus hard byte and age limits. At 60 actual committed versions/s, 128 entries give about 2.13 s nominal retention; at 20/s, 6.4 s; at 120/s, 1.07 s. Real retention depends on activity, bytes and age. Event-driven commits can burst. A slot count alone does not bound memory.

A contiguous arena/page pool can back descriptors. Consecutive compatible records may be obtained as spans; wrap or variable allocation may require multiple slices. Read-only views are cheap to obtain; iterating, gathering, encoding or copying still costs actual memory traffic. Do not benchmark span creation as if it were a full traversal.

Single logical writer, multiple readers: reserve storage, write, seal, publish descriptor with appropriate memory ordering, publish latest committed version, retire oldest logical slots. A reader safely acquires a generation-qualified descriptor and protected lease before the writer may reclaim its bytes. A naked multiword slot read or check-version-then-pin protocol is insufficient if overwrite could race. Use immutable descriptor handles with an epoch guard, validated lease acquisition, or a short owner/shard lock. Keep data alive until all preparation and async I/O readers complete. Ring overwrite can retire a lookup entry without overwriting its still-leased payload. Count retired pinned pages in resource limits.

If a consumer is too far behind (initial cutoff 128 generations, expired bytes/time, or replay assembly cost exceeds baseline cost), use a complete current-state baseline at an explicit target. This is not simply sending the latest dirty delta. A baseline includes authoritative presence/roster so stale entities are removed, plus required definitions and full fields for the selected profile. Ordered required events use a distinct bounded recovery contract; a baseline cannot retroactively recreate them.

---

## 7. Chunk observer records

### 7.1 Static topology and shared version vectors

An observer stores a fixed slot list of source references and a sequence of immutable version vectors:

```text
Observer A source slots:    [S0, S1, S2, S3, S4, S5, S6, S7, S8]
Observer generation 100:    [41, 80, 12, 65,103, 32, 18, 91, 25]
Observer generation 101:    [41, 82, 12, 65,106, 32, 18, 92, 25]
```

Only S1, S4 and S7 advanced. The observer holds source version references, not copied entity records or compressed bodies. Source identity is implicit in stable slot ordering; retain an epoch reference per slot or an equivalent topology/source lifecycle scheme. For a 25-slot vector of 64-bit versions, one generation is 200 bytes before metadata; 128 generations are 25 KiB. At 10,000 active observers, the raw arrays are about 244 MiB. For 125 slots, the same configuration is five times larger. Allocate histories on demand and measure resident/pinned overhead.

Full contiguous vectors are the initial design because any retained generation can be accessed directly without reconstructing a chain. Delta vectors, compressed masks or shared pages are later benchmark candidates, not required complexity. Observer histories are independently bounded; retaining a vector does not require pinning every referenced delta indefinitely. A missing source range causes recovery against a coherent current target, not a false historical reconstruction.

### 7.2 Observer activation and capture

An observer exists logically for every usable cell/profile but is active only when there is demand (network, local consumer or explicit history service). On activation, establish topology and a coherent vector/baseline. On last demand, stop new observation work and retire after an explicit grace period and after resource leases finish. Deactivate reverse notification interest where practical.

A due observer obtains the previous selected vector and reads the latest eligible committed source versions for due slots. Clean identical versions need no new record. Changed slots update a new vector; undued slots retain their previous choices. If no slot changes, no new generation. A chosen vector may intentionally mix capture times due to band cadence, provided lifecycle and ownership dependencies are coherent.

```text
Observe(observer, dueBands):
    if no demand or no pending due work: return
    previous = committedVector
    candidate = copy(previous)
    for source slot in due bands:
        candidate[slot] = newestEligibleCommittedVersion(slot)
    resolve required lifecycle dependencies
    if candidate == previous: return
    seal and commit observer generation
    register affected subscriber cohorts once
```

Compare versions rather than trusting a transient dirty flag. A source may be clean relative to observer B yet dirty relative to A.

### 7.3 Pull, push and hybrid work discovery

Implement and compare three notification controls:

| Variant | Operation | Trade-off |
|---|---|---|
| Pull | Due active observer scans its static source slots | Simple, sequential/gather read; may scan unchanged slots |
| Push | Source commit marks active reverse-dependent observers/bands pending | Avoid idle scans; fan-out of notifications can be expensive |
| Hybrid | Dirty notifications deduplicate pending observers, then observers pull their selected committed versions | Preferred initial candidate; notification cost still measured |

Never notify every inactive neighbor merely because a source changed. A reverse work queue is not authoritative history. Pending masks/counts survive skipped deadlines, and activation/recovery falls back to version comparisons. For high dirty density, a batched scan of active observers or due version arrays may be cheaper than individual push notifications. Measure notification edges, duplicate registrations, due slots and actual changes; select policy based on evidence. The essential CxC behavior remains shared observer histories under any discovery control.

---

## 8. Independent cadences and early/late publication

Independent rates are foundational, not merely a tuning option. Example configuration:

```ini
[Source]
CaptureHz = 60
MigrationHz = 60
HistoryVersions = 128

[Observation]
Extent = 2
LocalHz = 60
CloseHz = 60
NearHz = 30
FarHz = 15
OuterHz = 7.5

[Publication]
LocalHz = 60
SurroundingHz = 50
WindowMode = EarlyLocalLateBands
ImmediateSend = true
```

The profile's actual ring definitions and extent determine which bands exist; unused bands do not schedule work. Cadence settings are configurable examples, not validated defaults. A 5×5 profile only contains rings 0–2; larger profiles can use further bands. Input may arrive at 120 Hz, simulation run at 120 Hz, source capture at 60 Hz, observer bands at their own rates, while publication fires at 50 Hz. None needs to divide another.

Positive Hz schedules periodic opportunities; **0 Hz means event-triggered eligibility**, not disabled. Use an explicit disabled/manual mode. Event-triggered work is deduplicated: the first dirty transition schedules a job; more changes merge before it runs; if new work arrives while it is running, safely re-register. Do not create a task or capture version for every individual property mutation. Empty scheduled updates should return after a pending-count/deadline check. Record categories can independently be periodic, event-driven or hybrid (transforms periodic, equipment on change, critical lifecycle/events expedited).

Use monotonic absolute deadlines, rational or fractional periods, precomputed phase offsets and bounded overrun behavior. Avoid accumulating drift or firing an unbounded burst of missed periodic callbacks. Replaceable state samples the latest eligible committed version, not every missed intermediate value. Actual required events remain ordered according to their contract.

### 8.1 Example independent timeline

At 60 Hz source capture and 50 Hz publication, assuming changes at every capture, coincident captures complete before publication, and no additional observer delay:

| Publication time | Latest source capture | Required range |
|---:|---:|---|
| 20 ms | 1 | 0 → 1 |
| 40 ms | 2 | 1 → 2 |
| 60 ms | 3 | 2 → 3 |
| 80 ms | 4 | 3 → 4 |
| 100 ms | 6 | 4 → 6 |

The 100 ms opportunity resolves one coalesced transition, not two separate transmissions. A faster publication clock than source capture can skip unchanged state. The send opportunity interval is 20 ms; a specific mutation that misses capture or observation can still wait longer. Distinguish publication interval, sampled state age, mutation-to-capture, capture-to-selection, selection-to-send, and client apply freshness. Queueing/network transit and additional periodic stages matter; neither a universal 20 ms change-to-wire guarantee nor an obligatory sum of stage intervals describes actual latency.

### 8.2 Two-window profile

- **Window A / early local:** ring 0 receives the highest-priority update from its latest coherent committed source version. Distribute to compatible consumers contained within that local observer before spending delivery budget on surrounding bands.
- **Concurrent preparation:** source and observer workers prepare the eligible close/near/far history ranges while simulation proceeds. They read immutable generations.
- **Window B / later surrounding:** deliver due prepared close/near/far publications at their deadlines. Close can update every frame, merely later within the frame; distant bands can update less often and coalesce.
- **Continuous transport:** incoming data, control, crypto, ready eligible sends and completions are not globally frame-bound.

An early send cannot contain mutations not yet committed. Treat windows as priorities/deadlines, not hard global synchronization barriers. Compare against a single combined update window, especially for small populations where splitting may increase datagrams and reduce compression opportunity. If independent local and surrounding updates are applied separately, they have separate confirmed cursors and coherent membership dependencies (see §9).

### 8.3 Publication LOD (optional)

A shared profile can independently select temporal rate, numeric precision and semantic record fields. Local might receive full public data; distant sources might deliver lower-frequency quantized transforms and template references. Generate derived representations only on demand. A profile promotion requires a baseline for newly required fields; a coarse version cannot be claimed to represent full-detail knowledge. Critical lifecycle/discovery is separately prioritized so a slow movement band does not create excessive spawn/despawn delay. This is an explicit fidelity policy, not an optimization allowed to change benchmark semantics silently.

## 9. Consumer cursors, transition resolution and recovery

### 9.1 Desired location is not confirmed knowledge

The minimal conceptual state is:

```text
DesiredObserver = observer for current authoritative position and profile

ConfirmedSpatialCursor:
    ObserverHandle / topology/profile epoch
    ObserverGeneration
    [LocalSourceVersion]    // separate ring-0 stream only
```

A conceptual 32-bit observer ID and two 32-bit versions fit in 12 bytes, but a production cursor needs epoch/generation qualification, likely 64-bit versions, alignment and bounded pending metadata. This is a spatial knowledge cursor, not a complete NetState. Session security, packet sequence, ACK windows, input, congestion, queue state, private overlays and required event streams are separate.

Never update the confirmed cursor simply because position changed, a packet was queued, or a socket send completed. It represents a state the client has actually applied, or an equivalent delivery guarantee. Store the desired observer separately; after a movement or teleport the old confirmed observer describes what the client knows until a transition succeeds.

### 9.2 Same-observer update

For an observer with one logical combined stream:

```text
Target = latest eligible committed generation of desired observer

if confirmed is absent or incompatible:
    resolve complete target baseline
else if confirmed observer differs:
    resolve observer transition
else if confirmed generation differs:
    compare old vector to target vector
    for changed slots: resolve source version range
else:
    skip spatial state publication

submit prepared transition to eligible cohort
advance confirmed cursor only after required apply confirmation
```

Example: generations 100 and 101 from §7 require S1 v80→82, S4 v103→106 and S7 v91→92. Every source that stayed at the same version needs no history retrieval. A consumer three generations behind can compare two complete vectors directly; it need not replay observer vectors 1 by 1. For each differing source, resolve its required range or baseline.

### 9.3 Observer transitions when crossing cell boundaries

Precompute slot correspondence for adjacent observer cells. A 5×5 neighborhood shifted one cell horizontally retains 20 source slots, retires five, and acquires five. A diagonal move retains 16, retires nine and acquires nine. A long teleport resolves coordinates directly and need not visit intermediate cells.

```text
Retained source: compare old selected version -> new selected version
Acquired source: baseline at chosen target version
Retired source: remove its contribution to view membership
```

A retained entity moving between sources is reconciled by stable identity and lifecycle transaction; scope retirement is not global destruction. Unchanged known source records need not be resent just because observer ID changed.

A critical edge case: due to different band phases, a new observer may reference an overlapping source at an older version than a consumer already has. A naive assignment of the new observer generation would regress the consumer or lie about what it knows.

Recommended initial correctness policy:
- For observer changes, select a compatible target generation covering all required retained-source knowledge without regression. On demand, refresh the destination observer to a coherent current source cut (including acquired baselines), commit that shared vector, then proceed. This may temporarily expedite normally slower bands; measure added work and enforce a bounded policy.
- If history is missing or a compatible transition cannot be cheaply resolved, use a complete coherent current-view baseline. Do not replace it with a baseline from an older source version.
- Fence the transition with new subscription/session-view epoch or equivalent ordering. Old in-flight transitions must not regress or overwrite the new view.
- The normal shared cursor may be claimed only when the receiver exactly satisfies that target vector. A temporary reconciliation overlay or exceptional cursor is an alternative experiment if forced refresh/rebaseline is too expensive; it must be bounded and eventually converge to the shared representation.

The initial policy favors straightforward correctness and sharing. Compare against a more elaborate rebased transition only if measurements justify the added state.

### 9.4 Two independently applied lanes

The two-window profile represents surrounding slots in an observer vector, excluding local slot 0, plus the local source version. The combined confirmed view is the concatenation of that vector and the local version for the current observer identity. Local publication must not advance surrounding knowledge, and surrounding publication must not re-emit or falsely acknowledge local records. An observer move reconciles the complete combined old view against a compatible new view, even when a source changes from local to surrounding or the reverse.

Use explicit view epochs and a coherent transition fence when moving between observers. Lifecycle transactions spanning streams require staged atomic application, dependency-induced promotion, or a distinct membership stream with a bounded cursor. If the independent lane design cannot demonstrate exact presence and version correctness under loss and migration, retain the one-stream implementation as the supported control and leave two-window independent apply experimental. Priority scheduling can still send segments early within a coherent logical publication, though application latency benefits then depend on the receiver contract.

### 9.5 Cohorts and batching

The ordinary key for a same-observer transition is conceptually:

```text
(observer identity, fromGeneration, toGeneration,
 profile, topology/schema/definition/membership epochs,
 selected lane, visibility/record policy, encoding/framing class)
```

Cross-observer transitions also identify the old observer/cursor; source-range keys identify the source and from/to versions. A key must include every input that affects correctness or bytes. Different transport MTUs or compression configurations can create distinct packetization variants while still sharing encoded source bodies. Session-specific control/encryption is not part of a shared plaintext body.

Maintain subscriber references partitioned by observer/profile and connection shard, and optionally group them by confirmed cursor. Update membership and cohort index on confirmed progress, movement and lifecycle changes. Compare incremental cohort maintenance with a cheap contiguous scan of active subscribers per due observer. Do not build an elaborate per-player structure if simple readiness lists prove cheaper.

In the synchronized common case, hundreds of consumers require one transition and body. If 500 consumers have four distinct confirmed generations, one common target and identical other requirements, at most four corresponding transition representations are needed. Actual similarity depends on packet loss, RTT, churn, visibility and negotiated capabilities. Track the distribution of cohort sizes and compatibility-key diversity; do not assume all players are synchronized.

### 9.6 Loss, application proof, and bounded in-flight state

A scalar generation is only sufficient when the receiver applies a coherent logical transition, or the protocol has equivalent dependency and knowledge semantics. The recommended initial contract is a bounded atomic logical transition (possibly multiple packets), carrying explicit view epoch, from/to knowledge identities, transition identity and fragment/section bounds. The receiver validates all dependencies, stages the required data, applies once, confirms applied knowledge and rejects stale/duplicate transitions. Do not advance a cursor from fragment receipt alone.

Avoid stop-and-wait publication: support a bounded in-flight window, cumulative application confirmation, and safe latest-state supersession. One possible control is several transitions based on the same confirmed cursor, where each independently reconstructs its target from that cursor; application ordering rules discard older obsolete transitions after a newer compatible state is applied. Another is an ordered chain with explicit dependencies and selective repair. Benchmark both; never assume that a delta based on an old state can be applied to an arbitrary newer state without validating the algebra of fields and lifecycle. Required ordered events use a separate contract where necessary.

FiveM's public Legacy implementation provides a historical example of negative acknowledgement (NAK) recovery. Evaluate selective gap reports plus cumulative/periodic confirmation as a candidate, not an excuse to assume unreported packets arrived. Silent tail loss, incomplete logical publications, duplicate ACKs, out-of-order proof, reconnect, epoch changes and exhausted history need explicit handling.

Recovery policy:

| Condition | Resolution |
|---|---|
| Next retained version | Reuse encoded delta |
| Several retained versions | Reuse range or build one coalesced latest-state delta |
| Replay more expensive than baseline | Complete current baseline |
| Source or observer history expired | Renew coherent target and baseline |
| Lost/invalid membership generation | Roster/baseline recovery before dependent updates |
| Too much outstanding work | Coalesce/cancel obsolete state, budget recovery, or disconnect per policy |

The suggested 128-version cutoff applies to retained or requested replay work, plus byte and age limits. It is not a reason to retain exactly 128 versions in all circumstances. A consumer must not indefinitely pin old versions. Receiver staging and in-flight transitions are hard-bounded per session and globally. No arbitrary per-entity client knowledge map on the common path; if exceptions dominate, treat that as evidence against the minimal-cursor hypothesis.

---

## 10. Shared record preparation and columnar wire formats

### 10.1 Reuse hierarchy

| Artifact | Scope |
|---|---|
| Canonical changed fields | Once per changed source record at capture |
| Source delta/baseline | All compatible observing regions |
| Coalesced source range | All compatible transitions requesting that range |
| Observer vector | All subscribers to that observer/profile/generation |
| Observer transition | All consumers with compatible confirmed and target knowledge |
| Common encoded/framed/compressed body | All compatible transport representations |
| Session envelope, sequence and authentication | Per independent session/datagram |
| Physical send | Per recipient datagram under ordinary unicast |

The source history should be usable directly whenever a consumer is one revision behind or replay is cheaper than assembly. Otherwise coalesce replaceable state across required ranges. Cache useful ranges and transitions (single-flight per key), not every possible pair of retained versions. Cache residency, history addressability and lease lifetimes are different. Evict cold or obsolete entries under hard byte limits. Identical bodies across different observer transitions can reuse underlying source blocks, even if the aggregate manifests differ.

The profile deliberately puts sharing ahead of individualized message construction. Avoid preparing each player's body and then comparing hashes in an attempt to discover reuse. Identify compatible transition cohorts first; only build each needed representation once.

### 10.2 Compact columnar encoding

A wire format may carry SoA-style contiguous columns rather than a repeated entity-property structure:

```text
Header: source/epoch, schema, from/to, roster generation, counts/lengths
Selector: implicit full roster | bitmap | sorted slot IDs | stable IDs
Columns:  X[] | Y[] | Z[] | Heading[] | MoveStateFlags[]
Optional keyed sections: changed attributes/equipment/appearance
Lifecycle and definitions: explicit required dependencies
Codec/fragment metadata: mode, sizes, dictionary identity, fragment identity
```

Use versioned wire membership; slot order is not necessarily the mutable storage row order. If a receiver has the same roster generation it can interpret changed slots from a bitmap, sparse index list or implicit ordering. A full dirty bitmap for 1,000 slots is 125 bytes vs 4,000 bytes for 1,000 explicit 32-bit IDs. With only four changed slots, four short indices can be cheaper than a full bitmap. Choose based on actual size and decode cost. Never recycle a wire slot or remap old columns silently; publish the new roster/membership dependency before its values or fall back to stable IDs/baseline.

A candidate compact movement tuple is three 16-bit local coordinates, one 8-bit heading and one byte for movement/flags: eight bytes before amortized identity, headers and additional fields. A 64 m horizontal extent gives about 0.98 mm per 16-bit quantization step. Vertical domain and orientation precision may require different sizes; full 3D rotation may not fit this tuple. Define rounding, endian/bit order, overflow handling, and absolute vs baseline-dependent values. Avoid silent saturation. Equipment/appearance generally use immutable definition IDs and changed overrides instead of being repeated on every transform.

Three compression layers:
1. Structural: omit unchanged fields, superseded records, repeated IDs and constant columns.
2. Numerical: precision-limited quantization, bit packing, small categorical values, residual or delta coding where appropriate.
3. Algorithmic: optionally compress canonical blocks using fast LZ4-class, stronger Zstd-class or dictionary candidate.

Candidate column encodings include constant-value flags, run lengths, sparse selectors and byte shuffling. Compact data is not automatically easy to compress; random quantized motion may have high entropy. Benchmark flat and varied terrain, independent and correlated movement, mixed equipment/appearance changes and roster churn. A 4–8 effective bytes per ordinary changed movement entity (including amortized IDs and metadata) is an exploratory target, not guaranteed. Maintain an uncompressed stable-ID format as the correctness control.

The wire format is a separately specified encoding, not a native C# memory dump. Validate lengths, offsets, counts, integer arithmetic, decoded sizes, dictionary/definition epochs and fragment bounds before application. Compare decoder CPU and client memory alongside encoder CPU.

### 10.3 Compression and preframing as shared resources

Prepare common headers, section boundaries and packet-sized payload plans once per compatible transition. Coalesce before compressing. Separate recipient-specific sequence/ACK/session fields from reusable compression input. One expensive compression can be worthwhile across a large cohort if it measurably reduces transmitted bytes or datagrams. Compressing 8 KiB to 4 KiB once saves around 3.91 MiB of application payload across 1,000 recipients. The save is not repeated compression cost; it is repeated delivery byte reduction.

Compare source-block compression (greater cross-observer reuse) with whole compatible observer bodies (possibly better ratio and aggregation). Independently decodable blocks may improve repair but add headers and reduce compression; logical transition completion still must respect dependency rules. Set size/fan-out/savings and CPU/freshness thresholds. Use raw bodies when compression loses on total cost. Never run the same compression repeatedly for identical compatible input or cache all possible range pairs.

At the transport boundary, prefer invariant common plaintext frames or payload blocks. Apply session-specific framing and authentication/encryption only where required. Account for copies into final buffers; scatter/gather, batch I/O and direct-to-final encrypted storage are candidates, not assumptions about a particular socket or crypto API. Use actual path MTU, segment oversized publications explicitly, and bound reassembly. A publication is not necessarily a single datagram.

### 10.4 Secure distribution

The default is authenticated independent unicast. Although everyone in a cohort can share the same application bytes, independent session keys, nonces, authentication, packet sequence and delivery metadata normally require per-session/datagram encryption. Never reuse ciphertext across independent session security contexts or reuse an AEAD nonce under the same key after failed admission.

Encrypt-once group ciphertext would be a separate optional transport/security research branch, requiring an explicit threat model, secure sender authenticity, key admission/revocation/rekey, replay protection, epoch boundaries and visibility guarantees. It does not remove ordinary unicast fan-out. True multicast is a different deployment assumption. Neither is required for CxC adoption.

---

## 11. Parallel execution and NetState distribution

### 11.1 Ownership and work partitioning

Use persistent bounded workers, not a task per entity or packet. Start with a small deterministic serial execution path plus a phase-parallel equivalent. Precompute default partitions, active neighborhood lists, schedule phases and schema plans, but adapt execution to real activity. Static topology does not imply static population: a crowd can concentrate in one observer. Divide large source work into disjoint record ranges, merge deterministic section descriptors and commit one logical version; distribute one dense observer's prepared publication across multiple session shards. No unnecessary global lock or atomic increment per mutation.

| Stage | Parallel work unit |
|---|---|
| Change collection / classification | Entity batch or producer partition |
| Migration | Intent batch, then destination-owner groups |
| Source capture | Chunk or disjoint ranges in a large chunk |
| Observer capture | Observer/profile; read-only committed source descriptors |
| Preparation | Distinct source-range or transition build key |
| Compression | Compatible independent encoded block |
| Session processing | Stable owner shard |
| Egress and ingress | Ready datagrams / I/O batches with completion ownership |

Use partition-local scratch and dirty state; workload-dependent thresholds allow small cooperative workloads to stay serial. Compare cache locality and false sharing, contiguous vs spatially ordered partitions and load balance. Do not use a separate fully populated worker pool for every stage if that oversubscribes CPU. Reserve resources for simulation. Only remove coherent commit barriers where finer-grained readiness, lifecycle fencing and reclamation have been proven correct. Multiple generations may overlap in flight.

### 11.2 RunUO-inspired logical connection state

Each session has an independent lifecycle and logical TX/RX state, not necessarily a dedicated socket or thread. This adopts RunUO's useful connection-ownership model while supporting datagram semantics.

```text
Session(slot, generation)
  owner shard, endpoint/path, negotiated schema and MTU
  confirmed spatial cursor, desired observer, bounded pending transition(s)
  TX: lane cursors, packet numbering, pacing, congestion, live leases
  RX: authentication/replay, sequencing, input accumulation
  independent security and control state
```

Use compact hot/cold state and bounded queues. TX should hold leased prepared publication handles and offsets/lengths, not one copy of the same plaintext per session. For example, 1,000 conceptual 12-byte send descriptors plus one 4 KiB shared body consume ~15.72 KiB versus ~3.91 MiB for 1,000 plaintext copies; actual descriptors, security buffers and lifetime metadata add overhead. Async sockets must retain relevant buffers until completion. Session-specific encrypted output remains separately owned.

Suggested lanes:

| Lane | Semantics |
|---|---|
| Control | Reliable session/lifecycle management, reserved priority |
| Local state | Highest-priority versioned replaceable state |
| Surrounding state | Shared observer transitions at band/deadline policy |
| Private state | Authorized individual overlays |
| Required events/actions | Reliable or ordered where the application requires |
| Bulk/recovery | Pacing-limited baselines and other large transfers |

The receive path continuously obtains datagrams, routes by checked session handle, authenticates and validates, accumulates permitted replaceable input and ordered actions, and deduplicates readiness registration. Simulation samples pending inputs at its own rate. Do not scan all connected sessions merely to find new input. TX/RX independently progress but coordinate mutable ACK, security, sequencing and congestion state under explicit ownership. Bound receive work and malformed packet sizes; no input should bypass gameplay authority.

### 11.3 Group submission and Async Immediate Send

```text
SubmitMany(publicationHandle, leasedRecipientGroup, deliveryPolicy)
    -> one ready job per nonempty owner shard
    -> validate session generations, permissions and dependencies
    -> shard processes per-session delivery state and framing
    -> encrypt into bounded owned output
    -> submit immediately if eligible; opportunistically batch already-ready I/O
    -> completion / ACK / application proof handled independently
```

Map compatible subscriber lists to stable session shards at subscription time or cheaply partition a leased snapshot. Do not issue one global scheduling operation or callback per recipient when a group job can carry shared work. Processing still scales with actual recipients and datagrams. Validate subscription generation and authorization at admission; canceled or rejected work cannot mark a cursor complete. A shard may admit a subset; define retry/accounting and fairness rather than silently dropping required work.

Immediate means ready and eligible, not unconstrained. Use bounded per-session and global queues, pacing, backpressure, byte/age limits, empty-to-nonempty wakes and completion-driven advancement. Batch immediately available sends when supported; do not wait artificially for batch fullness unless policy expressly budgets that latency. Async send overlaps simulation and removes blocking from its critical path; it does not eliminate CPU, bandwidth or NIC/OS scheduling costs. Track accepted, completed and applied work separately. Never hold an unbounded history to service a stalled session.

---

## 12. Activity gating, resource pressure and cancellation

Each stage should have an O(1)-ish no-work test per scheduled partition (plus due timers/housekeeping). Resident capacity determines memory requirements; activity determines changes; observation determines publication demand; diversity determines unique preparation; consumption determines actual send or draw work.

When a ready job is requested, reuse an existing resource or let a single builder prepare it. Use a generation-qualified lease. The resource lifecycle is requested → preparing → ready → leased → retired → reclaimed. Retirement removes addressability, not ownership of in-flight bytes. Bound all pools, waiters and scratch memory, including retired pages and outstanding send leases.

| Pressure | Policy |
|---|---|
| Normal | Process due work and optional low-priority speculative preparation |
| Elevated | Cancel speculative work; reduce bulk/recovery admission, trim cold cache |
| High | Coalesce obsolete replaceable state, reserve local/control/lifecycle budgets, enforce fairness |
| Limit | Baseline reset or explicit refusal/disconnect according to contract; no silent discard of required events |

Measure actual queue age, freshness, pinned bytes, CPU and datagram/byte rate; avoid oscillation with hysteresis. Rate/PLOD changes are allowed only by explicit fidelity policy. Under overload report missed deadlines rather than silently claim a high publication rate.

If a waiting movement transition becomes obsolete, cancel it and resolve from *confirmed* knowledge to a newer compatible target. Do not blindly drop a delta on which another transition depends. Already submitted I/O keeps its memory through completion. A separate ordered/lifecycle stream cannot simply be superseded by an unrelated transform snapshot.

Optional prefetch can warm likely destination baselines or adjacent enter/retain/retire preparation before crossing. Use spare bounded CPU/memory and compare with no prediction. Client-side prefetch requires authorization; speculative movement must not leak hidden entities. A useful goal is to avoid a recovery burst on fast travel without making every neighbor resident. Current-state baselines are first-class shared resources.

---

## 13. Alternative producer and consumer integration

### 13.1 ECS and DOO/DOS

CxC must not force a simulation architecture. Existing ECS can report dirty public component changes directly and provide immutable cuts. Specialized managers can maintain native SoA columns and dirty indices, expose typed object facades, and use direct spatial membership integration. Either can avoid a full extraction/reclassification pass with the correct producer contract. A purpose-built DOO/DOS backend has potential integration advantages but is not assumed faster. Compare real equivalent pipelines:

- Existing ECS + CxC adapter.
- Managed object-oriented gameplay + specialized SoA systems + CxC adapter.
- Synthetic producer with exact same mutation trace as an isolated publication control.

Preserve one owner per authoritative field. No duplicate ECS and DOO/DOS authoritative stores just to satisfy adapters. A stable world object identity may outlive class facades, simulation activity and presentation resources. Generic ECS remains optional for compositional workloads; do not remove or rewrite it for this experiment.

### 13.2 Simulation LOD is independent of AoI

Define separately whether an object is fully simulated, individually tracked with reduced or scheduled behavior, or represented statistically at regional level. These are independent choices from whether it is observed, networked or rendered. A logical traveler can keep identity, route, inventory and scheduled arrival without simulating every footstep; promotion to high-fidelity simulation preserves continuity. A fully simulated but unobserved NPC need not produce network packets. CxC consumes the public records that actually exist; it does not create simulation accuracy from replication. Never compare different simulation fidelities as if they were equivalent AoI performance.

### 13.3 Rendering and static objects

A local presentation consumer may reuse spatial membership, immutable state cuts, dirty tracking and resource handles. It should read typed presentation data, not decompress network packets unnecessarily. Static client-side assets/models use compact instance records and preprocessed chunk batches. Separate model/texture residency, instance residency and GPU buffer lifetime. Prepare compatible instance buffers once, upload dirty ranges, render repeatedly. Camera frustum/occlusion and visual LOD refine spatial candidates; they are not network visibility policy. Dynamic state interpolation and static-to-dynamic ownership transitions preserve identity and coherent presentation.

This is analogous to the asset streaming philosophy discussed in the parent proposal: shared resources, selective residency, asynchronous preparation, bounded pressure and cancellation. Do not make the initial network experiment depend on a renderer or general asset system.

---

## 14. Expected scaling and limits

### 14.1 Cost model

Define C changed records, M migrations, R due static observation relationships, U distinct compatible prepared transition/range byte-work, N eligible recipient obligations, D datagrams and B delivered bytes.

```text
CPU work ≈ mutation reports + capture(C) + migration(M)
         + version observations(R) + unique preparation(U)
         + recipient bookkeeping(N) + per-datagram work(D) + byte work(B)
         + receive/control/reliability
```

This is an accounting model, not a proof of elapsed time. Version lookup can be O(1); dense array scans scale with bytes and cache behavior. Avoid a world-size term on the ordinary active processing path. Initialization, residency, cache/TLB effects and explicit maintenance still cost resources.

Example: 5,000 consumers spread across 200 occupied observer regions, each with 25 source slots: an individualized observer-to-source comparison model performs 125,000 comparisons; shared observers perform 5,000 for the same due opportunity. That is a 25× reduction for that stage, not total replication. In a dense one-observer cohort of 500, there may be 25 slot comparisons and one prepared transition; in a sparse case with 500 separate observers, there are up to 12,500 comparisons and more distinct bodies.

### 14.2 Dense delivery and packet pressure

Prepare once/send many eliminates repeated application encoding, not physical delivery. If 200 players are continuously moving in one chunk, encode 200 public transforms and build one common body, not 40,000 separately encoded records. At 12 bytes per record, the body is 2,400 bytes; unicast to 200 recipients sends 480,000 payload bytes per opportunity. The exact common body may include self records to preserve reuse. Excluding self reduces bytes slightly but may create personalized bodies; compare explicitly.

For N mutually visible moving entities/recipients, changed fraction d, effective record bytes b, frequency f and usable datagram payload MtuPayload:

```text
S = N * d * b                     // bytes per shared body, including self
PayloadBitsPerSecond = 8 * N * f * S
DatagramsPerSecond ≈ N * f * ceil(S / MtuPayload)
```

At fixed body size, unicast fan-out is linear in recipient count. When the body itself grows with fully active dense population, delivered bytes can grow quadratically. Headers, fragmentation, recovery, additional record types, receiver decode, encryption, incoming traffic and link utilization margins all matter. Compression and cadence can change the body, but must be measured at declared fidelity.

| Dense players | 60 Hz, effective B/entity | Shared payload | Outbound payload | Datagrams/s at 1,200 B usable |
|---:|---:|---:|---:|---:|
| 380 | 12 | 4,560 B | 0.832 Gbps | 91,200 |
| 500 | 12 | 6,000 B | 1.440 Gbps | 150,000 |
| 1,000 | 12 | 12,000 B | 5.760 Gbps | 600,000 |
| 1,000 | 8 | 8,000 B | 3.840 Gbps | 420,000 |
| 1,000 | 4 | 4,000 B | 1.920 Gbps | 240,000 |
| 2,048 | 8 | 16,384 B | 16.106 Gbps | 1,720,320 |
| 2,048 | 4 | 8,192 B | 8.053 Gbps | 860,160 |

These are illustrative all-dirty, common-body payload calculations, not rated network throughput. A 1 Gbps link cannot deliver the 1,000-player 60 Hz fully moving examples regardless of CPU speed. A social crowd where only 10% are changing may have much lower dynamic body volume; fixed overhead and packet rounding do not necessarily fall proportionally. Benchmark both fixed-byte fan-out and naturally growing all-to-all bodies.

### 14.3 Historical context and planning objectives

Earlier UltraSim Dirty Chunk Push and Entity×Entity/Observer×Observer experiments were recalled at approximately **380 dense / 1,400 sparse**. Exact hardware, fidelity and test conditions were not recovered here. Historical PF5-R8-R1 attribution (reported in the PF5-R9 producer audit) for R128/high gave mean source/wakeup 0.018 ms, schedule/codec/queue 0.519 ms, proof 0.126 ms, Network/other 0.474 ms and parent 1.136 ms, rounding permitting. This supports investigating downstream routing, framing, copying, compression and packet production; it does not establish causation for the recalled population limits. Sharing source data alone may have already captured much of the benefit.

FiveM Enhanced's previously reported supported configuration (2,048 slots, 60 Hz default sync, up to 120 Hz, parallel culling/sync) and stress-test reports above 1,300 participants demonstrate relevant engineering objectives. They do not establish fully dense, all-moving, server-authoritative 2,048-player performance. FiveM uses different authority, visibility and data models; do not treat its slot count as an equivalent benchmark.

Prior discussion proposed the following conditional planning ranges for a modern 8–16 physical-core host with sufficient CPU allocated to networking, compact data, real secure delivery, bounded queues and sufficient link bandwidth. These are uncalibrated engineering estimates, retained to size fixtures, not promised capacity.

| Publication Hz | Dense planning range | Sparse planning range |
|---:|---:|---:|
| 20 | 1,000–1,800 | 5,000–10,000 |
| 30 | 850–1,500 | 4,000–8,000 |
| 60 | 600–1,000 | 3,000–5,000 |
| 90 | 450–850 | 2,000–4,000 |
| 120 | 400–700 | 1,500–3,500 |

At 60 Hz:
- Minimum worthwhile improvement scenario: 500 dense / 2,000 sparse.
- Primary engineering objective: 1,000 dense / 5,000 sparse.
- Stretch fixtures: 2,048 dense / 10,000 sparse with favorable activity, compact encoding and sufficient transport capacity.

These are distinct scenarios, not simultaneous populations or pass requirements regardless of hardware. Recalibrate from transport-only, serial and parallel experiments. Earlier speculative serial ranges were 450–600 dense / 1,600–2,500 sparse, with larger gains hoped for across multiple cores; actual results may be similar to previous optimized AoI implementations. A matched-work CPU gain of 4× would only double the capacity of a purely quadratic remaining cost; it could quadruple an entirely linear one. Do not convert parallel speedup directly into dense CCU.

A successful outcome can be lower CPU, memory, tails and integration complexity at equivalent CCU, even if a physical network boundary prevents a population increase.

## 15. Technical interfaces and initial configurations

The following interfaces are illustrative, not ABI commitments. Prefer compact handles, bulk spans and explicit result statuses rather than per-entity virtual dispatch on hot paths. Parameterize storage sizes and scheduler policy at startup, freeze topology/schema epochs during ordinary processing, and expose read-only committed views.

```text
Producer:
    RegisterObject(id, publicState, position)
    ReportChanges(partition, changedRecordSpan)
    ReportMigrations(partition, intentSpan)
    ReportRequiredEvents(partition, eventSpan)
    CommitMembership(watermark)
    CaptureDueSources(now, budget)

Observation:
    ResolveObserver(position, world, profile)
    AcquireObserver(observerKey)
    ReleaseObserver(observerKey)
    ObserveDue(now, budget)
    GetCommittedVector(observerHandle, generation)

Publication:
    Resolve(confirmedCursor, desiredTarget, policy)
    AcquirePrepared(transitionKey)
    ReleasePrepared(resourceLease)
    TrySubmitMany(compatibleRecipientGroup, publicationLease, deliveryPolicy)

Session adapter:
    ReceiveReady(shard, budget)
    CompleteSend(completionToken)
    ConfirmApplied(session, transitionToken)
    DrainEligibleInputs(partition, budget)
    RetireSession(sessionHandle)
```

Each stage reports no-work, success, partial, deferred, stale/incompatible, capacity pressure or recovery-required rather than silently succeeding. An implementation may fuse compatible operations when that avoids copies and preserves ownership; the contract does not require a separate service call for every arrow.

### 15.1 Configuration profiles for experiments

| Profile | Initial purpose |
|---|---|
| CxC-Reference | Small deterministic single-worker, stable-ID records, one coherent observer stream, no compression, matched cadence and visibility |
| CxC-Shared | Same semantics, versioned rings, cohort preparation, shared preframing, bounded recovery |
| CxC-Columnar | Same semantics with compact columnar/roster/codec candidates |
| CxC-Parallel | Same semantics with persistent worker partitions and session shards |
| CxC-Multirate | Independent scheduled/event capture and publication, staggered bands |
| CxC-DualWindow | Ring-0 early and surrounding late, independent cursors only if validated |
| CxC-LOD | Explicit alternate fidelity policy; compared separately against matched-fidelity controls |

These are experimental variants of the same functional design, not seven product implementations to maintain forever. Keep configuration independent of rate arithmetic and test one feature at a time. Do not initially combine new identity encoding, new cadence, a new transport and new threading in one unmeasured comparison.

A narrow initial fixture can use a 5×5 2D profile, 128-entry active history rings with fixed byte/age budgets, simple stable-ID transforms, deterministic migrations, one shared observer generation stream, one visibility class, and 60 Hz source/observer/publication. Use the same geometry, source record precision, self-inclusion, visibility, event semantics and wire obligations in comparisons. The values are a proposed starting point, not final product defaults.

---

## 16. Experimental campaign and evidence requirements

### 16.1 General methodology

The architectural hypothesis is not "the new profile must win." Establish honest controls, measure the actual source of residual cost, and retain or reject mechanisms based on evidence. Keep the existing AoI implementations available; do not replace the production path until the proposed profile earns adoption.

Use identical deterministic mutation traces, membership changes, source content, visibility rules, delivered precision and required freshness for the matched-work series. Record when a candidate intentionally changes fidelity or visibility and evaluate that series separately. If real historical code and harness are unavailable, construct a labeled reference model of the algorithm rather than claim an exact reproduction. The independent oracle reconstructs expected selected public state/membership/events; compare actual applied client state, not merely counts of emitted messages.

Use bounded repetitions: an initial pass of three warmed measured runs per decisive point; expand only when variability or failure attribution requires it. Suggested sustained run length at initial rated anchors: 60 s measured after warmup, multiple repetitions, with explicit bounded drain and separate recovery/pressure tests. Report runtime, CPU/core count and worker assignment, memory, OS, NIC/link, client topology, security, MTU, and measuring-window boundaries. Avoid competing benchmark processes. Use actual real transports in the integrated experiment, and separate in-process, loopback and physical-network evidence. Loopback throughput does not demonstrate real Internet or NIC capacity, and co-hosted clients consume CPU.

### 16.2 Milestones (CxC.0–CxC.7)

Suggested checkpoint names; use the next available project identifiers if those are already assigned.

| Checkpoint | Work | Decision gate |
|---|---|---|
| CxC.0 — Transport ceiling | Prepared immutable payloads only, common bytes, real secure sessions, one-recipient vs group submission, 1/2/4/8/16 workers as supported | Separate producer/framing/crypto/queue/physical send/receive boundaries and establish sustainable packet/byte rate with bounded queues |
| CxC.1 — Source and migration | Compact projection, dirty indices, exact baseline, bounded single-writer source ring, consistent source/destination ownership | Reference state parity; no duplicate dirty entries, stale IDs or lost concurrent reports |
| CxC.2 — Shared observer | Static topology, activation, full vector history, same-observer and across-observer resolution, single coherent cursor | Correct version/membership/transition parity and shared observation cost; compare pull/push/hybrid |
| CxC.3 — Serial prepared reuse | Range coalescing, bounded cache, cohort single-flight, canonical common frame, columnar/codec candidates | Prove actual work elimination relative to same-semantics Dirty Push and individualized controls; measure total bytes/copies |
| CxC.4 — Parallel capture/observe | Persistent partitions, source and observer worker ownership, migration grouping, ring protection and dense subdivision | Correctness preserved, measured worker scaling and wall time; no unbounded retained buffers |
| CxC.5 — Parallel NetState | Session shards, group submit, TX/RX lanes, secure datagram creation and completion, readiness scheduling | Measure throughput and tail improvements without excessive total CPU/queue age; preserve delivery and security |
| CxC.6 — Multirate and delivery windows | Arbitrary Hz, zero/event mode, band phases, early/late versus single window, cancellation and recovery pressure | Verify independent clocks, no lost pending work, coherent apply, actual age and packet cost |
| CxC.7 — Integration decision | Realistic mixed schemas, sparse/dense/churn and large resident worlds; optional ECS and DOO/DOS adapters; optional renderer locally | Adopt only proven variants at equivalent requirements; document residual bottleneck and disposition |

CxC.0 may reveal that the packet producer or physical link is already the dominant ceiling. Do not redesign the spatial kernel repeatedly to address a verified unrelated transport limit. Conversely, if prepared transport has headroom but the integrated path collapses, use stage attribution to identify unnecessary work. A candidate may legitimately be rejected, supported only for certain workloads, or retained as an alternative profile.

### 16.3 Required matched comparison matrix

| ID | Reference/candidate |
|---|---|
| A | Existing Entity×Entity / Observer×Observer where reproducible; otherwise explicit individualized reference with efficient spatial discovery |
| B | Existing Dirty Chunk Push, or labeled source-triggered shared-record model |
| C | Dirty Chunk Push with equivalent cadence, efficient recipient aggregation and shared canonical body caching |
| D | CxC stationary version vectors with same fidelity and same transport, serial |
| E | D + shared transition/body preparation and invariant frame reuse |
| F | E + compact columnar encoding and selected codec; count bytes changed by representation |
| G | F + parallel source/observer/transport workers, same delivered work |
| H | G + independent windows/cadence/coalescing under declared freshness policy; matched and changed-fidelity cases distinguished |
| T | Prepared transport-only and no-transport application sink controls |

Do not make the older algorithm artificially inefficient (e.g., force a full entity scan when it already has an index, or disable its existing canonical reuse). The comparison C is critical: if CxC only beats a naive push implementation, it may not justify a replacement. Count actual equality of common bytes and actual unique materializations rather than assuming shared objects imply shared serialized frames.

### 16.4 Workloads

| Workload | Purpose |
|---|---|
| Empty / idle | No pending mutations, no subscriptions, unchanged populated world, maintenance separately |
| Capacity-only | 1K → 100K → 1M → 10M registered objects at fixed observed active work; increase logical chunk capacity independently |
| Small cooperative | 1–16 clients, low scheduling/worker overhead |
| Dense single cell | 128, 256, 380/384, 512, 768, 1,024, 1,536, 2,048 as capacity permits; everyone moving and mutually relevant |
| Dense partially dirty | Same population, 5/10/25/50/100% changed; stationary crowd with burst events |
| Dense multi-cell | Same population split across adjacent observer regions; isolates neighborhood topology, cadence and sharing |
| Sparse | 100, 500, 1,000, 1,400, 2,048, 4,096, 5,000, 8,192, 10,000 as capacity permits; declare weighted visible entity counts |
| Fixed-body fan-out | One identical immutable body delivered to increasing recipient counts, no growth of body |
| Fixed-delivery topology | Equal delivered records/bytes/packet shape while topology and number of unique preparations vary |
| Fixed mutation | Same source changes, increasingly many observed regions/recipients |
| NPC-heavy | Many dirty non-consuming objects with few consumers; no-subscription and mixed-interest cases |
| Frequent migration | Boundary oscillation, diagonal/corner, rapid crossing, teleports, different bands |
| Heterogeneous schemas | Transform, appearance, equipment, public state, roster churn and ordered events |
| Loss and churn | RTT/jitter/drop/reorder/duplication, slow consumers, reconnect, divergent confirmed cohorts, expired histories |
| Pressure | Bounded queue saturation, partial admission/send failure and controlled recovery; separate from ordinary rated runs |

The naturally growing dense fixture and fixed-body recipient fixture answer different questions. Do not conclude linear dense population scaling based only on a fixed-size body benchmark. Sparse must specify actual occupancy, radius, entity mix and weighted observation edges rather than just player count.

Sweep capture/observer/publication rates independently (20, 30, 50, 60, 90, 120 Hz including non-divisible 120/60/50 and zero/event combinations), source-cell size and observer extent, selector/encoding variants, history caps 32/64/128/256, cohort divergence, visibility profiles, worker counts 1/2/4/8/16 where supported, link capacity, and MTU. Start with a small decisive matrix, then expand only along observed bottlenecks; do not run every Cartesian product without a reason. Keep cadence/profile/record-precision changes labeled. The target population is never permission to weaken security or drop required work.

### 16.5 Required instrumentation

| Stage | Counters / measurements |
|---|---|
| Producer | Mutation reports, distinct dirty rows/groups, coalesced changes, indices touched, actual scan/copy bytes |
| Spatial | Active/resident cells, migration intents and commits, stale/rejected intents, topology edges, active source/observer counts |
| Source capture | Clean skips, changed records/bytes, versions created, baseline builds, benchmarked warm/cold data access |
| Observation | Notifications attempted vs unique pending registrations, due slots, changed slots, generations created, no-work skips, active vs configured capacity |
| Knowledge | Subscribers, distinct cohorts, cohort sizes, transitions, overlap retained/acquired/retired, baseline/repair cause, age and history misses |
| Preparation | Unique build requests vs materializations, cache hits, actual compatible bodies, unique prepared bytes, coalescing time, common framing reuse |
| Encoding | Raw/structural/compressed/+metadata bytes, compression attempts/selected results, codec/decode time, bitmaps/roster changes, datagrams saved |
| Session producer | Lane probes, per-recipient header work, copies and bytes at each boundary, crypto calls/bytes and packet sizes, attempted/admitted obligations |
| Egress/ingress | Actual datagrams, bytes, send calls/batches, submitted/completed/failed/stale/retried, queue age/depth, receive/ACK/application-confirmation cost |
| Runtime | Stage CPU, elapsed critical path, authority occupancy, process CPU, worker imbalance, allocations/GC, memory/cache/history/pinned bytes |
| Latency | p50/p95/p99/max of capture, preparation, tick, queue age, sampled-state age, mutation-to-wire and client apply freshness |
| Correctness | Expected vs applied state, identity/lifecycle, required event sequence, stale generation rejection, authorization and bounded recovery |

Measure steady delivery, not just how quickly producers generate queue entries. Use accepted, physical completed and application-applied counters distinctly. Do not sum unrelated stage percentiles to reconstruct total p99. Obtain detailed attribution in bounded diagnostic runs and quantify profiling overhead; use instrumentation-light runs for the primary performance decision. A worker shifting CPU off the authority thread is not the same as reducing total CPU. Use warmed allocation counters and report retained/pinned memory versus logical configured capacity.

### 16.6 Acceptance and falsification

Mandatory correctness gates:

- Precisely matching expected selected public state, roster and required events for every accepted test case; no unauthorized records.
- No lost mutations during dirty handoff, missing due work when newly dirty count is zero, or unsafe history overwrite.
- Correct behavior for missing history, slot/generation reuse, malformed packets, loss, reordering, subscription changes, migration and reconnect.
- No unbounded queue, cache, history, reassembly, event or pinned-buffer growth.
- Unique nonce use and correct session ownership; retain buffers through I/O completion.
- All supported worker counts preserve equivalent simulation/publication semantics.
- Skipped empty work must still service explicitly due control and recovery.

Performance goals to validate, not arbitrarily assumed thresholds:

- With fixed actual activity and consumption, growing configured capacity should not cause a capacity-wide hot-loop scan or clear. Demonstrate via operation counts and timing/memory.
- With fixed compatible publication body and target, increasing subscriber count must not increase source encoding, observer construction, compression or common body build counts. The number of eligible deliveries and session-specific work increases.
- Several observers requiring the same source range reuse one compatible source representation. Distinct targets/profiles may legitimately require distinct builds.
- At equal fidelity, serial CxC should reduce at least the targeted redundant work versus the efficient matched push control, without introducing a larger penalty elsewhere. If it cannot, revise or reject the proposed sharing mechanism.
- Parallel candidate must improve sustainable throughput or critical-path occupancy at equal delivered state while reporting total CPU and tail latency. Measure where scaling plateaus.
- A rated population requires stable queues, bounded state freshness, completed secure delivery and receiver convergence over the full measured interval. Establish actual deadlines and CPU budgets before rating. The historical ~4 ms remote-replication authority budget at a 60 Hz server tick is context, not an automatic product requirement for this new standalone profile.
- Zero warmed managed allocation is a hot-path goal; exceptions require measurement and explicit justification.
- If cohort diversity, cross-band reconciliation, recovery or per-session metadata costs dominate, report that honestly; the minimal cursor and reuse hypothesis may work only for certain profiles.

A final comparison report should show previous controls and CxC stage-by-stage, raw reproducible runs, exact workload and correctness results, memory and wire pressure, serial and worker-count curves, actual common-body reuse, and the first proven bottleneck. Record what was adopted, rejected, optional or inconclusive.

---

## 17. Critical correctness test catalogue

| Group | Required cases |
|---|---|
| Addressing | Negative positions, boundary equality, 3D or 2D policy, coordinate overflow/rejection, world namespaces |
| Membership | Spawn/remove, swap-removal, identity reuse, duplicate/stale intent, teleport, simultaneous transfers and re-entry |
| Dirty tracking | Repeated mutation dedup, sub-quantization change, restored value, same row redirtied during capture, empty pending counts, work registered during retirement |
| Histories | Wraparound, stale requested version, byte/age limit, concurrent lease acquisition/retirement, async completion, bounded overflow, cursor out of retained window |
| Observation | Active/dormant activation, new source epoch, absent slot, same-version skip, undued band pending, overlapping observers, no subscriber |
| Transition | Same observer multi-version jump, adjacent/diagonal overlap, arbitrary jump, profile change, old observer newer overlapping source, stale pre-move packets |
| Mixed cadence | Local/far transfer, membership create/despawn delayed relative to transform, local/outer independent proof, dependency-induced promotion and closure bound |
| Wire | Implicit/bitmap/sparse IDs, invalid roster epoch, slot reuse, malformed length/count, codec fallback, oversized decompression, unknown definition/schema |
| Recovery | Partial fragment set, duplicate completion, out-of-order ACK/NAK, silent loss, baseline replacement and stale object removal, required event ordering |
| Transport | Session generation and endpoint/path changes, nonce uniqueness on refused admission, bounded retries, partial send, pressure cancellation, shutdown/drain |
| Parallelism | Different worker counts, deterministic equivalent output, hot-cell subdivision, shard fairness, lost-wakeup race, no read/write lifetime conflict |
| Scheduling | 120/60/50 clocks, capture faster/slower, event 0 vs disabled, no drift, overrun, rate change, early/late priorities, no global phase dependency beyond coherence |
| Visibility | Public shared cohort, private overlay, permission revocation, routing split, prefetch authorization, promotion/demotion |
| Capacity | No capacity-wide scan/clear on idle, fixed active work across larger resident world, pinned budget and slow consumer isolation |

Use independent randomized traces and targeted deterministic regressions. Concurrency stress must include a writer committing while an observer resolves a range and an egress worker holds the existing payload; never accept a timing-only test as proof of lifetime correctness.

---

## 18. Research ancestry and adoption boundaries

The parent Revision 3 proposal contains the wider research and references. Its relevant findings are summarized below to explain the design rationale, not to assert that the cited implementations match CxC exactly.

| Reference | Relevant precedent | CxC decision |
|---|---|---|
| UltraSim Dirty Chunk Push | Shared dirty source publication, historical canonical-body reuse/cadences | Preserve as efficient control; extend sharing into explicit observer knowledge and complete compatible frames |
| UltraSim Observer×Observer | Individual observer publication and delivery | Preserve as exact-control/fallback where individual policies are genuinely required |
| FiveM OneSync Legacy | Compact encoded entity sync nodes, spatial relevance, per-client history and NAK recovery, conditional entity cadence and compressed assembled packets | Retain encoded fields and support bounded selective repair; replace normal individual region discovery with shared vectors |
| FiveM Enhanced | Reported parallel synchronization/culling, specialized raw UDP sync path and higher configured update rates | Parallelize remaining session-specific producer work and measure specialized transport independently |
| RunUO | NetState, independent buffered I/O, cached packet compile/compression, dirty queues, sectors, reusable packet variants and workload-dependent parallel execution | Modern logical session shards, reference-based queues, group submission, compatible publication variants, activity gating |
| ModernUO | Span-based and pooled binary packet preparation | Span/bulk memory operations and immutable leased async buffers |
| Rockstar/open-world streaming research | Selective residency, locality, shared asset resources, priorities and bounded streaming | Treat publications and baselines as ready resources, cancel obsolete replaceable work and separate renderer/asset residency |
| DOO/DOS discussion | Typed gameplay façade, specialized manager-owned data | Optional direct producer adapter; ECS remains supported |

Public Legacy FiveM source and original RunUO source were the inspectable references in the earlier conversation. Modern RAGE and parts of Enhanced are proprietary; their complete internal methods are not established here. Do not assume they use or lack stationary observer sharing. RunUO source is an architectural reference; independently implement primitives rather than importing GPL code without a separate licensing decision. This document does not constitute a new external research audit.

References carried forward:
- *Spatial_Publication_and_Distribution_Kernel_Proposal_v3.md*, notably §§4–11 and §§15–19.
- Historical *UltraSim_Packet_Producer_Audit_Codex_Task.md* (PF5-R9), as summarized in the parent proposal.
- FiveM: [OneSync](https://docs.fivem.net/docs/scripting-reference/onesync/), [server commands](https://docs.fivem.net/docs/server-manual/server-commands/), [public ServerGameState.cpp](https://github.com/citizenfx/fivem/blob/master/code/components/citizen-server-impl/src/state/ServerGameState.cpp), [SyncTrees_Header.h](https://github.com/citizenfx/fivem/blob/master/code/components/citizen-server-impl/include/state/SyncTrees_Header.h), [Enhanced development update](https://forum.cfx.re/t/development-update-3-fivem-for-gtav-enhanced/5415045).
- RunUO: [NetState](https://github.com/runuo/runuo/blob/master/Server/Network/NetState.cs), [SendQueue](https://github.com/runuo/runuo/blob/master/Server/Network/SendQueue.cs), [Packets](https://github.com/runuo/runuo/blob/master/Server/Network/Packets.cs), [Mobile](https://github.com/runuo/runuo/blob/master/Server/Mobile.cs), [Sector](https://github.com/runuo/runuo/blob/master/Server/Sector.cs).
- ModernUO: [networking packets](https://github.com/modernuo/ModernUO/blob/main/dev-docs/networking-packets.md).
- Streaming: [FiveM model request/release example](https://docs.fivem.net/docs/scripting-manual/introduction/creating-your-first-script/), [DirectStorage developer guidance](https://github.com/microsoft/DirectStorage/blob/main/Docs/DeveloperGuidance.md); wider Rockstar references are in the parent proposal.

The attached Revision 3.0 was used as the primary written source, supplemented by the subsequent conversation about DOO/DOS and selective simulation. Prior sources and historical figures were not re-researched for this focused specification.

---

## 19. Open decisions and recommended starting point

| Decision | Recommendation for first implementation |
|---|---|
| Cell geometry and size | Regular horizontal grid with explicit vertical policy; configurable, benchmark cell sizes and optional 3D |
| Topology storage | Stable contiguous source slots; reusable relative offset tables |
| Observer vector representation | Full vectors, 64-bit version + lifetime qualification |
| Retention | 128 versions candidate plus hard age/byte/pinned limits; exact baseline recovery |
| Notification | Same semantics with pull, push, hybrid controls; hybrid initial candidate |
| Knowledge apply | One coherent logical observer stream as correctness oracle, bounded in-flight apply proof |
| Movement between different-age observers | Coherent fresh shared target on demand; compare more complex reconciliation only if justified |
| Local fast lane | Independent cursor as experimental two-window mode after cross-lane migration correctness |
| Source identity encoding | Stable-ID fixed-width first; versioned roster/bitmap/implicit order after parity |
| Compression | Raw control; shared LZ4/Zstd or structural codec candidates based on actual packet savings |
| Session adapter | Independent authenticated unicast with logical NetState, bounded handles, stable worker shards |
| Group ciphertext | Optional separate security branch, not default |
| Capture demand | Current-only unobserved where no other history consumer exists; coherent activation |
| PLOD/prefetch | Optional pressure/fidelity features after matched-fidelity proof |
| ECS vs DOO/DOS | Both valid adapters; no simulation rewrite in initial experiment |

The first decisive experiment should be narrow: produce deterministic transforms, resolve a 5×5 shared observer vector, and distribute identical prepared payloads. First measure prepared transport in isolation; then serial source/observer/packet preparation, then worker scaling; only then add non-divisible clocks, two-window publication, compression variants and richer records. The goal is to validate the fundamental source→observer→consumer chain, not to implement every feature in the wider kernel immediately.

### Final architectural principle

**Chunks own spatially associated public records. Observer chunks own the versions of records they select. Consumers own their confirmed references to that shared knowledge.**

Prepare once at every compatible boundary. Process only pending work. Reuse coherent immutable resources. Distribute in parallel. Treat delivery, freshness, memory, security and simulation accuracy as real independent constraints.

If the architecture achieves its intended result, the cost of a large world is not proportional to everything registered in it. It is proportional to the useful changes being produced, the information actually observed, the genuinely distinct representations required, and the final work of consuming them.

