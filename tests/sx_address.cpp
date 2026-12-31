#include "address_prefix.hpp"
#include <random>
#include <iostream>
#include <source_location>

using namespace spatial;
using namespace spatial::prefix;
namespace {
void check(bool ok,std::source_location l=std::source_location::current()) {
    if (!ok) throw std::runtime_error("address case at "+std::to_string(l.line()));
}
template<class F> void rejects(F f) {
    try { f(); } catch (const std::logic_error &) { return; }
    check(false);
}
void verify(Cell x,Cell y,unsigned bits) {
    Axis a=split(x,bits);
    check(join(a,bits)==x && directed(x).decode()==x);
    check((rank(x)<rank(y))==(x<y));
    auto d=difference(x,y);
    check(distance(directed(x),directed(y))==WideDistance{false,d.magnitude});
    if (x!=INT64_MAX) check(directed(x).neighbour(true)==directed(x+1));
    if (x!=INT64_MIN) check(directed(x).neighbour(false)==directed(x-1));
    check(shifted(y,d)==x && shifted(x,{!d.negative,d.magnitude})==y);
    check(d.negative==(x<y));
    unsigned k=common({x,0,x},{y,1,x})[0];
    check(split(x,k).base==split(y,k).base);
    if (k) check(split(x,k-1).base!=split(y,k-1).base);
    if (bits<63) {
        auto size=Cell{1}<<bits;
        Cell floorQuotient=x/size-(x%size<0);
        check(unrank(a.base)==floorQuotient*size);
        check(a.offset==Word(x-floorQuotient*size));
    } else check(unrank(a.base)==(bits==64||x<0?INT64_MIN:0));
    // Explicit byte order, independent of the host integer layout.
    std::array<unsigned char,8> b{};
    for(int i=0;i<8;++i)b[i]=static_cast<unsigned char>(a.offset>>(i*8));
    Word offset=0;
    for(int i=7;i>=0;--i)offset=256*offset+b[i];
    check(join({a.base,offset},bits)==x);
}
void motion() {
    auto beam=std::make_shared<Obstacles>(Scene{{{37,Box{{-9,-.125,-.125},{9,.125,.125}},0}},{}});
    std::array<Domain,2> group{{{2,0,{},{}},{7,2,{},beam}}};
    Domains old(1,group);
    group[0].local=Rigid::rotation({0,1,0},std::acos(-1.)*.5);
    Domains turned(2,group);
    auto hits=[](const Domains &world,Vec p){
        auto q=world.candidates({p,p},2);
        check(q.has_value());
        if (!q->empty()) check(q->size()==1 && q->front().domain==7 && q->front().local.id==37);
        return !q->empty();
    };
    check(hits(old,{8,0,0}) && !hits(turned,{8,0,0}));
    check(!hits(old,{0,0,8}) && hits(turned,{0,0,8}));
    check(old.world(7).origin==turned.world(7).origin);
    // A 7 m translation remains in the same 8 m centre prefix. The far
    // tip still reaches the next prefix and the opposite tip vacates it.
    auto slide=group;
    slide[0].local.origin.z=7.125;
    Domains translated(3,slide);
    check(split(index(7.125),13).base==split(index(0),13).base);
    check(!hits(turned,{0,0,16}) && hits(translated,{0,0,16}));
    check(hits(turned,{0,0,-8}) && !hits(translated,{0,0,-8}));
    group[1].parent=0;
    group[1].local=turned.world(7);
    group[0].local.origin.x=50;
    Domains detached(3,group);
    check(hits(detached,{0,0,8}) && detached.get(7).geometry==beam);
    auto h=detached.obstacles().first({0,2,8},{0,-5,0},4);
    check(h.complete && h.closestKnown && h.closestKnown->id==37 && h.closestKnown->metres==1.875);
}
}
int main() try {
    static_assert(0x400*pitch==1 && 0x10000*pitch==64);
    static_assert(difference(INT64_MAX,INT64_MIN).magnitude==UINT64_MAX);
    static_assert(!shifted(INT64_MAX,{false,1}) && !shifted(INT64_MIN,{true,1}));
    static_assert(origin({-1,18,9},{4,1,3})==Point{-16,18,8});
    check(index(-0.)==0 && index(+0.)==0 && index(-pitch/2)==-1 && index(pitch)==1);
    check(DirectedCell{true,0}.decode()==-1 && DirectedCell{false,0}.decode()==0);
    constexpr DirectedCell left{true,UINT64_MAX}, right{false,UINT64_MAX};
    static_assert(distance(left,right)==WideDistance{true,UINT64_MAX});
    static_assert(distance(left,{false,0})==WideDistance{true,0});
    static_assert(!left.neighbour(false) && !right.neighbour(true));
    static_assert(DirectedCell{true,0}.neighbour(true)==DirectedCell{false,0});
    static_assert(DirectedCell{false,0}.neighbour(false)==DirectedCell{true,0});
    static_assert(DirectedCell{true,1}.decode()==-2);
    static_assert(directed(INT64_MIN)==DirectedCell{true,sign-1});
    check(shifted(0,{true,0})==0 && shifted(0,{false,0})==0);
    check(shifted(-1,{false,1})==0 && shifted(0,{true,1})==-1);
    check(shifted(INT64_MIN,{false,UINT64_MAX})==INT64_MAX);
    check(difference(INT64_MAX,INT64_MAX-1).magnitude*pitch==pitch);
    rejects([]{join({0,16},4);});
    rejects([]{join({1,0},4);});
    rejects([]{mask(65);});
    rejects([]{DirectedCell{true,sign}.decode();});
    rejects([&]{left.decode();});
    rejects([&]{right.decode();});
    rejects([]{index(limit*pitch);});
    std::array<Cell,11> cases{INT64_MIN,INT64_MIN+1,-65537,-65536,-1,0,1,65535,65536,INT64_MAX-1,INT64_MAX};
    for (Cell x:cases) for (Cell y:cases) for (unsigned k=0;k<=64;++k) verify(x,y,k);
    std::mt19937_64 rng(57);
    for (int i=0;i<100000;++i) {
        Cell x=unrank(rng()),y=unrank(rng());
        verify(x,y,rng()%65);
    }
    motion();
} catch(const std::exception &e) { std::cerr<<e.what()<<'\n'; return 1; }
