# SpatialLab comparison guide

**I3a follow-up, 29 December 2026.** Revisited the sibling's `docs/Wind-Integration.md`, `src/Spatial.Wind/HorizontalShelter.cs` and `WindAdvection.cs` read-only. Its upstream direction can remain the same under positive speed scaling. The tracer experiment distinguishes display motion from transported inventory. Our [terrain projection](../../benchmarks/results/Terrain_Air.md) keeps separate unit X and Z solutions across changes to the wind vector. Verify shelter, reversed through-flow and zero flux on a closed roof directly. Keep the [arrows](../../client/presentation/terrain_view.inl) outside that accounting. No source was copied.

Read-only survey on 2026-12-25 of the C# sibling `Spatial Engine` at `781dfc08c578c3c2ff0fc5ab9178723bd967d332`. Paths in code refer to that checkout. All numbers here are its authors' recorded measurements. No sibling builds, replay, extraction to disk or source adaptation were performed. The C++ [results register](../../benchmarks/results/README.md) owns our measurements.

## How to use this guide

Find a related operation here before designing another experiment. Read the named report including corrections, then check the corresponding implementation, fixture and raw data in `docs/evidence`. Bring back a comparison or failure case. Recheck the revision if the sibling changes. Keep any reproduction in this project, respecting the owner's concepts-only instruction. Neither checkout requires the other.

This is a map by experiment family. For individual runs and negative results use `docs/RESEARCH.md`, `PROJECT_MEMORY/EXPERIMENT_DISPOSITIONS.md`, `docs/Consolidation.1B-Benchmark-Inventory.md`, `docs/LABS.md` and `README-HISTORY.md`. For current versus historical surfaces check `docs/WORKSPACE.md`, `docs/SPATIAL_COMPATIBILITY.md` and `archive/README.md`. Report names below live in `docs/` with extension `.md`. A lab, design proposal or archived prototype does not imply a supported API.

## Space, publication and consumers

| Need | Where to look | Question to carry into C++ |
|---|---|---|
| Signed occupancy, unavailable data, held reads and rays | SPATIAL_FOUNDATION, R1.1–1.6, R1.8, `src/Spatial.Core.Next`, `tests/Next.Tests`, `src/Spatial.Reference` | Do negative boundaries, empty skips, retained snapshots and a dense oracle agree? |
| Sparse mutation and compression | R1.7A–F2, WSVT.0, Consolidation.1A–G | Compare compact pages, localized roots, columnar children, path compression, overlays on uniform volumes and deferred aggregates. Include mutation, queries and reclamation. |
| Mixed detail, discovery and ownership | R1.7G0–G3B, H–H5, `experiments/Spatial.{Ordinary,Detail,Micro,Hybrids}`, Consolidation.2A–B | Compare retained traversal, nearest-first search, bulk queries, object associations, partitioned authority and specialist detail under conventional workloads. |
| Public operations and versioning | Architecture-Review.1A–1D.3B.3, Regression.1, `tests/Architecture.Review`, `tests/PrivateMath` | Check dependency and packaging boundaries, strict parallel ray geometry and the 1D.2A predecessor correction. Separate provider lifetime from numerical time. |
| Sparse activity and summary publication | Consolidation.2C–F, Architecture-Review.1D.3B.4A–4C, `experiments/Spatial.Activity` | Test active connectivity separately from occupancy. 4C kept writer populations and published presence. Unchanged membership avoided new summary allocations in the separated candidates. Original lookup remained competitive. |
| Objects, ports, connected channels, prepared samples | EF.4A–C, `src/Spatial.Objects`, `src/Spatial.Volumes`, `src/Spatial.Observations`, `examples/Spatial.Volumes.Sample` | Overlap, transport connectivity and channel availability differ. Can readers retain history, identify stale coverage and sample at their own cadence? |

## Environmental experiments

| Need | Reports and source leads | Comparison or limitation |
|---|---|---|
| Ambient flow, windbreaks, shelter and recovery | R2.0–2.4, AHFF.0–3A-E, Wind-Baseline-Corpus, `src/Spatial.Wind`, `src/Spatial.Flow` | Compare implicit background, analytical lists, owner grouping, hierarchy, compressed routes, operating depth masks and active publication. Sweep queries per update and retained readers. |
| Interactive terrain and camera costs | Sandbox.0–2 including 0-D and 1B-M, `tools/Spatial.Viewer` | Separate residency and render preparation from world activity. Visible tracers alone give no inventory evidence. |
| Conduction, materials and contact | Sandbox.3A–C, Thermal-QuickStart, Architecture-Review.1C, `experiments/HeatRoom`, `tests/RoomHeat.Materials`, `src/Spatial.Thermal` | Check storage, local refinement, material parameters and independent thermal capacities before adding another contact approximation. |
| Oblique wind, paths and forest scaling | Sandbox.4A–4B incl. D, F/F2, G0–G2, R and S | Separate display trails, captured web reuse, repeated shelter, changing strength, direction, expiry and query cost. |
| Thermal advection and mixed movement | Sandbox.5A–D incl. 5B-control-note and 5C-L, `fixtures/Scaling`, `src/Spatial.Thermal/PortPatch.cs` | Compare fixed donors, aperture transport, predictive refinement, local repair and condensed transport. See below. |
| Smoke, ceiling layers and ventilation | Sandbox.6A–D including amendments, `src/Spatial.Smoke`, `src/Spatial.Carrier` | Compare accumulated layer removal with capture of fresh emissions. 6D found that a draft could intercept fresh smoke while leaving much of a high layer. |
| Enclosures and pressure | EF.0–1, EF.2A–D, archived Foundation hosts Rooms, Coupling, Convergence, Pressure, Hierarchy | Exercise sealed rooms, door edits, synchronization, warm iteration and geometric correction. EF.2D's warm hierarchy cleared its full speed screen only on its finest grid. |
| Exposure, transit, restart | EF.2E–H, archived Features, Observations, Transit, Condensation | EF.2E's cheap model stayed within 0.21 K on room means yet smoke arrived 33.9 s early in lower B. Measure local samples and arrival separately. |
| Changing connections and reuse | EF.3A–C, archived Grouping, ThroughFlow, MovementReuse | Test joins, splits, pressure reach, parcel travel and guarded reuse. EF.3C's passive 32-room workload fell from 180–191 ms to 38–40 ms with prepared weights. A heated freeze missed locally by 10.05 K despite balanced ledgers. |
| Weather, mixing and thermal plume width | ED.0, ED.1A, ED.1B.1–3A, `archive/Environmental` and `archive/Environmental.3A` | Compare island circulation, ceiling height, vertical inertia, physical mixing versus numerical spread and sampling height. Treat cloud and rain outcomes as model-sensitive. |
| Independent airborne inventories and time | ED.1B.3B–3C.2, ENVIRONMENTAL_DYNAMICS, `experiments/Environmental.Dynamics*`, `tests/Dynamics.Public.Tests` | Check depletion, restart, interval consistency, prescribed motion and paired heat exchange. Distinguish research from supported capabilities. |
| Building, playable inspection and replay | PW.0A.1–0C.1, Bridge.0A, PWED.0A, `games/Spatial.PlayableWorld`, `tests/Windward.Replay` | Windward uses common settlement and player components, survey bounds and contributor history. Compare reconstruction, dismantling, collisions, workshop ventilation, stove and vane. |
| Future channels | ENVIRONMENTAL_WATER_VOLUMES, ENVIRONMENTAL_TRANSPORT_NETWORK, ENVIRONMENTAL_FLUID_METHODS, SPATIALLAB_LIGHT_FIELD_PROPOSAL, `PROJECT_MEMORY/FUTURE_RESEARCH.md` | Research leads for storage, networks, fluids and lighting. Check for actual executable evidence before relying on a proposal. |

## Follow-up leads for coupling

- `experiments/HeatRoom/Results/Report.md` used 1,920 air cells in a 30 m³ sealed room with separate lining. The modulating convector met its whole-air tolerance at 1,100 simulated seconds, then switched off two seconds later. Mean excess air temperature halved after another 2,359.2 s. Track both the worst cell and the mean, and include lining energy during shutdown. The Godot replay interpolates a recording. For [R10l](../../benchmarks/results/README.md#two-way-wall-heat-in-shared-air) we checked `Simulation/Room.cs` and `Simulation/Experiment.cs` under that directory for face coverage and separate air and lining inventories. Our C++ check uses existing thermal stencils and an isolated-wall control.
- Sandbox.6D and `examples/Spatial.Fire.Sample/Program.cs` separate power and smoke emission. The public-client trial reported 3,998 smoke records and 71 heat records with independent 40 kJ and 3 U inputs. Inspect `examples/Spatial.Draft.Sample/RiseProbe.cs` for the diagnostic. Its smoke units and source rules do not establish a fuel or oxygen calibration for our engine.
- ED.1B.3C.1–2 and `experiments/Environmental.Dynamics/Inventory.cs` cover inventory depletion, restored state and interval consistency. When consumption approaches the available quantity, compare one complete interval, smaller steps and restart. Check that fuel, oxygen, heat and emitted mass all use the same accepted burn amount.

## Movement reuse for R11j

Rechecked the read-only sibling's `docs/EF.3C.md`. It reports reusable prepared transfers in passive rooms and a 10.05 K local error when movement was frozen during heated circulation. This informed the local probe and cumulative drift checks in [R11j](../../benchmarks/results/README.md#independent-movement-scheduling). Our solver reuses projected velocities separately from its older certified transfer plans. No sibling implementation or test data was imported.

## Activity dependencies for R11i

The sibling's read-only `experiments/Spatial.Activity/Inventory.cs` separates frozen and changing information and uses masks and aligned spatial keys. The useful comparison is whether unchanged local inventory proves inactivity. A linear temperature gradient can have zero net change while each interior face carries energy. [R11i](../../tests/README.md#block-owned-atmospheric-scheduling) preserves those appointments and tests the column against the expected number of conducting faces. Independent C++ implementation. No imported source, timings or dependency.

## Interval boundaries for R11h

The sibling's read-only `docs/ED.1B.3C.2.md` records wrong-duration rejections, retained inventories and restored branches. Its `experiments/Environmental.Dynamics/Inventory.cs` intersects each source schedule with the requested time span. [R11h](../../engine/README.md#configurable-atmospheric-advancement) instead ends the coupled interval at the actual intervention, so pressure, geometry and combustion all see the correct inputs. The [local tests](../../tests/README.md#configurable-atmospheric-advancement) cover rejection and retry including a failed second half. No code or timing is imported.

## Inventory accounting for R11g

Revisited the read-only sibling's `experiments/Environmental.Dynamics/Inventory.cs`, particularly `Advance`. Its trial inventory, timed event demand and separate additions, removals and outflow motivate checking a complete balance across each intervention. [Grouped oxygen](../../engine/README.md#independent-oxygen-storage) uses the existing local combustion order, including finite post-transport supply. It compares each accepted fuel receipt with retained and exported deficit and tests rejected proposals. No sibling implementation or timing was imported.

## Stable links for R11f

The read-only sibling's `docs/EF.3C.md` separates preparing reusable spatial links from reading changing values. [R11f](../../engine/README.md#sparse-atmospheric-transport) uses Spatial Engine's existing gas directory and prepared receivers, reads the post-advection amounts each step and handles fresh arrivals separately. [Local measurements](../../benchmarks/results/README.md#sparse-atmospheric-transport) cover the full coupled step. No sibling code or measurements were imported.

## Mixing controls for R11e

Checked the read-only sibling's `docs/ED.1B.3A.md`. Its controls separate explicit thermal mixing from numerical spreading and momentum exchange. Its thermal anomaly ledger above a selected height also illustrates the importance of measuring a spatial subset separately from total loss. [R11e](../../benchmarks/results/README.md#local-atmospheric-mixing) independently varies heat and soot in a still-air enclosure and isolates a pressure-free pulse. The sibling's coastal coefficients, reference atmosphere and performance figures do not transfer to this fixture. No source reused.

## Pressure coverage for R11d

Revisited the sibling's `docs/EF.2D.md` convergence report. Its comparison of pressure solution methods motivated a control that keeps the projection method fixed and changes only its spatial extent. [R11d](../../benchmarks/results/README.md#atmospheric-boundaries) tests this independently of world dimensions and explicit mixing. The sibling's iteration results cannot establish the needed halo or plume dispersion here. Read-only reference, no source reused.

## Shutter transfers for R11c

Read the sibling's `src/Spatial.Thermal/PortPatch.cs` for its signed donor transfers and occupancy checks. For [R11c](../../benchmarks/results/README.md#adjustable-openings) keep gross crossing in each direction alongside net flow. Derive aperture and thermal contact from the same clipped geometry. The sibling's controlled transfer step has different assumptions. Independent implementation and results.

## Thermal mass for R11b

Rechecked the sibling's `experiments/HeatRoom/Results/Report.md`. Its separate lining and long cooldown illustrate why an air temperature threshold alone cannot establish solid equilibrium. In our [open shaft comparison](../../benchmarks/results/README.md#air-lab-materials), track energy in the walls, both face temperatures, core and flow past shutdown. The sibling used a closed room with a regulated convector. Its cooling time does not predict the result here.

## Playable comparison for R11a

Checked the sibling's `examples/Spatial.Draft.Sample/RiseProbe.cs`, `docs/Sandbox.6D-correction.md` and `docs/Sandbox.6D-diagnostic.md` for how to interpret rise and flow diagnostics. For the [shaft sweep](../../benchmarks/results/README.md#three-playable-atmospheres), measure signed crossings on a fixed plane. Pair them with a cap intervention and separate upper and lower directions at the breach. Visible rise alone cannot quantify vent throughput. Independent C++ implementation and local results.

## Matched Air Lab replay for R10z

Read the sibling's `docs/ED.1B.3C.2.md` for its distinction between committed mass, restart and fresh reporting. For [R10z](../../benchmarks/results/README.md#matched-air-lab-replay), compare exact committed values before any further activity, then track discrepancies after successive reloads. Repeat the ventilation test with previously accumulated smoke and the source off. Independent implementation and measurements throughout.

## Shelter and remote activity for R10y

Revisited the sibling's `docs/Sandbox.6D.md` read-only. Capturing fresh smoke and clearing a layer already in the enclosure are distinct questions. [R10y](../../benchmarks/results/README.md#local-shelter-and-remote-activity) measures shaft flow and upper tracer after extinguishing as well as during burning. The sibling supplied a comparison idea only. This fixture uses our own pressure, material and combustion implementations.

## Optimization consolidation for R10x

Rechecked the sibling's `experiments/Spatial.Activity/Inventory.cs` read-only for local offsets and changed versus occupied data. Revisited [movement reuse](#prepared-transfers-for-r10p) and the local [R10h storage](../../engine/README.md#compact-atmospheric-storage) comparison. R10x retains membership through a change of packed offsets and independently tests reusing same-step movement fractions. No sibling code or dependencies imported.

## Sparse intervals for R10w

Revisited `experiments/Spatial.Activity/Inventory.cs` read-only. Its occupied and changed masks suggest separating the arrival of a new address from a value update. [R10w](../../engine/README.md#sparse-atmospheric-evolution) uses the local C++ packed ordinal index while building intervals, admits receivers through the existing transaction and retains sorted changes. No sibling code, storage format or dependency imported.

## Connected pressure for R10v

The sibling's `docs/EF.2D.md` reports that hierarchical correction helped at 0.125 m while successive over-relaxation remained competitive or faster on coarser grids. That motivated separating operator setup from repeated solves and including a small-region control. [R10v](../../benchmarks/results/README.md#connected-pressure-solves) independently exploits separability of uniform rectangular grids and keeps all fine modes. Read-only comparison. No code, dependencies or performance figures imported.

## Pressure sharing for R10u

Rechecked the sibling's `docs/EF.3C.md` read-only. Its heated error under frozen movement reinforces checking current local forcing, including after interruption. [R10u](../../engine/README.md#equivalent-pressure-regions) instead compares separate spatial regions on the same step. No sibling code, numerical tolerances or timings were imported.

## Deferred evolution for R10t

Revisited the sibling's `docs/EF.3C.md`, `docs/evidence/ef.3c/summary.csv` and archived `experiments/Environmental.MovementReuse/Feedback.cs` read-only. The heated counterexample motivates following local temperature after shutdown as well as checking total quantities. [R10t](../../benchmarks/results/README.md#deferred-atmospheric-evolution) checks scheduled threshold changes, reactivation and contact heat against its own eager control. The C++ implementation is independent.

## Routing changes for R10s

Revisited `experiments/Spatial.Activity/Inventory.cs` read-only. The distinction between an occupancy change and a write to an already occupied address informs the insertion and revisit comparison. Also checked the engine's own [R10h compact storage](../../engine/README.md#compact-atmospheric-storage) for parent handles independent of sorted traversal. [R10s](../../engine/README.md#incremental-atmospheric-routing) keeps separate gas and oxygen storage. No sibling source or dependency was imported.

## Regional renewal for R10r

Rechecked `docs/EF.3C.md` and `docs/AHFF.3A-E.md` in the read-only project. EF.3C motivates a check on reactivation and heat after reuse. AHFF separates owner grouping, maintenance and retained-reader costs. Its spatial lookup buckets do not measure temporal staggering. [R10r](../../benchmarks/results/README.md#distributed-regional-renewal) measures those timing effects locally. Concepts only.

## Residual cadence for R10q

Revisited `experiments/Environmental.MovementReuse/Feedback.cs` in the read-only `archive/Foundation/sources.zip`. The EF.3C heated comparison tests the danger of stale movement when the transported quantities also drive movement. That motivated comparing local probes after re-ignition and checking thresholds alongside whole-world ledgers. [R10q](../../benchmarks/results/README.md#regional-atmospheric-cadence) uses independent C++ regional windows and a separate constant-rate trial. No code or dependency was imported.

## Prepared transfers for R10p

At the same sibling revision, rechecked `docs/EF.3C.md`, `docs/evidence/ef.3c/summary.csv` and the frozen `experiments/Environmental.MovementReuse/Transport.cs` inside `archive/Foundation/sources.zip`. The passive trial compared signed face fluxes and prepared donor/receiver weights while keeping independent tracer accounts. The heated counterexample in the report missed local temperature by 10.05 K with unguarded motion reuse. These are external results.

For [our headless comparison](../../benchmarks/results/README.md#prepared-atmospheric-transfers), separate the lifetime of a neighbour address from the lifetime of a transfer amount. Resolve possible destinations on layout changes, refresh rates from the current projection and check per-channel order. Our oxygen stores have different support and receiver order from the gas inventory. The archive was read in place for concepts only.

## Movement comparison for R10j

- Reviewed Sandbox.5B and `fixtures/Scaling/PortProjection.cs`. A fixed-rate channel used 536 movement volumes over 2,048 heat cells. Reported maximum near-opening difference was 0.02667 K and downstream heat differed by 0.165% at worst for significant values. A reclosed door passed no advective heat. Sampling missed finer arrival timing, worst-call cost rose and empty extent remained expensive.
- Read the archived `experiments/Environmental.Hierarchy/Level.cs` and `Environmental.MovementReuse/{Engine,Feedback}.cs` directly inside `archive/Foundation/sources.zip` (EF.0–3C at af6ce69). Coarse residual correction with fine smoothing and guarded reuse address different questions from changing movement resolution itself.
- Our comparison keeps a half-metre transport grid and varies the pressure operator. Check integrated normal flux, local divergence, panel closure, local thermal history, reuse invalidation and the full cost of publishing fine faces. Separate C++ and C# timing populations.
