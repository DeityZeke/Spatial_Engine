#include "condensed.hpp"
#include "regions.hpp"
#include "lighting.hpp"
#include <iostream>

using namespace spatial;
static void require(bool b) {
    if(!b) throw std::logic_error("Region contract");
}
template<class F> static void refused(F f) {
    try { f(); } catch(const std::logic_error &) { return; }
    throw std::runtime_error("Expected rejection");
}

int main() {
    using Field=Condensed<uint32_t>;
    auto stone=Field::Value::solid(1),ore=Field::Value::solid(2);
    GridBox cube{{0,0,0},{16384,16384,16384}},corner{{0,0,0},{8,8,8}};
    Field material(cube,8,stone);
    Condensed<double> heat(cube,1,{Coverage::uniform,16.});
    auto warm=heat.painted({{0,64,0},{16384,65,16384}},{Coverage::uniform,95.});
    require(warm.summary().leaves==3 && warm.at({3,64,7}).payload==95.);
    require(heat.summary().leaves==1 && material.summary().leaves==1);
    constexpr uint64_t cells=uint64_t(2048)*2048*2048;
    auto cut=material.painted(corner,{});
    require(material.summary().occupied==cells && cut.summary().occupied==cells-1);
    require(cut.summary().leaves==4 && cut.summary().state==Coverage::partial);
    require(cut.at({7,7,7}).state==Coverage::empty && cut.at({7,7,8})==stone);
    auto mixed=cut.painted(corner,ore);
    require(mixed.summary().state==Coverage::mixedSolid && mixed.summary().occupied==cells);
    int visits=0;
    mixed.visit([&](GridBox,auto s,auto){++visits;return s.state!=Coverage::mixedSolid;});
    require(visits==1);
    auto repaired=mixed.painted(corner,stone);
    require(repaired.summary().leaves==1 && repaired.summary().occupied==cells && cut.summary().leaves==4);
    auto unknown=cut.painted(corner,{Coverage::unavailable,17});
    require(!unknown.summary().occupied && unknown.at({1,1,1}).state==Coverage::unavailable);
    auto rule=unknown.painted(corner,{Coverage::procedural,101});
    require(!rule.summary().occupied && rule.at({1,1,1}).payload==101);
    refused([&]{material.painted(corner,{},1);});
    refused([&]{material.painted({{1,2,3},{9,10,11}},{});});
    refused([&]{material.at({16384,1,1});});
    require(material.summary().occupied==cells);
    std::cout<<"16 m stone "<<cells<<" cells, leaves before/cut/repair 1/"<<cut.summary().leaves<<"/1\n";

    // Dense oracle for overlapping edits including negative and thin supports.
    GridBox small{{-8,0,0},{8,9,7}};
    Field f(small,1);
    uint32_t dense[16][9][7]{};
    uint32_t seed=467;
    auto random=[&](int n){ seed=seed*1664525u+1013904223u;return int((seed>>8)%n); };
    for(int i=0;i<150;++i) {
        int x=random(16),y=random(9),z=random(7),a=x+1+random(16-x),b=y+1+random(9-y),c=z+1+random(7-z);
        unsigned value=random(4);
        f=f.painted({{x-8,y,z},{a-8,b,c}},value?Field::Value::solid(value):Field::Value{});
        unsigned count=0;
        for(int u=0;u<16;++u) for(int v=0;v<9;++v) for(int w=0;w<7;++w) {
            auto &d=dense[u][v][w];
            if(u>=x && u<a && v>=y && v<b && w>=z && w<c) d=value;
            require(f.at({u-8,v,w}).payload.value_or(0)==d);
            count+=d!=0;
        }
        require(f.summary().occupied==count);
    }

    std::vector<RegionEntry> entries{{{{-48,0,-1},{72,1,1}},42},{{{-5,0,-3},{-1,1,3}},84}};
    std::vector<PointLight> lights;
    for(unsigned i=0;i<240;++i) {
        float x=float(random(128)-64),z=float(random(128)-64);
        lights.push_back({x,1,z,4.f+random(16),1,1,1,i});
    }
    LightField flat(lights);
    for(unsigned side:{8,16,32,64}) {
        RegionIndex tree(entries,side);
        unsigned hits=0;
        tree.visit([](Box b){return b.contains({70,.5,0});},[&](uint32_t id){hits+=id==42;});
        require(hits==1);
        auto stats=tree.visit([](Box){return false;},[](uint32_t){require(false);});
        require(stats.regions==1 && stats.skipped==2 && !stats.entries);
        LightField indexed(lights,side);
        auto same=[](auto a,auto b){return std::equal(a.begin(),a.end(),b.begin(),b.end());};
        require(same(flat.starts(),indexed.starts()) && same(flat.indices(),indexed.indices()));
    }
    entries.push_back(entries.front());
    refused([&]{RegionIndex duplicate(entries,16);});
}
