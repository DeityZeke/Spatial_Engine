#pragma once
#include "deposits.hpp"

namespace formations::atlas {
// Soil can fill a wind shadow on the downwind (+X) side. Trunk and
// deposited sand are non-overlapping even in the buried part of a stem.
inline Column coppice(double x,double z,unsigned seed) {
    using enum Facies;
    double bed=13.+.021*z+2.*noise(x,z,52,seed),sheet=bed+1.4+.6*noise(x,z,13,seed);
    Column c;
    c.raise(bed,shale);
    c.raise(sheet,sand);
    double deposit=0.,stem=0.;
    for(int i=-2;i<=2;++i)for(int j=-1;j<=1;++j) {
        double u=x-56.*i-9.*j,v=z-47.*j;
        auto key=hash(i,j,seed);
        double height=4.+(key&15)*.33;
        if(i || j) {u+=double((key>>8)&15)-7.;v+=double((key>>16)&15)-7.;}
        double r2=sq(u/(u<0?11.:34.))+sq((v-2.*std::sin(.1*u))/13.);
        deposit=std::max(deposit,height*sq(std::max(0.,1.-r2)));
        if(u*u+v*v<2.25)stem=height+3.;
    }
    if(stem)c.raise(sheet+stem,wood);
    else c.raise(sheet+deposit,sand);
    return c;
}

// Truncate the younger mantle against ravines. Where incision exceeds
// its thickness the older rock is left exposed at the original height.
inline Column loess(double x,double z,unsigned seed) {
    using enum Facies;
    double bed=31.+.125*z+6*noise(x,z,49,seed);
    double y=bed+15.+4.5*noise(x,z,37,seed+1);
    for(int j=-1;j<=1;++j) {
        double u=x-74.*j-8*std::sin(z*.052+j)-6*noise(x,z,34,seed);
        double reach=std::min(std::abs(u),std::abs(u-.48*z-12.)+3.);
        y-=21.*ramp(12.,2.,reach)*ramp(124.,5.,z);
    }
    Column c;
    c.raise(bed,shale);
    c.raise(std::max(bed,y),silt);
    return c;
}

enum class WaterSource { rain, mineralSeep };
struct Wetland {
    WaterSource source;
    Column operator()(double x,double z,unsigned seed) const {
        using enum Facies;
        double rough=noise(x,z,17,seed);
        double warp=noise(x,z,61,seed+1);
        double r=std::hypot((x+9.*warp)/96.,(z+6.*warp)/85.);
        double centre=ramp(1.,0.,r);
        double plain=19.+rough*.28;
        double base,depth;
        if(source==WaterSource::rain) {
            base=plain-9.*centre+6.*ramp(.93,1.4,r);
            depth=14.*centre;
        } else {
            // Strings cross the seepage gradient, becoming weaker at
            // the margins of the depression.
            double ridge=sq(.5+.5*std::cos(.41*x+.053*z+warp));
            double margin=ramp(1.14,.64,r);
            base=plain+.042*x-2.2*margin+5.*ramp(.76,1.27,r);
            depth=(1.1+1.9*ridge)*margin;
        }
        Column c;
        c.raise(base,gravel);
        c.raise(base+depth,peat);
        return c;
    }
};
inline constexpr Wetland bog{WaterSource::rain},fen{WaterSource::mineralSeep};
}
