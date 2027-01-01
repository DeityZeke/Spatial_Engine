# P1 · Bounded transport between local processes

31 December 2026 · [Implementation](../../network/transport/peer_transport.cpp) · [Interface](../../network/transport/peer_transport.hpp) · [Test](../../tests/peer_transport.cpp) · [Seven runs](p1_transport/echo.csv)

**Use TCP for the trusted development host.** A client and the server may run in separate processes on the same machine. Both endpoints restrict addresses to `127.0.0.1` and `localhost`. These names resolve directly to IPv4 loopback without consulting DNS. The service provides no authentication, confidentiality or public hosting. Other local programs can connect. Keep this prototype on a trusted machine. Remote deployment would require a maintained secure transport, identity and authorization policy, and separate testing.

## Choice and reference

The existing [socket replay](../../tests/socket_replay.cpp) exercises revisions and recovery over a pair of local UDP sockets. That control deliberately drops a publication and supplies a fresh baseline. P1 also needs concurrent connections, partial receives, large initial baselines, rejection under pressure and disconnect handling.

| Option | Advantage | Cost or limitation |
| --- | --- | --- |
| Native TCP with nonblocking readiness | System handles ordered reliable bytes, congestion and retransmission. WinSock and POSIX interfaces keep this trial dependency-free. | One FIFO per connection. An earlier large write delays later movement and commands on that stream. |
| Raw UDP as in the local replay | Individual replaceable observations can expire independently. | The application would have to implement or obtain reliable delivery, congestion control and bounded fragmentation. |
| Managed UDP or QUIC library with independent streams | Candidate for deployment with authenticated sessions and separate delivery classes. | Additional integration, packaging and verification. No library comparison on this hardware yet. |

The owner’s [UltraSim reference](https://github.com/DeityZeke/UltraSim/tree/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3) supplied conceptual comparisons. No source was copied or linked.

| Source at the pinned revision | Relevant behaviour | Decision here |
| --- | --- | --- |
| [Direct server](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Server/DirectConnect/Program.cs#L281-L308) | Limits operator commands before servicing the host, authority and operator. | Bound each peer's work per service opportunity. Keep advancement in the world owner. |
| [Direct client](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Network/ClientDirectConnectSession.cs#L266-L332) | Discovery, secure handshake, established service and drain use distinct states. | Separate socket connection, message and disconnect events. Session admission and shutdown policy belong above the socket. This trial omits the secure UDP deployment design. |
| [Applied proofs](https://github.com/DeityZeke/UltraSim/blob/1ec876c1235db53a66ea4e77fb2f2af146b2a9b3/Client/Network/RemoteChunkWorldStateClient.cs#L274-L307) | Retains pending proofs when an enqueue fails. | Return explicit refusal on capacity exhaustion. Recipient knowledge needs a separate semantic confirmation, as specified in the [observer profile](../../docs/todo/Chunk_x_Chunk_AoI_Profile.md). |

## Transport contract

One service owner drives one listener or a set of outgoing connections. Each connection gets a fresh 64-bit transport-local identifier. A message has a four-byte little-endian payload length followed by 1 to 8,388,608 bytes. The listener can set a lower receive limit for command traffic. An invalid length disconnects just that peer. The parser keeps incomplete prefixes and payloads across polls. It allocates payload storage as bytes arrive. It never emits a partial message.

| Resource | Bound or lifetime |
| --- | --- |
| Live sockets | Up to 64 connections per service, default listener cap 16. Up to eight accepts per poll. |
| Send queue | 128 frames and 16 MiB per peer, whichever binds first. This accounts for prefixes and the full retained size of partially written frames. |
| Work per peer per poll | 16 complete frames and 256 KiB in each direction. Reads and writes stop on would-block. |
| Receive storage | One incomplete frame per peer. Completed byte vectors move to the caller on each poll. The caller must bound its own retained messages. |
| Diagnostics | Cumulative bytes and complete frames per direction, current and peak retained output, refusals, malformed messages and rejected sends. TCP/IP overhead, allocator slack and kernel buffers are outside these counters. |

`send` copies the frame into a FIFO on success. A false return leaves the FIFO unchanged. Success establishes local ownership of that copy only. Under pressure an application can coalesce unsent replaceable information, retry a durable operation or abandon a session explicitly. The service never removes a queued frame to make room for a new one. `close` discards pending output for that peer and emits a disconnect on the next poll. Abrupt termination and a received FIN can leave operations unconfirmed. Use application revision checks and baseline recovery on reconnect.

Limits scale with admitted peers. Sixteen fully stalled output queues could retain 256 MiB before receive storage and OS buffers. A silent peer can also occupy an admission slot. Admission timeout, command authorization, rate policy and semantic acknowledgements are separate host responsibilities.

## Measured loopback behaviour

Windows 10 Pro build 19045, Ryzen 7 7800X3D, LLVM MinGW Clang 23.1.8, C++20 `-O3`. Each repeat used a real listener and separate TCP connections in one process. One thread serviced both ends with zero-timeout polling. Each round queued a 64-byte message on **every** active connection and measured elapsed time until all matching echoes were received. There were 256 rounds per case in each of seven invocations. The table reports the median of each per-run statistic, except for the worst round across all runs. Percentiles use nearest ranks. Connection setup is excluded.

| Active clients | Other work | First µs | Mean µs | p50 µs | p95 µs | p99 µs | Worst µs |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | None | 27.9 | 17.2 | 17.0 | 18.2 | 24.9 | 37.8 |
| 8 | None | 119.9 | 88.3 | 87.0 | 92.6 | 124.7 | 214.5 |
| 8 | Ninth reader stopped | 121.9 | 87.9 | 86.5 | 91.0 | 121.9 | 248.1 |
| 32 | None | 406.8 | 332.4 | 328.9 | 350.0 | 407.3 | 528.1 |
| 1 | 1 MiB ahead of first echo | 809.2 | 20.2 | 17.0 | 18.1 | 21.0 | 896.5 |

The stopped client requested a 4 KiB receive buffer, then stopped reading. Its output FIFO filled to 16 MiB, refused the next message and retained 16 MiB during the measured rounds. The eight other clients completed 2,048 echoes per run, transferring 139,264 framed bytes in each direction. The small p95 difference is within observed variation. A large cold transfer on the **same** stream increased first-echo latency from 27.9 to 809.2 µs. Its effect barely registers in p95. Keep cold transfers bounded and prioritize urgent updates before enqueueing a new baseline. Separate lanes or streams remain a candidate for large updates.

These numbers isolate transport cost on one machine. They exclude physical simulation, command validation, semantic application, rendering, network impairment and real process scheduling. They provide no production player-capacity estimate. The POSIX branch was not exercised on this Windows host.

## Reproduction and correctness

Run the [transport test](../../tests/peer_transport.cpp) seven times in an optimized build and retain the five summary lines from each invocation. The [CSV](p1_transport/echo.csv) records each line's named values in the original case order. The standalone Windows compile also passed `-Wall -Wextra -Wpedantic -Wconversion -Werror`.

```powershell
clang++ -std=c++20 -O3 -Isrc tests/peer_transport.cpp network/transport/peer_transport.cpp -lws2_32 -o build/peer_transport_probe.exe
1..7 | ForEach-Object { & build/peer_transport_probe.exe }
```

A plain socket independently checks the header bytes, split prefix, incomplete payload, concatenated frames and clean EOF. Tests reject invalid addresses, oversize and zero lengths, truncated input and admission overflow. They drain two large messages through many bounded polls, refuse a full queue by both count and bytes, discard pending writes on close, reject stale peer handles and rebind the listener on the same port three times. The [passive observation checks](../../docs/Verification_and_Benchmarking.md) still require separate evidence for F-08 and F-09 at the authority boundary.
