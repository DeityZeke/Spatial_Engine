# P1i · Retained record updates

31 December 2026, Windows x64, Ryzen 7 7800X3D, LLVM-MinGW Clang 23.1.8.
This is a bounded check of publication and reconstruction for F-08 and F-09.
The [codec](../../network/replication/record_delta.hpp) accepts a single immutable record of
up to 6 MiB. The publisher chooses a confirmed key, generation and revision
and skips unchanged revisions. A missing baseline requests a full refresh.
The receiver stages a new vector and must still validate the decoded values
before committing a group of related changes.

## Method

The [test](../../tests/record_delta.cpp) compares two calls to the same
checked codec. The **full** control passes no baseline. **Retained** supplies
the last applied bytes. The 92 and 25,648 byte sizes come from the
[observer trial](P1_Observers.md). All contents here are synthetic.

- Sparse changes affect the first and last eight bytes and byte 64 of each KiB.
- Grow and shrink make the same sparse edits while adding or dropping 40 bytes.
  The table lists the final decoded size.
- Alternating changes affect every second eight-byte word. Dense changes touch every byte.
- Each timing is the median across three runs of the median of seven batches.
  A batch repeats one operation floor(4,000,000 / record size) times on warm
  data. The order rotates. Timings include allocation, copying, checksums and
  release. They exclude world capture, baseline lookup, session framing, sockets
  and semantic installation. Other work ran on this machine during the trial.

| Bytes | Changes | Wire B full → retained | Encode ns full → retained | Decode ns full → retained |
|---:|---|---:|---:|---:|
| 92 | sparse | 104 → 65 | 127 → 202 | 107 → 154 |
| 92 | grow | 104 → 88 | 127 → 174 | 105 → 134 |
| 92 | shrink | 104 → 65 | 126 → 243 | 106 → 188 |
| 92 | alternating | 104 → 104 | 126 → 141 | 106 → 105 |
| 92 | dense | 104 → 104 | 126 → 139 | 106 → 105 |
| 1,024 | sparse | 1,036 → 65 | 936 → 1,063 | 933 → 969 |
| 1,024 | grow | 1,036 → 97 | 938 → 1,041 | 923 → 964 |
| 1,024 | shrink | 1,036 → 65 | 942 → 1,076 | 916 → 999 |
| 1,024 | alternating | 1,036 → 1,036 | 939 → 1,033 | 930 → 941 |
| 1,024 | dense | 1,036 → 1,036 | 934 → 1,003 | 929 → 921 |
| 25,648 | sparse | 25,660 → 281 | 26,085 → 24,069 | 25,861 → 26,554 |
| 25,648 | grow | 25,660 → 313 | 23,537 → 23,974 | 23,293 → 24,135 |
| 25,648 | shrink | 25,660 → 281 | 23,392 → 24,085 | 23,218 → 23,685 |
| 25,648 | alternating | 25,660 → 25,660 | 23,108 → 24,996 | 23,272 → 23,139 |
| 25,648 | dense | 25,660 → 25,660 | 23,428 → 24,339 | 23,408 → 23,316 |
| 65,536 | sparse | 65,548 → 632 | 62,675 → 60,903 | 62,108 → 60,649 |
| 65,536 | grow | 65,548 → 664 | 62,874 → 61,026 | 63,097 → 60,290 |
| 65,536 | shrink | 65,548 → 632 | 58,875 → 60,861 | 58,777 → 61,234 |
| 65,536 | alternating | 65,548 → 65,548 | 59,254 → 63,361 | 58,851 → 59,084 |
| 65,536 | dense | 65,548 → 65,548 | 60,975 → 63,261 | 63,561 → 63,233 |

The 25,648 byte sparse case saved 98.9% on the wire. Checksumming the
baseline and copying the reconstructed record still take work proportional
to the size of the touched record. Small changes can cost extra CPU.
Alternating and dense edits fell back to full replacement. The first
implementation emitted an offset and length for each alternating field
before falling back, taking 52 µs to encode the 25,648 byte alternating
case in an exploratory run. Bridging eight unchanged bytes costs the same
on the wire and avoided those tiny writes.

## Bounds and replay

Every update carries a four-byte tag, decoded length and trailing record
checksum. FUL1 carries the raw bytes and DEL1 explicitly erases a record.
RUN1 carries ordered disjoint offset/length/byte ranges followed by the
range count, previous size and previous checksum. Each integer uses four
little-endian bytes. RUN1 must be smaller than FUL1. It checks the previous
size and checksum, truncates implicitly at the new length and requires the
entire growing tail to be covered by the last range.
Replacement and erase work independently of the previous contents. The
checksum detects accidental corruption and provides no authentication.

Release and undefined-behaviour sanitizer runs passed. The oracle compares
reconstructed bytes directly to the target, including partial words,
shrink/grow, erase and the 6 MiB boundary. Failure probes cover wrong or
missing baselines, truncated and corrupted updates, unknown tags, excessive
sizes, malformed lengths, range overlap, reordering and trailing data.

Run in the repository root with LLVM-MinGW on PATH.

```powershell
New-Item -ItemType Directory -Force build-p1i-delta | Out-Null
clang++ -std=c++20 -O3 -Wall -Wextra -Wpedantic -static -I src network/replication/record_delta.cpp tests/record_delta.cpp -o build-p1i-delta/record_delta_tests.exe
1..3 | ForEach-Object { & build-p1i-delta/record_delta_tests.exe --bench }
```
