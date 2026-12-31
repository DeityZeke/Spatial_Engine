#include "forest.hpp"
#include "terrain.hpp"
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace forest;
using Map=Uplands::Map;
void check(bool ok,std::source_location where=std::source_location::current()){
    if(!ok)throw std::runtime_error("stand_replay.cpp "+std::to_string(where.line()));
}
auto replay(const char *name,const save::Bytes &bytes) {
    Walker camera;
    auto site=Terrain::restore(bytes,camera);
    auto &east=*site.uplands;
    east.admit(site.world());
    const auto &map=east.land();
    auto start=std::chrono::steady_clock::now();
    Stand stand(map,site.world());
    auto packet=stand.publish();
    double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::array<int,types> count{};
    int sampled=0;
    for(auto &tree:stand.trees) {
        ++count[tree.species];
        if(tree.species>=reed)continue;
        auto [x,y,z]=tree.p;
        double tx=(x-Map::x0)/Map::pitch,tz=(z-Map::z0)/Map::pitch;
        int i=int(tx),j=int(tz);
        double u=tx-i,v=tz-j;
        double a=map.height(i,j),b=map.height(i+1,j+1);
        double bed=u>=v ? a+u*(map.height(i+1,j)-a)+v*(b-map.height(i+1,j))
                        : a+v*(map.height(i,j+1)-a)+u*(b-map.height(i,j+1));
        check(std::abs(y-bed)<1.e-7);
        // GPU roots use the current terrain, even if a local grade
        // differs from the original station used for habitat selection.
        double floor=east.top(x,z);
        check(Geology::solid(site.materialAt({x,floor-.0001,z})));
        check(site.materialAt({x,floor+.0001,z})==Rock::air);
        ++sampled;
        if(tree.species==willow)check(y<100);
        if(tree.species==redwood)check(x<1150 && y<=145);
        if(y>145)check(tree.species==pine || tree.species==fir);
    }
    auto physical=site.world().checkpoint();
    auto fluid=east.crown->checkpoint();
    for(int i=0;i<heather;++i) {
        if(!count[i]){check(stand.focus[i]==-1);continue;}
        auto &tree=stand.trees.at(stand.focus[i]);
        check(tree.species==i);
        site.visitScenic(camera,{stand.viewpoint[i],tree.p+Vec{0,75*tree.scale,0},names[i]});
        check(site.materialAt(camera.eye)==Rock::air);
        if(i<reed)for(bool crown:{false,true}) {
            site.visitScenic(camera,stand.inspect(tree.species,crown),.5);
            check(site.materialAt(camera.eye)==Rock::air);
        }
    }
    for(unsigned i=0;i<Map::landmarks;++i){
        auto view=map.landmark(i);
        site.visitScenic(camera,view);
        check(site.materialAt(camera.eye)==Rock::air);
        double distance=spatial::length(view.aim-camera.eye);
        check(distance>0 && spatial::length(camera.eye+camera.forward()*distance-view.aim)<1.e-7);
    }
    east.publish([](unsigned,auto){});
    site.visitWest(camera,7);
    east.retire();
    check(!east.live());
    east.admit(site.world());
    check(physical==site.world().checkpoint() && fluid==east.crown->checkpoint());
    Stand again(east.land(),site.world());
    check(packet==again.publish() && stand.viewpoint==again.viewpoint && stand.focus==again.focus);
    auto next=site.checkpoint(camera);
    auto reload=Terrain::restore(next,camera);
    reload.uplands->admit(reload.world());
    check(Stand(reload.uplands->land(),reload.world()).publish()==packet);
    std::cout<<name<<" seed "<<site.world().regionSeed()<<" trees "<<sampled<<" bytes "<<packet.size()*4
             <<" ms "<<elapsed<<" by kind";
    for(int n:count)std::cout<<" "<<n;
    std::cout<<'\n';
    return packet;
}
}
int main(int argc,char **argv) {
    library();
    std::vector<Word> expected;
    for(unsigned seed:{3701u,1u,7793u,9187u}){
        Terrain t;
        t.populate(true,true,seed,true,Map::Recipe::wild);
        Walker w;
        t.visitScenic(w,t.uplands->land().landmark(0));
        auto data=replay("fresh",t.checkpoint(w));
        if(expected.empty())expected=data;
        else check(data!=expected);
    }
    for(int i=1;i<argc;++i)check(replay(argv[i],save::read(argv[i]))==expected);
}
