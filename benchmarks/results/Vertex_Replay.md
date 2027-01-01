# Local beam endpoints during survey travel

31 December 2026 · GEO-05 · [Driver](../../tests/vertex_replay.cpp) · [Encoding](../../engine/geometry/grid_encoding.hpp)

The generated control and both saved surveys passed 144 placements each. The test moves one regular beam between two landed, continuously rotated frames 2,056.89 m apart. Each run restores the survey, confirms ground under both anchors and round-trips the unchanged survey bytes.

| Beam length in minimum cells | Fixed stride, bits per axis | Coarsest exact stride in cells | Coarsened bits |
|---:|---:|---:|---:|
| 255 | 8 | 1 | 8 |
| 256 | 16 | 128 | 8 |
| 32768 | 16 | 128 | 16 |
| 65535 | 16 | 1 | 16 |
| 65536 | rejected | 128 | 16 |

All beams have a 128 × 128 cell cross section and a negative local origin on two axes. The 64 m far vertex would require 17 bits with unit stride. Rejecting that request leaves the source intact. Each accepted encoding packs eight corners in 24 or 48 bytes plus separate metadata. The test decodes against the integer source endpoints, checks half-open ownership, rejects half steps and overflow and projects through both poses with a 10⁻¹⁰ m tolerance for the inverse transform.

Build and run `vertex_replay_tests` with no arguments or pass the two [client save paths](WQ7_Replay.md). This is a headless staging test. The beam has no persisted game identity. Shaped and continuous geometry retain their own representations.
