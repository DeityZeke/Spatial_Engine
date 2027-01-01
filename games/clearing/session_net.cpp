#include "session_net.hpp"
#include "world_image.hpp"
#include <algorithm>
#include <bit>
#include <set>

namespace clearing::shared {
namespace {
using namespace records;
using Clock=std::chrono::steady_clock;
enum Message : unsigned { hello=1,control,command,ack,state };
void put(Writer &w,Proof p){w.wide(p.generation);w.wide(p.serial);w.wide(p.revision);}
Proof proof(Reader &r){return {r.wide(),r.wide(),r.wide()};}
void put(Writer &w,const Player &p) {
    w.wide(p.id);w.wide(p.visit);
    w.vec(p.pose.eye);w.real(p.pose.yaw);w.real(p.pose.pitch);
}
Player player(Reader &r) {
    Player p{r.wide(),r.wide(),{r.vec(),r.real(),r.real()}};
    auto v=p.pose.eye;
    valid(p.id && p.visit && std::abs(v.x)<=2000 && std::abs(v.z)<=2000 && std::abs(v.y)<500 &&
          std::abs(p.pose.pitch)<=1.571 && std::abs(p.pose.yaw)<=1.e6);
    return p;
}
bool flag(Reader &r){auto n=r.get();valid(n<=1);return n!=0;}
int axis(Reader &r){auto n=r.get();valid(n<=2);return int(n)-1;}
Action action(Reader &r){auto v=r.get();valid(v<=unsigned(Action::turn));return Action(v);}
void send(net::Transport &wire,net::Peer peer,const Writer &w) {
    if(!wire.send(peer,w.data))throw std::runtime_error("Peer queue full or closed");
}
void submit(net::Transport &wire,net::Peer peer,const Inputs &in) {
    if(in.confirmed.serial) {
        Writer w;w.put(ack);put(w,in.confirmed);send(wire,peer,w);
    }
    if(in.look) {
        auto &l=*in.look;
        Writer w;w.put(control);
        w.wide(l.generation);w.wide(l.visit);w.wide(l.serial);
        w.real(l.yaw);w.real(l.pitch);
        w.put(l.ahead+1);w.put(l.right+1);w.put(l.up+1);w.put(l.fast);
        send(wire,peer,w);
    }
    for(auto &c:in.commands) {
        Writer w;w.put(command);
        w.wide(c.generation);w.wide(c.visit);w.wide(c.sequence);w.put(unsigned(c.action));
        w.real(c.yaw);w.real(c.pitch);
        for(int i:c.cell)w.put(std::bit_cast<unsigned>(i));
        w.wide(c.target);w.put(c.phase);
        send(wire,peer,w);
    }
}
void receiveState(const Link &link,View bytes,Terrain &decoder,Proof &decoded,Image &cache) {
    Reader r{bytes};
    valid(r.get()==state && r.get()==protocol && r.get()==recipe && r.get()==decoder.world().regionSeed());
    auto f=std::make_shared<Frame>();
    f->stamp=proof(r);
    auto stamp=f->stamp;
    valid(stamp.serial>decoded.serial && stamp.generation && stamp.generation>=decoded.generation &&
          stamp.revision && stamp.revision>=decoded.revision);
    f->tick=r.wide();f->physical=r.wide();f->debt=r.wide();
    f->admin=flag(r);f->population=r.get();f->self=player(r);
    unsigned n=r.get();
    valid(n && n<=f->population && f->population<=capacity);
    std::vector<Player> nearby;
    std::set<Id> ids;
    while(n--) {
        nearby.push_back(player(r));
        valid(ids.insert(nearby.back().id).second);
    }
    valid(ids.contains(f->self.id));
    f->nearby=std::make_shared<const std::vector<Player>>(std::move(nearby));
    n=r.get();valid(n<=backlog);
    std::vector<Receipt> results;
    while(n--) {
        Receipt receipt{r.wide(),r.wide(),action(r),Verdict(r.get())};
        valid(unsigned(receipt.result)<=unsigned(Verdict::failed) && receipt.generation<=stamp.generation);
        results.push_back(receipt);
    }
    if(!r.rest.empty())cache=WorldImage::decode(r.rest,decoder);
    else valid(cache && decoded.generation==stamp.generation && decoded.revision==stamp.revision);
    f->image=cache;
    link->deliver(std::move(f),results);
    decoded=stamp;
}
}

Listener::Listener(Host &server,std::uint16_t port,bool firstAdmin)
    :host(server),seed(server.seed()),delegate(firstAdmin) {
    wire.listen(port,"127.0.0.1",capacity,128);
}
Listener::~Listener() {
    for(auto &[peer,c]:peers)if(c.link)c.link->close();
}
void Listener::receive(Connection &c,View bytes) {
    Reader r{bytes};
    auto kind=r.get();
    if(!c.link) {
        valid(kind==hello && r.get()==protocol && r.get()==recipe && r.get()==seed && r.rest.empty());
        c.link=host.open(delegate);
        delegate=false;
        return;
    }
    switch(kind) {
    case control: {
        Look l{r.wide(),r.wide(),r.wide(),r.real(),r.real(),axis(r),axis(r),axis(r),flag(r)};
        valid(r.rest.empty());
        c.link->steer(l);
        break;
    }
    case command: {
        Command input{r.wide(),r.wide(),r.wide(),action(r),r.real(),r.real()};
        for(int &i:input.cell)i=std::bit_cast<int>(r.get());
        input.target=r.wide();input.phase=r.get();
        valid(r.rest.empty() && c.link->send(input));
        break;
    }
    case ack: {
        auto got=proof(r);
        valid(r.rest.empty() && c.outstanding.serial && c.outstanding==got);
        c.applied=got;c.outstanding={};
        c.link->confirm(got);
        break;
    }
    default:throw std::invalid_argument("unexpected peer message");
    }
}
void Listener::publish(net::Peer peer,Connection &c) {
    if(!c.link || c.outstanding.serial) {
        if(Clock::now()-c.since>std::chrono::seconds(c.link?20:5))wire.close(peer);
        return;
    }
    if(c.link->closed){wire.close(peer);return;}
    auto batch=c.link->take();
    if(!batch.frame)return;
    auto &f=*batch.frame;
    Writer w;w.put(state);w.put(protocol);w.put(recipe);w.put(seed);
    put(w,f.stamp);
    w.wide(f.tick);w.wide(f.physical);w.wide(f.debt);
    w.put(f.admin);w.put(f.population);put(w,f.self);
    w.put(unsigned(f.nearby->size()));
    for(auto &p:*f.nearby)put(w,p);
    w.put(unsigned(batch.receipts.size()));
    for(auto &receipt:batch.receipts) {
        w.wide(receipt.generation);w.wide(receipt.sequence);
        w.put(unsigned(receipt.action));w.put(unsigned(receipt.result));
    }
    // Only an application acknowledgement establishes the baseline.
    if(f.stamp.generation!=c.applied.generation || f.stamp.revision!=c.applied.revision) {
        if(last!=f.image) {
            encoded=f.image->encode();
            last=f.image;++images;
        }
        w.data.insert(w.data.end(),encoded.begin(),encoded.end());
    } else ++reuses;
    send(wire,peer,w);
    c.outstanding=f.stamp;c.since=Clock::now();
}
void Listener::service(unsigned timeoutMs) {
    for(auto &e:wire.poll(timeoutMs)) {
        if(e.kind==net::Event::connected)peers.try_emplace(e.peer);
        else if(auto it=peers.find(e.peer);it!=peers.end()) {
            if(e.kind==net::Event::disconnected) {
                if(it->second.link)it->second.link->close();
                peers.erase(it);
            } else {
                try {receive(it->second,e.bytes);}
                catch(const std::invalid_argument &) {
                    if(it->second.link)it->second.link->close();
                    wire.close(e.peer);peers.erase(it);++bad;
                }
            }
        }
    }
    for(auto &[peer,c]:peers) {
        try {publish(peer,c);}
        catch(const std::exception &){if(c.link)c.link->close();wire.close(peer);++bad;}
    }
}

Remote::Remote(std::uint16_t port,unsigned seed):thread([this,port,seed]{run(port,seed);}) {}
Remote::~Remote() {link->close();thread.join();}
void Remote::run(std::uint16_t port,unsigned seed) {
    try {
        Terrain decoder;
        populate(decoder,seed);
        net::Transport wire;
        auto peer=wire.connect("127.0.0.1",port);
        Writer w;w.put(hello);w.put(protocol);w.put(recipe);w.put(seed);send(wire,peer,w);
        Image cache;
        Proof decoded;
        auto last=Clock::now();
        while(!link->closed) {
            for(auto &e:wire.poll(2)) {
                if(e.kind==net::Event::disconnected) {link->close("Server disconnected");return;}
                if(e.kind==net::Event::frame) {
                    receiveState(link,e.bytes,decoder,decoded,cache);
                    last=Clock::now();
                }
            }
            if(Clock::now()-last>std::chrono::seconds(25))throw std::runtime_error("Server timeout");
            submit(wire,peer,link->drain());
        }
    } catch(const std::exception &e){link->close(e.what());}
}
} // namespace clearing::shared
