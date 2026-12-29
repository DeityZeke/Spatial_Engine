#pragma once
#include "shape_profiles.hpp"
#include "strata.hpp"
#include <compare>

namespace formations {
// Geography authoring policy. The profile is a generator input. Only the
// resulting Strata support owns edits, contacts and material quantities.
struct ShapeSpec {
    unsigned mask=9,diagonal{},curve{},scale{},bands=4;
    auto operator<=>(const ShapeSpec &) const=default;
    bool valid() const {
        return mask<16 && diagonal<2 && curve<3 && scale<3 &&
               (bands==2 || bands==4 || bands==8);
    }
    double side() const {return scale==0?4.:scale==1?1.:.125;}
    double bend() const {return curve==0?0.:curve==1?-1.:1.;}
    // A quarter turn puts the other diagonal on the provider's normal
    // low-low to high-high split. The authored corners stay in world space.
    spatial::Vec local(spatial::Vec p) const {
        return diagonal?spatial::Vec{-p.z,p.y,p.x}:p;
    }
};

namespace shape_detail {
// Terraced outcrops on opposite sides of a winding cleft. Each entry is
// the number of complete rises at one corner of the 11 by 11 assembly.
inline unsigned terraces(unsigned x,unsigned z) {
    constexpr const char *heights[]{
        "000000000000",
        "000000001100",
        "001100012210",
        "012210013210",
        "012310012100",
        "013321001100",
        "012321001210",
        "011210012310",
        "001100123310",
        "000000122110",
        "000000011000",
        "000000000000"
    };
    return unsigned(heights[z][x]-'0');
}
// Adjacent tiles read identical corner stacks. A common bend and
// segmentation therefore also agree at every intervening edge point.
inline unsigned levels(ShapeSpec s,unsigned tiles,unsigned x,unsigned z) {
    if(tiles==11)return terraces(x,z);
    unsigned first=tiles/2;
    return (s.mask>>(((x+first)&1)+2*((z+first)&1)))&1;
}
inline unsigned maskAt(ShapeSpec s,unsigned tiles,unsigned x,unsigned z,unsigned layer) {
    unsigned m=0;
    for(unsigned i=0;i<4;++i)
        if(levels(s,tiles,x+(i&1),z+(i>>1))>layer)m|=1u<<i;
    return m;
}
inline double height(ShapeSpec s,unsigned tiles,unsigned i,unsigned j) {
    unsigned x=std::min(i/s.bands,tiles-1),z=std::min(j/s.bands,tiles-1);
    double u=double(i-x*s.bands)/s.bands,v=double(j-z*s.bands)/s.bands;
    double y=0.;
    for(unsigned k=0;k<(tiles==11?3u:1u);++k) {
        unsigned mask=maskAt(s,tiles,x,z,k);
        y+=profiles::Profile(mask,s.diagonal,s.bands,s.bend()).height(u,v);
    }
    return y*s.side();
}

// A binary corner triangle has a constant height or a gradient parallel
// to one of the two axes or their difference in chart coordinates.
// Every band breakpoint is thus on an edge of this conforming grid.
// Stacking several ramps sums affine functions on the same triangles.
inline spatial::Strata::Layout build(ShapeSpec s,unsigned tiles) {
    using spatial::Rock;
    spatial::records::valid(s.valid() && (tiles==1 || tiles==3 || tiles==11));
    spatial::Strata::Layout l;
    l.bottom=-8;
    double side=s.side(),half=side*tiles*.5;
    unsigned count=tiles*s.bands;
    // The narrow sloping rim connects the specimen to its support. The
    // chart stays 48 m across so all existing lab bounds still apply.
    l.x={-24.,-half-side/32};
    for(unsigned i=0;i<=count;++i)l.x.push_back(i*side/s.bands-half);
    l.x.push_back(half+side/32);l.x.push_back(24.);
    l.z=l.x;
    for(unsigned j=0;j<l.z.size();++j)for(unsigned i=0;i<l.x.size();++i) {
        bool inside=i>=2 && j>=2 && i<=count+2 && j<=count+2;
        double y=-side*.2;
        if(inside)y=height(s,tiles,s.diagonal?j-2:i-2,s.diagonal?count-(i-2):j-2);
        // Keep the sample's boundaries crisp. Blend only interior
        // stations on curved profiles and within the larger outcrop.
        unsigned group=inside && (s.curve || tiles==11) &&
                       (i-2)%s.bands && (j-2)%s.bands?1:0;
        l.nodes.push_back({y,y,y,Rock::sandstone,Rock::sandstone,group,group});
    }
    l.beds={{-8,Rock::granite},{-.17*side,Rock::shale},{-.05*side,Rock::sandstone},
            {.28*side,Rock::limestone},{.35*side,Rock::sandstone},
            {.75*side,Rock::limestone},{.80*side,Rock::sandstone}};
    if(tiles==11)l.beds.insert(l.beds.end(),{
        {1.12*side,Rock::shale},{1.19*side,Rock::sandstone},
        {1.76*side,Rock::limestone},{1.88*side,Rock::sandstone},
        {2.5*side,Rock::limestone},{2.66*side,Rock::sandstone},{2.94*side,Rock::clay}});
    return l;
}
} // namespace shape_detail
} // namespace formations
