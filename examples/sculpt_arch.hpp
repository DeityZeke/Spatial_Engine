#pragma once
#include "inspection.hpp"
#include <cmath>
#include <numbers>

// G2. Hand-built front elevations in units of 1/128 metre. Each occupied
// coordinate owns the symmetric stone span [-depth, depth) along Z.
// The profile is temporary authoring data. All later operations use the
// same material-bearing cells, oriented half-spaces and masks as the yard.
namespace clearing::masonry {
struct Course {
    int depth{},tone{};
};
inline Course elevation(int x,int y) {
    double u=std::abs(x+.5);
    if(y<150) {
        // Foot, lower moulding, five dressed blocks and a stepped impost.
        int dx=int(std::abs(u-100));
        if(y<18)return dx<30 ? Course{39-std::max({0,dx-27,y-15}),5}:Course{};
        if(y<23)return dx<26 ? Course{35,6}:Course{};
        if(y>=138) {
            int half=y<146?30:33;
            return dx<half ? Course{half+6,5}:Course{};
        }
        if(dx>=21)return {};
        int row=(y-23)/23;
        int end=(y-23)%23;
        int bevel=std::max({0,dx-18,2-end,end-20});
        int joint=end==0||end==22;
        int palette=1+(row+(x>0?1:0))%3;
        int back=28+(row+(x>0?2:0))%2;
        // A chipped edge on the east pier. Retain stone in the joint.
        int chip=row==3 && x>0 ? std::max(0, x-114+end-17):0;
        return {back-bevel-joint-chip,joint?8:palette};
    }
    double v=y-149.5,r=std::hypot(u,v);
    constexpr double step=std::numbers::pi/11;
    double angle=std::atan2(u,v);
    int sector=int(angle/step+.5);
    double seam=r*std::sin(step*.5-std::abs(angle-step*sector));
    bool key=sector==0;
    double inner=r-(key?66.:73.);
    double outer=(key?142.:130.+2.*(sector%2))-r;
    if(inner<0 || outer<0)return {};
    if(seam<1 && y>152)return {25,8};
    int edge=std::max(0,3-int(std::min({inner,outer,seam})));
    if(key) {
        double diamond=std::abs(u+std::abs(v-106)-11);
        if(diamond<=1)return {35,8};
        if(diamond<=2)return {36,6};
        if(diamond<=3)return {37,6};
        return {38-edge,4};
    }
    // Proud inner and outer mouldings follow the circular arch.
    double band=std::min(std::abs(r-78.5),std::abs(r-122.5));
    if(band<4.4 && seam>=1.5)return {33-std::max(0,int(band)-2),6};
    return {29+(sector%2)-edge,1+(sector+(x>0?1:0))%3};
}

inline inspection::Assets arch() {
    constexpr int width=272,height=294;
    std::vector<Course> columns(width*height);
    auto at=[&](int x,int y)->Course&{return columns[x+width/2+width*(y+1)];};
    for(int y=0;y<height-2;++y)for(int x=-133;x<133;++x)at(x,y)=elevation(x,y);
    std::map<mvx::Key,mvx::Block> chunks;
    for(int y=0;y<height-2;++y)for(int x=-133;x<133;++x) {
        auto [d,tone]=at(x,y);
        if(!d)continue;
        // Ease exposed steps in each layer, even behind the raised trim.
        // Keep the bearing face square at the ground.
        int left=at(x-1,y).depth,right=at(x+1,y).depth;
        int below=y?at(x,y-1).depth:d,above=at(x,y+1).depth;
        // Low-contrast clustered colour. Leave the interior coherent for
        // long runs and use the same substance on a newly cut surface.
        unsigned grain=unsigned((x+144)/5)*73856093u ^ unsigned(y/4)*19349663u;
        grain=(grain^(grain>>11))*0x45d9f3bu;
        for(int z=-d;z<d;) {
            auto &block=chunks[{x>>4,y>>4,z>>4}];
            int end=std::min(d,z+(16-(z&15)));
            for(;z<end;++z) {
                bool face=z==-d || z==d-1;
                int layer=z<0?-z:z+1;
                int sx=int(right<layer)-int(left<layer);
                int sy=int(above<layer)-int(below<layer);
                unsigned shape=0;
                if(sx && sy)shape=inspection::wedge(sx,sy);
                else if(face && (sx||sy))shape=inspection::wedge(sx,sy,z<0?-1:1);
                unsigned shade=(tone<=4 && face && grain%7==0)?8:0;
                block[(x&15)+16*((y&15)+16*(z&15))]=shape|unsigned(tone+shade);
            }
        }
    }
    return inspection::sculpt(chunks,{0,0xc6a078,0xd1ad80,0xc29b71,0xebc587,
        0xaa835e,0xdab47f,0x997858,0x78604b,0xbf9971,0xcaa679,0xbb946b,0xe4be80},128);
}
} // namespace clearing::masonry
