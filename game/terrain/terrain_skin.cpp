#include "terrain.hpp"

namespace clearing {
LandSkin Terrain::skin(double x,double z) const {
    return landSkin(ground,x,z,[&](int i,int k){
        if(auto h=preparedElevation(i,k))return double(*h);
        return station(ground,i,k);
    });
}

Terrain::Cell Terrain::parcelAddress(Vec p) const {
    int y=ground.riverlands() && !eastern(p)?skin(p.x,p.z).layer(p.y):int(std::floor(p.y));
    return {int(std::floor(p.x)),y,int(std::floor(p.z))};
}

double Terrain::supportHeight(double x,double z) const {
    x=std::clamp(x,-1999.5,1999.5);
    z=std::clamp(z,-1999.5,1999.5);
    if(eastern({x,0,z}))return uplands->top(x,z);
    if(auto local=profile({x,0,z}))return local->height();
    int i=int(std::floor(x)),j=int(std::floor(z));
    auto s=skin(x,z);
    // Most admitted points only need the top parcel. An excavated
    // column or a natural shaft may expose a different floor.
    if(Geology::solid(preparedCell({i,s.top-1,j})))return s.height;
    return ground.surface(i,j)+s.shift();
}

std::optional<Terrain::Target> Terrain::skinRay(Vec eye,Vec d,double reach,Picking mode) const {
    std::optional<Target> result;
    auto face=[&](int,int,Vec p) {
        return mode==Picking::reuse?skin(p.x,p.z):landSkin(ground,p.x,p.z);
    };
    landRay(eye,d,reach,face,[&](int x,int y,int z,double t) {
        Vec centre{x+.5,y+.5,z+.5};
        if(eastern(centre) || (hasBasin() && formations::BasinSite::side(centre)>=0) ||
           (layers && y>=-12 && layers->column(centre.x,centre.z)))return false;
        Cell cell{x,y,z};
        auto m=mode==Picking::reuse?preparedCell(cell):Rock::unknown;
        if(m==Rock::unknown)m=ground.sample(x,y,z);
        if(!Geology::solid(m))return false;
        result=Target{cell,m,t};
        return true;
    });
    return result;
}
} // namespace clearing
