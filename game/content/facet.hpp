#pragma once
#include "spatial.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace clearing {
// Local shape-1 cuts for secondary relief. One 16-bit record stores an
// octahedral normal, a plane offset and a recess / pigment grade. Zero is
// empty. A saturated offset fills the subcell. Same representation on leaves.
inline std::uint32_t facet(spatial::Vec n,double depth,double shade) {
    using Word=std::uint32_t;
    double norm=std::abs(n.x)+std::abs(n.y)+std::abs(n.z);
    if(depth<=-.5*norm)return 0;
    Word cut=depth>=.5*norm?31:Word(std::clamp(16.+std::round(depth*17.),1.,30.));
    auto axis=[&](double a,double b){
        double v=n.z<0?std::copysign(1.-std::abs(b)/norm,a):a/norm;
        return Word(std::round(7.5+7.5*v));
    };
    return axis(n.x,n.y)|(axis(n.y,n.x)<<4)|(cut<<8)|
           (Word(std::clamp(std::round(7*shade),0.,7.))<<13);
}
} // namespace clearing
