#pragma once
#include "peer_transport.hpp"
#include "shared_world.hpp"
#include "world_image.hpp"
#include <map>

namespace clearing::shared {
int runServer(int argc,char **argv);
inline constexpr std::uint16_t defaultPort=37641;

// Server sockets and encoders have a single owner independent of simulation.
class Listener {
    struct Connection {
        Link link;
        Proof outstanding{},applied{};
        std::chrono::steady_clock::time_point since=std::chrono::steady_clock::now();
    };
    net::Transport wire;
    Host &host;
    unsigned seed;
    bool delegate;
    std::map<net::Peer,Connection> peers;
    Image last;
    net::Bytes encoded;
    Id images{},reuses{},bad{};
    void receive(Connection &,records::View);
    void publish(net::Peer,Connection &);
public:
    Listener(Host &,std::uint16_t port=defaultPort,bool firstAdmin=false);
    ~Listener();
    void service(unsigned timeoutMs=2);
    std::uint16_t port() const {return wire.port();}
    net::Stats stats() const {return wire.stats();}
    Id encodes() const {return images;}
    Id baselines() const {return reuses;}
    Id rejected() const {return bad;}
};

class Remote {
    Link link=std::make_shared<Channel>();
    std::thread thread;
    void run(std::uint16_t,const WorldBasis &);
public:
    Remote(std::uint16_t port,Terrain &);
    ~Remote();
    Link channel() const {return link;}
};
}
