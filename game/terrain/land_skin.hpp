#pragma once
#include "geology.hpp"
#include <algorithm>
#include <cmath>

namespace clearing {
// The fixed water and air experiments own literal metre cells. The
// entrance, gallery and chamber tours retain their original passages.
// Stored once per loaded column in the corner stencil, bit 20.
inline bool metreSite(const spatial::Geology &g,int x,int z) {
    if(!g.riverlands())return true;
    auto in=[&](int a,int b,int w,int h){return x>=a && x<a+w && z>=b && z<b+h;};
    if(in(-216,-23,22,16) || in(280,258,22,16) || in(-892,12,16,17) ||
       in(-264,1258,23,21) || in(-20,-19,80,128))return true;
    if(x< -1200 && z>1200) {
        auto centre=g.westView(5).aim;
        return in(int(std::floor(centre.x))-64,int(std::floor(centre.z))-112,136,224);
    }
    return false;
}

// Each column of parcels follows two planar halves per centre lattice
// square. All vertical intervals in a column translate by the same amount.
// This shear preserves volume and leaves the GEO1 material keys intact.
struct LandSkin {
    double height,dx,dz;
    int top;
    double shift() const {return height-top;}
    int layer(double y) const {return int(std::floor(y-shift()));}
};
inline LandSkin planes(double a,double b,double c,double d,double u,double v) {
    double dx=u>=v?b-a:d-c,dz=u>=v?d-b:c-a;
    return {a+dx*u+dz*v,dx,dz,int(std::floor((v<.5?(u<.5?a:b):(u<.5?c:d))+.5))};
}
template<class Height>
LandSkin landSkin(const spatial::Geology &g,double x,double z,Height h) {
    int i=int(std::floor(x-.5)),k=int(std::floor(z-.5));
    if(metreSite(g,int(std::floor(x)),int(std::floor(z)))) {
        int top=int(std::floor(h(int(std::floor(x)),int(std::floor(z)))+.5));
        return {double(top),0,0,top};
    }
    return planes(h(i,k),h(i+1,k),h(i,k+1),h(i+1,k+1),x-.5-i,z-.5-k);
}
inline double station(const spatial::Geology &g,int i,int k) {
    int bound=g.extent()/2;
    return float(g.relief(std::clamp(i,-bound,bound-1)+.5,std::clamp(k,-bound,bound-1)+.5));
}
inline LandSkin landSkin(const spatial::Geology &g,double x,double z) {
    return landSkin(g,x,z,[&](int i,int k){return station(g,i,k);});
}

// Split at column sides, station lines and the common diagonal. Between
// events a world ray is a straight line in material space. Visit just
// the layers crossed, including when travelling horizontally uphill.
template<class Surface,class Visit>
bool landRay(spatial::Vec eye,spatial::Vec d,double limit,Surface skin,Visit visit) {
    auto edge=[](double p,double v){
        if(std::abs(v)<1.e-12)return 1.e30;
        return ((v>0?std::floor(p)+1:std::ceil(p)-1)-p)/v;
    };
    for(double t=0.;t<limit;) {
        auto q=eye+d*(t+1.e-9);
        double span=std::min({edge(2*q.x,2*d.x),edge(2*q.z,2*d.z),edge(q.x-q.z,d.x-d.z)});
        double end=std::min(limit,t+1.e-9+span);
        auto p=eye+d*((t+end)*.5);
        int x=int(std::floor(p.x)),z=int(std::floor(p.z));
        auto s=skin(x,z,p);
        double speed=d.y-s.dx*d.x-s.dz*d.z;
        double h=p.y-s.shift()-speed*((end-t)*.5);
        int y=int(std::floor(h+(speed<0?-1.e-9:1.e-9)));
        if(y<s.top || h+speed*(end-t)<=s.top) {
            double enter=t;
            if(y>=s.top && speed<0.) {
                y=s.top-1;
                enter=std::max(t,t+(s.top-h)/speed);
            }
            while(enter<end && y<s.top) {
                if(visit(x,y,z,enter))return true;
                if(std::abs(speed)<1.e-12)break;
                y+=speed>0.?1:-1;
                enter=t+(y+(speed<0.)-h)/speed;
            }
        }
        t=end;
    }
    return false;
}
} // namespace clearing
