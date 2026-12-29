#pragma once
#include "strata_cell.hpp"

// GEO2g derived geometry control. One material, square footprints and
// upward-facing piecewise planar tops. Caps are internal cell limits.
// They never enter Strata's public surface or its material ledger.
namespace stack_fit {
using spatial::Vec;
using spatial::Triangle;
using spatial::Strata;
using spatial::records::valid;

using spatial::strata_clip::Polygon;
using spatial::strata_clip::band;
using spatial::strata_clip::volume;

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
