#include "terrain.hpp"
#include "../examples/twin_pools.hpp"
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
namespace fs=std::filesystem;
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("participant replay line "+std::to_string(p.line()));
}

struct Interrupted {};
void interrupt(save::Boundary phase) {
    if(phase==save::Boundary::flushed)throw Interrupted{};
}
struct Slot {
    fs::path dir=fs::temp_directory_path()/("watershed-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::path file=dir/"part";
    Slot() {check(fs::create_directory(dir));}
    ~Slot(){
        std::error_code ec;
        fs::remove(file,ec);
        fs::remove(dir,ec);
    }
};
void replay(const save::Bytes &start) {
    Walker camera;
    auto t=Terrain::restore(start,camera);
    check(!t.liquid() && t.checkpoint(camera)==start);
    t.visit(camera,13);
    auto target=t.target(camera);
    check(target && target->cell==twins::landing);
    t.excavate(camera);
    t.visit(camera,11);
    target=t.target(camera);
    check(target && target->cell==twins::mainCut);
    t.pump(6000);
    t.excavate(camera);
    for(int i=0;i<30;++i)t.advance(true);
    auto saved=t.checkpoint(camera);
    auto &g=t.world();
    auto image=t.liquid()->checkpoint(g);
    auto mass=t.liquid()->balance().flight;
    check(mass>200);
    auto stale=*t.liquid();
    stale.advance();
    for(int i=0;i<180;++i)t.advance(true);
    auto final=t.liquid()->checkpoint(g);

    Slot slot;
    for(unsigned startPart:{0u,1u})for(unsigned first:{0u,1u}) {
        Walker w;
        auto world=Terrain::restore(saved,w);
        auto &owner=world.world();
        auto liquid=*world.liquid();
        std::array<save::Bytes,2> packets;
        for(auto id:{startPart,1-startPart})packets[id]=liquid.unload(id);
        auto previous=stale;
        auto obsolete=previous.unload(first);
        save::publish(slot.file,obsolete);
        try {save::publish(slot.file,packets[first],interrupt);check(false);}
        catch(const Interrupted &) {}
        auto old=save::read(slot.file);
        check(old==obsolete && !liquid.reload(old));
        auto damaged=packets[first];
        damaged.back()^=1;
        check(!liquid.reload(damaged));
        for(auto id:{first,1-first}) {
            if(id!=first) {
                // Interruption between arrivals must leave the first packet a duplicate.
                try {save::publish(slot.file,packets[id],interrupt);check(false);}
                catch(const Interrupted &) {}
                check(!liquid.reload(save::read(slot.file)) && !liquid.ready());
            }
            save::publish(slot.file,packets[id]);
            check(liquid.reload(save::read(slot.file)) && !liquid.reload(packets[id]));
            if(id==first) {
                check(!liquid.ready());
                try {liquid.advance();check(false);}catch(const std::invalid_argument &) {}
                try {liquid.checkpoint(owner);check(false);}catch(const std::invalid_argument &) {}
            }
        }
        check(liquid.ready() && liquid.checkpoint(owner)==image);
        check(liquid.balance().flight==mass);
        for(int i=0;i<180;i++) {
            liquid.advance();
            world.advance(true);
            check(liquid.checkpoint(owner)==world.liquid()->checkpoint(owner));
            auto b=liquid.balance();
            double water=b.supply+b.source+b.receiver+b.reach+b.lower+b.outlet+b.flight;
            check(std::abs(water-14000)<1.e-6 && std::abs(b.jouleError)<.001);
        }
        check(liquid.checkpoint(owner)==final && world.checkpoint(w)==t.checkpoint(camera));
        if(!startPart && !first)
            std::cout<<start.size()<<" B survey, "<<mass<<" kg falling, "<<packets[0].size()
                     <<" + "<<packets[1].size()<<" B, final flight "<<liquid.balance().flight<<" kg\n";
    }
}
}
int main(int argc,char **argv) try {
    Terrain terrain;
    Walker w;
    terrain.populate(true,true,3701,true,Uplands::Recipe::wild);
    terrain.visit(w,14);
    terrain.paused=true;
    replay(terrain.checkpoint(w));
    for(int i=1;i<argc;i++)replay(save::read(argv[i]));
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
