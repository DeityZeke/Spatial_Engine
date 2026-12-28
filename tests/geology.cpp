#include "geology.hpp"
#include <source_location>
#include <string>

using namespace spatial;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("geology line "+std::to_string(loc.line()));
}
void reject(auto op,std::source_location loc=std::source_location::current()) {
    try {op();} catch(const std::invalid_argument &) {return;}
    check(false,loc);
}
void generation() {
    Geology g;
    check(g.extent()==4000 && g.depth()==384 && g.revision()==1);
    auto old=g.checkpoint();
    auto r=Geology::restore(old);
    check(r.sample(-2000,1000,-2000)==Rock::air && r.sample(1999,0,2000)==Rock::unknown);
    check(r.sample(-2001,0,0)==Rock::unknown && r.sample(0,-385,0)==Rock::unknown);
    check(r.sample(1999,-384,1999)==Rock::granite);
    check(Geology(4000,384,4).sample(g.column(0,0),20)==Rock::unknown);
    reject([]{Geology invalid(3999);});
    reject([&]{g.fragments(1999,0,0,2,1,1);});
    reject([&]{g.fill(0,0,0,2,2,2,{});});

    // Compare disjoint neighbouring pages with one query spanning the
    // seam. Traverse in reverse from a freshly restored authority.
    for(int y:{-68,20,45,62,80}) {
        std::vector<Rock> all(32*16*96),page(16*16*16);
        g.fill(-16,y,-16,32,16,96,all);
        for(int z=64;z>=-16;z-=16) for(int x:{0,-16}) {
            r.fill(x,y,z,16,16,16,page);
            for(int k=0;k<16;++k) for(int i=0;i<16;++i) {
                auto column=g.column(x+i,z+k);
                for(int j=0;j<16;++j) {
                    auto rock=page[i+16*(j+16*k)];
                    check(rock==g.sample(column,y+j));
                    check(rock==all[16+x+i+32*(j+16*(z+16+k))]);
                }
            }
        }
    }
    for(int size:{1000,4000,16000,64000}) {
        Geology world(size,512);
        for(int x=-498;x<499;x+=7)
            check(world.sample(x,50,x)==g.sample(x,50,x));
    }
    check(g.checkpoint()==old && r.checkpoint()==old);

    // Compare relief extrema and the drop in the lowest sampled bed
    // across 1.2 km. Connectivity under flowing water is a later test.
    int low=500,high=-500,minZ=0;
    std::array<bool,unsigned(Rock::unknown)> seen{};
    auto alt=Geology(4000,384,9000);
    int changed=0;
    for(int x=-1999;x<2000;x+=23) for(int z=-1999;z<2000;z+=23) {
        auto c=g.column(x,z);
        low=std::min(low,c.top);high=std::max(high,c.top);
        if(c.top!=alt.column(x,z).top) ++changed;
        for(int y=c.top;y>=-384;y-=3) seen[unsigned(g.sample(c,y))]=true;
    }
    check(low<0 && high>180 && changed>20000);
    for(bool present:seen) check(present);
    for(int z=-800;z<400;z+=10) {
        int channel=500;
        for(int x=-195;x<-25;++x) channel=std::min(channel,g.column(x,z).top);
        if(z==-800) minZ=channel;
        if(z==390) check(channel<minZ-25);
    }
    check(g.sample(0,53,int(g.ore().z))==Rock::copper);
}

bool connected(const Geology &g) {
    // Independent 6-neighbour flood in an excavation window. The default
    // entrance reaches both levels, but the eastern pocket is sealed.
    constexpr int width=96,height=96,depth=128;
    std::vector<Rock> voxels(width*height*depth);
    g.fill(-32,16,-16,width,height,depth,voxels);
    auto at=[](int x,int y,int z){return x+32+width*(y-16+height*(z+16));};
    int start=at(0,68,-13);
    check(voxels[start]==Rock::air && voxels[at(42,53,36)]==Rock::air);
    std::vector<int> stack{start};
    voxels[start]=Rock::unknown;
    while(!stack.empty()) {
        int n=stack.back();stack.pop_back();
        int x=n%width,y=(n/width)%height,z=n/(width*height);
        auto add=[&](int p) {
            if(voxels[p]==Rock::air) {
                voxels[p]=Rock::unknown;
                stack.push_back(p);
            }
        };
        if(x>0) add(n-1);
        if(x+1<width) add(n+1);
        if(y>0) add(n-width);
        if(y+1<height) add(n+width);
        if(z>0) add(n-width*height);
        if(z+1<depth) add(n+width*height);
    }
    for(auto n:{at(0,53,31),at(0,53,50),at(23,34,79),at(-6,90,38)})
        check(voxels[n]==Rock::unknown);
    return voxels[at(42,53,36)]==Rock::unknown;
}
void materialization(const Geology &g) {
    check(g.fragments(0,-384,0,16,16,16).size()==1);
    check(g.fragments(0,600,0,16,16,16).empty());
    std::vector<Rock> all(16*16*16);
    auto shapes=g.fragments(-8,45,46,16,16,16);
    Scene scene;
    for(auto [box,type]:shapes) {
        auto [a,b]=box;
        gridBox(scene,box,unsigned(scene.items.size()+1),unsigned(type));
        for(int x=int(a.x);x<b.x;++x) for(int y=int(a.y);y<b.y;++y) for(int z=int(a.z);z<b.z;++z) {
            auto &cell=all[x+8+16*(y-45+16*(z-46))];
            check(cell==Rock::air);
            cell=Rock(type);
        }
    }
    std::vector<Rock> raw(all.size());
    g.fill(-8,45,46,16,16,16,raw);
    check(raw==all);
    Vec far{0x1p36,-0x1p34,0x1p39};
    Domain placed{17,0,{far},std::make_shared<Obstacles>(scene)};
    auto domains=Domains::paged(g.revision(),{&placed,1});
    auto hit=domains->obstacles().first(g.oreView(),{0,0,1},8,far);
    check(hit.complete && hit.closestKnown && hit.closestKnown->domain==17);
    check(hit.closestKnown->metres==(g.sample(0,53,int(g.ore().z))==Rock::air?4.5:3.5));
}
void bulkQueries() {
    Geology g;
    constexpr int edge=16;
    std::array<Rock,edge*edge*edge> cells;
    auto compare=[&](int x,int y,int z) {
        g.fill(x,y,z,edge,edge,edge,cells);
        for(int k=0;k<edge;++k) for(int j=0;j<edge;++j) for(int i=0;i<edge;++i)
            check(g.sample(x+i,y+j,z+k)==cells[i+edge*(j+edge*k)]);
    };
    for(int i=-15;i<=16;++i)
        check(g.dig(i,-232+i/2,-i) && g.dig(i,-20+i/2,-i));
    for(int x:{-16,0,1,1994}) for(int y:{-392,-240,-28,512}) compare(x,y,-8);
    // Combined mixed window with an entire vertical span and a
    // retained view taken between two changes to the same cell.
    auto c=g.column(-7,7);
    check(g.sample(c,-235)==Rock::air);
    check(g.replace(-7,-235,7) && g.sample(c,-235)==Rock::granite);
    compare(-12,-236,3);
}

void capacity() {
    Geology g;
    for(size_t i=0;i<Geology::editLimit;++i)
        check(g.dig(int(i%256),-280,int(i/256)));
    auto full=g.checkpoint();
    check(!g.dig(-1,-280,0) && g.checkpoint()==full);
    auto copy=Geology::restore(full);
    check(copy.count()==Geology::editLimit && copy.checkpoint()==full);
    check(copy.replace(0,-280,0) && copy.dig(-1,-280,0));
    check(copy.sample(0,-280,0)==Rock::granite && g.sample(0,-280,0)==Rock::air);
}

void excavation() {
    Geology g;
    check(!connected(g));
    materialization(g);
    auto p=g.ore();
    auto prior=g;
    auto cached=g.column(0,int(p.z));
    check(g.dig(0,53,int(p.z)) && g.count()==1 && g.count(Rock::copper)==1);
    check(g.journal().affects(1,0,{Channel::geometry},Box{p,p}));
    check(!g.journal().affects(1,0,{Channel::geometry},Box{{0,0,0},{1,1,1}}));
    auto parcel=g.parcel(0,53,int(p.z));
    check(parcel && parcel->highWater()==2 && parcel->solid().inventory().mass==3300);
    check(g.inventory().mass==3300 && g.inventory().energy==3300*700*12);
    check(g.sample(cached,53)==Rock::air && prior.sample(cached,53)==Rock::copper);
    materialization(g);
    auto initial=g.checkpoint();
    check(!g.dig(0,53,int(p.z)) && !g.dig(2500,0,0) && !g.replace(0,0,0));
    check(g.checkpoint()==initial);
    auto y=g.surface(-1,-1);
    check(g.dig(-1,y-1,-1) && g.surface(-1,-1)<y);
    int coal=-42;
    while(coal<=0 && g.sample(-2,coal,3)!=Rock::coal) ++coal;
    check(coal<=0 && g.dig(-2,coal,3));
    for(int i=0;i<42;++i) g.dig(i,53,36);
    check(connected(g) && !connected(prior));
    for(int x=-33;x<=-10;++x) check(g.dig(x,-200,7));
    check(g.revision()>Journal::capacity+1 && g.journal().affects(1,0,{Channel::geometry}));
    auto bytes=g.checkpoint();
    auto restored=Geology::restore(bytes);
    check(restored.checkpoint()==bytes && restored.inventory().volume==g.count());
    check(restored.parcel(0,53,int(p.z))->highWater()==2 && connected(restored));
    check(restored.inventory().energy==g.inventory().energy && restored.inventory().mass==g.inventory().mass);
    auto corrupt=bytes;
    corrupt.back()^=2;
    reject([&]{Geology::restore(corrupt);});
    for(auto pos:{4,44}) { // Unsupported generation or mismatched material with a valid checksum.
        records::Writer changed{bytes};
        changed.data.resize(bytes.size()-4);
        changed.data[pos]^=33;
        records::seal(changed);
        reject([&]{Geology::restore(changed.data);});
    }
    for(int x=-10;x>=-33;--x) check(restored.replace(x,-200,7));
    for(int i=41;i>=0;--i) restored.replace(i,53,36);
    check(!connected(restored));
    check(restored.replace(-2,coal,3) && restored.replace(-1,y-1,-1));
    check(restored.replace(0,53,int(p.z)));
    check(restored.count()==0 && restored.inventory().mass==0 && restored.inventory().energy==0);
    check(restored.dig(0,53,int(p.z)) && restored.parcel(0,53,int(p.z))->highWater()>2);
    check(parcel->solid().inventory().mass==3300);
}
}
int main() {
    generation();
    bulkQueries();
    capacity();
    excavation();
}
