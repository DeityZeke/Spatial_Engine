#pragma once
#include "strata.hpp"
#include <limits>

namespace spatial {
namespace strata_clip {
using records::valid;

struct Polygon {
    // Starting with a triangle each axis clip adds at most one corner.
    // A child footprint needs up to four side planes and two Y planes.
    Vec p[9];
    unsigned n;
    explicit Polygon(Triangle t):p{t.a,t.b,t.c},n(3){}
    Polygon():n(0){}
    void push(Vec v) {valid(n<9);p[n++]=v;}
    template<class Distance,class Snap>
    Polygon clipPlane(Distance distance,Snap snap,bool below) const {
        Polygon out;
        if(!n)return out;
        Vec a=p[n-1];
        for(unsigned i=0;i<n;++i) {
            Vec b=p[i];
            double u=distance(a),v=distance(b);
            if((u<0 && v>0) || (u>0 && v<0)) {
                // Use the same direction on a shared edge.
                auto lo=u<0?a:b,hi=u<0?b:a;
                double t=u<0?u/(u-v):v/(v-u);
                out.push(snap(lo+(hi-lo)*t));
            }
            if(below?v<=0:v>=0)out.push(v==0?snap(b):b);
            a=b;
        }
        return out;
    }
    Polygon clip(int axis,double level,bool below) const {
        return clipPlane([&](Vec v){return v[axis]-level;},[&](Vec v){
            if(axis==0)v.x=level;
            if(axis==1)v.y=level;
            if(axis==2)v.z=level;
            return v;
        },below);
    }
    static double offset(Vec v,double intercept) {
        // A shared edge interpolated at large world Z can land a couple
        // of ulps off its ramp. Treat roundoff at contact as coincidence.
        double d=v.y-(v.z+intercept);
        double scale=std::max({std::abs(v.y),std::abs(v.z),std::abs(intercept)});
        return std::abs(d)<=2*std::numeric_limits<double>::epsilon()*scale?0:d;
    }
    Polygon ramp(double intercept,bool below) const {
        return clipPlane([&](Vec v){return offset(v,intercept);},
                         [&](Vec v){v.y=v.z+intercept;return v;},below);
    }
    template<class Emit> void fan(Emit emit) const {
        for(unsigned i=2;i<n;++i) {
            Triangle t{p[0],p[i-1],p[i]};
            if(cross(t.b-t.a,t.c-t.a).y>0.)emit(t);
        }
    }
};

// Restrict the occupied prism beneath a polygon to one Y interval.
// The sloped part ends exactly where a horizontal cap begins. Clamping
// just the original corner heights would distort the contact location.
template<class Emit> void band(const Polygon &p,double low,double high,Emit emit) {
    bool above=false,inside=false;
    for(unsigned i=0;i<p.n;++i) {
        above|=p.p[i].y>high;
        inside|=p.p[i].y>low;
    }
    if(!inside)return;
    if(above) {
        auto cap=p.clip(1,high,false);
        for(unsigned i=0;i<cap.n;++i)cap.p[i].y=high;
        cap.fan(emit);
    }
    p.clip(1,low,false).clip(1,high,true).fan(emit);
}

inline double volume(Triangle t,double bottom) {
    return cross(t.b-t.a,t.c-t.a).y*((t.a.y-bottom)+(t.b.y-bottom)+(t.c.y-bottom))/6.;
}

// Intersect a bed prism with lower <= Y-Z < upper. Split at the
// changes of the active top and bottom. Both are then affine over
// each triangle and its mean thickness is the mean at the corners.
template<class Emit> void rampBand(Triangle top,double low,double lower,double upper,Emit emit) {
    auto floor=[&](const Polygon &p) {
        if(!std::isfinite(lower))
            return p.fan([&](Triangle t){emit(t,low,false);});
        double split=low-lower;
        p.clip(2,split,true).fan([&](Triangle t){emit(t,low,false);});
        p.clip(2,split,false).ramp(lower,false).fan([&](Triangle t){emit(t,lower,true);});
    };
    Polygon p(top);
    if(!std::isfinite(upper))return floor(p);
    // A top coincident with the upper plane belongs to just one fan.
    if(Polygon::offset(top.a,upper)>0 || Polygon::offset(top.b,upper)>0 || Polygon::offset(top.c,upper)>0) {
        auto cap=p.ramp(upper,false).clip(2,low-upper,false);
        // The seam at Z=low-upper can round a few ulps below the bed
        // when converted back to Y. Preserve nonnegative corner depths.
        for(unsigned i=0;i<cap.n;++i)cap.p[i].y=std::max(low,cap.p[i].z+upper);
        floor(cap);
        p=p.ramp(upper,true);
        for(unsigned i=0;i<p.n;++i)p.p[i].y=std::max(low,p.p[i].y);
    }
    floor(p);
}
} // namespace strata_clip

// Disposable intersection of one box with accepted Strata terrain.
// Each piece occupies a triangular footprint between two planes.
// A cap at a bed or box limit is internal geometry.
// The ledger measures that same solid, never separate material stock.
struct StrataCell {
    struct Piece {
        Triangle top;
        double bottom;
        Rock rock;
        bool sloped{};
        double floorAt(double z) const {return sloped?z+bottom:bottom;}
        double volume() const {
            if(!sloped)return strata_clip::volume(top,bottom);
            auto depth=[&](Vec v){return v.y-floorAt(v.z);};
            auto [a,b,c]=top;
            return cross(b-a,c-a).y*(depth(a)+depth(b)+depth(c))/6.;
        }
    };
    Strata::Ledger ledger{};
    std::vector<Piece> pieces;

    size_t storageBytes() const {
        return sizeof(*this)+pieces.capacity()*sizeof(Piece);
    }

    // A valid cell can be empty. Unknown coverage, dipping beds or
    // any positive-area overlap with a roof decline the whole query.
    static std::optional<StrataCell> derive(const Strata &s,Box box) {
        return derivePrisms(s,box,[](StrataCell &result,Piece p){result.append(p);});
    }
    // Bounds on Y-Z in world metres. Either bound may be absent
    // (-infinity below, +infinity above). Equal bounds remove nothing.
    static std::optional<StrataCell> deriveBand(const Strata &s,Box box,double lower,double upper) {
        constexpr double inf=std::numeric_limits<double>::infinity();
        if(!(lower<=upper) || lower==inf || upper==-inf)return {};
        if(lower==-inf && upper==inf)return derive(s,box);
        return derivePrisms(s,box,[&](StrataCell &result,Piece p) {
            if(lower==upper)return;
            strata_clip::rampBand(p.top,p.bottom,lower,upper,[&](Triangle t,double height,bool sloped){
                result.append({t,height,p.rock,sloped});
            });
        });
    }
private:
    void append(Piece p) {
        double v=p.volume();
        if(v<=0.)return;
        pieces.push_back(p);
        ledger[unsigned(p.rock)].volume+=v;
    }
    template<class Emit> static std::optional<StrataCell> derivePrisms(const Strata &s,Box box,Emit emit) {
        for(int k=0;k<3;++k)
            if(!std::isfinite(box.lo[k]) || !std::isfinite(box.hi[k]) || box.lo[k]>=box.hi[k])
                return {};
        auto &l=s.layout();
        if(l.dipX || l.dipZ || box.lo.y<l.bottom ||
           box.lo.x<l.x.front() || box.hi.x>l.x.back() ||
           box.lo.z<l.z.front() || box.hi.z>l.z.back())return {};

        auto first=std::upper_bound(l.beds.begin(),l.beds.end(),box.lo.y,
            [](double y,const Strata::Bed &b){return y<b.base;});
        StrataCell result;
        bool supported=true;
        s.visitProjected(box.lo,box.hi,[&](const Strata::Face &face) {
            // A roof always emits an upward top. Its downward ceiling
            // would duplicate the same footprint when there is a gap.
            if(!supported || face.part==Strata::ceiling)return;
            auto p=strata_clip::Polygon(face.triangle)
                .clip(0,box.lo.x,false).clip(0,box.hi.x,true)
                .clip(2,box.lo.z,false).clip(2,box.hi.z,true);
            if(p.n<3)return;
            if(face.part!=Strata::floor) {
                p.fan([&](Triangle){supported=false;});
                return;
            }
            auto [a,b,c]=face.triangle;
            double limit=std::min(box.hi.y,std::max({a.y,b.y,c.y}));
            double low=box.lo.y;
            for(auto next=first;low<limit;++next) {
                double high=next==l.beds.end()?limit:std::min(limit,next->base);
                Rock rock=l.beds.empty()?face.rock:next[-1].rock;
                strata_clip::band(p,low,high,[&](Triangle top) {
                    emit(result,{top,low,rock});
                });
                if(high==limit)break;
                low=high;
            }
        });
        if(!supported)return {};
        for(unsigned i=1;i<result.ledger.size();++i) {
            auto &bin=result.ledger[i];
            if(bin.volume>0)bin=Geology::inventory(Rock(i),bin.volume);
        }
        return result;
    }
};
} // namespace spatial
