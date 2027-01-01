# Mutable Riverlands objects

The [workshop guide](../../../../game/gameplay/Authored_scene.md#working-objects-at-the-riverlands-workshop) describes placement, physical bindings, input, support and limitations. These are Windows x64 headless Release checks for C3i. The [focused suites](ctest.txt) cover the new and preserved paths. This subset leaves broader qualification open.

## Ownership and motion

[The owner control](../../../../tests/material_scene.cpp) uses the shipped plan and a second plan placing two quarter-turned [stoves](../../../../game/content/objects/stove-g1.mvx). [Measured outputs](owner.txt) include initial masses, first hits, cold restart during motion, two deliveries and the inelastic energy loss.

| First cut | Initial kg | Carried kg | Remaining kg | Impact loss J |
|---|---:|---:|---:|---:|
| Stool 601 | 4.72206248 | 0.01098633 | 4.71107615 | 30.04018 |
| Stove 801 | 2867.85811 | 0.87890625 | 2866.97920 | 18281.29288 |

The large stove is a geometry stress case. Its mass follows the authored occupied volume and explicit [material bindings](../../../../game/content/objects/materials.txt). No sheet-metal gauge, working firebox or commercial stove mass is assumed.

- A full recount over the definition partitions the original cells into the removed 8³ region and its complement, independent of the live debit traversal. Both use the native shape fractions. The [shape control](../../../../tests/authored_scene.cpp) also checks known wedge and cube volumes.
- The edited movement segment clears the former hit. The sibling retains its original cells and readings. Releasing an occupied support fails. With the column clear, the guide follows the independent clearance equation max(0, 0.65 − 9.81 t² / 2). Gravitational potential plus kinetic energy and recorded loss equals the post-cut initial potential throughout. Contact occurs at step 22. A later cut leaves the earlier impact loss intact.
- The repeated run alternates eight deliveries from each stove. A further cut fails with unchanged bytes. Injecting allocation failure at each of the two first-cut requests preserved the accepted state. Corruption tests reseal the outer checksum before trying invalid definitions, claims, poses, mass and transfers. [Paired participants](../../../../tests/material_session.cpp) exercise conflict, reconnect, transfer and observation independence.

## Cost

[The raw profile](profile.csv) uses the two-stove control with the catalog already loaded. Run `material_scene_tests.exe --profile` to repeat. Each cut starts with fresh placement storage outside the timer. The sparse operation targets, checks, removes and assigns the parcel. The copy control performs that same transaction and additionally detaches a complete writable object, applies the same removal and destroys the copy. An untimed sweep compares 101 aim rays against a detached reference. These timings isolate the cost avoided by omitting a full copy in this case. They do not compare two independent engines or measure editor brush latency.

A single and a paired placement both use 8,142,848 bytes of raw cell words. The second placement adds a 200-byte owner allocation increment in this build. The first cut grew a two-object MAT1 checkpoint from 284 to 288 bytes and a view payload from 188 to 192 bytes. The payload excludes the outer network and save envelopes. A pair of released pieces settled in 22 steps with zero ordinary allocation requests. Samples below timer resolution can report zero. Allocation counts measure ordinary C++ requests during the operation. They exclude the catalog, retained metadata, other allocations, peak working set, application scheduling, graphics and network transport.
