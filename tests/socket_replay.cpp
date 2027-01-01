#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#endif
#include "survey_origin.hpp"
#include "survey_wire.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing::survey;
void check(bool value,std::source_location line=std::source_location::current()){
    if(!value)throw std::runtime_error("socket replay "+std::to_string(line.line()));
}
#ifdef _WIN32
struct Session {
    Session(){WSADATA d{};check(WSAStartup(MAKEWORD(2,2),&d)==0);}
    ~Session(){WSACleanup();}
};
using Size=int;
constexpr DWORD timeout=2000;
#else
struct Session {};
using Size=socklen_t;
constexpr timeval timeout{2,0};
#endif
struct Endpoint {
    decltype(socket(AF_INET,SOCK_DGRAM,0)) fd=socket(AF_INET,SOCK_DGRAM,0);
    sockaddr_in addr{};
    Endpoint() {
        addr.sin_family=AF_INET;
        addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        check(bind(fd,reinterpret_cast<sockaddr *>(&addr),sizeof(addr))==0);
        Size len=sizeof(addr);
        check(getsockname(fd,reinterpret_cast<sockaddr *>(&addr),&len)==0);
        check(setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char *>(&timeout),sizeof(timeout))==0);
    }
    void pair(const Endpoint &e){
        check(connect(fd,reinterpret_cast<const sockaddr *>(&e.addr),sizeof(e.addr))==0);
    }
    ~Endpoint() {
#ifdef _WIN32
        closesocket(fd);
#else
        close(fd);
#endif
    }
    Endpoint(const Endpoint &)=delete;
};
struct Link {
    Endpoint host,reader;
    size_t bytes=0;
    Link(){host.pair(reader);reader.pair(host);}
    bool sendTo(Receiver &r,const save::Bytes &packet) {
        check(packet.size()<=41000);
        check(send(host.fd,reinterpret_cast<const char *>(packet.data()),int(packet.size()),0)==int(packet.size()));
        std::array<char,41000> buffer;
        auto n=recv(reader.fd,buffer.data(),int(buffer.size()),0);
        check(n==int(packet.size()));
        bytes+=n;
        return r.receive({reinterpret_cast<const uint8_t *>(buffer.data()),size_t(n)});
    }
};
size_t run(const save::Bytes &start){
    clearing::Walker w;
    auto t=clearing::Terrain::restore(start,w);
    auto &water=*t.uplands->crown;
    WetSurface feed;
    obs::Publisher p(feed.sources(),obs::Mode::vector,1);
    obs::Stats stats;
    Subscription s{1,centre(water.point(water.pass))};
    auto revision=[&]{
        for(int i=0;i<18;++i)t.advance(true);
        feed.update(water);
        std::optional<obs::View> v=s.view;
        p.publish({&v,1},stats);
        check(p.deliver(0,p.pending(0),stats));
        return frame(s,p,0);
    };
    Receiver viewer(s);
    auto first=revision();
    size_t sent=0;
    {
        Link wire;
        check(wire.sendTo(viewer,first) && viewer.samples()==confirmed(p,0));
        auto known=viewer.samples();
        check(!known.empty());
        auto late=revision();
        revision(); // lose a complete publication
        auto fresh=revision();
        auto damaged=fresh;
        damaged.pop_back();
        check(!wire.sendTo(viewer,damaged) && viewer.samples()==known);
        // Bad slot with repaired framing must still fail before publication.
        records::Writer invalid{fresh};
        check(fresh.size()>28);
        invalid.data.resize(fresh.size()-4);
        std::fill_n(invalid.data.begin()+24,4,0);
        records::seal(invalid);
        check(!wire.sendTo(viewer,invalid.data) && viewer.samples()==known);
        check(wire.sendTo(viewer,fresh));
        check(!wire.sendTo(viewer,late) && !wire.sendTo(viewer,fresh));
        check(viewer.samples()!=known && viewer.samples()==confirmed(p,0));
        sent=wire.bytes;
    }
    auto restart=t.checkpoint(w);
    auto old=frame(s,p,0);
    s={2,centre(water.point(water.source),false)};
    viewer.subscribe(s);
    Link other;
    check(!other.sendTo(viewer,old) && viewer.samples().empty());
    auto resumed=clearing::Terrain::restore(restart,w);
    WetSurface fresh;
    fresh.update(*resumed.uplands->crown);
    obs::Publisher q(fresh.sources(),obs::Mode::direct,1);
    std::optional<obs::View> v=s.view;
    q.publish({&v,1},stats);
    check(q.deliver(0,q.pending(0),stats));
    check(other.sendTo(viewer,frame(s,q,0)) && viewer.samples()==confirmed(q,0));
    check(!viewer.samples().empty() && resumed.checkpoint(w)==restart);
    for(auto &[id,r]:viewer.samples())check(!r.appearance && r.y==water.stage(int(id-1)));
    std::cout<<"loopback bytes "<<sent+other.bytes<<" rows after reconnect "<<viewer.samples().size()<<"\n";
    return sent+other.bytes;
}
}
#ifdef ASLW_DIAGNOSTICS
#include <filesystem>
namespace clearing::ui {
std::string checkLoopback() {
    [[maybe_unused]] Session session;
    auto bytes=run(survey_test::origin(nullptr));
    return "Isolated UDP comparison on loopback\n"+std::to_string(bytes)+
           " bytes delivered\nDamage rejected and restart baseline verified.";
}
}
#else
int main(int argc,char **argv) {
    [[maybe_unused]] Session session;
    for(int i=1;i<std::max(argc,2);++i)run(survey_test::origin(argc==1?nullptr:argv[i]));
}
#endif
