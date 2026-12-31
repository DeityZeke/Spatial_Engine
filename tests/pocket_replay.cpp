#include "terrain.hpp"
#include "space_flow.hpp"
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("pocket replay line "+std::to_string(loc.line()));
}
constexpr int x0=12,y0=44,z0=24,width=44,height=20,depth=24;
constexpr int divide=32; // exact face of the last rock in the bore
constexpr double levels[]={53.,53.5,54.};
constexpr double mirror=y0*2+height;
struct Measurement {
    double reachable[3]{},opening[3]{},rate{};
    bool operator==(const Measurement &) const=default;
};
struct Result {
    Measurement water,air;
    int pocket{};
    bool operator==(const Result &) const=default;
};

// Build a full disjoint partition from current accepted material runs.
// Reflect Y to ask the same sublevel question above a horizontal stage.
SpaceRegion region(const Geology &g,int first,int end,bool gas) {
    SpaceRegion r;
    r.status=SpaceStatus::known;
    r.stamp={Geology::terrain,Geology::version,g.revision(),Geology::terrain};
    r.region={{double(first),y0,z0},{double(end),y0+height,z0+depth}};
    std::vector<Fragment> runs;
    for(int z=z0;z<z0+depth;++z)for(int x=first;x<end;++x) {
        auto column=g.column(x,z);
        for(int y=y0;y<y0+height;) {
            int start=y;
            auto m=g.sample(column,y);
            check(m!=Rock::unknown);
            do ++y;while(y<y0+height && g.sample(column,y)==m);
            double low=gas?mirror-y:start,high=gas?mirror-start:y;
            runs.push_back({{{double(x),low,double(z)},{x+1.,high,z+1.}},unsigned(m)});
        }
    }
    for(auto [b,material]:recoverSupport(std::move(runs))) {
        if(material==unsigned(Rock::air))r.free.push_back(ConvexSpace::box(b));
        else r.solids.push_back({ConvexSpace::box(b),unsigned(material)});
    }
    return r;
}

// Independent unit-cell flood using bulk reads. Each occupied fraction
// of a free cell is measured in the original, unreflected frame.
struct Oracle {
    static constexpr int slab=width*height;
    std::vector<Rock> cells;
    explicit Oracle(const Geology &g):cells(slab*depth) {
        g.fill(x0,y0,z0,width,height,depth,cells);
        for(auto r:cells)check(r!=Rock::unknown);
    }
    static int index(int x,int y,int z) {return x-x0+width*(y-y0+height*(z-z0));}
    struct Flood {bool joined{},edge{};double volume{};};
    Flood trace(double y,bool gas) const {
        int a=index(14,gas?54:52,36),b=index(42,gas?54:52,36);
        auto fraction=[&](int k) {
            double floor=y0+k/width%height;
            return std::clamp(gas?floor+1.-y:y-floor,0.,1.);
        };
        check(cells[a]==Rock::air && cells[b]==Rock::air && fraction(a)>0 && fraction(b)>0);
        std::vector<bool> seen(cells.size());
        std::vector<int> queue{b};
        seen[b]=true;
        Flood f;
        for(size_t i=0;i<queue.size();++i) {
            int k=queue[i],u=k%width,v=k/width%height,w=k/slab;
            f.volume+=fraction(k);
            auto visit=[&](int next,bool boundary) {
                if(boundary){f.edge=true;return;}
                if(cells[next]==Rock::air && !seen[next] && fraction(next)>0.) {
                    seen[next]=true;queue.push_back(next);
                }
            };
            visit(k-1,!u);visit(k+1,u==width-1);
            visit(k-width,!v);visit(k+width,v==height-1);
            visit(k-slab,!w);visit(k+slab,w==depth-1);
        }
        f.joined=seen[a];
        return f;
    }
};
Measurement measure(const Geology &g,const Oracle &ref,bool gas,bool open) {
    std::array<SpaceRegion,2> halves{region(g,x0,divide,gas),region(g,divide,x0+width,gas)};
    SpaceGraph graph(halves);
    check(graph.known());
    Vec chamber{14.5,gas?mirror-54.5:52.5,36.5},pocket{42.5,chamber.y,36.5};
    auto path=graph.path(chamber,pocket);
    double threshold=gas?mirror-54.:53.;
    check(path && path->connected==open);
    if(open)check(path->spill==threshold);
    std::vector<SpaceFace> faces;
    for(auto &link:graph.links)
        if(graph.nodes[link.a].region!=graph.nodes[link.b].region)faces.push_back(link.opening);
    auto throat=SpaceFlow::make(faces);
    check(throat && throat->area()==(open?1.:0.));
    Measurement view;
    for(int i=0;i<3;++i) {
        double level=levels[i],stage=gas?mirror-level:level;
        auto flood=ref.trace(level,gas);
        check(flood.joined==(path->connected && stage>path->spill));
        check(flood.joined==(open && (gas?level<54.:level>53.)));
        auto capacity=reachableCapacity(halves,pocket,stage);
        check(capacity && std::abs(*capacity-flood.volume)<1.e-8);
        view.reachable[i]=*capacity;
        auto face=graph.aperture(0,1,stage);
        check(face && *face==(open?stage-threshold:0.) && *face==throat->area(stage));
        view.opening[i]=*face;
    }
    if(!gas) {
        // Diagnostic rate through the measured face under a prescribed
        // head difference only. No liquid is deposited into this dry cave.
        view.rate=throat->rate(53.5,52.5);
        check(throat->rate(53.,52.5)==0. && (view.rate>0.)==open);
        check(throat->rate(52.5,53.5)==-view.rate);
    }
    return view;
}
Result inspect(const Terrain &t,bool open) {
    auto &g=t.world();
    auto prior=g.checkpoint();
    Oracle ref(g);
    auto all=ref.trace(y0+height,false);
    // A closed pocket must be wholly enclosed, with no route leaving
    // this measurement window and reconnecting beyond it.
    check(all.joined==open && all.edge==open);
    Result result{measure(g,ref,false,open),measure(g,ref,true,open),int(all.volume)};
    check(g.checkpoint()==prior);
    return result;
}
Result restart(Terrain &t,Walker &w,bool open) {
    auto before=t.checkpoint(w);
    auto prior=inspect(t,open);
    check(t.checkpoint(w)==before);
    Walker cold{};
    auto resumed=Terrain::restore(before,cold);
    check(resumed.checkpoint(cold)==before && inspect(resumed,open)==prior);
    t=std::move(resumed);w=cold;
    return prior;
}
save::Bytes replay(const char *label,save::Bytes bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes && !t.world().count() && t.uplands && t.uplands->crown);
    auto wet=t.uplands->checkpoint();
    t.visit(w,4);
    auto ore=t.target(w);
    check(ore && ore->kind==Rock::copper);
    t.visit(w,3);
    w.pitch=w.yaw=0.;
    t.move(w,1,0,0,5.);
    w.yaw=std::numbers::pi/2.;
    t.move(w,1,0,0,15.);
    check(length(w.eye-Vec{15.5,53.5,36.5})<1.e-9);
    auto closed=restart(t,w,false);
    auto bore=[&](int x) {
        t.prepare(w.eye);
        auto hit=t.target(w);
        Terrain::Cell cell{x,53,36};
        check(hit && hit->cell==cell && hit->kind==Rock::sandstone);
        t.excavate(w);
        check(t.resident(cell)==Rock::unknown);
        t.prepare(w.eye);
        check(t.resident(cell)==Rock::air && t.world().parcel(x,53,36));
        t.move(w,1,0,0,1.);
        check(std::abs(w.eye.x-x-.5)<1.e-9);
    };
    for(int x=16;x<32;++x)bore(x);
    check(t.world().count()==16 && restart(t,w,false)==closed);
    bore(32);
    check(t.world().count(Rock::sandstone)==17);
    auto opened=restart(t,w,true);
    auto state=t.world().checkpoint();
    t.replace(w); // replacement would embed the observer in solid
    check(t.world().checkpoint()==state);
    t.move(w,1,0,0,10.);
    check(length(w.eye-Vec{42.5,53.5,36.5})<1.e-9);
    t.move(w,-1,0,0,11.);
    t.replace(w);
    check(t.world().count()==16 && restart(t,w,false)==closed);
    t.move(w,-1,0,0,16.);
    for(int i=0;i<16;++i)t.replace(w);
    check(t.world().count()==0 && !t.world().inventory().mass && inspect(t,false)==closed);
    check(t.uplands->checkpoint()==wet);
    std::cout<<label<<" pocket_m3 "<<closed.pocket<<" wet_53.5_m3 "<<closed.water.reachable[1]
             <<" -> "<<opened.water.reachable[1]<<" air_53.5_m3 "<<closed.air.reachable[1]
             <<" -> "<<opened.air.reachable[1]<<" rate_m3s "<<opened.water.rate<<'\n';
    return t.world().checkpoint();
}
}
int main(int argc,char **argv) {
    check(argc==1 || argc==3);
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visit(w,3);
    auto expected=replay("generated",t.checkpoint(w));
    if(argc==3) {
        check(replay("grid",save::read(argv[1]))==expected);
        check(replay("mesh",save::read(argv[2]))==expected);
    }
}
