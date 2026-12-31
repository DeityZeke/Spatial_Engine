# Saving a queued edit during a waterfall release

31 December 2026 · RUN-02 to RUN-04 · [Survey driver](../../tests/survey_commit.cpp) · [Process control](../../tests/survey_commit.cmake) · [Existing shelf comparison](Ridge_Control_Replay.md)

A 19,000 kg water charge entered the open channel. At tick 20 a parcel was falling toward the selected landing. The test queued excavation at (−881, 44, 18) for the next step. A test-owned PND1 wrapper binds this instruction to a specific world revision and surveyed target. The original SRVB bytes remain intact inside. No queue was added to the normal save format.

| Input | Pending bytes | Tick 180 bytes | Received kg |
|---|---:|---:|---:|
| Generated control | 15,268 | 16,372 | 0.316786 |
| Saved Microvoxel site | 42,628 | 43,892 | 0.316786 |
| Saved Traditional 3D site | 42,628 | 43,892 | 0.316786 |

The uninterrupted run applied the edit directly without viewers. Two restarts on each input decoded the command and sampled before or after rebuilding the view. Their complete survey bytes at tick 180 matched the control for that input. Both saved clients matched each other. The channel checkpoints also matched the generated control, whose unrelated eastern water history differed. These checks exercise camera work and publication headlessly. They exclude display and sound.

Corrupt checksums, a resealed foreign command, stale ground revision and a resealed unsupported landscape recipe were rejected. The live survey and walker encoded identically after each attempt.

The harness exits the writer without stack unwinding at each of five boundaries. Opening, half-writing, completing the data and flushing all left the complete pending command under the committed filename. Each fresh process loaded and continued it to the expected result. Exiting after replacement left the complete finished result. The process trial uses the shared client input when supplied and the generated control otherwise. It assumes one writer and tests process interruption on this filesystem. Power loss and hardware failure remain outside scope.

```powershell
cmake --build build --target survey_commit_tests
ctest --test-dir build -R "^survey_commit$" --output-on-failure
cmake -DTEST="$pwd/build/survey_commit_tests.exe" -DGRID="$pwd/build/wq7final/Terrain/grid.srv" -DMESH="$pwd/build/wq7final/Terrain/mesh.srv" -P tests/survey_commit.cmake
```
