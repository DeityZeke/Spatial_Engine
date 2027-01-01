# Signed addresses in a saved survey

31 December 2026 · SP-09 and SP-10 · [Replay](../../tests/address_replay.cpp) · [All 80 measurements](Address_Replay.csv) · [SX1 arithmetic](SX_Address.md)

**Keep the current GEO1 metre addresses.** In this 64-cut trace, inherited offsets saved 296 bytes when eight parents covered all cuts. Spreading the same number of cuts across 64 parents doubled the native index size. Both local indexes cost more to build and search. No save, ownership scheme or admitted coordinate range changed.

## Survey checks

The Microvoxel and Traditional 3D [WQ7 Crown](Crown_Water.md) saves were identical 29,520-byte SRVB records. They exercise two client captures of one state. The generated CTest control starts from a fresh wild survey at seed 3701. Each input runs four encodings over two sets of 64 surface parcels.

* An 8 × 8 patch crosses X and Z zero at the origin. Scattered cuts include the outermost columns, both sides of zero and negative and positive parent boundaries.
* Each index maps an owner to its edit ordinal. All 64 owner hits, misses one metre above them and a distant missing parent are checked. The replay reconstructs the ordered cuts from sorted rows and aims the survey tool from above each decoded owner. Every actual pick must equal that owner.
* Each transfer checks the parcel identity, stock volume, revision, exact local journal box and conservative world coverage. Each 31,824-byte open survey survives reload with its parcel identities. Returning a parcel from inside its cavity leaves the checkpoint unchanged. Reverse-order returns restore the original materials and empty stock. Open and returned checkpoints match the native control byte for byte across encodings.

**One boundary defect surfaced.** The survey point guard previously excluded both −2000 m faces even though GEO1 owns those lower faces. [The guard](../../game/terrain/terrain.cpp) now admits them. Both axes pass exact lower-face and adjacent exterior probes, as well as picks in the first and last columns and misses outside. The positive 2000 m face remains excluded.

For the aligned GEO1 region, mathematical floor is the independent owner oracle. Point checks compare it with [SX1](../../engine/spatial/address_prefix.hpp) tick decomposition, reconstructed half-open boxes, provider samples and survey materials. Cases include signed zero, adjacent floating-point values, one-tick offsets, negative heights, the bed and survey ceiling. A GEO1 copy rejects attempted digs and returns outside its horizontal extent and below its bed without changing its checkpoint.

The engine conversion admits ticks in [−2⁴⁰, 2⁴⁰) at 1/1024 m. Both endpoint cells work. Outside ticks fail conversion before narrowing to metre indices. Separate directions encode negative tick indices as −M−1. Even a valid signed index can exceed the engine envelope. A magnitude of 2⁶³ already fails conversion to a signed index for either sign. Address arithmetic never grants provider coverage.

## Costs

Each immutable sorted vector includes a 32-bit edit ordinal, padding, capacity and vector headers. Full keys store three signed 32-bit metres or three signed 64-bit ticks. Direction rows store three unsigned 64-bit magnitudes and a sign mask alongside the ordinal. Local rows use a 20-bit directory index and three four-bit whole-metre offsets. The directory stores unique 16 m cube origins in ticks. A missing parent has a reserved index and cannot be dereferenced as an owner.

| Trace and key | Directory bytes | Row bytes | Header bytes | Total bytes | Conversion peak bytes | Build µs, grid / mesh | Lookup ns, grid / mesh |
|---|---:|---:|---:|---:|---:|---:|---:|
| Cluster, metres | 0 | 1,024 | 24 | 1,048 | 1,840 | 0.380 / 0.330 | 6.76 / 6.77 |
| Cluster, ticks | 0 | 2,048 | 24 | 2,072 | 2,864 | 0.391 / 0.398 | 5.86 / 5.97 |
| Cluster, local | 192 | 512 | 48 | 752 | 2,592 | 1.312 / 1.225 | 8.54 / 8.55 |
| Cluster, direction | 0 | 2,560 | 24 | 2,584 | 3,376 | 0.565 / 0.555 | 7.08 / 7.05 |
| Scattered, metres | 0 | 1,024 | 24 | 1,048 | 1,840 | 0.316 / 0.320 | 7.19 / 7.23 |
| Scattered, ticks | 0 | 2,048 | 24 | 2,072 | 2,864 | 0.363 / 0.366 | 5.96 / 6.00 |
| Scattered, local | 1,536 | 512 | 48 | 2,096 | 3,936 | 1.384 / 1.377 | 10.27 / 10.28 |
| Scattered, direction | 0 | 2,560 | 24 | 2,584 | 3,376 | 0.576 / 0.573 | 7.39 / 7.49 |

Conversion peak estimates include the source owner vector (792 bytes). Local construction sorts a temporary origin vector (1,560 bytes) and releases it before allocating the rows. The peak counts the larger of scratch or rows alongside the finished directory and headers. The estimate excludes allocator internals, sorting stack, the game, and the replay harness. Inserting a new parent could change later directory indices and require rewriting their local keys. This trial measures a full rebuild from metre triples. Persistent migration, online updates and concurrent readers remain untested.

Each value is the median of five passes after warm-up. A pass builds and retires 128 tables and separately looks up 128 shuffled metre addresses 1,024 times, half hits and half misses. Lookup includes key conversion and binary searches. The warm repeated sequence and fixed variant order favour cache and branch prediction. Timing excludes terrain simulation, checkpoint I/O and rendering. The native vector isolates key costs from GEO1's live map and parcel storage. These small trials cover selected F-03 and F-04 cases. Sparse world scaling, transformed providers and large active populations need separate checks.

## Reproduction

Windows x64 Release, LLVM MinGW Clang 23.1.8, Ryzen 7 7800X3D. The default CTest case passed in 2.48 s. The optional invocation requires two local survey captures with empty GEO1 stock in ordinary 3D view. It reads the files and prints CSV to standard output.

```powershell
cmake --build build-sp-replay --target address_replay_tests
ctest --test-dir build-sp-replay -R '^address_replay$' --output-on-failure
.\build-sp-replay\address_replay_tests.exe build/wq7final/Terrain/grid.srv build/wq7final/Terrain/mesh.srv
```
