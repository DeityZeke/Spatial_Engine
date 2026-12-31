#include "terrain.hpp"
#include "evidence.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using spatial::Channel;
using spatial::EvidenceLine;
using spatial::Geology;
using Bed=std::vector<double>;
template<class T> using Slot=spatial::EvidenceSlot<T,Channel::geometry>;
namespace gully=terrain_air_site;

void check(bool ok,std::source_location loc=std::source_location::current()){
    if(!ok)throw std::runtime_error("evidence_replay.cpp "+std::to_string(loc.line()));
}

// The two derived predicates read different providers. Terrain owns both
// immediate physical changes. Only their geometry observations are lazy.
Bed beds(const Terrain &t){
    auto &flow=*t.liquid();
    auto b=flow.site();
    Bed result;
    for(unsigned i=0;i<flow.size();++i) {
        int x=b.x+int(i%b.width),z=b.z+int(i/b.width);
        check(flow.floor(i)==t.world().surface(x,z));
        result.push_back(flow.floor(i));
    }
    return result;
}
bool vent(const Terrain &t){
    auto p=gully::aim;
    bool open=t.windField()->velocity(p).has_value();
    check(open==(t.materialAt(p)==Rock::air));
    return open;
}
void replay(const char *name,const save::Bytes &bytes){
    Walker w;
    auto t=Terrain::restore(bytes,w);
    t.visit(w,14);
    t.pump(19000);
    t.visit(w,18);
    auto &journal=t.world().journal();
    auto b=t.liquid()->site();
    EvidenceLine line;
    // Use whole columns. A newly removed roof can affect the first bed
    // or expose outside pressure far above the queried height.
    Slot<Bed> river(Geology::terrain,{{double(b.x),-384,double(b.z)},
                      {double(b.x)+b.width,561,double(b.z)+b.depth}});
    Slot<bool> roof(Geology::terrain,{gully::bounds.lo-Vec{1,0,1},
                      {gully::bounds.hi.x+1,561,gully::bounds.hi.z+1}});
    auto before=river.publish(river.request(line,journal),line,journal,beds(t));
    auto closed=roof.publish(roof.request(line,journal),line,journal,vent(t));
    check(before && closed && !*closed);
    auto stale=river.request(line,journal);
    auto remote=roof.request(line,journal);
    t.visit(w,14);
    t.earthworks(w,reach::Plan::channel);
    auto after=beds(t);
    check(*before!=after && !river.lookup(line,journal));
    check(!river.publish(stale,line,journal,*before));
    check(roof.lookup(line,journal)==closed);
    check(roof.publish(remote,line,journal,*closed) && !vent(t));
    auto valid=river.publish(river.request(line,journal),line,journal,after);
    t.visit(w,18);
    auto pending=roof.request(line,journal);
    t.excavate(w);
    check(vent(t) && !roof.lookup(line,journal));
    check(!roof.publish(pending,line,journal,false));
    check(river.lookup(line,journal)==valid && beds(t)==after);
    auto open=roof.publish(roof.request(line,journal),line,journal,vent(t));
    auto head=journal.revision();
    t.lantern=gully::aim;
    t.replace(w);
    check(journal.revision()==head && roof.lookup(line,journal)==open && *open);
    t.lantern.reset();
    t.replace(w);
    check(!vent(t) && !roof.lookup(line,journal) && *open);
    check(river.lookup(line,journal)==valid);
    auto old=roof.request(line,journal);
    auto record=t.checkpoint(w);
    auto restored=Terrain::restore(record,w);
    EvidenceLine fresh;
    auto &current=restored.world().journal();
    check(current.revision()==journal.revision());
    check(!river.lookup(fresh,current) && !roof.publish(old,fresh,current,false));
    check(beds(restored)==*valid && !vent(restored));
    auto retained=river.publish(river.request(fresh,current),fresh,current,beds(restored));
    restored.visit(w,4);
    auto start=current.revision();
    for(unsigned i=0;i<=spatial::Journal::capacity;++i){
        restored.excavate(w);
        restored.replace(w);
    }
    check(current.revision()-start>spatial::Journal::capacity);
    check(!river.lookup(fresh,current) && beds(restored)==*retained);
    std::cout<<name<<" beds "<<after.size()<<" changed ";
    int changes=0;
    for(unsigned i=0;i<after.size();++i)changes+=after[i]!=before->at(i);
    std::cout<<changes<<" skipped revisions "<<current.revision()-start<<'\n';
}
}
int main(int argc,char **argv){
    Terrain t;
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    Walker w;
    t.visit(w,4);
    replay("fresh",t.checkpoint(w));
    for(int i=1;i<argc;++i)replay(argv[i],save::read(argv[i]));
}
