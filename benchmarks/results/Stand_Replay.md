# Habitat and landmark replay

WQ7 · [Test](../../tests/stand_replay.cpp) · [Landforms](WQ7_Landforms.md) · [Projection measurements](wq7/README.md)

`stand_replay_tests` reconstructs four fresh persistent surveys and optionally accepts seed 3701 [wet Crown saves](WQ7_Replay.md). Both 29,520-byte client records returned the same instance and tile words as the untouched seed. A raised pass changes the ground sampled by the shader. It does not trigger a new forest.

| Seed | Oak | Ash | Redwood | Willow | Pine | Birch | Fir | Acacia | All trees | Directory and instances, B | Build and pack, ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 3701 | 271 | 566 | 18 | 530 | 379 | 366 | 288 | 273 | 2,691 | 1,000,620 | 12.01 |
| 1 | 333 | 607 | 167 | 513 | 450 | 421 | 220 | 128 | 2,839 | 965,844 | 12.13 |
| 7793 | 186 | 467 | 1 | 555 | 367 | 280 | 252 | 905 | 3,013 | 1,020,980 | 12.99 |
| 9187 | 246 | 539 | 34 | 556 | 404 | 390 | 258 | 287 | 2,714 | 1,040,368 | 12.28 |

Single desktop Release runs on 31 December 2026 with the library warm. Bytes include sedge, heather and scree and overlapping tile references. The shared model library, upload reservation and GPU work are excluded. The two reloaded seed 3701 stands took 11.45 and 11.49 ms. The redwood count illustrates that a species can be scarce. Empty habitats do not force a fallback placement.

Each root centre is checked by separate interpolation of the accepted triangles. Material immediately above and below the **current** ground must agree with the host. The test checks the willow altitude, redwood range and high forest policy. Each of ten landmark cameras must occupy air and point at the declared target to within 10⁻⁷ m. All present species viewpoints must occupy air. Travel west, release the eastern surface, readmit and reconstruct the stand. Focus, eye positions and the entire render packet agree. Regenerating again from the next saved world returns identical words. Geological and Crown receipts survive the trip.

The material check covers centres, not collisions with limbs. Root tips additionally reject steep drops during initial placement. Subsequent terrain changes can still bury or expose part of a model. Environment readings guide placement once. The scene has no growing or collidable forest.
