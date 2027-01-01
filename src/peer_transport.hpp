#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace spatial::net {
using Peer=std::uint64_t;
using Bytes=std::vector<std::uint8_t>;

struct Event {
    enum Kind {connected, frame, disconnected};
    Kind kind;
    Peer peer;
    Bytes bytes;
};
struct Stats {
    std::uint64_t bytesIn{},bytesOut{},framesIn{},framesOut{},rejected{},malformed{},refused{};
    std::size_t queuedBytes{},peakQueuedBytes{},peers{};
};

// One transport belongs to one network service thread. There are no callbacks
// into the world owner. Peer IDs are unique for the life of this transport.
// P1 only connects trusted processes on this machine, without authentication.
class Transport {
public:
    static constexpr std::size_t maxFrame=8*1024*1024,queueLimit=16*1024*1024;
    static constexpr unsigned peerLimit=64,frameLimit=128;

    Transport();
    ~Transport();
    Transport(const Transport &)=delete;
    Transport &operator=(const Transport &)=delete;

    // Choose a listener or outgoing connections. A zero listen port picks
    // an available port. A reconnect gets a new Peer within this transport.
    // Command-only listeners can reject snapshot-sized inputs at the prefix.
    void listen(std::uint16_t port,std::string_view bind="127.0.0.1",unsigned maxPeers=16,
                std::size_t maxInboundBytes=maxFrame);
    std::uint16_t port() const;
    Peer connect(std::string_view host,std::uint16_t port);

    // Receive complete messages and progress writes. The timeout limits
    // readiness waiting. Busy peers have separate byte and frame quotas.
    std::vector<Event> poll(unsigned timeoutMs=0);
    // Opt in on the owner thread. An empty function means unavailable.
    // The returned callback may run on any thread, even after destruction.
    // Publish work before signalling. Wakes coalesce and are best effort,
    // so recheck the work queue after every poll and use a bounded timeout.
    std::function<void()> waker();
    // A successful enqueue says nothing about remote application.
    bool send(Peer,std::span<const std::uint8_t>);
    // Abandon pending writes. A disconnect event follows on the next poll.
    void close(Peer);
    // Retained frame bytes including framing and partially delivered frames.
    std::size_t queued(Peer) const;
    Stats stats() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
} // namespace spatial::net
