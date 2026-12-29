#pragma once
#include "cell_shapes.hpp"

// GEO2f headless controls. The four bits name the raised corners at
// (0,0), (1,0), (0,1), (1,1). They are local research codes, never MVX IDs.
namespace profiles {
using spatial::Vec;
using spatial::Triangle;
using Corners=std::array<double,4>;

inline double linear(Corners h,bool reverse,double x,double z) {
    if(reverse) {
        x=1.-x;
        std::swap(h[0],h[1]);
        std::swap(h[2],h[3]);
    }
    return (1.-std::max(x,z))*h[0]+std::abs(x-z)*h[x>z?1:2]+std::min(x,z)*h[3];
}

// Integrate the two triangles beneath a height field over a unit footprint.
inline double mean(Corners h,bool reverse) {
    return (h[0]+h[1]+h[2]+h[3]+(reverse?h[1]+h[2]:h[0]+h[3]))/6.;
}

class Profile {
    uint8_t mask;
    bool reverse;
    uint8_t count;
    double bend;
    double node(double t) const {return t+bend*t*(1.-t);}
    double value(unsigned index) const {return (mask>>index)&1;}
public:
    Profile(unsigned raised,bool flip,unsigned segments=1,double b=0)
        :mask(uint8_t(raised)),reverse(flip),count(uint8_t(segments)),bend(b) {
        if(raised>=16 || !segments || segments>16 || !(std::abs(b)<=1.))
            throw std::invalid_argument("corner profile");
    }
    double height(double x,double z) const {
        double t=linear({value(0),value(1),value(2),value(3)},reverse,x,z);
        if(count==1)return t;
        double i=std::floor(t*count);
        return std::lerp(node(i/count),node((i+1.)/count),t*count-i);
    }
    // Split each binary triangle into bands perpendicular to its gradient.
    // Each band has a disjoint projected interior. Emit only the exposed
    // faces, including for a recess where a convex hull would add material.
    template<class Emit> void surface(Emit emit) const {
        auto vertex=[&](unsigned i){return Vec{double(i&1),value(i),double(i>>1)};};
        auto bands=[&](Vec a,Vec b,Vec c){
            if(a.y==b.y && b.y==c.y) {emit(Triangle{a,b,c});return;}
            // Move the lone high or low vertex to a, preserving winding.
            if(b.y!=c.y && a.y==b.y) {std::swap(a,c);std::swap(b,c);}
            else if(b.y!=c.y) {std::swap(a,b);std::swap(b,c);}
            auto edge=[&](Vec end,double t){
                Vec p=a+(end-a)*t;
                p.y=node(p.y);
                return p;
            };
            Vec u=a,v=a;
            for(unsigned i=1;i<=count;++i) {
                Vec p=edge(b,double(i)/count),q=edge(c,double(i)/count);
                emit(Triangle{u,p,q});
                if(i>1)emit(Triangle{u,q,v});
                u=p;v=q;
            }
        };
        auto a=vertex(0),b=vertex(1),c=vertex(2),d=vertex(3);
        if(reverse) {bands(a,c,b);bands(c,d,b);}
        else {bands(a,c,d);bands(a,d,b);}
    }
    // Along a shared X boundary both profiles are linear between the
    // union of their breakpoints. Increasing Z on both sides.
    bool joinsEast(const Profile &east) const {
        for(unsigned n:{count,east.count})for(unsigned j=0;j<=n;++j) {
            double z=double(j)/n;
            if(std::abs(height(1.,z)-east.height(0.,z))>1.e-12)return false;
        }
        return true;
    }
};

// A compact native candidate for a single boundary cube over an implicit
// solid column. Opposite highs need an extra split and fail this candidate.
struct Native {
    unsigned shape;
    bool swapXZ,flipX,flipZ;
    double height(double x,double z) const {
        if(swapXZ)std::swap(x,z);
        x=flipX ? .5-x : x-.5;
        z=flipZ ? .5-z : z-.5;
        double y=1.;
        spatial::cellPlanes(shape,[&](Vec n,double h){
            if(n.y<=0)throw std::invalid_argument("native profile needs upper planes");
            y=std::min(y,.5+(h-n.x*x-n.z*z)/n.y);
        });
        return y;
    }
};
inline std::optional<Native> native(unsigned mask) {
    switch(mask) {
    case 15:return Native{0,false,false,false};
    case  3:return Native{2,true,true,false};
    case 12:return Native{2,true,false,false};
    case  5:return Native{2,false,true,false};
    case 10:return Native{2,false,false,false};
    case  0:case 6:case 9:return {};
    default:
        if(mask>15)throw std::invalid_argument("native mask");
        // Shape 3 rises toward (1,1). Shape 8 lowers only (1,1).
        bool rise=(mask&(mask-1))==0;
        auto single=rise?mask:15-mask;
        return Native{rise?3u:8u,false,bool(single&5),bool(single&3)};
    }
}
} // namespace profiles
