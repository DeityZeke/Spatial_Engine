#include "terrain.hpp"
#include <source_location>
#include <string>
using namespace clearing;

namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("terrain view test at "+std::to_string(at.line()));
}
void compare(Terrain &t,Vec eye) {
    t.prepare(eye);
    int x=int(std::floor(eye.x/8))*8,z=int(std::floor(eye.z/8))*8;
    for(int i=-64;i<64;i+=3) for(int j=-64;j<64;j+=5) {
        for(int y=t.floorY();y<t.floorY()+192;y+=7)
            check(t.resident({x+i,y,z+j})==t.world().sample(x+i,y,z+j));
    }
    check(t.resident({x+64,int(eye.y),z})==Rock::unknown);
    check(t.resident({x,t.floorY()+192,z})==Rock::unknown);
}
}
int main() {
    Terrain t;
    check(t.prepare({0,53,0}).size()==256);
    check(t.prepare({.3,46,4}).empty());
    check(t.prepare({8,45,0}).size()==16);
    check(t.prepare({8,96,0}).size()==256);
    compare(t,{-7.1,53,-8.2});
    compare(t,{-1999.1,-350,1999.1});
    Walker w;
    for(int mark:{1,2,3,6,4}) {
        t.visit(w,mark);
        check(t.world().sample(int(std::floor(w.eye.x)),int(std::floor(w.eye.y)),
                               int(std::floor(w.eye.z)))==Rock::air);
    }
    compare(t,w.eye);
    auto hit=t.target(w);
    check(hit && hit->kind==Rock::copper && hit->metres==3.5);
    auto a=hit->cell;
    t.excavate(w);
    check(t.prepare(w.eye).size()==1 && t.resident(a)==Rock::air);
    auto b=t.target(w);
    check(b && b->metres>hit->metres);
    auto mass=t.world().inventory().mass;
    t.excavate(w);
    check(mass>0 && t.world().inventory().mass>mass && t.world().count()==2);
    auto bytes=t.checkpoint(w);
    t.visit(w,6);
    compare(t,w.eye);
    check(t.resident(a)==Rock::unknown);
    t.visit(w,4);
    compare(t,w.eye);
    check(t.resident(a)==Rock::air && t.resident(b->cell)==Rock::air);
    Walker loaded;
    auto second=Terrain::restore(bytes,loaded);
    check(second.checkpoint(loaded)==bytes && second.prepare(loaded.eye).size()==256);
    second.replace(loaded);
    check(second.prepare(loaded.eye).size()==1 && second.resident(b->cell)==b->kind);
    check(second.world().inventory().mass==mass);
    second.move(loaded,1,0,0,4);
    second.replace(loaded);
    check(second.world().count()==1);
    second.move(loaded,-1,0,0,3);
    second.replace(loaded);
    check(!second.world().count() && second.prepare(loaded.eye).size()==1);
    check(second.resident(a)==Rock::copper);
    second.move(loaded,1,0,0,20);
    check(loaded.eye.z<a[2]);
    second.toggleSection(loaded);
    second.move(loaded,1,0,0,1);
    auto selected=second.target(loaded);
    check(second.section && selected && selected->kind==Rock::copper);
    second.excavate(loaded);
    check(!second.world().count());
    auto slice=second.checkpoint(loaded);
    second=Terrain::restore(slice,loaded);
    check(second.section);
    second.toggleSection(loaded);
    check(loaded.eye.y>53.5 && !second.section);
    auto prior=second.checkpoint(loaded);
    auto reject=[&](const save::Bytes &data) {
        bool bad=false;
        try {second=Terrain::restore(data,loaded);} catch(const std::invalid_argument &) {bad=true;}
        check(bad && second.checkpoint(loaded)==prior);
    };
    bytes.back()^=1;
    reject(bytes);
    // Corrupt only the cut order, then re-seal the outer payload.
    records::Writer forged;
    forged.data.assign(bytes.begin(),bytes.end()-4);
    forged.data[52]^=1;
    records::seal(forged);
    reject(forged.data);
}
