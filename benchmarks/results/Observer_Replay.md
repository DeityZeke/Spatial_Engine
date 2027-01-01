# Eight observers above the spring

[Stage projection](../../game/presentation/survey_observer.hpp) · [Survey replay](../../tests/observer_replay.cpp) · [Earlier observer controls](Observation.md) · [Input files](WQ7_Replay.md)

For a fixed Crown recipe, each wet triangle supplies a replaceable public point at its plan centroid and current water level. Its local ID survives drying and refilling. A colour field identifies the owning region and can be suppressed. Observers cannot infer inventory or edit liquid from this projection. Start a fresh publisher for each world generation.

The [C3 publisher](../../examples/observation.hpp) runs in direct and shared modes for 16 samples at 12-tick intervals. Five readers share a location. The others change profile, look downstream or skip eight opportunities. The absent reader keeps its earlier confirmed view. On return the four-entry history has expired and it must receive a fresh roster. Empty the catchment and restart the spring. Reject incorrect and repeated acknowledgements.

| Path | Plans | Records projected | Expired reader recoveries |
|---|---:|---:|---:|
| Direct | 113 | 36,146 | 0 |
| Shared version vector | 47 | 12,495 | 1 |

All delivered selections matched an exhaustive scan over 8,192 triangles or a reader already checked against that scan. Both paths left the same complete checkpoint. The generated and two client starts had the same counts. These are work counts, excluding construction of the public source. Run `observer_replay_tests` alone or with the two Crown paths. The [SpatialLab comparison](../../docs/research/SpatialLab.md) and EF.4C informed the distinction between an old sample and current coverage. No sibling code is used.
