# Recovering a wet-surface subscription

[Wire format](../../game/presentation/survey_wire.hpp) · [Local UDP comparison](../../tests/socket_replay.cpp) · [Observer baseline](Observer_Replay.md)

**Scope.** One read-only client, one host, connected IPv4 datagrams on loopback. Both endpoints bind ephemeral ports on 127.0.0.1 in the test process. The host chooses the subscription in process. No user service, remote listener or gameplay command path is installed.

Every message supplies a complete replaceable surface sample for a 5 × 5 neighbourhood of 16 m cells. The host selects a fresh nonzero epoch on reconnection or a view change. The receiver requires that epoch and a strictly newer publication within it. It decodes into a temporary collection and checks all IDs, spatial bounds, counts, finite values and appearance permissions before replacement. At most 1,024 rows of 40 bytes fit a trial message with 28 bytes of framing. The checksum detects accidental damage. It does not authenticate a sender.

The test withholds an update, drops another, sends a truncated packet and then a malformed ID with a valid outer checksum. The next full message corrects the view. Earlier and repeated packets leave it unchanged. After a cold host restart and replacement sockets, a new subscription rejects an old message, withholds appearance and recovers from a new publication numbered from one.

`socket_replay_tests` passed on Windows from the generated and both [saved surveys](WQ7_Replay.md). Each sent 122,183 application bytes including rejected packets. The final 131 samples matched the direct publisher and original water heights. The source checkpoint stayed unchanged. This tests loss and reordering by controlled send order. Internet transport, packet fragmentation controls, authentication, reliable commands and multiplayer prediction remain deferred.
