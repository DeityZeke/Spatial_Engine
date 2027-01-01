#pragma once
#include "peer_transport.hpp"
#include "shared_world.hpp"
#include "world_image.hpp"
#include <map>

namespace clearing::shared {
int runServer(int argc,char **argv);
inline constexpr std::uint16_t defaultPort=37641;

// Only the last sent manifest survives per peer. It is ineligible as a
// baseline until the application acknowledges the exact outstanding proof.
struct EncodedPage {
    std::shared_ptr<const void> source;
    std::shared_ptr<const save::Bytes> bytes;
};
using Manifest=std::map<unsigned,EncodedPage>;

// Only serialized water bytes can outlive an omitted page. Both ends
// derive eligibility from the same ordered manifest and publication IDs.
class WaterBaseline {
    Proof last{};
    std::shared_ptr<const save::Bytes> bytes;
public:
    static constexpr size_t limit=64*1024;
    static constexpr Id horizon=120;
    records::View lookup(Proof now) const;
    void advance(Proof,std::shared_ptr<const save::Bytes>);
};

// Server sockets and encoders have a single owner independent of simulation.
class Listener {
    struct Connection {
        Link link;
        Proof outstanding{},applied{};
        Manifest sent;
        WaterBaseline water;
        std::shared_ptr<const std::vector<Player>> roster;
        std::chrono::steady_clock::time_point since=std::chrono::steady_clock::now();
    };
    net::Transport wire;
    const Notification wake=wire.waker();
    Host &host;
    unsigned seed;
    bool delegate;
    std::map<net::Peer,Connection> peers;
    // One captured revision can span many admissions and observer moves.
    Id encodingRevision{};
    Manifest encoded;
    Id images{},reuses{},returns{},bad{};
    void receive(Connection &,records::View);
    void publish(net::Peer,Connection &);
public:
    Listener(Host &,std::uint16_t port=defaultPort,bool firstAdmin=false);
    ~Listener();
    // The bounded timeout also covers a lost or unavailable wake signal.
    void service(unsigned timeoutMs=50);
    std::uint16_t port() const {return wire.port();}
    net::Stats stats() const {return wire.stats();}
    Id encodes() const {return images;}
    Id baselines() const {return reuses;}
    Id waterReturns() const {return returns;}
    Id rejected() const {return bad;}
};

class Remote {
    net::Transport wire;
    const Notification wake=wire.waker();
    Link link=std::make_shared<Channel>(wake);
    std::thread thread;
    void run(std::uint16_t,const WorldBasis &);
public:
    Remote(std::uint16_t port,Terrain &);
    ~Remote();
    Link channel() const {return link;}
};
}
