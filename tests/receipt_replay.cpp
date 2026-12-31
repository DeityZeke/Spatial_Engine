#include "terrain.hpp"
#include "mutable_stock.hpp"
#include "sculpt_oak.hpp"
#include "yard.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace clearing::inspection;
namespace hot=terrain_trial::hot;
namespace fs=std::filesystem;
using Bytes=save::Bytes;
constexpr unsigned tree=4,budget=yardWords(true);
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("receipt_replay.cpp "+std::to_string(p.line()));
}
void invalid(auto f) {
    try {f();}catch(const std::invalid_argument &){return;}
    check(false);
}
void near(double a,double b,std::source_location p=std::source_location::current()) {
    check(std::abs(a-b)<1.e-9*(1.+std::abs(b)),p);
}
struct Source {
    Terrain::Cell cell;
    Rock material;
    SolidOwner cold;
    Vec origin() const {return {double(cell[0]),double(cell[1]),double(cell[2])};}
    explicit Source(Terrain &t,Walker &w) {
        t.visit(w,4);
        auto hit=t.target(w);
        check(hit && hit->kind==Rock::copper);
        cell=hit->cell;material=hit->kind;
        t.excavate(w);
        cold=t.world().parcel(cell[0],cell[1],cell[2]);
        check(cold && t.world().count()==1 && t.materialAt(origin()+Vec{.5,.5,.5})==Rock::air);
    }
};

// The yard stores the one immutable assembly. This single-writer trial
// routes its exclusive use by placement, packet identity and generation.
// An escrowed packet is excluded from the originating tree's loose pool.
enum class Holder : unsigned { yard,survey,consumer };
struct Shipment {
    Revision generation=1;
    DomainId id;
    Holder holder=Holder::yard;
    explicit Shipment(const TimberBalance &balance):id(balance.packet?balance.packet->highWater():0) {}
    bool move(Holder from,Holder to,Revision expected,DomainId packet,bool filled) {
        if(!id || id!=packet || from!=holder || expected!=generation || from==to ||
           (filled && to==Holder::survey))return false;
        holder=to;++generation;
        return true;
    }
};
struct Host {
    Terrain t;
    Walker w;
    SolidOwner hotRock;
    bool returned=false;
    Shipment wood;
    bool move(Holder from,Holder to,Revision expected,DomainId packet) {
        return wood.move(from,to,expected,packet,returned);
    }
    bool unpack(Store &store,const Library &lib,const Damage &shape,Revision expected) {
        auto q=store.timber(tree);
        if(wood.holder!=Holder::yard || !q.packet || wood.id!=q.packet->highWater() ||
           wood.generation!=expected)return false;
        store.transfer(lib,tree,q.revision,WoodEdit::togglePacket,shape,shape,budget);
        wood.id=0;
        ++wood.generation;
        return true;
    }
    Inventory copper(bool atSite) const {
        return atSite==returned?hotRock->solid().inventory():Inventory{};
    }
    bool replace(const Source &source) {
        if(returned || wood.holder==Holder::survey)return false;
        auto next=t;
        next.replace(w);
        if(next.world().count() || next.materialAt(source.origin()+Vec{.5,.5,.5})!=source.material)return false;
        t=std::move(next);
        returned=true;
        return true;
    }
    // Thermal state replaces the immutable parcel's 12 C accounting.
    // Once returned, the same assembly supplies temperatures in place.
    std::optional<double> temperature(const Source &source,Vec p) const {
        if(!returned || t.materialAt(p)!=source.material)return {};
        auto &body=hotRock->solid().body;
        auto sample=body.worldSample(p-source.origin());
        if(!sample)return {};
        return body.degrees(sample->value);
    }
    bool packetHit(const Source &source,const TimberBalance &q) const {
        if(wood.holder!=Holder::survey)return false;
        check(!returned && q.packet && q.packet->highWater()==wood.id);
        Vec p=source.origin();
        auto item=std::make_shared<Obstacles>(q.packet->solid().scene);
        ObstacleField placement;
        placement.place(item,Rigid{p+Vec{.375,0,.5}},wood.id);
        auto r=placement.first(p+Vec{.5,.0625,.125},{0,0,1},.75);
        return r.complete && r.closestKnown && r.closestKnown->metres==.375 && r.closestKnown->domain==wood.id;
    }
    Bytes save(const Source &source,const TimberBalance &q) const {
        check(wood.id==(q.packet?q.packet->highWater():0));
        auto terrain=t.checkpoint(w);
        auto assembly=MaterialCheckpoint{*hotRock,t.world().revision(),hot::origin(source.cell,t.world().seed())}.encode();
        records::Writer out;
        out.put(tree);out.wide(q.revision);out.wide(wood.id);out.wide(wood.generation);
        out.put(unsigned(wood.holder));out.put(returned);
        out.put(unsigned(terrain.size()));
        out.data.insert(out.data.end(),terrain.begin(),terrain.end());
        out.data.insert(out.data.end(),assembly.begin(),assembly.end());
        records::seal(out);
        return std::move(out.data);
    }
    static Host restore(const Bytes &bytes,const Source &s,const TimberBalance &q,Revision expected) {
        using records::valid;
        auto r=records::openChecked(bytes);
        valid(r.get()==tree && r.wide()==q.revision && r.wide()==(q.packet?q.packet->highWater():0));
        Shipment claim(q);
        claim.generation=r.wide();
        auto place=r.get(),site=r.get();
        valid(claim.generation==expected && place<=unsigned(Holder::consumer) && site<=1 &&
              (claim.id || place==unsigned(Holder::yard)) &&
              !(site && place==unsigned(Holder::survey)));
        claim.holder=Holder(place);
        Walker w{};
        auto t=Terrain::restore(r.take(r.get()),w);
        auto p=s.origin()+Vec{.5,.5,.5};
        auto key=s.cold->highWater();
        valid(t.world().revision()==key+site && t.world().count()==1-site &&
              t.materialAt(p)==(site?s.material:Rock::air));
        if(!site) {
            auto prior=t.world().parcel(s.cell[0],s.cell[1],s.cell[2]);
            valid(prior && prior->highWater()==key);
        }
        auto piece=hot::restore(r.rest,t.world().revision(),key,s.cold->definitions().front(),s.cell,t.world().seed());
        return {std::move(t),w,std::move(piece),bool(site),claim};
    }
};
void audit(const Host &h,const Source &s,const TimberBalance &q,const Inventory &initial,double removed) {
    auto piece=q.packet->solid().inventory();
    check(q.packet->highWater()==h.wood.id && piece.mass==.375 && piece.energy==6750.);
    near(q.pooled.volume+piece.volume,removed);
    near(q.pooled.mass+piece.mass,removed*384.);
    for(auto k:{&Inventory::volume,&Inventory::mass,&Inventory::capacity,&Inventory::energy})
        near(q.retained.*k+q.pooled.*k+piece.*k,initial.*k);
    auto hot=h.hotRock->solid().inventory(),cold=s.cold->solid().inventory();
    check(h.hotRock->highWater()==s.cold->highWater() && h.hotRock->budget().balanced());
    near(cold.mass,3300.);near(hot.mass,cold.mass);near(hot.energy,cold.energy+2000000.);
    auto &body=h.hotRock->solid().body;
    check(body.field().regions.size()==8);
    for(int i=0;i<8;++i) {
        Vec local{.25+.5*(i%2),.25+.5*(i/2%2),.25+.5*(i/4)};
        double expected=12.+(i?0.:16000000./(3300.*700.));
        near(body.degrees(body.worldSample(local)->value),expected);
        auto at=h.temperature(s,s.origin()+local);
        check(bool(at)==h.returned);
        if(at)near(*at,expected);
    }
    auto stock=h.copper(false),site=h.copper(true);
    near(stock.mass,h.t.world().inventory().mass);
    near(site.volume+stock.volume,1.);
    near(site.mass+stock.mass,cold.mass);
    near(site.energy+stock.energy,cold.energy+2000000.);
    near(h.t.world().inventory().mass,h.returned?0.:cold.mass);
    check(h.packetHit(s,q)==(h.wood.holder==Holder::survey));
}

void replay(const char *name,const Bytes &base,const Library &lib,const Damage &round,fs::path dir) {
    check(fs::create_directory(dir));
    Store yard(dir);
    yard.trackTimber(lib);
    check(yard.load(lib,tree).empty());
    auto initial=yard.timber(tree).retained;
    yard.transfer(lib,tree,0,WoodEdit::carve,{},round,budget);
    yard.transfer(lib,tree,1,WoodEdit::togglePacket,round,round,budget);
    auto q=yard.timber(tree);
    check(bool(q.packet));
    auto id=q.packet->highWater();
    Walker w{};
    auto t=Terrain::restore(base,w);
    check(t.checkpoint(w)==base && t.paused);
    Source s(t,w);
    Host h{std::move(t),w,hot::heated(*s.cold,2000000),false,Shipment(q)};
    auto removed=lib.removedVolume(round);
    audit(h,s,q,initial,removed);
    check(h.move(Holder::yard,Holder::survey,1,id));
    auto inSocket=h.save(s,q);
    check(!h.replace(s) && inSocket==h.save(s,q));
    Store resumed(dir);
    resumed.trackTimber(lib);
    check(resumed.load(lib,tree)==round);
    q=resumed.timber(tree);
    // Rebuild the qualification data from the original survey capture.
    // No mutable receipt or packet from the first session is required.
    Walker again{};
    auto previous=Terrain::restore(base,again);
    Source witness(previous,again);
    h=Host::restore(inSocket,witness,q,2);
    check(inSocket==h.save(s,q));
    audit(h,s,q,initial,removed);
    check(h.move(Holder::survey,Holder::consumer,2,id));
    auto taken=h.save(s,q);
    check(!h.unpack(resumed,lib,round,3));
    h=Host::restore(taken,witness,q,3);
    invalid([&]{(void)Host::restore(inSocket,s,q,3);});
    check(!h.move(Holder::survey,Holder::yard,2,id));
    check(!h.move(Holder::consumer,Holder::yard,3,id+1));
    bool blocked=false;
    try {resumed.transfer(lib,tree,q.revision,WoodEdit::returnAll,round,{},budget);}
    catch(const std::runtime_error &){blocked=true;}
    check(blocked && !resumed.writes && resumed.load(lib,tree)==round && h.save(s,q)==taken);
    check(h.replace(s));
    auto filled=h.save(s,q);
    h=Host::restore(filled,witness,q,3);
    audit(h,s,q,initial,removed);
    check(!h.replace(s) && !h.move(Holder::consumer,Holder::survey,3,id));
    check(h.save(s,q)==filled);
    check(h.move(Holder::consumer,Holder::yard,3,id));
    check(!h.move(Holder::consumer,Holder::yard,3,id));
    check(!h.unpack(resumed,lib,round,3) && h.unpack(resumed,lib,round,4));
    check(!h.unpack(resumed,lib,round,5));
    check(!resumed.timber(tree).packet);
    near(resumed.timber(tree).pooled.volume,removed);
    invalid([&]{(void)Host::restore(filled,witness,resumed.timber(tree),3);});
    resumed.transfer(lib,tree,3,WoodEdit::returnAll,round,{},budget);
    check(resumed.load(lib,tree).empty() && resumed.timber(tree).revision==4);
    near(resumed.timber(tree).retained.mass,initial.mass);
    check(!resumed.timber(tree).pooled.mass);
    auto final=h.save(s,resumed.timber(tree));
    Store finished(dir);
    finished.trackTimber(lib);
    check(finished.load(lib,tree).empty() && finished.timber(tree).revision==4);
    h=Host::restore(final,witness,finished.timber(tree),5);
    check(h.save(s,resumed.timber(tree))==final && !h.wood.id && h.returned);
    near(h.temperature(s,s.origin()+Vec{.25,.25,.25}).value(),12.+16000000./(3300.*700.));
    near(h.temperature(s,s.origin()+Vec{.75,.75,.75}).value(),12.);
    check(!h.copper(false).mass);
    near(h.copper(true).energy,3300.*700.*12.+2000000.);
    check(!h.move(Holder::yard,Holder::consumer,5,id));
    check(h.t.world().count()==0 && h.t.materialAt(s.origin()+Vec{.5,.5,.5})==Rock::copper);
    std::cout<<name<<" socket="<<s.cell[0]<<','<<s.cell[1]<<','<<s.cell[2]
             <<" hot_C="<<h.temperature(s,s.origin()+Vec{.25,.25,.25}).value()
             <<" oak_kg="<<removed*384.<<" paired_B="<<filled.size()<<'\n';
    check(fs::remove(dir/"4.yard") && fs::remove(dir));
}
}
int main(int argc,char **argv) {
    auto a=woodcraft::oldOak();
    Library lib(a,true);
    double reach=3.;
    auto front=lib.pick({},{.005,.63,1},{0,0,-1},reach);
    check(front.has_value());
    auto round=lib.scoop({},*front,12);
    check(!round.empty());
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visit(w,4);t.paused=true;
    auto path=fs::temp_directory_path()/("survey-receipt-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    replay("generated",t.checkpoint(w),lib,round,path);
    for(int i=1;i<argc;++i)replay(argv[i],save::read(argv[i]),lib,round,path);
}
