#pragma once
#include "deposits.hpp"

namespace formations::atlas {
namespace hollow {
// RK-09 and RK-14. The pedestal and its cap are continuous beds.
// In the adjacent hollow, detached blocks replace part of the soil.
// Stripping the soil leaves the original lower face of each block.
inline Column outcrop(double x,double z,unsigned seed,bool blocks,bool strip) {
    using F=Facies;
    double rough=noise(x,z,7,seed),fold=noise(x,z,34,seed+1);
    double datum=16+3*fold+.8*rough;
    double r=std::hypot(x+34+2*fold,1.17*z)+rough*1.6;
    double rise=29*std::exp(-sq(r/26))+7*std::exp(-sq(r/55));
    double base=datum+rise;
    double fill=datum+9+1.6*noise(x,z,18,seed+3);
    Column c;
    c.raise(base,F::shale);
    if(r<42) {
        double join=66+.065*(x+34)+1.9*fold+.45*rough;
        double waist=10+1.7*fold+.7*rough;
        double foot=std::min(join,base+16*ramp(23,waist,r));
        c.raise(foot,F::sandstone);
        if(r<=waist)c.raise(join,F::shale);
        double cap=std::hypot((x+30)*.93,z*1.25)+rough+2*fold;
        if(cap<32) {
            double low=join+8*std::pow(cap/32,4);
            if(r<=waist)low=join;
            double high=92-9*sq(cap/32)+2.6*fold+rough;
            c.add(low,low+3,F::shale);
            c.raise(high,F::sandstone);
        }
        return c;
    }
    struct Block {double x,z,w,d,h;};
    constexpr Block debris[]{{42,1,19,15,17},{73,-3,9,12,10},{96,2,12,13,12},
                             {66,26,15,11,13},{34,-30,12,9,8}};
    if(blocks)for(auto b:debris){
        double dx=(x-b.x+.11*(z-b.z))/b.w,dz=(z-b.z)/b.d;
        double q=1-sq(dx)-sq(dz)+.13*rough;
        if(q<=0)continue;
        double h=b.h*std::pow(q,.36);
        double mid=datum+b.h+2+.9*dx;
        double low=std::max(base,mid-h),high=mid+h;
        if(!strip)c.raise(std::max(base,std::min(low,fill)),F::soil);
        c.add(low,high,F::granite);
        if(!strip && high<fill)c.raise(fill,F::soil);
        return c;
    }
    if(!strip && fill>base)c.raise(fill,F::soil);
    return c;
}
}
inline Column pedestal(double x,double z,unsigned seed) {
    return hollow::outcrop(x,z,seed,true,false);
}

// RK-12 and RK-13. A shorter channel cuts through the neck, leaving
// the western loop open. The eastern recess stops inside the same ridge.
inline Column bridge(double x,double z,unsigned seed) {
    using F=Facies;
    double fold=noise(x,z,33,seed+1),grain=noise(x,z,7,seed+2);
    double bend=-32-73*sq(std::cos(std::min(1.,std::abs(z)/84)*1.5707963267948966));
    double loop=std::abs(x-bend+2*fold);
    double span=(x+32+2*std::sin(z*.061)+fold)/24;
    double recess=(x-53+2*fold)/23;
    double floor=19-.035*z+2*fold+.6*grain;
    double ridge=ramp(53,33,std::abs(z)+4*fold)*ramp(119,82,std::abs(x-4));
    double top=floor+(11+ridge*(62+9*fold+2*grain))*ramp(9,27,loop);
    double arch=1-sq(span)+.025*grain;
    double blind=1-sq(recess)-sq(std::max(0.,z+9)/22)+.035*grain;
    bool through=arch>0,alcove=blind>0;
    double bed=floor+(alcove?7:0);
    double roof=bed;
    if(through)roof+=47*std::sqrt(arch);
    if(alcove)roof+=28*std::sqrt(blind);
    Column c;
    c.raise(floor-4,F::shale);
    c.raise(through || alcove?bed:floor,through || loop<11?F::gravel:F::sandstone);
    double start=std::max(c.top(),roof);
    if(top>start) {
        double seam=std::clamp(60+.048*x+fold,start,top);
        c.add(start,seam,F::shale);
        c.add(seam,top,F::sandstone);
    }
    return c;
}

namespace hollow {
// KA-05 and KA-12. The mineral sheet grows down from a corrugated
// underside. Thickness can change without moving the older limestone.
inline Column canyon(double x,double z,unsigned seed,double thickness) {
    using F=Facies;
    double fold=noise(x,z,25,seed),grain=noise(x,z,6,seed+10);
    double wall=std::abs(x+2*fold)+2*grain;
    double top=101+6*fold+2*grain-.00038*x*x;
    Column c;
    c.raise(4,F::granite);
    if(wall>=96) {
        c.raise(top,F::limestone);
        return c;
    }
    double centre=12*std::sin(z*.054)+fold;
    double channel=std::abs(x-centre);
    double low=22+2*std::cos(z*.13)-12*std::exp(-sq(z/19))+.8*grain;
    double ledge=42+.04*x+3*fold+.7*grain;
    double bench=std::lerp(low,ledge,ramp(7,21,channel+.9*grain));
    double roof=82-29*std::pow(wall/96,4)+3*fold+grain;
    double pleat=x+50+3*std::sin(z*.18)+2*grain;
    double drape=std::exp(-sq(pleat/15))*(.6+.4*std::cos(pleat*.8));
    roof-=7*drape;
    c.raise(bench-2,F::limestone);
    c.raise(bench,channel<11?F::gravel:F::shale);
    double coat=thickness*drape;
    c.add(roof-coat,roof,F::calcite);
    c.add(roof,top-4,F::limestone);
    c.raise(top,F::soil);
    return c;
}
}
inline Column gorge(double x,double z,unsigned seed) {
    return hollow::canyon(x,z,seed,17);
}

// KA-13 and KA-15. A surface stream enters from the west, drops into a
// roofed conduit, crosses three mineral lips and re-emerges downslope.
inline Column karst(double x,double z,unsigned seed) {
    using F=Facies;
    double fold=noise(x,z,27,seed),grain=noise(x,z,7,seed+17);
    double u=z-5*std::sin(x*.058)-fold;
    double slope=30-.148*x;
    double floor=slope+.6*grain+21*ramp(-76,-104,x);
    double side=ramp(8,21,std::abs(u)+.6*grain);
    double roof=floor+(29+3*fold+grain)*(1-side);
    double ridge=ramp(99,73,std::abs(x)+4*fold);
    double hill=slope+41+13*ridge+6*fold+1.2*grain+15*ramp(-76,-104,x);
    double over=std::min(hill,103.);
    Column c;
    c.raise(floor-2,F::limestone);
    c.raise(floor,F::gravel);
    double crest=0;
    for(int i=-1;i<=1;++i){
        double dx=x-41*i+.026*sq(u);
        double notch=std::exp(-sq((u-i*4)/2.5));
        crest=std::max(crest,(10-4*notch)*std::exp(-sq(dx/2.7)));
    }
    double rise=side*22+crest*(1-side);
    if(side>0)c.raise(floor+std::min(rise,side*22),F::limestone);
    c.raise(floor+rise,F::calcite);
    double entrance=-77-8*side+2*grain;
    double outlet=78+10*side+2*fold;
    if((x>entrance && x<outlet) || side>=1) {
        c.add(std::max(c.top(),roof),over-2,F::limestone);
        c.raise(over,F::soil);
    }
    return c;
}
}
