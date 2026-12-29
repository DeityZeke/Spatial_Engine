#pragma once
#include "terrain_water.hpp"

// Survey marks and excavation plans. No path is installed in the solver.
namespace reach {
using namespace spatial;
using Cell=TerrainWater::Cell;
inline constexpr TerrainWater::Site site{-892,12,16,17,-881,16,
    TerrainWater::Receiver{-881,25,21},TerrainWater::Reach{-883,25}};
constexpr unsigned index(int x,int z){return (z-site.z)*site.width+(x-site.x);}
inline constexpr Cell dam{-881,45,21},sill{-882,45,25};
enum class Plan { channel, barrier, bypass };
inline std::vector<Cell> work(const Geology &g,Plan task,bool returning=false) {
    std::vector<Cell> cells;
    auto trench=[&](int x,int z,int bottom){
        for(int y=g.surface(x,z)-1;y>=bottom;--y)cells.push_back({x,y,z});
    };
    if(task==Plan::channel) {
        for(int z=24;z>=17;--z)trench(-881,z,z==17?48:45);
    } else if(task==Plan::barrier) {
        if(returning) {
            for(int y=dam[1];y<=46;++y)cells.push_back({dam[0],y,dam[2]});
        } else trench(dam[0],dam[2],45);
    } else {
        for(int z=24;z>=20;--z)trench(-882,z,45);
    }
    return cells;
}
}
