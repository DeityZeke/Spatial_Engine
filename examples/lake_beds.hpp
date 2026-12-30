#pragma once
#include <algorithm>
#include <cmath>

namespace formations {
// Tarn hollows. The long axes bend independently under one
// low divide. The shoulder softens towards the surrounding valley.
// All parameters are geometry. There are no liquid masks or levels.
inline double lakeBed(double x,double z,double baseY,double valleyY) {
    double u=x-1088,v=z-1140;
    auto square=[](double a){return a*a;};
    auto hollow=[&](double a,double b,double rx,double rz,double depth) {
        return (1.+depth)*(square(a/rx)+square(b/rz))-depth;
    };
    double fold=2.8*std::sin(v*.13)+.035*u;
    double bend=2.5*std::sin(.17*u);
    double west=hollow(u+32+fold,v+5+bend,33,24,5);
    double east=hollow(u-32+fold,v-4-bend,33,21,6);
    double pond=hollow(u-9-fold,v-65+.2*u,18,13,1.8);
    double h=std::min({west,east,pond});
    double shoulder=12+.85*std::sin(.13*u+.025*v)+1.5*std::cos(.083*v-.044*u);
    if(h>5)h=5+(shoulder-5)*(1.-std::exp((5-h)/(shoulder-5)));
    double a=std::clamp((std::max(std::abs(u),std::abs(v-12))-96)/32.,0.,1.);
    return std::lerp(valleyY+h,baseY,a*a*(3.-2.*a));
}
} // namespace formations
