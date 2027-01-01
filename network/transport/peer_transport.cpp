#include "peer_transport.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <deque>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

namespace spatial::net {
namespace {
#ifdef _WIN32
using Descriptor=SOCKET;
using Size=int;
using Watch=WSAPOLLFD;
constexpr Descriptor invalid=INVALID_SOCKET;
constexpr short readable=POLLRDNORM,writable=POLLWRNORM;
int lastError(){return WSAGetLastError();}
bool retry(int e){return e==WSAEWOULDBLOCK || e==WSAEINTR || e==WSAEINPROGRESS;}
void release(Descriptor fd){closesocket(fd);}
struct Runtime {
    Runtime(){
        WSADATA data;
        if(WSAStartup(MAKEWORD(2,2),&data))throw std::runtime_error("Winsock startup failed");
    }
    ~Runtime(){WSACleanup();}
};
bool nonblocking(Descriptor fd){
    u_long enable=1;
    return ioctlsocket(fd,static_cast<long>(FIONBIO),&enable)==0;
}
int wait(Watch *fds,unsigned count,int timeout){return WSAPoll(fds,count,timeout);}
#else
using Descriptor=int;
using Size=socklen_t;
using Watch=pollfd;
constexpr Descriptor invalid=-1;
constexpr short readable=POLLIN,writable=POLLOUT;
int lastError(){return errno;}
bool retry(int e){return e==EAGAIN || e==EWOULDBLOCK || e==EINTR || e==EINPROGRESS;}
void release(Descriptor fd){::close(fd);}
struct Runtime {};
bool nonblocking(Descriptor fd){
    int flags=fcntl(fd,F_GETFL);
    return flags>=0 && fcntl(fd,F_SETFL,flags|O_NONBLOCK)==0;
}
int wait(Watch *fds,unsigned count,int timeout){return ::poll(fds,count,timeout);}
#endif
struct Socket {
    Descriptor fd;
    explicit Socket(Descriptor value):fd(value){}
    ~Socket(){if(fd!=invalid)release(fd);}
    Socket(Socket &&s) noexcept:fd(std::exchange(s.fd,invalid)){}
    Socket(const Socket &)=delete;
    Socket &operator=(const Socket &)=delete;
};
[[noreturn]] void fail(const char *operation){
    int code=lastError();
    throw std::runtime_error(std::string(operation)+" failed ("+std::to_string(code)+")");
}
sockaddr_in address(std::string_view host,std::uint16_t port) {
    if(host!="127.0.0.1" && host!="localhost")
        throw std::invalid_argument("P1 accepts only localhost or 127.0.0.1");
    sockaddr_in a{};
    a.sin_family=AF_INET;
    a.sin_port=htons(port);
    a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    return a;
}
bool setup(Descriptor fd){
    const int one=1;
#if defined(SO_NOSIGPIPE) && !defined(MSG_NOSIGNAL)
    if(setsockopt(fd,SOL_SOCKET,SO_NOSIGPIPE,&one,sizeof(one))!=0)return false;
#endif
    return nonblocking(fd) && setsockopt(fd,IPPROTO_TCP,TCP_NODELAY,
                                        reinterpret_cast<const char *>(&one),sizeof(one))==0;
}
// A connected, nonblocking loopback datagram socket can wake either poll
// implementation. A concurrent sender may briefly outlive the transport,
// so it retains just this socket and its own Winsock startup reference.
struct Wake {
    Runtime platform;
    Socket socket;
    std::atomic<bool> pending{};
    explicit Wake(Socket endpoint):socket(std::move(endpoint)){}

    void signal() noexcept {
        if(!pending.exchange(true) && ::send(socket.fd,"!",1,0)!=1)pending=false;
    }
    void consume() noexcept {
        char byte;
        // One datagram covers every signal through this exchange. A later
        // signal sends a new one for the next poll.
        if(::recv(socket.fd,&byte,1,0)==1)pending.exchange(false);
    }
};
// Charge a partially written frame in full until its storage is released.
// Completed inbound frames move straight to this poll's result.
struct Channel {
    Socket socket;
    bool connecting;
    std::array<std::uint8_t,4> prefix{};
    std::size_t prefixSize{},expected{};
    Bytes incoming;
    std::deque<Bytes> outgoing;
    std::size_t offset{},retained{};

    explicit Channel(Socket s,bool pending):socket(std::move(s)),connecting(pending){}
    static constexpr unsigned frameBudget=16;
    static constexpr std::size_t byteBudget=256*1024;
    bool receive(Peer id,std::vector<Event> &out,Stats &stats,std::size_t maxInboundBytes){
        std::array<std::uint8_t,32768> buffer;
        std::size_t left=byteBudget;
        for(unsigned completed=0;left && completed<frameBudget;){
            bool header=prefixSize<4;
            auto size=header?4-prefixSize:std::min(expected-incoming.size(),buffer.size());
            auto dst=header?prefix.data()+prefixSize:buffer.data();
            auto n=::recv(socket.fd,reinterpret_cast<char *>(dst),int(std::min(size,left)),0);
            if(n<0)return retry(lastError());
            if(n==0){
                if(prefixSize)++stats.malformed;
                return false;
            }
            left-=std::size_t(n);
            stats.bytesIn+=std::size_t(n);
            if(header){
                prefixSize+=std::size_t(n);
                if(prefixSize<4)continue;
                expected=0;
                for(unsigned i=0;i<4;++i)expected|=std::size_t(prefix[i])<<(8*i);
                if(!expected || expected>maxInboundBytes){++stats.malformed;return false;}
                // A length field alone must not reserve a complete snapshot.
                continue;
            }
            incoming.insert(incoming.end(),buffer.begin(),buffer.begin()+n);
            if(incoming.size()<expected)continue;
            out.push_back({Event::frame,id,std::move(incoming)});
            incoming.clear();
            expected=prefixSize=0;
            ++stats.framesIn;
            ++completed;
        }
        return true;
    }
    bool flush(Stats &stats){
#ifdef MSG_NOSIGNAL
        constexpr int flags=MSG_NOSIGNAL;
#else
        constexpr int flags=0;
#endif
        std::size_t left=byteBudget;
        for(unsigned completed=0;left && completed<frameBudget && !outgoing.empty();){
            auto &data=outgoing.front();
            auto n=::send(socket.fd,reinterpret_cast<const char *>(data.data()+offset),
                          int(std::min(left,data.size()-offset)),flags);
            if(n<0)return retry(lastError());
            if(n==0)return false;
            left-=std::size_t(n);
            stats.bytesOut+=std::size_t(n);
            offset+=std::size_t(n);
            if(offset<data.size())continue;
            stats.queuedBytes-=data.size();
            retained-=data.size();
            outgoing.pop_front();
            offset=0;
            ++stats.framesOut;
            ++completed;
        }
        return true;
    }
};
} // namespace

struct Transport::Impl {
    Runtime platform;
    std::shared_ptr<Wake> wake;
    Socket listener{invalid};
    std::uint16_t port{};
    unsigned limit=peerLimit;
    std::size_t maxInboundBytes=maxFrame;
    Peer next{1};
    std::map<Peer,Channel> channels;
    std::vector<Event> pending;
    Stats traffic;

    Peer add(Socket s,bool connecting){
        if(!next)throw std::overflow_error("peer IDs exhausted");
        auto id=next++;
        channels.try_emplace(id,std::move(s),connecting);
        return id;
    }
    void drop(Peer id,std::vector<Event> &events){
        auto it=channels.find(id);
        if(it==channels.end())return;
        events.push_back({Event::disconnected,id,{}});
        traffic.queuedBytes-=it->second.retained;
        channels.erase(it);
    }
    void acceptClients(std::vector<Event> &events){
        for(unsigned i=0;i<8;++i){
            Socket client{::accept(listener.fd,nullptr,nullptr)};
            if(client.fd==invalid){
                if(!retry(lastError()))++traffic.refused;
                return;
            }
            if(channels.size()>=limit || !setup(client.fd)){
                ++traffic.refused;
                continue;
            }
            auto id=add(std::move(client),false);
            events.push_back({Event::connected,id,{}});
        }
    }
    bool progress(Peer id,short flags,std::vector<Event> &events){
        auto &c=channels.at(id);
        if(c.connecting){
            int error=0;
            Size size=sizeof(error);
            if(!(flags&writable) || (flags&(POLLERR|POLLHUP|POLLNVAL)) ||
               getsockopt(c.socket.fd,SOL_SOCKET,SO_ERROR,reinterpret_cast<char *>(&error),&size)!=0 || error)
                return false;
            c.connecting=false;
            events.push_back({Event::connected,id,{}});
        }
        if(flags&POLLNVAL)return false;
        // FIN may accompany unread data. Keep draining bounded batches until
        // recv observes the end of the stream, including any complete frames.
        if((flags&(readable|POLLHUP)) && !c.receive(id,events,traffic,maxInboundBytes))return false;
        if(flags&POLLERR)return false;
        return !(flags&writable) || c.flush(traffic);
    }
};

Transport::Transport():impl(std::make_unique<Impl>()){}
Transport::~Transport()=default;

void Transport::listen(std::uint16_t port,std::string_view host,unsigned maxPeers,std::size_t maxInboundBytes){
    auto &s=*impl;
    if(s.listener.fd!=invalid || !s.channels.empty())throw std::logic_error("transport in use");
    if(!maxPeers || maxPeers>peerLimit)throw std::invalid_argument("invalid peer capacity");
    if(!maxInboundBytes || maxInboundBytes>maxFrame)throw std::invalid_argument("invalid receive limit");
    auto local=address(host,port);
    Socket listener{::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP)};
    if(listener.fd==invalid || !nonblocking(listener.fd))fail("create listener");
#ifndef _WIN32
    const int reuse=1;
    if(setsockopt(listener.fd,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse)))fail("set listener option");
#endif
    if(::bind(listener.fd,reinterpret_cast<sockaddr *>(&local),sizeof(local)))fail("bind");
    if(::listen(listener.fd,int(maxPeers)))fail("listen");
    Size size=sizeof(local);
    if(getsockname(listener.fd,reinterpret_cast<sockaddr *>(&local),&size))fail("listener port");
    s.listener.fd=std::exchange(listener.fd,invalid);
    s.port=ntohs(local.sin_port);
    s.limit=maxPeers;
    s.maxInboundBytes=maxInboundBytes;
}
std::uint16_t Transport::port() const{return impl->port;}

Peer Transport::connect(std::string_view host,std::uint16_t port){
    auto &s=*impl;
    if(s.listener.fd!=invalid || s.channels.size()+s.pending.size()>=peerLimit)
        throw std::logic_error("transport in use or full");
    if(!port)throw std::invalid_argument("invalid destination port");
    auto target=address(host,port);
    Socket endpoint{::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP)};
    if(endpoint.fd==invalid || !setup(endpoint.fd))fail("create client");
    if(::connect(endpoint.fd,reinterpret_cast<sockaddr *>(&target),sizeof(target)) && !retry(lastError()))
        fail("connect");
    return s.add(std::move(endpoint),true);
}
std::function<void()> Transport::waker(){
    if(!impl->wake){
        Socket endpoint{::socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP)};
        auto loop=address("127.0.0.1",0);
        auto *addr=reinterpret_cast<sockaddr *>(&loop);
        Size size=sizeof(loop);
        if(endpoint.fd==invalid || !nonblocking(endpoint.fd) ||
           ::bind(endpoint.fd,addr,size) || getsockname(endpoint.fd,addr,&size) ||
           ::connect(endpoint.fd,addr,size))return {};
        try {impl->wake=std::make_shared<Wake>(std::move(endpoint));}
        catch(const std::runtime_error &){return {};}
    }
    return [weak=std::weak_ptr<Wake>(impl->wake)]() noexcept {
        if(auto wake=weak.lock())wake->signal();
    };
}
std::vector<Event> Transport::poll(unsigned timeoutMs){
    auto &s=*impl;
    std::vector<Event> events;
    events.swap(s.pending);
    std::array<Watch,peerLimit+2> watchers;
    std::array<Peer,peerLimit> ids;
    unsigned count=0;
    for(auto &[id,c]:s.channels){
        short flags=readable;
        if(c.connecting || !c.outgoing.empty())flags|=writable;
        ids[count]=id;
        watchers[count++]={c.socket.fd,flags,0};
    }
    const unsigned peers=count;
    bool listening=s.listener.fd!=invalid;
    if(listening)watchers[count++]={s.listener.fd,readable,0};
    if(s.wake)watchers[count++]={s.wake->socket.fd,readable,0};
    int delay=events.empty()?int(std::min(timeoutMs,unsigned(std::numeric_limits<int>::max()))):0;
    if(!count){
        if(delay)std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        return events;
    }
    int ready=wait(watchers.data(),count,delay);
    if(ready<0){
        if(retry(lastError()))return events;
        fail("poll");
    }
    if(!ready)return events;
    if(s.wake){
        auto flags=watchers[count-1].revents;
        if(flags&(POLLERR|POLLHUP|POLLNVAL))s.wake.reset();
        else if(flags&readable)s.wake->consume();
    }
    for(unsigned i=0;i<peers;++i){
        short flags=watchers[i].revents;
        if(flags && !s.progress(ids[i],flags,events))s.drop(ids[i],events);
    }
    if(listening){
        auto flags=watchers[peers].revents;
        if(flags&(POLLERR|POLLHUP|POLLNVAL))throw std::runtime_error("listener no longer available");
        if(flags&readable)s.acceptClients(events);
    }
    return events;
}
bool Transport::send(Peer peer,std::span<const std::uint8_t> bytes){
    auto &s=*impl;
    auto it=s.channels.find(peer);
    if(it==s.channels.end() || bytes.empty() || bytes.size()>maxFrame ||
       it->second.outgoing.size()>=frameLimit || bytes.size()+4>queueLimit-it->second.retained){
        ++s.traffic.rejected;
        return false;
    }
    auto &c=it->second;
    Bytes frame(4+bytes.size());
    for(unsigned i=0;i<4;++i)frame[i]=std::uint8_t(bytes.size()>>(8*i));
    std::copy(bytes.begin(),bytes.end(),frame.begin()+4);
    c.outgoing.push_back(std::move(frame));
    c.retained+=bytes.size()+4;
    auto &t=s.traffic;
    t.queuedBytes+=bytes.size()+4;
    t.peakQueuedBytes=std::max(t.peakQueuedBytes,t.queuedBytes);
    return true;
}
void Transport::close(Peer peer){impl->drop(peer,impl->pending);}
std::size_t Transport::queued(Peer peer) const{
    auto it=impl->channels.find(peer);
    return it==impl->channels.end()?0:it->second.retained;
}
Stats Transport::stats() const{
    auto result=impl->traffic;
    result.peers=impl->channels.size();
    return result;
}
} // namespace spatial::net
