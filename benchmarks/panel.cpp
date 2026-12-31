#include "spatial.hpp"
#include <chrono>
#include <iostream>

using namespace spatial;
int main() {
    const Box slab{{-1,-1,0},{-.1,-.3,.1}}, channel{{-1,-1,-1},{-.1,-.3,1}};
    Scene box,mesh;
    box.items.push_back({1,slab,0});
    meshBox(mesh,slab,1,0);
    Scene panel=mesh;
    panel.items.resize(2);
    const Scene *scenes[]={&box,&panel,&mesh};
    const char *names[]={"box","panel","mesh"};
    bool passed=true;
    std::cout<<"geometry,query,pass,calls,ns,wrong\n";
    for(int pass=0;pass<7;++pass)for(int j=0;j<3;++j) {
        int id=(pass+j)%3;
        auto &scene=*scenes[id];
        Obstacles index(scene);
        auto measure=[&](const char *query,int calls,auto sample) {
            int wrong=0;
            auto start=std::chrono::steady_clock::now();
            for(int i=0;i<calls;++i)wrong+=!sample(i);
            double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/calls;
            std::cout<<names[id]<<','<<query<<','<<pass<<','<<calls<<','<<ns<<','<<wrong<<'\n';
            passed&=!wrong;
        };
        measure("regular",200000,[&](int i) {
            auto hit=scene.first({-.85+(i%32)*.01,-.4,-1},{0,0,1},1.05).closestKnown;
            return hit && std::abs(hit->metres-1)<1.e-12;
        });
        measure("oblique",200000,[&](int i) {
            auto hit=scene.first({-.85+(i%32)*.01,-.4,-1},{.03,-.04,1},1.05).closestKnown;
            return hit && std::abs(hit->metres-std::sqrt(1.0025))<1.e-12;
        });
        measure("diagonal",200000,[&](int) {
            auto hit=scene.first({-.55,-.65,-1},{0,0,1},1.05).closestKnown;
            return hit && hit->metres==1.;
        });
        measure("indexed",200000,[&](int) {
            return index.distance({-.55,-.65,-1},{0,0,1},1.05)==1.;
        });
        measure("opening",30000,[&](int) {return scene.opening(channel,2)->area==0;});
    }
    return passed?0:1;
}
