#include "session_net.hpp"
#include "record_delta.hpp"
#include <algorithm>
#include <bit>
#include <set>

namespace clearing::shared {
records::View WaterBaseline::lookup(Proof now) const {
    if(!bytes || now.generation!=last.generation || now.serial<last.serial ||
       now.serial-last.serial>horizon)return {};
    return *bytes;
}
void WaterBaseline::advance(Proof now,std::shared_ptr<const save::Bytes> current) {
    if(current && current->size()<=limit) {
        last=now;
        bytes=std::move(current);
    } else if(current || lookup(now).empty())bytes.reset();
}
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
bool samePlayer(const Player &a,const Player &b) {
    return a.id==b.id && a.visit==b.visit && a.pose.eye==b.pose.eye &&
           a.pose.yaw==b.pose.yaw && a.pose.pitch==b.pose.pitch;
}
Player player(Reader &r) {
    Player p{r.wide(),r.wide(),{r.vec(),r.real(),r.real()}};
    auto v=p.pose.eye;
    valid(p.id && p.visit && ((std::abs(v.x)<=2000 && std::abs(v.z)<=2000 && std::abs(v.y)<500) ||
          SizeComparison::contains(v)) &&
          std::abs(p.pose.pitch)<=1.571 && std::abs(p.pose.yaw)<=1.e6);
    return p;
}
bool flag(Reader &r){auto n=r.get();valid(n<=1);return n!=0;}
int axis(Reader &r){auto n=r.get();valid(n<=2);return int(n)-1;}
Action action(Reader &r){auto v=r.get();valid(v<=unsigned(Action::depositObject));return Action(v);}

// A quiet, distant installation adds nothing to the frame. Once stock has
// moved, distant observers receive the checkout summary and edit revision.
// The addresses of the installed parts derive from the shared recipe.
constexpr unsigned installationFlag=1u<<31;
void putWorkshop(Writer &w,const WorkshopView &v) {
    w.put(v.revision);
    w.put(v.visible | v.carryingWood<<1 | v.carryingRock<<2 | v.busy<<3 |
          v.queued<<4 | v.usedParcels<<5);
    w.put(unsigned(std::lround(v.usedTimber/RiverWorkshop::beamVolume)));
    w.put(v.spentBeams);
    if(!v.visible)return;
    const auto &s=v.hearth;
    w.put(v.bridge | s.received<<1 | s.active<<2 | s.burning<<3 | s.door<<4 | s.flue<<5 |
          s.window<<6 | s.billet<<7 | s.made<<8 | s.doses<<12 |
          unsigned(v.blocks[0])<<16 | unsigned(v.blocks[1])<<20 | s.valve<<24 | s.cup<<25);
    w.put(s.benchMask | s.handMask<<12);
    w.put(s.fireMask);
    w.wide(s.ticks);
    for(double x:{s.consumedKg,s.fuelJ,s.plateC,s.roomC,s.oxygen,s.smoke,s.watts,s.panKg,s.steamKg,s.shaftFlow})
        w.real(x);
    for(double x:{s.reservoirKg,s.cupKg,s.flowKg,s.missedKg,s.transferKg})w.real(x);
}
WorkshopView readWorkshop(Reader &r,const Frame &frame) {
    WorkshopView v;
    v.revision=r.get();
    auto flags=r.get();
    v.visible=flags&1;v.carryingWood=flags&2;v.carryingRock=flags&4;v.busy=flags&8;
    v.queued=flags&16;
    v.usedParcels=flags>>5;
    unsigned beams=r.get();
    v.spentBeams=r.get();
    valid(v.spentBeams<=v.revision && v.spentBeams<=beams && beams-v.spentBeams>=unsigned(v.queued));
    v.usedTimber=beams*RiverWorkshop::beamVolume;
    beams-=v.spentBeams+unsigned(v.queued);
    valid(beams<=3 && v.usedParcels<=2 && v.carryingWood+v.carryingRock+v.busy<=1 &&
          (!v.carryingWood || beams) && (!v.carryingRock || v.usedParcels));
    if(!v.visible)return v;
    v.origin=RiverWorkshop::origin;
    valid(length(frame.self.pose.eye-v.origin)<=RiverWorkshop::interest+.00001);
    auto &s=v.hearth;
    auto bits=r.get();
    v.bridge=bits&1;v.beam=s.received=bits&2;s.active=bits&4;s.burning=bits&8;
    s.door=bits&16;s.flue=bits&32;s.window=bits&64;s.billet=bits&128;
    s.made=(bits>>8)&15;s.doses=(bits>>12)&15;
    valid(!(bits>>26));
    s.valve=bits&(1u<<24);s.cup=bits&(1u<<25);
    unsigned a=(bits>>16)&15,b=(bits>>20)&15;
    valid(a<unsigned(Rock::unknown) && b<unsigned(Rock::unknown) &&
          (!v.bridge || (a && b)) && s.doses<=4 && s.made<=Timber::count && s.made%4==0);
    valid(int(beams)>=v.beam+v.bridge+v.carryingWood &&
          int(v.usedParcels)>=int(a!=0)+int(b!=0)+v.carryingRock &&
          int(beams+v.usedParcels)==v.beam+v.bridge+int(a!=0)+int(b!=0)+v.carryingWood+v.carryingRock+v.busy);
    v.blocks={Rock(a),Rock(b)};
    auto wood=r.get();
    s.benchMask=wood&4095;s.handMask=wood>>12;s.fireMask=r.get();
    valid((s.benchMask|s.handMask|s.fireMask)<(1u<<s.made) &&
          !(s.benchMask&s.handMask) && !((s.benchMask|s.handMask)&s.fireMask) && std::popcount(s.handMask)<=1);
    s.ticks=r.wide();
    valid(s.ticks<=frame.physical);
    for(auto x:{&s.consumedKg,&s.fuelJ,&s.plateC,&s.roomC,&s.oxygen,&s.smoke,&s.watts,&s.panKg,&s.steamKg,&s.shaftFlow})
        *x=r.real();
    for(auto x:{&s.reservoirKg,&s.cupKg,&s.flowKg,&s.missedKg,&s.transferKg}) {
        *x=r.real();
        valid(*x>=0.);
    }
    valid(s.reservoirKg<=RiverHearth::capacityKg && s.cupKg<=1. && s.panKg>=0. &&
          s.consumedKg>=v.spentBeams*RiverHearth::beamKg &&
          s.consumedKg<=(v.spentBeams+1.)*RiverHearth::beamKg+.000001 && s.fuelJ>=0 &&
          s.fuelJ<=RiverHearth::beamKg*Timber::yield && s.oxygen>=0 && s.oxygen<=1 &&
          (!s.burning || s.active) && (v.beam || !(s.made || s.billet || s.fuelJ || s.consumedKg)));
    return v;
}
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
// 0 is the structural root, 1 the wet participant. Higher keys are
// signed 64 m XZ leaf tiles with a bounded offset for this 4 km recipe.
constexpr unsigned rootKey=0,waterKey=1;
unsigned keyOf(LocalFields::Tile key) {
    auto [x,z]=key;
    valid(x>=-64 && x<64 && z>=-64 && z<64);
    return 2+unsigned((x+64)*128+z+64);
}
LocalFields::Tile tileOf(unsigned key) {
    valid(key>=2 && key<2+128*128);
    return {int((key-2)/128)-64,int((key-2)%128)-64};
}
struct Decoded {
    WaterBaseline water;
    std::shared_ptr<const Frame> frame;
    std::map<unsigned,std::shared_ptr<const save::Bytes>> records;
};

void readPages(Reader &r,Decoded &cache,const std::shared_ptr<Frame> &f,const WorldBasis &decoder) {
    auto *old=cache.frame.get();
    if(old && old->stamp.generation!=f->stamp.generation)old=nullptr;
    valid(r.wide()==(old?old->stamp.serial:0));
    auto &view=f->fields;
    view.litres=r.real();
    view.clock=r.wide();
    valid(view.litres>=0 && view.litres<=1e12 && view.clock<(1ull<<48));
    unsigned count=r.get();
    valid(count && count<=11);
    size_t total=0;
    Decoded next;
    for(unsigned i=0;i<count;++i) {
        unsigned key=r.get();
        valid(i?key>next.records.rbegin()->first:key==rootKey);
        auto patch=r.take(r.get());
        auto &entry=next.records[key];
        if(old)if(auto it=cache.records.find(key);it!=cache.records.end())entry=it->second;
        if(!patch.empty()) {
            // A returning page always carries a checked patch, even if
            // unchanged. Empty patches can only reuse visible state.
            View base=entry?View(*entry):View{};
            if(!entry && key==waterKey)base=cache.water.lookup(f->stamp);
            auto data=delta::decode(base,patch);
            valid(!data.empty());
            entry=std::make_shared<const save::Bytes>(std::move(data));
        } else valid(bool(entry));
        total+=entry->size();
        valid(total<=WorldImage::limit);
        if(key==rootKey) {
            f->image=patch.empty()?old->image:WorldImage::decode(*entry,decoder,true,old?old->image.get():nullptr);
        } else if(key==waterKey) {
            if(patch.empty() && f->image==old->image)view.water=old->fields.water;
            else view.water=f->image->decodeWater(*entry);
            valid(view.water->capacityKg()-view.water->balance().supply==view.litres);
            valid(view.select(f->self.pose).water!=nullptr);
        } else {
            auto tile=tileOf(key);
            valid(LocalFields::visible(tile,f->self.pose.eye));
            if(patch.empty() && f->image==old->image)view.pages.emplace(tile,old->fields.pages.at(tile));
            else view.pages.emplace(tile,f->image->decodeClouds(*entry,tile));
        }
    }
    valid(r.rest.empty());
    if(!old || view.pages!=old->fields.pages)f->image->checkClouds(view);
    next.water=cache.water;
    next.water.advance(f->stamp,view.water?next.records.at(waterKey):nullptr);
    next.frame=f;
    cache=std::move(next);
}
void receiveState(const Link &link,View bytes,const WorldBasis &decoder,Decoded &cache) {
    auto decoded=cache.frame?cache.frame->stamp:Proof{};
    Reader r{bytes};
    valid(r.get()==state && r.get()==protocol && r.get()==recipe && r.get()==decoder.seed &&
          r.wide()==AuthoredScene::installed().revision && r.wide()==MaterialScene::fingerprint());
    auto f=std::make_shared<Frame>();
    f->stamp=proof(r);
    auto stamp=f->stamp;
    valid(stamp.serial>decoded.serial && stamp.generation && stamp.generation>=decoded.generation &&
          stamp.revision && stamp.revision>=decoded.revision);
    f->tick=r.wide();f->physical=r.wide();f->debt=r.wide();
    f->admin=flag(r);f->population=r.get();f->self=player(r);
    const auto header=r.get();
    if(header&installationFlag)f->workshop=readWorkshop(r,*f);
    if(flag(r)) {
        valid(f->workshop.visible);
        f->objects=MaterialScene::readView(r);
    }
    auto mill=r.get();
    static_assert(RiverMill::capacity<=8);
    f->millCount=mill&15;f->millIndex=(mill>>4)&7;
    f->millVisible=mill&128;f->carryingWater=mill&256;f->waterWaiting=mill&512;
    unsigned others=mill>>10;
    valid(f->millCount<=RiverMill::capacity && (!mill || f->millIndex<f->millCount) &&
          (f->millVisible ? others<f->millCount : !others && !f->waterWaiting));
    if(f->millVisible) {
        f->millRevision=r.get();
        f->mill=RiverMill::readView(r);
        auto distance=[&](const RiverMill::View &v) {
            auto d=length(f->self.pose.eye-v.definition.origin);
            valid(v.ticks<=f->physical && d<=RiverMill::visibility+.00001);
            return d;
        };
        auto nearest=distance(f->mill);
        if(others) {
            std::array<RiverMill::Definition,RiverMill::capacity> visible;
            visible[0]=f->mill.definition;
            f->otherMills.reserve(others);
            for(unsigned i=0;i<others;++i) {
                auto &v=f->otherMills.emplace_back(RiverMill::readView(r));
                valid(distance(v)+.00001>=nearest);
                visible[i+1]=v.definition;
            }
            RiverMill::validate({visible.data(),others+1});
        }
    }
    const auto station=header&~installationFlag;
    if(station) {
        f->station=stationIndex(station);
        valid(f->station>=0);
        auto &s=f->sample;
        s.steps=r.wide();s.running=flag(r);s.failed=flag(r);
        valid(!(s.running && s.failed));
        for(auto &x:s.values)x=r.real();
        f->readings=readingsFor(unsigned(f->station),s);
    }
    unsigned n=r.get();
    valid(n<=f->population && f->population && f->population<=capacity);
    if(!n) {
        valid(decoded.generation==stamp.generation && cache.frame->nearby->size()<=f->population);
        f->nearby=cache.frame->nearby;
    } else {
        std::vector<Player> nearby;
        std::set<Id> ids;
        while(n--) {
            nearby.push_back(player(r));
            valid(ids.insert(nearby.back().id).second);
        }
        f->nearby=std::make_shared<const std::vector<Player>>(std::move(nearby));
    }
    valid(std::ranges::any_of(*f->nearby,[&](const Player &p){return samePlayer(p,f->self);}));
    n=r.get();valid(n<=backlog);
    std::vector<Receipt> results;
    while(n--) {
        Receipt receipt{r.wide(),r.wide(),action(r),Verdict(r.get())};
        valid(unsigned(receipt.result)<=unsigned(Verdict::failed) && receipt.generation<=stamp.generation);
        results.push_back(receipt);
    }
    readPages(r,cache,f,decoder);
    link->deliver(std::move(f),results);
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
        valid(kind==hello && r.get()==protocol && r.get()==recipe && r.get()==seed &&
              r.wide()==AuthoredScene::installed().revision && r.wide()==MaterialScene::fingerprint() && r.rest.empty());
        c.link=host.open(delegate,wake);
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
    // Receipt overflow closes the channel even if a peer never confirms
    // its last image. A closed channel has no more results to deliver.
    if(c.link && c.link->closed){wire.close(peer);return;}
    if(!c.link || c.outstanding.serial) {
        if(Clock::now()-c.since>std::chrono::seconds(c.link?20:5))wire.close(peer);
        return;
    }
    auto batch=c.link->take();
    if(!batch.frame)return;
    auto &f=*batch.frame;
    Writer w;w.put(state);w.put(protocol);w.put(recipe);w.put(seed);
    w.wide(AuthoredScene::installed().revision);
    w.wide(MaterialScene::fingerprint());
    put(w,f.stamp);
    w.wide(f.tick);w.wide(f.physical);w.wide(f.debt);
    w.put(f.admin);w.put(f.population);put(w,f.self);
    bool workshop=f.workshop.visible || f.workshop.revision;
    w.put((f.station>=0?unsigned(stations[f.station].id):0) | (workshop?installationFlag:0));
    if(workshop)putWorkshop(w,f.workshop);
    w.put(f.objects.has_value());
    if(f.objects)MaterialScene::writeView(w,*f.objects);
    w.put(f.millCount | f.millIndex<<4 | f.millVisible<<7 | f.carryingWater<<8 |
          f.waterWaiting<<9 | unsigned(f.otherMills.size())<<10);
    if(f.millVisible) {
        w.put(f.millRevision);
        RiverMill::writeView(w,f.mill);
        for(auto &v:f.otherMills)RiverMill::writeView(w,v);
    }
    if(f.station>=0) {
        const auto &s=f.sample;
        w.wide(s.steps);w.put(s.running);w.put(s.failed);
        for(auto x:s.values)w.real(x);
    }
    // Zero means reuse the complete roster of the confirmed view. Even
    // one changed pose or visit sends a new complete neighbourhood.
    if(c.applied.generation==f.stamp.generation && c.roster &&
       std::ranges::equal(*c.roster,*f.nearby,samePlayer))w.put(0);
    else {
        w.put(unsigned(f.nearby->size()));
        for(auto &p:*f.nearby)put(w,p);
        c.roster=f.nearby;
    }
    w.put(unsigned(batch.receipts.size()));
    for(auto &receipt:batch.receipts) {
        w.wide(receipt.generation);w.wide(receipt.sequence);
        w.put(unsigned(receipt.action));w.put(unsigned(receipt.result));
    }
    // The manifest is complete even when a page has no patch. Omission
    // retires the visible page. Only bounded water bytes may survive.
    valid(f.regional);
    if(encodingRevision!=f.stamp.revision) {
        encoded.clear();
        encodingRevision=f.stamp.revision;
    }
    if(c.applied.generation!=f.stamp.generation) {
        c.sent.clear();
        c.applied={};
    }
    w.wide(c.applied.serial);
    w.real(f.fields.litres);
    w.wide(f.fields.clock);
    w.put(1+unsigned(bool(f.fields.water))+unsigned(f.fields.pages.size()));
    Manifest next;
    bool reused=true;
    size_t total=0;
    auto page=[&](unsigned key,const auto &source,auto encode) {
        auto before=c.sent.find(key);
        auto &dest=next[key];
        w.put(key);
        if(before!=c.sent.end() && before->second.source==source) {
            dest=before->second;
            w.put(0);
        } else {
            auto &record=encoded[key];
            if(record.source!=source) {
                record={source,std::make_shared<const save::Bytes>(encode())};
                ++images;
            }
            dest=record;
            View base;
            if(before!=c.sent.end())base=*before->second.bytes;
            else if(key==waterKey) {
                base=c.water.lookup(f.stamp);
                if(!base.empty())++returns;
            }
            auto patch=delta::encode(base,*dest.bytes);
            w.put(unsigned(patch.size()));
            w.data.insert(w.data.end(),patch.begin(),patch.end());
            reused=false;
        }
        total+=dest.bytes->size();
        valid(total<=WorldImage::limit);
    };
    page(rootKey,f.image,[&]{return f.image->encode();});
    if(f.fields.water)page(waterKey,f.fields.water,[&]{return f.image->encodeWater(*f.fields.water);});
    for(auto &[tile,clouds]:f.fields.pages)
        page(keyOf(tile),clouds,[&]{return WorldImage::encodeClouds(clouds);});
    if(reused && next.size()==c.sent.size())++reuses;
    c.water.advance(f.stamp,f.fields.water?next.at(waterKey).bytes:nullptr);
    c.sent=std::move(next);
    send(wire,peer,w);
    c.outstanding=f.stamp;c.since=Clock::now();
}
void Listener::service(unsigned timeoutMs) {
    if(!wake && !peers.empty())timeoutMs=std::min(timeoutMs,2u);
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

Remote::Remote(std::uint16_t port,Terrain &client)
    :thread([this,port,decoder=WorldBasis(client)]{run(port,decoder);}) {}
Remote::~Remote() {link->close();thread.join();}
void Remote::run(std::uint16_t port,const WorldBasis &decoder) {
    try {
        auto peer=wire.connect("127.0.0.1",port);
        Writer w;w.put(hello);w.put(protocol);w.put(recipe);w.put(decoder.seed);
        w.wide(AuthoredScene::installed().revision);w.wide(MaterialScene::fingerprint());send(wire,peer,w);
        Decoded cache;
        auto last=Clock::now();
        while(!link->closed) {
            for(auto &e:wire.poll(wake?50:2)) {
                if(e.kind==net::Event::disconnected) {
                    link->close(cache.frame?"Server disconnected":"Join refused. Check capacity, protocol, seed and object files.");
                    return;
                }
                if(e.kind==net::Event::frame) {
                    receiveState(link,e.bytes,decoder,cache);
                    last=Clock::now();
                }
            }
            if(Clock::now()-last>std::chrono::seconds(25))throw std::runtime_error("Server timeout");
            submit(wire,peer,link->drain());
        }
    } catch(const std::exception &e){link->close(e.what());}
}
} // namespace clearing::shared
