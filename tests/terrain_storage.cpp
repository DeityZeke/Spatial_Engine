#include "../examples/terrain_receipts.hpp"
#include "../examples/terrain_faces.hpp"
#include <random>
#include <source_location>

namespace {
using namespace terrain_trial;
void check(bool ok,std::source_location s=std::source_location::current()) {
    if(!ok) throw std::runtime_error("terrain storage line "+std::to_string(s.line()));
}
void reject(auto op,std::source_location s=std::source_location::current()) {
    try {op();} catch(const std::invalid_argument &) {return;}
    check(false,s);
}
Mask flood(const Cells &c,int start) {
    Cells seen{};
    std::vector<int> pending;
    auto queue=[&](int i) {
        if(c[i] && !seen[i]) {seen[i]=1;pending.push_back(i);}
    };
    queue(start);
    while(!pending.empty()) {
        int i=pending.back();
        pending.pop_back();
        for(int s:{1,8,64}) {
            if(i/s%8) queue(i-s);
            if(i/s%8<7) queue(i+s);
        }
    }
    return occupancy(seen);
}
void compare(const Cells &c,const Mixed &page) {
    check(unpack(page)==c && page.mask()==occupancy(c));
    auto copy=Mixed::load(page.save());
    check(unpack(copy)==c && copy.mask()==page.mask());
    check(rowHits(c)==rowHits(page.mask()));
    check(connected(page.mask(),359)==flood(c,359));
}
void packing() {
    Cells c{};
    c.fill(8);
    Mixed m(c);
    for(int round=0;round<8;++round) {
        auto retained=m;
        auto before=c;
        for(int i=1;i<=17;++i) {
            int j=(i*29+round)%512;
            m.set(j,c[j]=Id(1000+i));
            compare(c,m);
            check(m.layers()==size_t(i>15?0:1+std::bit_width(unsigned(i))));
        }
        for(int i=17;i>0;--i) {
            int j=(i*29+round)%512;
            m.set(j,c[j]=8);
            compare(c,m);
        }
        Mask full;
        full.fill(~0ull);
        m.carve(full);c.fill(0);
        compare(c,m);
        check(m.kinds()==1 && !m.layers());
        for(int i=0;i<512;++i) {
            m.set(i,c[i]=8);
            compare(c,m);
        }
        check(!m.layers());
        compare(before,retained);
    }
    auto bad=m.save();
    bad.back()^=1;
    reject([&]{Mixed::load(bad);});
    Nibbles narrow(c);
    reject([&]{narrow.set(4,16);});
    check(unpack(narrow)==c);
    std::mt19937 rng(3701);
    for(int k=0;k<128;++k) {
        for(auto &v:c) v=Id(rng()%16);
        Mask cut;
        for(auto &w:cut) w=(std::uint64_t(rng())<<32)|rng();
        Nibbles n(c);
        Masked cached(c);
        m=Mixed(c);
        for(int j=0;j<18;++j) {
            int i=rng()%512;
            c[i]=Id(rng()%16);
            n.set(i,c[i]);m.set(i,c[i]);cached.set(i,c[i]);
            compare(c,m);
            check(unpack(n)==c);
            check(unpack(cached)==c && cached.mask()==m.mask());
        }
        size_t removed=0;
        for(int i=0;i<512;++i) if(cut[i/64]>>(i%64)&1) {
            removed+=!!c[i];
            c[i]=0;
        }
        check(n.overlap(cut)==removed && m.overlap(cut)==removed);
        n.carve(cut);m.carve(cut);cached.carve(cut);
        compare(c,m);
        check(unpack(n)==c);
        check(unpack(cached)==c && cached.mask()==m.mask());
    }
    Geology g;
    reject([&]{window(g,1993,50,0);});
    reject([&]{tile(g,1992,50,0);}); // known cells, missing neighbour
    reject([&]{tile(g,12,-384,4);});
}
void faces() {
    Geology g;
    auto checkWindow=[&](int x,int y,int z) {
        auto t=tile(g,x,y,z);
        for(int i=0;i<512;++i) {
            Point p{x+i%8,y+i/8%8,z+i/64};
            auto r=g.sample(p[0],p[1],p[2]);
            check(t.cells[i]==unsigned(r));
            for(int d=0;d<6;++d) {
                auto q=p;
                q[d/2]+=d%2?1:-1;
                check(t.visible(i,d)==(g.solid(r) && g.sample(q[0],q[1],q[2])==Rock::air));
            }
        }
        for(auto method:{Method::scalar,Method::masks,Method::runs,Method::greedy}) {
            Mesh m;
            m.rebuild(t,method);
            verify(t,m);
        }
    };
    for(int x:{-8,0}) {
        checkWindow(x,50,50);checkWindow(x,62,-8);checkWindow(x,-257,0);
    }
    for(int k=-3;k<=4;++k) check(g.dig(k,-255,0));
    for(int x:{-8,0}) for(int z:{-8,0}) checkWindow(x,-257,z);
    auto t=Tile::read([](int x,int y,int z) {
        return Id(x<0 || x>=8 || y<0 || y>=8 || z<0 || z>=8?0:x<4?7:9);
    });
    for(auto method:{Method::scalar,Method::masks,Method::runs,Method::greedy}) {
        Mesh m;
        auto work=t;
        m.rebuild(work,method);
        verify(work,m);
        check(m.count()==(method==Method::greedy?10:method==Method::runs?64:384));
        for(int j=0;j<512;++j) {
            int i=j*97%512;
            work.cells[i]=j%3?0:shaped;
            m.rebuild(work,method,Mesh::affected(i));
            verify(work,m);
        }
        check(m.count()==0);
    }
}
void same(Inventory a,Inventory b) {
    check(a.volume==b.volume && a.mass==b.mass && a.capacity==b.capacity && a.energy==b.energy);
}
template<class Index> void transfers() {
    using Owner=Stock<Index>;
    Geology g;
    Owner s;
    auto compareOwner=[&] {
        check(g.revision()==s.revision() && g.count()==s.count() && g.checkpoint()==s.checkpoint());
        same(g.inventory(),s.inventory());
        auto r=Owner::restore(g.checkpoint());
        same(g.inventory(),r.inventory());
        check(r.checkpoint()==s.checkpoint() && r.journal().records().empty());
        if(r.revision()>1) check(r.journal().affects(1,0,{Channel::geometry}));
    };
    auto edit=[&](int x,int y,int z,bool cut) {
        auto revision=g.revision();
        bool change=cut?g.dig(x,y,z):g.replace(x,y,z);
        check(change==(cut?s.dig(x,y,z):s.replace(x,y,z)));
        check(g.sample(x,y,z)==s.sample(x,y,z));
        if(change) {
            Vec p{x+.5,y+.5,z+.5};
            check(s.journal().affects(revision,0,{Channel::geometry},Box{p,p}));
            check(!s.journal().affects(revision,0,{Channel::appearance}));
            check(!s.journal().affects(revision,0,{Channel::geometry},Box{{901,42,33},{902,43,34}}));
        } else check(revision==s.revision());
        compareOwner();
    };
    edit(-2001,0,0,true);edit(0,999,0,true);edit(0,0,0,false);
    edit(0,53,54,true);edit(0,53,54,true);
    auto old=s;
    auto ore=s.parcel(0,53,54);
    check(ore && ore->highWater()==2 && ore->solid().inventory().mass==3300);
    auto split=s;
    check(split.individual({0,53,54},true));
    check(split.journal().affects(2,0,{Channel::representation}));
    check(!split.journal().affects(2,0,{Channel::geometry}) && split.sample(0,53,54)==Rock::air);
    check(!split.replace(0,53,54) && !split.individual({0,53,54},true));
    check(split.objects()==1 && !split.pooledInventory().volume);
    same(split.inventory(),ore->solid().inventory());
    auto loaded=Owner::restore(split.checkpoint());
    check(loaded.checkpoint()==split.checkpoint() && loaded.objects()==1);
    check(loaded.parcel(0,53,54)->highWater()==2 && !loaded.replace(0,53,54));
    check(loaded.individual({0,53,54},false) && !loaded.individual({0,53,54},false));
    same(loaded.pooledInventory(),ore->solid().inventory());
    check(loaded.replace(0,53,54) && loaded.sample(0,53,54)==Rock::copper);
    check(!Owner::restore(loaded.checkpoint()).inventory().mass);
    for(int x=-32;x<32;++x) {
        edit(x,-257,-x,true);
        edit(x,-10,x,true);
    }
    auto bytes=s.checkpoint();
    auto restored=Geology::restore(bytes);
    same(restored.inventory(),s.inventory());
    auto altered=[&](auto op) {
        records::Writer w{bytes};
        w.data.resize(w.data.size()-4);
        op(w.data);
        records::seal(w);
        reject([&]{Owner::restore(w.data);});
    };
    altered([](auto &v){v[4]^=1;});
    altered([](auto &v){v[44]=255;});
    altered([](auto &v){std::copy_n(v.begin()+48,8,v.begin()+72);}); // duplicate ID
    altered([](auto &v){std::copy_n(v.begin()+32,16,v.begin()+56);}); // duplicate support
    altered([](auto &v){v.pop_back();});
    check(bytes==s.checkpoint() && s.journal().records().size()==Journal::capacity);
    auto full=s;
    for(int i=-32;i<32;++i) check(full.individual({i,-257,-i},true));
    auto kept=full.checkpoint();
    check(!full.individual({0,53,54},true) && kept==full.checkpoint());
    check(Owner::restore(kept).objects()==64);
    check(s.journal().affects(1,0,{Channel::geometry}));
    for(int x=-32;x<32;++x) {
        auto a=s.parcel(x,-10,x),b=g.parcel(x,-10,x);
        check(a && b && a->highWater()==b->highWater());
        same(a->solid().inventory(),b->solid().inventory());
        check(a->definitions().front().conductivity==b->definitions().front().conductivity);
        edit(x,-257,-x,false);
        edit(x,-10,x,false);
    }
    edit(0,53,54,false);
    check(!s.count() && !s.parcel(0,53,54));
    edit(0,53,54,true);
    check(s.parcel(0,53,54)->highWater()>2 && old.parcel(0,53,54)->highWater()==2);
    same(old.inventory(),ore->solid().inventory());
}
void capacity() {
    Stock<Prefix> s;
    for(int x=-128;x<128;++x) for(int z=-64;z<64;++z) check(s.dig(x,-300,z));
    auto bytes=s.checkpoint();
    check(!s.dig(128,-300,0) && s.checkpoint()==bytes);
    reject([&]{Geology::restore(bytes);});
    auto copy=Stock<Prefix>::restore(bytes);
    check(copy.checkpoint()==bytes && copy.inventory().mass==2710.*s.limit);
    check(copy.replace(-128,-300,-64) && copy.dig(128,-300,0));
    check(s.sample(-128,-300,-64)==Rock::air && copy.sample(-128,-300,-64)==Rock::granite);
    check(s.parcel(-128,-300,-64)->highWater()==2 && copy.parcel(128,-300,0)->highWater()>s.limit);
}
}

int main() {
    packing();
    faces();
    transfers<Direct>();transfers<Prefix>();
    capacity();
}
