# WQ11 · Physical vegetation

31 December 2026 · Windows Release · RTX 4070 Ti SUPER · 1920 × 1080 · Riverlands seed 3701

Two pines now give different outcomes depending on the order of the cuts. An oak can lose most of its shade and all of its attached leaf parents while keeping the same wood inventory. Both clients consume the same [harvest owner](../../game/vegetation/harvest.cpp), [foliage owner](../../game/vegetation/leaves.cpp) and [shared tree library](../../game/vegetation/forest.hpp).

## Try the two pines

1. Open Terrain on a fresh reference world. **Ctrl + K** takes you to the first pine. Tap **Ctrl + X** four times. Use **Ctrl + semicolon** during the fall for the overview. Look for **Caught on tree**. **P** pauses and **N** advances one step.
2. **Ctrl + Shift + K** takes you to the other pine. Cut it four times. Return to the first with **Ctrl + K**. The first starts moving again. In both playthroughs it caught on the now grounded log.
3. Approach the lower pine again. Saw once with **Ctrl + X**. Return to the upper pine and check that it has settled. For a second experiment, start fresh and fell the lower pine first.

The shortcuts place the camera on opposite faces of two existing trees. Only the usual in-reach tool can remove wood. A sight-line check avoids placing an assisted camera inside a crossed log. The controls work with ordinary trees elsewhere using **Ctrl + semicolon**.

| Standing support | After cutting the lower pine |
| --- | --- |
| ![Held on a standing pine](vegetation11/held.jpg) | ![Re-arrest on the grounded log](vegetation11/released.jpg) |
| **Lower log in reach** | **Released after one recut** |
| ![Sawing through overlapping crowns](vegetation11/recut.jpg) | ![Upper pine settled](vegetation11/free.jpg) |

### How it works

[Timber contact](../../game/vegetation/timber_contact.cpp) reuses engine domains, bounds queries, rigid frames and the mechanics cylinder distance routine. Each shared specimen has up to nine axial bands. The largest central all-wood square at each band's midpoint gives a cylinder radius and offset. Band boundaries align with the three sawn sections. A swept query finds nearby stems and already grounded logs. The falling owner bounds translation plus angular travel, advances through the measured clearance and arrests at contact. A removed support lets the hinge accelerate from rest. Restoring an old trajectory keeps the original speed law.

The contact directories are disposable. The planted directory is built on demand. Settled membership changes invalidate the grounded directory. The prior [terrain support](Felling.md) still governs ground contact. This is a one-plane, inelastic approximation. Branches and crown tips can intersect. It cannot yet transfer an impulse between two moving logs, support a chain of suspended trees or block the player. An indeterminate cylinder result conservatively stops approach. The sampled cores can miss real contact or hold too early.

## Follow a leaf

Approach an oak with **Ctrl + semicolon**. **Ctrl + L** sheds one group of attached patches and frames the crown. Repeat for up to four waves on broadleaves or two on conifers. **Ctrl + B** reverses, calms and restores the imposed wind. **Ctrl + J** visits a large group from the latest release. Try it in flight, then again after landing. Use **F5** and **F9** to save and reload. The ground counter sums parent cells across the site. The airborne counter counts groups.

| Airborne after a shake | Resting in the grass |
| --- | --- |
| ![Leaves in flight](vegetation11/air.jpg) | ![Saved ground litter](vegetation11/floor.jpg) |
| **Four waves from an oak** | **Loose fir needles** |
| ![Loose leaves falling past the bare crown](vegetation11/bare.jpg) | ![Fir sprays](vegetation11/needle.jpg) |

A parent cell has a procedural address in the shared asset. Each 4³ patch hashes into one of four release waves. The shader uses this address before accepting a visible or shadow hit. The physical census uses the same patch rule, including the low cut band. The ledger counts foliage parent cells in rows 22 and above. Individual visual blades have no independent mass. Release can also result from severing the cut band or recovering a log section. The transformed centre of each group comes from that section at the instant of release. Each parent moves once from attached to detached. Within detached stock, a group can land and fall again as its supporting grade changes.

For new trees, **attached parents + airborne parents + grounded parents** remains equal to the initial detachable count. The receipt for a historical section can also include unlocated released material. Those old releases never spawn twice. There is no regrowth, decomposition, litter crafting or conversion to fuel in this trial.

### Local airflow and display

The drift field starts at (3, 0, 1) m/s. An eight-metre upwind query treats remaining trunk sections as strong obstructions and a surviving crown envelope as porous. The canopy attenuation falls with shed waves. A motion tick uses the current poses of detached logs. The local HUD reads this same estimate at the eye. The existing 4 m/s crosswind test remains separate. Regional air pressure, rain, gust-driven shedding and feedback to the atmosphere remain open.

The fixed 60 Hz world integrates active groups every third tick with drag toward a downward terminal velocity and seeded flutter. The simulation does not read the camera. Resting groups revisit supports on terrain or eastern grade revisions. The highest supporting surface wins, including on slopes. Water, cave ceilings, obstacle interception in flight and burial need more work. Changes currently recheck all resting groups. The wind query also scans detached logs after querying nearby standing stems.

The [view](../../game/presentation/litter_view.cpp) publishes representative folded sheets and needle fans into existing Terrain buffer space. It fades between 31 and 40 m and retains at most 64 entries per 32-pixel tile. A stationary view of settled groups needs no repeat upload. Visibility caps have no effect on inventory. Attached crowns retain their existing geometry. Wider whole-crown spacing, finer attached conifer sprays and longer-range cover remain separate comparisons.

## Persistence

SRVB bit 14 adds a sized foliage extension after any bit-12 harvest data. The source table stores seed-local placement keys, first located section and wave counts. A group stores its source, group number, state and position in 32 bytes, plus 24 bytes of velocity in flight. The extension has 20 bytes of fixed overhead and eight per changed tree. Species, representative seed, counts, placement indices and resting normals are derived. Loading verifies the exact required address set, including uniqueness, before returning a world.

The 52-byte moving-log suffix retains its shape. Phase 4 means standing support, 5 grounded timber and 6 a released hinge. The exact supporting ID is resolved on the first simulation step. Old section witnesses encode complete section counts before applying the shed mask. Historical stumps retain their original credit. An untouched world has no new extension. Terrain now uses the existing 64 MiB large-field budget at its outer record and disk boundaries. Ordinary record limits still apply to nested older sections. This is bounded storage, with no eviction policy for accumulated litter.

## Measurements

### Support and material transfers

[Two pines](vegetation11/timber_contact.txt) · [Test](../../tests/timber_contact.cpp) · [Harvest control](vegetation11/harvest.txt)

| Same first pine | Ticks to stop | Angle in radians | µs per tick | µs to stop |
| --- | ---: | ---: | ---: | ---: |
| Ground only | 259 | 1.78441 | 1.37 | 353.66 |
| Standing neighbour | 93 | 0.627985 | 3.65 | 339.77 |

The initial directory took 7.12 ms. Its four local candidates matched a brute-force scan. The 32 warm repeats per path included the four cuts. Contacts cost more per tick. The earlier stop accounts for the shorter total in this pair. The first step after severing support reached 0.01008 rad/s. Reversing the cut order stopped the upper pine at 1.64954 radians, on the grounded pine. One recut freed it. Reload reproduced both catches and twelve steps of the released trajectory. The separate 32-stem ground-only workload retained its 601.772 m³ balance and located 4,242,456 released parents before constructing a historical record.

[Eight species](vegetation11/leaf_fall.txt) · [Independent parent census](../../tests/leaf_fall.cpp) · [Projection](vegetation11/litter_view.txt)

| Species | Released by shaking | Detachable parents |
| --- | ---: | ---: |
| Oak | 133,035 | 133,035 |
| Ash | 123,986 | 123,986 |
| Redwood | 21,865 | 44,164 |
| Willow | 236,580 | 236,580 |
| Pine | 69,468 | 139,825 |
| Birch | 82,375 | 82,375 |
| Fir | 99,003 | 196,325 |
| Acacia | 104,324 | 104,324 |

All 870,636 released parents settled in 529 groups. The checkpoint grew by 29,708 bytes in flight and 17,012 at rest. The simulation averaged 226 µs per 60 Hz tick for the first 120 ticks with a warm directory. This includes the two ticks in three without a transport step. After settlement 6,000 unchanged calls produced no revisions. Reversal changed the trajectory. Lowering an eastern grade woke supported material. One oak probe measured 0.77 m/s with the original crown and 3.16 m/s after recovery. These are estimates from the local obstruction model.

The test also shook one wave and recovered the remaining oak in three stages. All 133,035 parents transferred exactly once. Replay checks include paused, airborne, settled and partially recovered states, malformed release sets, a legacy receipt, and an 894-source save of 1,074,260 bytes. Existing standalone replay tools that open files with the ordinary disk limit still expect saves up to 1 MiB.

Generating a separate [96-group projection](../../tests/litter_view.cpp) averaged 935 µs and 165,891 bytes per moving frame. The same settled scene produced zero repeat uploads over 600 calls. The saturation test retained 17,013 representatives in 679,092 bytes. These CPU costs exclude GPU work and uploads. The timings above were collected during a parallel test run and vary with system load.

### Unedited landscape comparison

The same 790-row survey ran with the Terrain optimizer on. Numbers are GPU milliseconds, median / nearest-rank p95. Flight includes all 241 positions. Crown and stand samples each pool six warm frames per tree species. The workload contains no falling leaves. It measures the cost of supporting the feature in an unchanged scene.

| Client and shader | Flight | Close crowns | Stands |
| --- | ---: | ---: | ---: |
| [Microvoxel WQ10](vegetation11/grid-before.csv) | 9.28 / 10.56 | 8.42 / 11.38 | 7.68 / 26.52 |
| [Early ownership check](vegetation11/grid-early.csv) | 9.34 / 10.65 | 10.56 / 20.68 | 8.15 / 26.82 |
| [Early repeat](vegetation11/grid-early-repeat.csv) | 9.07 / 10.68 | 10.88 / 14.02 | 8.45 / 25.43 |
| [Combine with patch selection](vegetation11/grid-combined.csv) | 8.84 / 10.40 | 10.25 / 16.30 | 8.93 / 23.47 |
| [Microvoxel, after coverage](vegetation11/grid-final.csv) | 9.26 / 10.41 | 8.89 / 12.41 | 8.45 / 22.58 |
| [Traditional 3D, after coverage](vegetation11/mesh-final.csv) | 9.30 / 10.99 | 10.21 / 15.29 | 8.89 / 26.30 |

Keep the ownership check after geometric coverage and before accepting either a shadow or a visible hit. This reduced the close-crown penalty in this trial. The Microvoxel crown and stand medians are still about 6% and 10% above the recorded WQ10 control. Single routes and small warm samples cannot isolate a stable percentage. Terrain device allocation stayed at 91,106,032 bytes. The grid candidate used the same compiled shader as the final clients. Of 65 matching baseline and final grid captures, 64 matched byte for byte. The ridge view had 2,296 changed pixels out of 2,073,600, with a maximum channel difference of 46. The cause is unresolved. The separate [shader audit](Shader_Audit.md) found no reason to change compilation defaults in village or asset inspection.

### Reproduce

Build the two clients and tests in Release. Run `ctest --test-dir build --output-on-failure` and inspect `build/Testing/Temporary/LastTest.log`. Run `build/microvoxel.exe --terrain-study` and `build/traditional_3d.exe --terrain-study` separately. Archive the generated survey folders before another run. For the baseline use revision `8caf496`. The earlier ownership experiments checked the wave at every parent lookup, then tried sharing the near-spray selection hash. The shipping path checks only covered cells.

I played both clients with isolated save slots, including wind changes, both saves, contact, removal of the supporting pine, a second catch, sawing the lower log and returning from the atlas. Early play exposed an inspection HUD that dropped out on reload and a saw view inside crossed branches. Both sequences were repeated after correcting the view. The screenshots show in-game captures at half resolution.
