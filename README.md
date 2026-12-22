# Spatial Engine

**Adaptive spatial information, simulation engine & emergent game world**  
**Design baseline:** [Spatial_Engine_Design_v0.3.md](docs/Spatial_Engine_Design_v0.3.md) (canonical master, preserved unchanged)  
**Documentation package:** companion revision 0.1, aligned with master v0.3  
**Status:** proposed architecture and game design; no engine source, executed tests or benchmark results are included.

> Realistic consequences, not necessarily realistic causes. Represent only what must be represented, and advance it at the cheapest fidelity that preserves the required information, interactions and consequences.

## 1. Project objective

Spatial Engine provides independent spatial domains, adaptive property representations, discovery and evidence-aware queries, optional topology/resource/transport services, and a modular simulation runtime. Environmental, industrial, optical, acoustic and fictional systems can interact through explicit contracts, without requiring a universal voxel grid or mathematical solver. The reference game is a persistent reactive sandbox that demonstrates construction, survival, ecology, industry and optional magic.

## 2. Repository structure

```text
Spatial_Engine/
├── README.md
├── docs/
│   ├── Spatial_Engine_Design_v0.3.md  # unchanged canonical master
│   ├── Foundational_Principles.md
│   ├── Spatial_Information_and_Representation.md
│   ├── Spatial_Addressing_and_Query_Contracts.md
│   ├── Interaction_and_Simulation_Contracts.md
│   ├── Environmental_and_Resource_Systems.md
│   ├── Industrial_Transport_and_Networks.md
│   ├── Reference_Game_Design.md
│   ├── Verification_and_Benchmarking.md
│   ├── Architecture_Decisions.md
│   └── decisions/                   # future individual ADRs
├── src/                             # future implementation
├── tests/                           # future executable acceptance tests
├── benchmarks/                      # future workloads and results
│   └── results/
└── examples/                        # future executable integration scenes
```

## 3. Documentation map

| Document | Its primary responsibility | Read when |
|---|---|---|
| [Master design](docs/Spatial_Engine_Design_v0.3.md) | Overall architecture, canonical principles, scope, module catalog and roadmap | Starting or resolving a cross-document question |
| [Foundational Principles](docs/Foundational_Principles.md) | Permanent objectives, capability profiles, correctness precedence and dependency boundaries | Reviewing any proposed design |
| [Spatial Information and Representation](docs/Spatial_Information_and_Representation.md) | Providers, independent properties, composition, equivalence, adaptation, lifetime and persistence obligations | Building storage or geometry providers |
| [Spatial Addressing and Query Contracts](docs/Spatial_Addressing_and_Query_Contracts.md) | Mathematical addresses, frames, conversion, traversal, evidence, aggregation and observation support | Building spatial queries or integration adapters |
| [Interaction and Simulation Contracts](docs/Interaction_and_Simulation_Contracts.md) | Time, typed topology, communication, atomic changes, scheduling, reproducibility and observation independence | Connecting independent systems |
| [Environmental and Resource Systems](docs/Environmental_and_Resource_Systems.md) | Materials, resource continuity/reserves, thermal, fluids, air, weather, ecology, combustion, light and sound | Implementing physical modules |
| [Industrial Transport and Networks](docs/Industrial_Transport_and_Networks.md) | Occupied pathways, logistics, routing, power, manufacturing and fictional conduits | Building factories and transport |
| [Reference Game Design](docs/Reference_Game_Design.md) | Intended player experiences, construction, survival, ecological agency, optional magic and demo scenarios | Designing application/game features |
| [Verification and Benchmarking](docs/Verification_and_Benchmarking.md) | Acceptance catalog (64 scenarios), IDs, fixtures, benchmarks, evidence protocol and delivery gates | Before writing or evaluating code |
| [Architecture Decisions](docs/Architecture_Decisions.md) | Open decision queue, alternatives, risks, ADR lifecycle and record template | Selecting or revisiting an implementation mechanism |

The documents elaborate one independent design. Read the master for canonical intent; use the companion responsible for a specific question. The master is retained in its original versioned filename rather than duplicated under `Spatial_Engine_Design.md`. Companion revisions are independent of the master version. If a companion contradicts the master, treat the master as controlling and resolve the discrepancy deliberately. New algorithms, examples, interface shapes and workflow suggestions are proposals, not accepted implementation choices.

## 4. Where new information belongs

- Stable, cross-cutting objectives or obligations: master and foundational principles, updated deliberately together.
- Detailed storage, query, or interaction contract: the corresponding primary companion; other documents reference it rather than establish competing rules.
- Module-specific physical or industrial semantics: the environmental or industrial companion.
- Game rules, scenarios, presentation and optional mechanics: reference game design.
- Test definitions and acceptance thresholds: verification plan and executable cases in `tests/`.
- Experimental data, timings, hardware and reproduction instructions: individual result artifacts in `benchmarks/results/`.
- Technology selections, rejected alternatives and implementation rationale: decision records linked from `docs/Architecture_Decisions.md`.
- Actual implementation status: code, tests and project tracking; do not mistake the conceptual spec for a progress report.

Some overlap is deliberate: the master remains a consolidated reference, and companion documents reproduce its relevant requirements or test tables when they need a stable local checklist. Avoid adding independent redefinitions. Any accepted change to a master-level guarantee must be reflected in the master and applicable companions, with a decision record explaining it.

## 5. Recommended start

Start with the smallest spatial-only experiment: checked dyadic coordinates, independent frames, exact uniform and explicit geometry providers, negative boundaries, evidence-aware queries, independent property storage and a credible brute-force reference. Use the master roadmap phases 0–1 and the acceptance IDs in the verification companion. Establish observation independence, coherent publication and required preservation before complex physics. Then add transactional resources and a small occupied-pipe/tank test; thermal/air/fire and industry follow as bounded vertical slices.

No build command or dependency installation is provided because the language, host and storage implementation are undecided. The repository folders are documentation placeholders, not working code. All implementation choices in the decision queue remain open. The design does not require any other project.
