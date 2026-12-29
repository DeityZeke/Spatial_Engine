#pragma once
#include "strata.hpp"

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
    Polygon clip(int axis,double level,bool below) const {
        Polygon out;
        if(!n)return out;
        Vec a=p[n-1];
        for(unsigned i=0;i<n;++i) {
            Vec b=p[i];
            double u=a[axis]-level,v=b[axis]-level;
            if((u<0 && v>0) || (u>0 && v<0)) {
                // Use the same direction on a shared edge.
                auto lo=u<0?a:b,hi=u<0?b:a;
                auto q=lo+(hi-lo)*((level-lo[axis])/(hi[axis]-lo[axis]));
                if(axis==0)q.x=level;
                if(axis==1)q.y=level;
                if(axis==2)q.z=level;
                out.push(q);
            }
            if(below?v<=0:v>=0)out.push(b);
            a=b;
        }
        return out;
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
} // namespace strata_clip

// Disposable intersection of one box with accepted Strata terrain.
// Each piece occupies a triangular footprint from the horizontal bottom
// to its affine top. A cap at a bed or box limit is internal geometry.
// The ledger measures that same solid, never separate material stock.
struct StrataCell {
    struct Piece {
        Triangle top;
        double bottom;
        Rock rock;
    };
    Strata::Ledger ledger{};
    std::vector<Piece> pieces;

    size_t storageBytes() const {
        return sizeof(*this)+pieces.capacity()*sizeof(Piece);
    }

    // A valid cell can be empty. Unknown coverage, dipping beds or
    // any positive-area overlap with a roof decline the whole query.
    static std::optional<StrataCell> derive(const Strata &s,Box box) {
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
                    result.pieces.push_back({top,low,rock});
                    result.ledger[unsigned(rock)].volume+=strata_clip::volume(top,low);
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
