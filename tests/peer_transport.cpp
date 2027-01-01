#include "peer_transport.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#else
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <iostream>
#include <numeric>
#include <optional>
#include <source_location>
#include <stdexcept>
#include <thread>

namespace {
using namespace spatial::net;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location at=std::source_location::current()){
    if(!ok)throw std::runtime_error("peer transport check line "+std::to_string(at.line()));
}
void within(auto run,std::source_location at=std::source_location::current()){
    auto stop=Clock::now()+std::chrono::seconds(6);
    while(!run())check(Clock::now()<stop,at);
}
void invalid(auto run){
    try {run();}
    catch(const std::invalid_argument &){return;}
    check(false);
}
Peer await(Transport &transport,Event::Kind kind){
    Peer peer=0;
    within([&]{
        for(auto &e:transport.poll(2)){
            check(e.kind==kind && e.bytes.empty() && !peer);
            peer=e.peer;
        }
        return peer!=0;
    });
    return peer;
}

// A plain OS socket provides independent framing, FIN and short reads.
struct Raw {
    decltype(socket(AF_INET,SOCK_STREAM,IPPROTO_TCP)) fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    explicit Raw(std::uint16_t port,bool smallWindow=false){
#ifdef _WIN32
        DWORD deadline=3000;
#else
        timeval deadline{3,0};
#endif
        check(setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char *>(&deadline),sizeof(deadline))==0);
        if(smallWindow){
            int size=4096;
            check(setsockopt(fd,SOL_SOCKET,SO_RCVBUF,reinterpret_cast<const char *>(&size),sizeof(size))==0);
        }
        sockaddr_in a{};
        a.sin_family=AF_INET;
        a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        a.sin_port=htons(port);
        check(::connect(fd,reinterpret_cast<sockaddr *>(&a),sizeof(a))==0);
    }
    Raw(const Raw &)=delete;
    void bytes(std::initializer_list<std::uint8_t> values){
        check(::send(fd,reinterpret_cast<const char *>(values.begin()),int(values.size()),0)==int(values.size()));
    }
    void verify(const Bytes &expected){
        Bytes read(expected.size());
        std::size_t offset=0;
        while(offset<read.size()){
            auto n=::recv(fd,reinterpret_cast<char *>(read.data()+offset),int(read.size()-offset),0);
            check(n>0);
            offset+=std::size_t(n);
        }
        check(read==expected);
    }
    ~Raw(){
#ifdef _WIN32
        closesocket(fd);
#else
        ::close(fd);
#endif
    }
};

void wakeups(){
    using namespace std::chrono_literals;
    std::function<void()> stale;
    {
        Transport service;
        auto notify=service.waker();
        stale=service.waker();
        check(notify && stale);
        // With no listener and no channels, only a wake can return early.
        for(int i=0;i<4;++i){
            std::atomic<bool> published{};
            std::jthread owner([&]{
                std::this_thread::sleep_for(15ms);
                published=true;
                notify();
            });
            auto start=Clock::now();
            check(service.poll(2000).empty());
            check(published && Clock::now()-start<1s);
        }
        {
            std::array<std::jthread,4> posters;
            for(auto &p:posters)p=std::jthread([&]{
                for(int i=0;i<4096;++i)stale();
            });
        }
        auto start=Clock::now();
        check(service.poll(2000).empty() && Clock::now()-start<1s);
        start=Clock::now();
        check(service.poll(40).empty() && Clock::now()-start>=20ms);
        auto stats=service.stats();
        check(!stats.peers && !stats.framesIn && !stats.framesOut && !stats.bytesIn &&
              !stats.bytesOut && !stats.malformed && !stats.peakQueuedBytes);

        service.listen(0);
        Raw remote(service.port());
        notify();
        auto id=await(service,Event::connected);
        check(service.send(id,Bytes{5}));
        notify();
        within([&]{check(service.poll(50).empty());return !service.queued(id);});
        remote.verify({1,0,0,0,5});
        remote.bytes({1,0,0,0,6});
        notify();
        within([&]{
            auto events=service.poll(50);
            if(events.empty())return false;
            auto &e=events.front();
            check(events.size()==1 && e.kind==Event::frame && e.peer==id && e.bytes==Bytes{6});
            return true;
        });
        stats=service.stats();
        check(stats.peers==1 && stats.framesIn==1 && stats.framesOut==1 &&
              stats.bytesIn==5 && stats.bytesOut==5);
    }
    stale();
    // Race descriptor release with notification, then invoke the old
    // callback while later sockets may have acquired the same handle.
    for(int i=0;i<16;++i){
        auto service=std::make_unique<Transport>();
        auto notify=service->waker();
        check(bool(notify));
        std::jthread producer([notify](std::stop_token stop){
            while(!stop.stop_requested())notify();
        });
        check(service->poll(2000).empty());
        service.reset();
        stale();
        stale=notify;
    }
    stale();
}

void framing(){
    Transport listener;
    invalid([&]{listener.listen(0,"0.0.0.0");});
    invalid([&]{listener.listen(0,"localhost",0);});
    invalid([&]{listener.listen(0,"127.0.0.1",Transport::peerLimit+1);});
    invalid([&]{listener.listen(0,"localhost",1,0);});
    invalid([&]{listener.listen(0,"localhost",1,Transport::maxFrame+1);});
    invalid([&]{listener.connect("example.org",4567);});
    invalid([&]{listener.connect("localhost",0);});
    listener.listen(0);
    check(listener.port()!=0);
    Peer previous;
    {
        Raw client(listener.port());
        previous=await(listener,Event::connected);
        check(listener.send(previous,Bytes{7,123,0,255}));
        within([&]{check(listener.poll(1).empty());return !listener.queued(previous);});
        client.verify({4,0,0,0,7,123,0,255});
        auto partial=[&](std::uint64_t size){
            within([&]{
                check(listener.poll(1).empty());
                return listener.stats().bytesIn==size;
            });
        };
        client.bytes({3,0});
        partial(2);
        client.bytes({0,0,6});
        partial(5);
        // A single write finishes the previous message and starts another.
        client.bytes({7,8,1,0,0,0,9});
    }
    std::vector<Bytes> messages;
    bool closed=false;
    within([&]{
        for(auto &event:listener.poll(1)){
            check(!closed && event.peer==previous);
            if(event.kind==Event::frame)messages.push_back(event.bytes);
            else {check(event.kind==Event::disconnected);closed=true;}
        }
        return closed;
    });
    check(messages==std::vector<Bytes>{{6,7,8},{9}});
    check(!listener.send(previous,Bytes{42}) && !listener.stats().peers && !listener.stats().malformed);
    auto bad=[&](std::initializer_list<std::uint8_t> b){
        Peer peer;
        {
            Raw raw(listener.port());
            peer=await(listener,Event::connected);
            check(peer>previous);
            previous=peer;
            raw.bytes(b);
        }
        check(peer==await(listener,Event::disconnected));
    };
    bad({0,0,0,0});
    bad({1,0,128,0});
    bad({1,0,0});
    bad({4,0,0,0,1,2,3});
    check(listener.stats().malformed==4 && listener.stats().framesIn==2);
    check(listener.stats().peers==0);
    Transport limited;
    limited.listen(0,"localhost",1,512);
    Raw open(limited.port());
    auto id=await(limited,Event::connected);
    open.bytes({1,2,0,0});
    check(await(limited,Event::disconnected)==id && limited.stats().malformed==1);
}
void pressure(){
    Transport host,a,b;
    host.listen(0,"localhost",1);
    Peer local=a.connect("127.0.0.1",host.port());
    check(await(a,Event::connected)==local);
    Peer remote=await(host,Event::connected);
    b.connect("localhost",host.port());
    within([&]{
        check(host.poll(1).empty());
        return host.stats().refused==1;
    });
    within([&]{
        for(auto &e:b.poll(1))if(e.kind==Event::disconnected)return true;
        return false;
    });
    check(!host.send(remote,{}));
    check(!host.send(remote,Bytes(Transport::maxFrame+1)));
    for(unsigned i=0;i<Transport::frameLimit;++i)check(host.send(remote,Bytes{std::uint8_t(i)}));
    check(!host.send(remote,Bytes{0}) && host.stats().rejected==3);
    check(host.queued(remote)==Transport::frameLimit*5);
    unsigned next=0;
    within([&]{
        check(host.poll().empty());
        auto batch=a.poll(1);
        check(batch.size()<=16);
        for(auto &e:batch){
            check(e.kind==Event::frame && e.peer==local && e.bytes==Bytes{std::uint8_t(next)});
            ++next;
        }
        return next==Transport::frameLimit;
    });
    check(a.stats().bytesIn==host.stats().bytesOut && !host.queued(remote));
    Bytes large(Transport::maxFrame);
    std::iota(large.begin(),large.end(),0u);
    check(host.send(remote,large) && !host.send(remote,large));
    check(host.send(remote,Bytes(Transport::maxFrame-8,9)));
    check(host.stats().queuedBytes==Transport::queueLimit && !host.send(remote,Bytes{1}));
    // A full snapshot must survive repeated short writes and reads.
    unsigned pieces=0;
    within([&]{
        check(host.poll().empty());
        for(auto &e:a.poll(1)){
            check(e.kind==Event::frame && e.peer==local);
            if(!pieces)check(e.bytes==large);
            else check(e.bytes.size()==large.size()-8 && std::all_of(e.bytes.begin(),e.bytes.end(),[](auto x){return x==9;}));
            ++pieces;
        }
        return pieces==2;
    });
    check(a.stats().bytesIn==host.stats().bytesOut && a.stats().framesIn==host.stats().framesOut);
    check(!host.stats().queuedBytes && host.stats().peakQueuedBytes==Transport::queueLimit);
    check(host.send(remote,large));
    host.close(remote);
    host.close(remote);
    check(!host.stats().queuedBytes && await(host,Event::disconnected)==remote);
    check(await(a,Event::disconnected)==local);
    auto fresh=b.connect("localhost",host.port());
    check(await(b,Event::connected)==fresh);
    check(await(host,Event::connected)>remote && !host.send(remote,Bytes{10}));
}

// Exercise a dedicated host restarting on its old port. The previous
// endpoint must never receive a new session's messages.
void restart(){
    Transport client;
    std::uint16_t port=0;
    for(int i=0;i<3;++i){
        Peer local;
        {
            Transport host;
            host.listen(port);
            port=host.port();
            local=client.connect("localhost",port);
            check(await(client,Event::connected)==local);
            auto peer=await(host,Event::connected);
            check(host.send(peer,Bytes{std::uint8_t(i)}));
            within([&]{check(host.poll(1).empty());return !host.queued(peer);});
        }
        bool got=false;
        within([&]{
            for(auto &event:client.poll(2)){
                check(event.peer==local);
                if(event.kind==Event::disconnected)return true;
                check(!got && event.kind==Event::frame && event.bytes==Bytes{std::uint8_t(i)});
                got=true;
            }
            return false;
        });
        check(got && !client.send(local,Bytes{1}));
    }
}

double micros(Clock::time_point start){
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void replay(unsigned count,bool stall,unsigned coldBytes=0){
    Transport server;
    server.listen(0,"127.0.0.1",count+1,64);
    std::vector<Peer> local,remote;
    Transport client;
    for(unsigned i=0;i<count;++i){
        auto p=client.connect("localhost",server.port());
        local.push_back(p);
        remote.push_back(await(server,Event::connected));
        check(await(client,Event::connected)==p);
    }
    std::optional<Raw> idle;
    Peer slow=0;
    if(stall){
        idle.emplace(server.port(),true);
        slow=await(server,Event::connected);
        Bytes chunk(1024*1024-4,3);
        for(int i=0;i<16;++i)check(server.send(slow,chunk));
        check(!server.send(slow,chunk));
        // Stop reading at one client while the others keep exchanging.
        for(int i=0;i<100;++i)check(server.poll().empty());
    }
    Bytes cold(coldBytes,42);
    if(coldBytes)check(server.send(remote.front(),cold));
    std::vector<double> elapsed;
    unsigned probes=0;
    auto sentAtStart=server.stats().bytesOut;
    for(unsigned i=0;i<256;++i){
        Bytes body(64,std::uint8_t(i));
        auto start=Clock::now();
        for(auto p:local)check(client.send(p,body));
        std::vector<Peer> answered;
        within([&]{
            ++probes;
            for(auto &e:client.poll()){
                check(e.kind==Event::frame);
                if(coldBytes && e.bytes==cold){check(e.peer==local.front());coldBytes=0;continue;}
                check(!coldBytes && e.bytes==body);
                answered.push_back(e.peer);
            }
            for(auto &e:server.poll()){
                check(e.kind==Event::frame && e.bytes==body && e.peer!=slow);
                check(server.send(e.peer,e.bytes));
            }
            return answered.size()==count;
        });
        elapsed.push_back(micros(start));
        std::sort(answered.begin(),answered.end());
        check(answered==local);
    }
    check(server.stats().framesIn==count*256 && server.stats().bytesIn==count*256*68);
    check(!coldBytes);
    if(stall)check(server.queued(slow)>0 && server.stats().peers==count+1);
    double first=elapsed.front(),mean=std::accumulate(elapsed.begin(),elapsed.end(),0.)/double(elapsed.size());
    std::sort(elapsed.begin(),elapsed.end());
    std::cout<<"clients "<<count<<" stalled "<<stall<<" cold_B "<<cold.size()
             <<" rounds 256 first_us "<<first<<" mean_us "<<mean
             <<" p50_us "<<elapsed[127]<<" p95_us "<<elapsed[243]
             <<" p99_us "<<elapsed[253]<<" max_us "<<elapsed.back()
             <<" poll_pairs "<<probes<<" server_in_B "<<server.stats().bytesIn
             <<" server_out_B "<<server.stats().bytesOut-sentAtStart
             <<" queue_peak_B "<<server.stats().peakQueuedBytes
             <<" stalled_retained_B "<<server.queued(slow)<<std::endl;
}
} // namespace

int main(){
    wakeups();
    framing();
    pressure();
    restart();
    replay(1,false);
    replay(8,false);
    replay(8,true);
    replay(32,false);
    replay(1,false,1024*1024);
}
