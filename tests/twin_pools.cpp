#include "../examples/twin_pools.hpp"
#include <source_location>
#include <string>
using namespace twins;

namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("twin pools "+std::to_string(at.line()));
}
template<class F> void reject(F f) {
    try{f();}catch(const std::invalid_argument &){return;}
    check(false);
}
void audit(const TerrainWater &w) {
    auto b=w.balance();
    double sum=b.supply;
    for(unsigned i=0;i<w.size();++i){
        double h=w.level(i)-w.floor(i);
        check(h>=0);
        sum+=1000*h;
    }
    for(auto f:w.flights()){
        check(f.height()>w.level(f.to));
        sum+=1000*f.m3;
    }
    check(!b.collected && std::abs(sum-14000)<1e-6 && std::abs(b.jouleError)<.001);
    check(std::abs(b.supply+b.source+b.receiver+b.reach+b.lower+b.outlet+b.flight-14000)<1e-6);
}
double discharge(double north,double south,bool other=false) {
    Geology g;
    TerrainWater w(g,site);
    check(w.capacityKg()==14000 && w.lip()==51);
    if(north)check(w.transfer(w.command(),north));
    if(south)check(w.transfer(w.command(),south,Port::receiver));
    for(int n=0;n<90;n++)w.advance();
    check(!w.active() && w.balance().source==north && w.balance().receiver==south);
    check(w.edit(g,g.revision(),other?bypass:mainCut,false));
    double q=0;
    for(int n=1;n<=3600;n++) {
        w.advance();
        if(n==360)q=w.balance().intoReceiverM3s;
        if(n%30==0)audit(w);
    }
    // Independent W1 oracle, both terraces and one newly opened sill.
    auto joined=Terrace::inspect(g,292,266);
    check(joined.result==Terrace::Result::closed && joined.interior.size()==15);
    SettledBasin basin(joined.interior);
    Liquid parcel{north+south,0};basin.pour(parcel);
    check(!parcel.kg);
    for(auto box:joined.interior)check(std::abs(w.level(index(int(box.lo.x),int(box.lo.z)))-basin.level())<.001);
    check(!w.active());
    return q;
}
void residency() {
    Geology g;
    TerrainWater w(g,site);
    check(w.edit(g,g.revision(),landing,false));
    check(w.transfer(0,6000) && w.edit(g,g.revision(),mainCut,false));
    for(int i=0;i<30;i++)w.advance();
    auto image=w.checkpoint(g);
    check(w.balance().flight>200);
    auto control=w;
    for(int i=0;i<720;i++)control.advance();
    for(unsigned start:{0u,1u})for(unsigned first:{0u,1u}){
        auto owner=Geology::restore(g.checkpoint());
        auto local=TerrainWater::restore(image,owner);
        std::array<save::Bytes,2> parts;
        parts[start]=local.unload(start);
        check(!local.ready());
        reject([&]{local.advance();});
        reject([&]{local.checkpoint(owner);});
        reject([&]{local.balance();});
        reject([&]{local.unload(start);});
        auto i=start?index(291,267):index(292,266);
        reject([&]{local.level(i);});
        check(!local.edit(owner,owner.revision(),mainCut,true) && !local.transfer(local.command(),-5));
        check(owner.checkpoint()==g.checkpoint());
        parts[1-start]=local.unload(1-start);
        auto bad=parts[first];bad.back()^=1;
        auto old=w;old.advance();
        check(!local.reload(bad) && !local.reload(old.unload(first)));
        check(local.reload(parts[first]) && !local.reload(parts[first]) && !local.ready());
        check(local.reload(parts[1-first]) && !local.reload(parts[1-first]));
        check(local.checkpoint(owner)==image);
        for(int i=0;i<720;i++)local.advance();
        audit(local);
        check(local.checkpoint(owner)==control.checkpoint(g));
    }
}
void closure() {
    Geology g;
    TerrainWater w(g,site);
    check(w.transfer(0,6000) && w.transfer(1,8000,Port::receiver));
    check(w.edit(g,g.revision(),mainCut,false));
    for(int n=0;n<60;n++)w.advance();
    auto before=w.checkpoint(g),terrain=g.checkpoint();
    // Total geometric room elsewhere cannot be spent through a full
    // local neighbourhood. Keep both the occupied cut and its stock.
    check(!w.edit(g,g.revision(),mainCut,true) && before==w.checkpoint(g) && terrain==g.checkpoint());
    check(w.transfer(2,-8000,Port::receiver));
    check(w.edit(g,g.revision(),mainCut,true));
    double m=w.balance().source;
    for(int n=0;n<180;n++)w.advance();
    check(std::abs(w.balance().source-m)<1e-6);
    check(w.edit(g,g.revision(),bypass,false));
    for(int n=0;n<360;n++)w.advance();
    check(w.balance().source<m-500);
    audit(w);
    auto invalid=site;invalid.receiver->splitZ=268;
    reject([&]{TerrainWater trial(g,invalid);});
}
}
int main() {
    auto free=discharge(6000,0);
    check(free>.15 && discharge(6000,4000)<free*.6);
    check(std::abs(discharge(6000,8000))<1e-6 && discharge(0,8000)<-.15);
    check(discharge(6000,0,true)>.15);
    residency();
    closure();
}
