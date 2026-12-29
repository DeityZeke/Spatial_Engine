#pragma once
#include "strata.hpp"

// GEO2g derived geometry control. One material, square footprints and
// upward-facing piecewise planar tops. Caps are internal cell limits.
// They never enter Strata's public surface or its material ledger.
namespace stack_fit {
using spatial::Vec;
using spatial::Triangle;
using spatial::Strata;
using spatial::records::valid;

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
inline double roof(std::span<const Triangle> pieces,double bottom,double x,double z) {
    for(auto t:pieces) {
        Vec a=t.b-t.a,b=t.c-t.a,o=Vec{x,0,z}-t.a;
        auto d=cross(a,b).y,u=cross(o,b).y,v=cross(a,o).y;
        double slack=d*1.e-10;
        if(u>=-slack && v>=-slack && u+v<=d+slack)
            return t.a.y+(u*a.y+v*b.y)/d;
    }
    return bottom;
}

// One sample cell per partial height interval. The full column below
// the first interval needs only a count. No air cells are materialized.
struct Store {
    struct Column {uint32_t first;uint16_t full,count;};
    double side;
    std::vector<Column> columns;
    std::vector<uint32_t> ends{0};
    std::vector<Triangle> pieces;
    explicit Store(double pitch):side(pitch) {valid(side>=spatial::pitch && side<=65536.);}
    void append(std::span<const Triangle> tops) {
        valid(!tops.empty());
        double lo=side*65536.,hi=0.;
        for(auto t:tops) {
            valid(cross(t.b-t.a,t.c-t.a).y>0.);
            for(Vec p:{t.a,t.b,t.c}) {
                valid(p.y>=0. && p.y<=65535.*side);
                lo=std::min(lo,p.y);hi=std::max(hi,p.y);
            }
        }
        unsigned full=unsigned(std::floor(lo/side)),last=unsigned(std::ceil(hi/side));
        valid(ends.size()+last-full<=UINT32_MAX);
        columns.push_back({uint32_t(ends.size()-1),uint16_t(full),uint16_t(last-full)});
        for(unsigned k=full;k<last;++k) {
            for(auto t:tops)
                band(Polygon(t),k*side,(k+1)*side,[&](Triangle f){pieces.push_back(f);});
            valid(pieces.size()<=UINT32_MAX);
            ends.push_back(uint32_t(pieces.size()));
        }
    }
    std::span<const Triangle> layer(Column c,unsigned j) const {
        auto start=ends[c.first+j],end=ends[c.first+j+1];
        return std::span(pieces).subspan(start,end-start);
    }
    double height(unsigned index,double x,double z) const {
        auto c=columns[index];
        for(unsigned j=c.count;j>0;--j) {
            auto low=side*(c.full+j-1);
            double y=roof(layer(c,j-1),low,x,z);
            if(y>low)return y;
        }
        return side*c.full;
    }
    bool occupied(unsigned index,Vec p) const {
        auto c=columns[index];
        if(p.y<0 || p.y>=(c.full+c.count)*side)return false;
        auto k=unsigned(p.y/side);
        return k<c.full || p.y<roof(layer(c,k-c.full),side*k,p.x,p.z);
    }
    double inventory() const {
        double sum=0;
        for(auto c:columns) {
            sum+=side*side*side*c.full;
            for(unsigned j=0;j<c.count;++j)
                for(auto f:layer(c,j))sum+=volume(f,side*(c.full+j));
        }
        return sum;
    }
    size_t bytes() const {
        return sizeof(*this)+columns.capacity()*sizeof(Column)+ends.capacity()*sizeof(uint32_t)+
               pieces.capacity()*sizeof(Triangle);
    }
};

// A regular, unwarped chart can supply a single column without
// extracting the complete surface. Each of its two supporting triangles
// can produce three pieces when a second slope crosses it.
inline void project(const Strata &source,Store &store,unsigned i,unsigned j) {
    auto &l=source.layout();
    valid(l.joinedFloor && l.beds.size()==1 && l.bottom<=0 && l.warp.positions.empty());
    valid(i<l.x.size()-1 && j<l.z.size()-1);
    valid(l.x[i+1]-l.x[i]==store.side && l.z[j+1]-l.z[j]==store.side);
    Vec centre{l.x[i]+.5*store.side,0,l.z[j]+.5*store.side};
    Triangle faces[6];
    size_t count=0;
    source.visitProjected(centre,centre,[&](const Strata::Face &f){
        valid(f.part==Strata::floor && count<6);
        faces[count++]=f.triangle;
    });
    store.append({faces,count});
}

// Split the already accepted pieces in X, Z and Y. Never call the
// generator or change a bend's segment count during this operation.
template<class Emit>
void subdivide(std::span<const Triangle> parent,Vec origin,double side,Emit emit) {
    double half=side*.5;
    for(unsigned child=0;child<8;++child) {
        Vec p=origin+Vec{double(child&1),double((child>>1)&1),double(child>>2)}*half;
        for(auto t:parent) {
            auto q=Polygon(t).clip(0,p.x,false).clip(0,p.x+half,true)
                             .clip(2,p.z,false).clip(2,p.z+half,true);
            band(q,p.y,p.y+half,[&](Triangle f){emit(child,p,f);});
        }
    }
}
} // namespace stack_fit
