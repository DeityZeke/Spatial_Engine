#include "sx_evidence.hpp"
#include "activity_mask.hpp"
#include "watershed.hpp"
#include <future>
#include <iostream>
#include <random>
#include <source_location>

namespace {
using namespace sx;
void check(bool valid,std::source_location at=std::source_location::current()) {
    if(!valid)throw std::runtime_error("evidence line "+std::to_string(at.line()));
}
void cache() {
    EvidenceLine line;
    Geology g;
    int z=int(g.ore().z);
    Patch p{0,53,z};
    Slot slot(Geology::terrain,p.bounds());
    auto get=[&]{
        auto t=slot.request(line,g.journal());
        return slot.publish(t,line,g.journal(),prepare(g,p));
    };
    auto old=get();
    check((old->copper&1) && old->known==~UINT64_C(0));
    check(g.dig(23,-201,0));
    check(slot.lookup(line,g.journal())==old);
    auto cut=g;
    auto worker=[&](auto ticket){
        return std::async(std::launch::async,[&,ticket,old]{
            auto proof=prepare(cut,p);
            check(*old==proof);
            return std::pair{ticket,proof};
        });
    };
    auto first=worker(slot.request(line,g.journal()));
    auto second=worker(slot.request(line,g.journal()));
    auto [t,a]=first.get();
    check(!slot.publish(t,line,g.journal(),a)); // superseded
    check(g.dig(0,53,z));
    auto [u,b]=second.get();
    check(!slot.publish(u,line,g.journal(),b)); // intervening change
    check(!slot.lookup(line,g.journal()));
    check(!(get()->solid&1) && (old->solid&1));
    auto evicted=slot.request(line,g.journal());
    slot.discard();
    check(!slot.publish(evicted,line,g.journal(),a));
    check(!slot.lookup(line,g.journal()));
    get();
    g=Geology::restore(g.checkpoint());
    line=EvidenceLine{};
    check(!slot.lookup(line,g.journal())); // same revision, new history
    get();
    check(g.replace(0,53,z) && !slot.lookup(line,g.journal()));
    check(*get()==*old);
    for(unsigned i=0;i<=Journal::capacity;++i)check(g.dig(40+i,-201,0));
    check(!slot.lookup(line,g.journal())); // even remote churn expires the cursor
    auto edge=prepare(g,{1999,600,0});
    check(edge.known==UINT64_C(0x1111111111111111) && !edge.solid);
    auto prior=g.checkpoint();
    for(int y:{-386,-202,53,512})for(int x:{-2001,0,1998}) {
        auto result=prepare(g,{x,y,z});
        for(int i=0;i<64;++i) {
            auto r=g.sample(x+i%4,y+i/4%4,z+i/16);
            check(bool(result.known>>i&1)==(r!=Rock::unknown));
            check(bool(result.solid>>i&1)==Geology::solid(r));
            check(bool(result.copper>>i&1)==(r==Rock::copper));
        }
    }
    check(g.checkpoint()==prior);
}
void frames() {
    Journal j;
    EvidenceLine line;
    Box here{{0,0,0},{1,1,1}};
    Support left(here,{}),right(here,Rigid{{20,0,0}});
    EvidenceSlot<int,Channel::geometry,Channel::availability,Channel::pose> a(0,left.world),b(0,right.world);
    EvidenceSlot<int,Channel::geometry,Channel::availability> local(1,here);
    auto publish=[&](auto &s){auto t=s.request(line,j);check(bool(s.publish(t,line,j,7)));};
    publish(a);publish(b);publish(local);
    auto advance=[&](Channel c){j=j.stage(j.revision(),1,{{1,c,left,right}});};
    advance(Channel::temperature);
    check(a.lookup(line,j) && b.lookup(line,j) && local.lookup(line,j));
    advance(Channel::pose);
    check(!a.lookup(line,j) && !b.lookup(line,j) && local.lookup(line,j));
    advance(Channel::availability);
    check(!local.lookup(line,j));
}
template<int Width,int Rows>
void edges(std::array<uint64_t,Rows> wet) {
    int prior=-1;
    std::array<bool,3*Width*Rows> seen{};
    triangleFrontier<Width>(wet,[&](int s,int slot){
        int id=3*s+slot;
        check(id>prior && id<int(seen.size()));
        prior=id;seen[id]=true;
    });
    for(int z=0;z<Rows;++z)for(int x=0;x<Width;++x) {
        int i=3*(z*Width+x);
        bool a=wet[z]>>(2*x)&1;
        check(seen[i]==bool((wet[z]>>(2*x))&3));
        check(seen[i+1]==(z && (a || (wet[z-1]>>(2*x+1)&1))));
        check(seen[i+2]==(x<Width-1 && (a || (wet[z]>>(2*x+3)&1))));
    }
}
void water() {
    using W=formations::Watershed;
    Geology g(4000,384,3701,3701,true);
    formations::Landscape land(g,true,true,formations::Landscape::Recipe::incised);
    W a(land,W::Layout::regions,W::Frontier::scatter),b(land,W::Layout::regions,W::Frontier::rows),
      c(land,W::Layout::regions,W::Frontier::retained);
    std::array<W*,3> all{&a,&b,&c};
    for(int batch=0;batch<120;++batch) {
        for(W *w:all) {
            if(batch==0 || batch==110)w->feeding=true;
            if(batch==30 || batch==34)
                w->suspend(W::owner(2*(w->source/W::n*W::width+w->source%W::n)),batch==30);
            if(batch==45)for(int k:w->trench)check(w->change(k,-4));
            if(batch==70)w->load(w->checkpoint());
            if(batch==109)w->recover();
            for(int i=0;i<600;++i)w->advance(batch%3==0);
        }
        for(auto w:{&b,&c})
            check(w->checkpoint()==a.checkpoint() && w->last.edges==a.last.edges &&
                  w->last.blocked==a.last.blocked && w->last.acrossKg==a.last.acrossKg &&
                  w->last.wet==a.last.wet && w->wetMask()==a.wetMask());
    }
}
}
int main() {
    cache();frames();
    for(uint64_t i=0;i<4096;++i)edges<3,2>({i&63,i>>6});
    std::mt19937_64 rng(3701);
    for(int i=0;i<2048;++i) {
        std::array<uint64_t,32> mask;
        for(auto &row:mask)row=rng();
        edges<32,32>(mask);
    }
    water();
    std::cout<<"Evidence and water frontier checks passed\n";
}
