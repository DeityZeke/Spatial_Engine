#pragma once
#include <algorithm>
#include <cmath>

namespace spatial::geology_detail {
// Fixed unsigned arithmetic gives each lattice corner a value independent
// of sampling order. All formation masks use world coordinates in metres.
inline unsigned mix(unsigned n) {
    n^=n>>16;
    n*=0x7feb352du;
    n^=n>>15;
    n*=0x846ca68bu;
    return n^(n>>16);
}
inline unsigned hash(int x,int z,unsigned seed) {
    return mix(unsigned(x)*0x8da6b343u ^ unsigned(z)*0xd8163841u ^ seed);
}
inline double cubic(double v) {return v*v*(3-2*v);}
inline double ramp(double a,double b,double t) {
    return cubic(std::clamp((t-a)/(b-a),0.,1.));
}
inline double noise(double x,double z,double scale,unsigned seed) {
    double u=x/scale,v=z/scale;
    int i=int(std::floor(u)),j=int(std::floor(v));
    auto sample=[&](int dx,int dz){return double(hash(i+dx,j+dz,seed)>>8)/8388608.-1;};
    double fx=cubic(u-i);
    double a=sample(0,0),b=sample(0,1);
    return std::lerp(a+(sample(1,0)-a)*fx,b+(sample(1,1)-b)*fx,cubic(v-j));
}
inline double sq(double x) {return x*x;}
} // namespace spatial::geology_detail
