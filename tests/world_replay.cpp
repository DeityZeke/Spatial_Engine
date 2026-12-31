#include "terrain.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Western replay line "+std::to_string(at.line()));
}
void visit(unsigned seed) {
    Terrain t;
    Walker w;
    t.populate(true,true,seed);
    auto &u=*t.uplands;
    u.publish([](unsigned,auto){});
    auto &fork=*u.fork();
    fork.toggleBranch();
    fork.toggleGate();
    check(fork.release());
    for(int i=0;i<1800;++i)t.advance(true);
    u.retire();
    check(!u.live());
    for(unsigned i=0;i<Geology::westViews;++i) {
        t.visitWest(w,i);
        check(t.materialAt(w.eye)==Rock::air);
        auto before=t.world().checkpoint();
        t.projectCorners(t.prepare(w.eye));
        check(t.world().checkpoint()==before);
    }
    t.visitWest(w,7);
    t.projectCorners(t.prepare(w.eye));
    int lit=0,shaded=0;
    // A clear metre at eye height in the gallery can see either
    // daylight through the shaft or an intact limestone ceiling.
    for(int z=int(w.eye.z)-25;z<int(w.eye.z)+25;++z)for(int x=int(w.eye.x)-25;x<int(w.eye.x)+25;++x) {
        int y=int(w.eye.y);
        if(t.world().sample(x,y,z)!=Rock::air)continue;
        auto page=((x&127)>>3)+16*((z&127)>>3);
        int above=int(t.stencil[page*Terrain::stencilPage+(x&7)+8*(z&7)]>>24)+t.floorY();
        check((above<=y)==(t.world().surface(x,z)<=y));
        if(above<=y)++lit;
        else ++shaded;
    }
    check(lit && shaded);
    w.pitch=-1.47;
    check(t.target(w).has_value());
    t.excavate(w);
    check(t.world().count()==1);
    auto mass=t.world().inventory().mass;
    check(mass>0 && !t.projectCorners(t.prepare(w.eye)).empty());
    auto snapshot=t.checkpoint(w);
    Walker restored;
    auto r=Terrain::restore(snapshot,restored);
    check(snapshot==r.checkpoint(restored));
    check(r.world().regionSeed()==seed && r.world().inventory().mass==mass);
    check(r.uplands->connected() && !u.live());
    r.uplands->admit(r.world());
    for(unsigned i=0;i<2700;++i) {
        t.advance(true);
        r.advance(true);
    }
    check(t.checkpoint(w)==r.checkpoint(restored));
    check(fork.state().side.kg>1.e4);
    r.replace(restored);
    check(!r.world().count() && !r.world().inventory().mass);
    std::cout<<seed<<','<<lit<<','<<shaded<<','<<mass<<','<<snapshot.size()<<','
             <<fork.state().side.kg<<','<<records::checksum(snapshot)<<'\n';
}
}
int main() {
    std::cout<<"region_seed,sky_columns,roof_columns,stock_kg,save_B,side_kg_75s,checksum\n";
    for(auto seed:{3701u,7793u,9187u})visit(seed);
}
