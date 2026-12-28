#include "terrain.hpp"
#include <source_location>
#include <string>
using namespace clearing;

namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("terrain view test at "+std::to_string(at.line()));
}
// Replay the exact partial upload spans on a different buffer, then
// compare every physical word to a separately admitted full window.
void streaming() {
    Terrain t;
    std::vector<uint32_t> published(Terrain::slots*Terrain::pageWords);
    auto publish=[&](Vec eye){
        size_t bytes=0;
        for(unsigned id:t.prepare(eye)) t.page(id).ranges([&](unsigned offset,auto words){
            check(offset+words.size()<=Terrain::pageWords);
            bytes+=words.size_bytes();
            std::copy(words.begin(),words.end(),published.begin()+id*Terrain::pageWords+offset);
        });
        for(unsigned id=0;id<Terrain::slots;id++) {
            auto &p=t.page(id);
            check(std::equal(p.words.begin(),p.words.end(),published.begin()+id*Terrain::pageWords));
            check(p.low==t.floorY() && p.low<=eye.y-64 && p.low+Terrain::height>=eye.y+64);
            for(int y=p.low;y<p.low+Terrain::height;y+=13)
                check(t.resident({p.x,y,p.z})==t.world().sample(p.x,y,p.z));
        }
        return bytes;
    };
    check(publish({0,0,0})==published.size()*4);
    check(publish({0,32,0})==Terrain::slots*Terrain::slabWords*4);
    check(publish({0,31,0})==0);
    check(publish({0,-1,0})==Terrain::slots*Terrain::slabWords*4);
    for(Vec eye:{Vec{8,-59,-8},{17,-178,15},{-20,-337,-8},{8,-239,3},{107,72,64},{0,550,0}}) {
        publish(eye);
        Terrain fresh;
        fresh.prepare({eye.x,double(t.floorY()+96),eye.z});
        for(unsigned i=0;i<Terrain::slots;i++)check(t.page(i).words==fresh.page(i).words);
    }
    Walker w;
    t.visit(w,7);
    check(t.exact && t.inspectRim(w));
    auto rim=t.target(w);
    check(rim && rim->cell==Terrain::Cell{-206,52,-15});
    t.excavate(w);
    check(Terrace::inspect(t.world(),-211,-16).result==Terrace::Result::lower);
    Walker restored;
    auto again=Terrain::restore(t.checkpoint(w),restored);
    check(again.inspectRim(restored));
    again.visit(restored,8);
    check(!again.exact);
    t.replace(w);
    check(Terrace::inspect(t.world(),-211,-16).interior.size()==12);
    t.visit(w,4);publish(w.eye);
    auto c=t.target(w).value().cell;
    t.excavate(w);
    check(t.resident(c)==Rock::unknown);
    check(publish(w.eye)==Terrain::slabWords*4 && t.resident(c)==Rock::air);
    t.replace(w);
    check(publish(w.eye)==Terrain::slabWords*4 && t.resident(c)==Rock::copper);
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
    streaming();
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
