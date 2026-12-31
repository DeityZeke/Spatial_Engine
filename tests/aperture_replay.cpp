#include "terrain.hpp"
#include "aerosol.hpp"
#include "pressure.hpp"
#include <iostream>
#include <numbers>
#include <source_location>

namespace {
using namespace clearing;
constexpr Box channel{{15.5,53,36},{33.5,54,37}};
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("aperture_replay.cpp "+std::to_string(p.line()));
}
Scene sleeve(const Terrain &t) {
    Scene scene;
    for(auto f:t.world().fragments(15,52,35,19,4,3))
        scene.items.push_back({unsigned(scene.items.size()+1),f.support,0});
    return scene;
}
uint64_t verify(const Terrain &t,std::span<const GridBox> pieces,int removed) {
    auto scene=sleeve(t);
    uint64_t actual=0,exact=0,cells=0;
    for(auto box:pieces)exact+=box.count();
    for(auto &item:scene.items)actual+=alignedBox(item.bounds()).count();
    for(int x=15;x<34;++x)for(int y=52;y<56;++y)for(int z=35;z<38;++z) {
        Vec p{x+.5,y+.5,z+.5};
        auto solid=Geology::solid(t.materialAt(p));
        check(std::count_if(pieces.begin(),pieces.end(),[&](auto g){return g.bounds().contains(p);})==int(solid));
        cells+=solid;
    }
    check(exact==actual && actual==cells*(uint64_t(1)<<30));
    check(t.world().inventory().volume==removed && int(t.world().count(Rock::sandstone))==removed);
    auto open=scene.opening(channel,0);
    check(open && open->area==double(removed==17));
    Obstacles index(scene);
    for(double y:{53+pitch,53.5,54-pitch})for(double z:{36+pitch,36.5,37-pitch}) {
        auto forward=index.distance({15.5,y,z},{1,0,0},18.);
        auto reverse=index.distance({33.5,y,z},{-1,0,0},18.);
        if(removed==17)check(!forward && !reverse);
        else check(forward==.5+removed && reverse==.5);
    }
    return cells;
}
// Independent exhaustive segment versus closed slabs, one pass over
// all geological supports and both translated shutter boxes.
bool visible(const Scene &scene,Vec p,Vec q) {
    for(auto &item:scene.items) {
        auto b=item.bounds();
        double lo=0,hi=1;
        for(int a=0;a<3;++a) {
            double v=q[a]-p[a];
            if(v==0.) {
                if(p[a]<b.lo[a] || p[a]>b.hi[a])hi=-1.;
            } else {
                double u=(b.lo[a]-p[a])/v,w=(b.hi[a]-p[a])/v;
                lo=std::max(lo,std::min(u,w));hi=std::min(hi,std::max(u,w));
            }
        }
        if(lo<=hi)return false;
    }
    return true;
}
// One driven local opening and a prescribed 1 m? reference return.
// This measures ventilation conductance under fixed test conditions.
std::optional<double> ventilation(const Scene &scene) {
    auto aperture=scene.opening(channel,0);
    auto paths=scene.passages(channel,0);
    if(!aperture || !paths)return {};
    double area=0;
    for(auto b:*paths)area+=(b.hi.y-b.lo.y)*(b.hi.z-b.lo.z);
    check(area==aperture->area);
    std::array edges{PressureEdge{0,1,area,2.},PressureEdge{1,0,1.,0.}};
    auto solution=balanceNetwork(1,edges);
    check(std::abs(solution.rate[0]-solution.rate[1])<1.e-10);
    return solution.rate[0];
}

void shutters(const Terrain &t) {
    // Both sliders can retract into known air on the pocket side.
    for(int z:{35,36,37})check(t.world().sample(33,53,z)==Rock::air);
    auto stone=sleeve(t);
    auto rock=std::make_shared<const Obstacles>(stone);
    Box panel{{0,0,0},{pitch,1,.5}};
    Scene one;
    one.items.push_back({1,panel,0});
    auto slab=std::make_shared<const Obstacles>(one);
    Plumes plume;
    plume.clouds.push_back({{{32.3,53.5,36.5},1.,1.5},0,0,{1,0,0}});
    Dispersion model{1,5,1.5,0,0,0,.02};
    std::shared_ptr<const Domains> sealed;
    double previous=-1.,middle=0.,first=0.;
    int blocked=0,clear=0;
    // Alternate the sliders. Exactly one physical panel moves by one
    // 1/1024 m engine pitch at every edit, through a one metre sweep.
    for(int i=0;i<=1024;++i) {
        Rigid a{{33.,53,36.-pitch*((i+1)/2)}},b{{33.,53,36.5+pitch*(i/2)}};
        std::array entries{Domain{1,0,{},rock},Domain{2,0,a,slab},Domain{3,0,b,slab}};
        auto placed=std::make_shared<const Domains>(t.world().revision()+i,entries);
        if(!i)sealed=placed;
        auto scene=stone;
        scene.items.push_back({900,Box{a.point(panel.lo),a.point(panel.hi)},0});
        scene.items.push_back({901,Box{b.point(panel.lo),b.point(panel.hi)},0});
        double expected=i*pitch;
        auto gap=scene.opening(channel,0);
        check(gap && gap->area==expected);
        if(i)check(std::abs(gap->centre.z-(a.origin.z+.5+b.origin.z)*.5)<1.e-12);
        double q=ventilation(scene).value();
        check(q>previous && std::abs(q-1.24*expected/std::sqrt(1.+expected*expected))<1.e-7);
        previous=q;
        if(i==1)first=q;
        if(i==512)middle=q;
        Vec start{32.3,53.5,36.5},end{33.42,53.5,36.5};
        check(placed->obstacles().clear(start,end)==visible(scene,start,end));
        if(i==512) {
            auto missing=stone;
            missing.unavailable.push_back({{32.,53.,36.},{33.,54.,37.}});

            entries[0].geometry=std::make_shared<Obstacles>(missing);
            missing.items.push_back(scene.items[scene.items.size()-2]);
            missing.items.push_back(scene.items.back());
            check(!missing.opening(channel,0) && !missing.passages(channel,0) && !ventilation(missing));
            Domains unknown(placed->revision()+2048,entries);
            check(!unknown.obstacles().first(start,end-start,1.3).complete);
            bool refused=false;
            try {(void)unknown.obstacles().clear(start,end);}
            catch(const std::runtime_error &){refused=true;}
            check(refused);
            auto uncertain=plume;
            uncertain.rebind(std::make_shared<const ObstacleField>(unknown.obstacles()));
            refused=false;
            try {(void)uncertain.density(end);}
            catch(const std::runtime_error &){refused=true;}
            check(refused);
        }
        if(i%16)continue;
        auto field=std::shared_ptr<const ObstacleField>(placed,&placed->obstacles());
        plume.tickShared({},{.15,0,0},model,field,1./120.,{});
        auto &cloud=plume.clouds.at(0);
        for(int j=0;j<21;++j)for(int k=0;k<5;++k) {
            Vec target{33.42,53.1+.2*k,36.01+.049*j};
            double raw=cloud.density(target);
            bool seen=visible(scene,cloud.centre,target);
            check(raw>0. && field->clear(cloud.centre,target)==seen);
            check(plume.density(target)==(seen?raw:0.));
            if(seen)++clear;else ++blocked;
        }
    }
    // From fully open, move the left panel across the mouth until
    // it splits the flow into two separate quarter-metre slots.
    for(int i=1;i<=768;++i) {
        auto scene=stone;
        Vec p{33.,53.,35.5+i*pitch},r{33.,53.,37.};
        scene.items.push_back({900,Box{p,p+panel.hi},0});
        scene.items.push_back({901,Box{r,r+panel.hi},0});
        double expected=std::max(.5,1.-i*pitch);
        auto paths=scene.passages(channel,0).value();
        check(paths.size()==size_t(i<=512?1:2));
        if(i>512)check(paths[0].hi.z<=paths[1].lo.z || paths[1].hi.z<=paths[0].lo.z);
        if(i==768)for(auto b:paths)check(b.hi.z-b.lo.z==.25);
        auto q=ventilation(scene).value();
        check(std::abs(q-1.24*expected/std::sqrt(1.+expected*expected))<1.e-7);
    }
    check(!sealed->obstacles().clear({32.3,53.5,36.5},{33.42,53.5,36.5}));
    check(clear && blocked && plume.retained()==1. && plume.clouds.front().centre.x>32.4);
    std::cout<<" one_pitch_m3s="<<first<<" half_m3s="<<middle<<" full_m3s="<<previous<<" visible="<<clear<<" hidden="<<blocked;
}
void replay(const char *label,const save::Bytes &bytes) {
    Walker w{};
    auto t=Terrain::restore(bytes,w);
    check(t.checkpoint(w)==bytes && !t.world().count());
    auto eastern=t.uplands->checkpoint();
    t.visit(w,3);
    w.pitch=w.yaw=0;
    t.move(w,1,0,0,5.);
    w.yaw=std::numbers::pi/2;
    t.move(w,1,0,0,15.);
    check(length(w.eye-Vec{15.5,53.5,36.5})<1.e-9);
    std::vector<GridBox> pieces;
    auto original=sleeve(t);
    for(auto &item:original.items)pieces.push_back(alignedBox(item.bounds()));
    auto initial=verify(t,pieces,0);
    std::cout<<label<<" initial_m3="<<initial;
    auto socket=[](int x){return alignedBox({{double(x),53,36},{x+1.,54,37}});};
    for(int x=16;x<=32;++x) {
        auto hit=t.target(w);
        check(hit && hit->cell==Terrain::Cell{x,53,36} && hit->kind==Rock::sandstone);
        t.excavate(w);
        std::vector<GridBox> next;
        for(auto box:pieces) {
            auto result=box.subtract(socket(x));
            next.insert(next.end(),result.begin(),result.end());
        }
        pieces.swap(next);
        check(verify(t,pieces,x-15)==initial-unsigned(x-15));
        t.move(w,1,0,0,1.);
    }
    auto open=t.checkpoint(w);
    t=Terrain::restore(open,w);
    check(t.checkpoint(w)==open);
    shutters(t);
    t.move(w,-1,0,0,17.);
    for(int x=32;x>=16;--x) {
        t.replace(w);
        pieces.push_back(socket(x));
        check(verify(t,pieces,x-16)==initial-unsigned(x-16));
    }
    check(!t.world().count() && t.uplands->checkpoint()==eastern);
    auto restored=t.checkpoint(w);
    t=Terrain::restore(restored,w);
    check(verify(t,pieces,0)==initial && restored==t.checkpoint(w));
    std::cout<<'\n';
}
}
int main(int argc,char **argv) {
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visit(w,3);t.paused=true;
    replay("generated",t.checkpoint(w));
    for(int i=1;i<argc;++i)replay(argv[i],save::read(argv[i]));
}
