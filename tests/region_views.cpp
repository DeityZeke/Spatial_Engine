#include "terrain.hpp"
#include "terrain_air.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace spatial;
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("region views "+std::to_string(p.line()));
}

// CPU presentation experiment. One 32 m tile has 64 half-open stations.
// Parent samples every fourth station. Both refer to published geometry.
struct Window {
    struct Tile {int x=-1,z=-1;std::array<double,64> h{};};
    static constexpr int side=8;
    std::array<Tile,side*side> ring;
    int prepared=0;
    Tile &slot(int x,int z){return ring[x%side+side*(z%side)];}
    void invalidate(int i,int j){slot(i/8,j/8).x=-1;}
    void update(const Uplands &u,int x,int z,int budget) {
        for(int j=z;j<z+side;++j)for(int i=x;i<x+side;++i) {
            auto &t=slot(i,j);
            if(t.x==i && t.z==j)continue;
            if(!budget)return;
            Tile next{i,j};
            for(int k=0;k<64;++k)next.h[k]=u.overview(i*8+k%8,j*8+k/8);
            t=next;--budget;++prepared;
        }
    }
    double sample(const Uplands &u,int i,int j) {
        auto &t=slot(i/8,j/8);
        if(t.x==i/8 && t.z==j/8)return t.h[i%8+8*(j%8)];
        return u.overview(i/4*4,j/4*4);
    }
};
void windowTrial() {
    Terrain t;
    t.populate(true,true,3701,true,Uplands::Recipe::incised);
    auto &u=*t.uplands;
    auto publish=[&]{u.publish([](unsigned,auto){});};
    publish();
    auto state=u.checkpoint();
    Window w;
    int total=0;
    for(auto [x,z]:{std::pair{4,14},{5,14},{6,15},{5,14},{30,2},{4,14}}) {
        w.update(u,x,z,3);
        for(int j=z*8;j<(z+8)*8;++j)for(int i=x*8;i<(x+8)*8;++i) {
            auto h=w.sample(u,i,j);
            auto &tile=w.slot(i/8,j/8);
            bool ready=tile.x==i/8 && tile.z==j/8;
            check(h==(ready?u.overview(i,j):u.overview(i/4*4,j/4*4)));
        }
        w.update(u,x,z,64);
        total+=64;
        for(int j=z*8;j<(z+8)*8;++j)for(int i=x*8;i<(x+8)*8;++i)
            check(w.sample(u,i,j)==u.overview(i,j));
    }
    check(w.prepared==230 && state==u.checkpoint());
    int i=52,j=148;
    auto old=w.sample(u,i,j);
    u.grade({320.+4*i,old,384.+4*j},false);
    publish();w.invalidate(i,j);
    check(w.sample(u,i,j)==old-.25);
    u.retire();check(!u.live());
    w.update(u,4,14,64);
    check(w.sample(u,i,j)==old-.25);
    u.admit(t.world());
    check(u.top(320.+4*i,384.+4*j)==old-.25);
    std::cout<<"window tiles "<<w.prepared-1<<" rebuild "<<total<<" tile bytes "<<sizeof(w.ring)<<"\n";
}
void air(unsigned seed) {
    Geology g(4000,384,3701,seed,true);
    auto p=g.westView(6).aim;
    Vec lo{std::floor(p.x)-18,84,std::floor(p.z)-27};
    TerrainAir a(g,{lo,lo+Vec{36,20,44}});
    auto initial=g.checkpoint();
    a.setWind({0,0,6});
    for(int i=0;i<2100;++i)a.advance();
    auto original=a.checkpoint(g);
    double peak=0,covered=0;
    int probes=0;
    for(int k=1;k<43;k+=2)for(int i=1;i<35;i+=2) {
        Vec point=lo+Vec{i+.5,10.5,k+.5};
        auto v=a.velocity(point);
        if(!v)continue;
        peak=std::max(peak,length(*v));
        if(g.surface(int(std::floor(point.x)),int(std::floor(point.z)))>point.y){
            covered=std::max(covered,length(*v));++probes;
        }
    }
    check(probes && covered>0 && a.work().imbalance<1.e-8 &&
          a.checkpoint(g)==original && g.checkpoint()==initial);
    auto b=TerrainAir::restore(original,g);
    b.setWind({0,0,-6});
    for(int i=0;i<2100;++i)b.advance();
    for(int k=0;k<44;++k)for(int i=0;i<36;++i) {
        Vec point=lo+Vec{i+.5,10.5,k+.5};
        auto v=a.velocity(point),r=b.velocity(point);
        check(bool(v)==bool(r));
        if(v)check(length(*v+*r)<1.e-8);
    }
    std::cout<<"arch "<<seed<<" probes "<<probes<<" peak "<<peak<<" covered "<<covered
             <<" imbalance "<<a.work().imbalance<<"\n";
}
}
int main(){
    windowTrial();
    for(unsigned seed:{3701u,7793u,9187u})air(seed);
}
