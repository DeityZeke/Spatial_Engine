#pragma once
#include "inspection.hpp"
#include "sculpt.hpp"

// Only the two closest tapered limbs can contribute to a fillet. The
// temporary authoring field is discarded once the cells are chosen.
namespace clearing::woodcraft {
using spatial::Vec;
using Candidates=std::vector<const sculpt::Limb *>;
using Bins=std::map<mvx::Key,Candidates>;
constexpr double relief=.009, blend=.088, pitch=1./128;
inline Bins candidates() {
    Bins lists;
    auto add=[&](const sculpt::Limb &l) {
        // Half diagonal sqrt(3)/16 m. Radius at every point of the
        // centreline is bounded by the larger endpoint radius.
        double r=std::max(l.r,l.s)+relief+blend+3*pitch;
        mvx::Key low,high;
        for(int j=0;j<3;++j) {
            low[j]=int(std::floor(8*(std::min(l.a[j],l.b[j])-r)));
            high[j]=int(std::floor(8*(std::max(l.a[j],l.b[j])+r)));
        }
        for(int y=std::max(low[1],0);y<=high[1];++y)
        for(int z=low[2];z<=high[2];++z)
        for(int x=low[0];x<=high[0];++x) {
            Vec p{(x+.5)/8,(y+.5)/8,(z+.5)/8};
            Vec v=l.b-l.a;
            double t=std::clamp(dot(p-l.a,v)/dot(v,v),0.,1.);
            if(length(p-l.a-v*t)<=r+std::sqrt(3.)/16)
                lists[{x,y,z}].push_back(&l);
        }
    };
    for(auto &l:sculpt::tree_form::stem)add(l);
    for(auto &l:sculpt::tree_form::roots)add(l);
    return lists;
}
struct Bark {
    double d,wood,hollow,ridge,cut;
    unsigned color(Vec p) const {
        double x=p.x,y=p.y,z=p.z;
        if(hollow<.016)return 1;
        if(wood<-.039 || (wood<-.017 && cut>-.012))return 8;
        if(y<.28 && ridge+.55*std::sin(12*z-6*x)+.47*std::sin(10*y+15*x)>.62)return 7;
        if(wood<-.022)return 6;
        double twist=15*x-4*y+.7*std::sin(6*y)+12*z;
        int grain=int(std::floor(3*twist+.47*std::sin(12*y+25*x)+.32*std::sin(57*z-8*y)));
        unsigned n=(unsigned(grain)*0x7feb352dU)^(unsigned(int(7*y+ridge))*0x846ca68bU);
        return unsigned(2+((n^(n>>13))%3)+(ridge>.44));
    }
};
inline Bark sample(Vec p,const Candidates &parts) {
    double near1=1,near2=1;
    for(auto l:parts) {
        double a=l->distance(p);
        if(a<near1) {near2=near1;near1=a;}
        else near2=std::min(a,near2);
    }
    if(near1>relief+blend/4+2*pitch)return {1,1,1,0,0};
    double d=sculpt::join(near1,near2,blend);
    double x=p.x,y=p.y,z=p.z;
    double cut=y-.11*x+.07*z-2.148;
    if(x<-.68)cut=std::max(cut,.014*std::sin(65*z)+y-1.926);
    if(x>.7)cut=std::max(cut,x+.19*y-1.109);
    double hollow=length(Vec{x-.004,(y-1.026)*.73,z-.199})-.068;
    double ridge=std::sin(41*x+24*z+2*y)*std::sin(15*x-32*z+.7*y);
    // Round the lip of the cavity into the bark and bevel the sawn edges.
    double flute=std::sin(99*x-56*z-6*y+1.6*std::sin(9*y+14*z));
    double furrow=std::max(0.,flute-.52)*(.5-.5*std::sin(8*y+12*x));
    double surface=-sculpt::join(relief*ridge-d-.009*furrow,hollow,.027);
    return {std::max({surface,cut,surface+cut+.005}),d,hollow,ridge,cut};
}

// Fit the slope through a cell to the eight lattice samples shared with
// its neighbours. Each component is the difference of opposing face means.
// Reuse a round MVX shoulder at exposed ridges and the sawn lip.
inline unsigned material(Vec p,const Candidates &parts,std::vector<inspection::Slope> &slopes) {
    auto f=sample(p,parts);
    if(f.d>1.5*pitch)return 0;
    if(f.d< -1.5*pitch)return f.color(p);
    Vec g{};
    double sum=0;
    for(int i=0;i<8;++i) {
        Vec q{(i&1)-.5,(i>>1&1)-.5,(i>>2)-.5};
        double d=sample(p+q*pitch,parts).d;
        g=g+q*d;
        sum+=d;
    }
    double limit=.5*(std::abs(g.x)+std::abs(g.y)+std::abs(g.z)),h=-.25*sum;
    double mag=length(g);
    if(h<=-limit+.001*mag)return 0;
    if(h>=limit-.001*mag)return f.color(p);
    auto axis=[&](int a){return (a+1)*(g[a]<0?-1:1);};
    int i=0,j=1,k=2;
    auto order=[&](int &a,int &b){if(std::abs(g[a])<std::abs(g[b]))std::swap(a,b);};
    order(i,j);order(j,k);order(i,j);
    if((f.cut>-.012 || f.hollow<.02 || f.ridge>.58) &&
       h>.45*mag && h<.53*mag && std::abs(g[j])>.55*mag && std::abs(g[k])<.12*mag)
        return f.color(p)|inspection::oriented(5,axis(i),axis(j));
    if(slopes.size()>=(inspection::fitted>>12))throw std::length_error("Tree slope budget");
    unsigned value=f.color(p)|inspection::fitted|(unsigned(slopes.size())<<12);
    slopes.push_back({float(g.x/mag),float(g.y/mag),float(g.z/mag),float(h/mag)});
    return value;
}
inline inspection::Assets stump() {
    std::vector<inspection::Slope> slopes;
    std::map<mvx::Key,mvx::Block> blocks;
    for(auto &[k,parts]:candidates()) {
        mvx::Block block{};
        bool used=false;
        for(int i=0;i<4096;++i) {
            Vec p{(16*k[0]+(i&15)+.5)/128,(16*k[1]+(i/16&15)+.5)/128,
                  (16*k[2]+(i/256)+.5)/128};
            block[i]=material(p,parts,slopes);
            used|=block[i]!=0;
        }
        if(used)blocks.emplace(k,block);
    }
    return inspection::sculpt(blocks,{0,0x472713,0x704025,0x80492b,0x8f5631,
                            0xa46a3e,0xb27642,0x686a2b,0xd9a96d},128,slopes);
}
} // namespace clearing::woodcraft
