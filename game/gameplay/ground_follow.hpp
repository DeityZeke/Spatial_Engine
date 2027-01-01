#pragma once
#include "land_skin.hpp"

namespace clearing {
// Survey camera policy for metre cells. The first free cell above the
// highest solid may be on a roof, several levels above the visitor.
template<class Surface>
inline bool followGround(const spatial::Geology &ground,spatial::Vec previous,
                         spatial::Vec &p,int steps,Surface skin) {
    using namespace spatial;
    if(std::abs(p.x)>=ground.extent()*.5-.25 || std::abs(p.z)>=ground.extent()*.5-.25)
        return false;
    constexpr int riser=3; // also covers the excavated waterfall step
    struct Band {
        int floor,ceiling;
        bool open() const {return floor<ceiling;}
    };
    auto band=[&](const Geology::Column &c,int y) -> Band {
        if(ground.sample(c,y)!=Rock::air)return {};
        int low=std::min(c.top,y),high=y+1;
        while(ground.sample(c,low-1)==Rock::air)--low;
        if(low==-ground.depth())return {}; // no known floor
        while(high<c.top && ground.sample(c,high)==Rock::air)++high;
        return {low,high>=c.top?560:high};
    };
    // Try the existing floor first, even if the eye is currently above a
    // lower lintel. Only step onto a ledge through a shared air interval.
    auto adjacent=[&](int x,int z,Band from,int eye) -> Band {
        auto c=ground.column(x,z);
        for(int y=from.floor;y<from.ceiling && y<=from.floor+riser;++y)
            if(ground.sample(c,y)==Rock::air)return band(c,y);
        // An eye descending across a shaft can still leave at its current level.
        return eye>from.floor+riser?band(c,eye):Band{};
    };
    auto cell=[](double a){return int(std::floor(a));};
    double before=skin(previous),after=skin(p);
    int u=cell(previous.x),v=cell(previous.z),y=cell(previous.y-before);
    int a=cell(p.x),b=cell(p.z);
    Band here=band(ground.column(u,v),y);
    if(!here.open())return false;
    Band next=a==u && b==v?here:adjacent(a,b,here,y);
    if(!next.open())return false;
    double low=std::max(here.floor+before,next.floor+after);
    double high=std::min(here.ceiling+before,next.ceiling+after);
    if(a!=u && b!=v) {
        // A diagonal substep must not cut through the corner of a wall.
        for(Vec corner:{Vec{p.x,0,previous.z},Vec{previous.x,0,p.z}}) {
            auto side=adjacent(cell(corner.x),cell(corner.z),here,y);
            double shift=skin(corner);
            low=std::max(low,side.floor+shift);
            high=std::min(high,side.ceiling+shift);
        }
    }
    if(low>=high)return false;
    // Blend cell centres only along neighbouring walkable floors. Ignore
    // closed walls and shafts when smoothing the path on this side.
    auto floor=[&](int x,int z) {
        if(x==a && z==b)return double(next.floor);
        auto n=adjacent(x,z,next,next.floor);
        return double(n.open() && std::abs(n.floor-next.floor)<=riser?n.floor:next.floor);
    };
    int x=cell(p.x-.5),z=cell(p.z-.5);
    auto row=[&](int k){return std::lerp(floor(x,k),floor(x+1,k),p.x-.5-x);};
    // The exposed surface already supplies a continuous floor. Blending
    // neighbouring parcel numbers here would smooth the same slope twice.
    double target=(ground.riverlands()?next.floor+after:std::lerp(row(z),row(z+1),p.z-.5-z))+2.4;
    target=std::clamp(target,low+.5,high-.5);
    double error=target-previous.y;
    double limit=std::clamp(.023*std::abs(error),.095,1.)/steps;
    p.y=previous.y+std::clamp(error*(1.-std::pow(.77,1./steps)),-limit,limit);
    // Ease up to a step or duck beneath a low roof before crossing. The
    // segment interpolated for display must also fit through the opening.
    if(previous.y<low+.35 || previous.y>high-.35) {
        p.x=previous.x;
        p.z=previous.z;
    }
    return true;
}
inline bool followGround(const spatial::Geology &g,spatial::Vec previous,spatial::Vec &p,int steps) {
    return followGround(g,previous,p,steps,[&](spatial::Vec q){
        return g.riverlands()?landSkin(g,q.x,q.z).shift():0.;
    });
}
} // namespace clearing
