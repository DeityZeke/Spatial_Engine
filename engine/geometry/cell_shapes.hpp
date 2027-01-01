#pragma once
#include "spatial.hpp"
#include <numbers>

namespace spatial {
// Native cell template cuts. The caller supplies the six cube faces,
// orientation and scale. Inside is dot(local,normal) <= offset.
// Template IDs and enumeration order are part of the asset contract.
template<class Emit> void cellPlanes(unsigned shape,Emit plane) {
    constexpr double pi=std::numbers::pi;
    if(shape>=15)throw std::invalid_argument("unsupported shape");
    switch (shape) {
    case 0: break;
    case 1: plane({0,1,0},0); break;
    case 2: plane({-1,1,0},0); break;
    case 3: plane({-1,1,0},0); plane({0,1,-1},0); break;
    case 4: plane({1,1,0},.5); break;
    case 5:
        for (int i=0; i<5; ++i) {
            double a=(i+.5)*pi/10;
            plane({std::cos(a),std::sin(a),0},.5);
        }
        break;
    case 6:
        for (int i=0; i<4; ++i)
            for (int j=0; j<4; ++j) {
                double a=(i+.5)*pi/8,b=(j+.5)*pi/8;
                plane({std::cos(a)*std::cos(b),std::sin(a),std::cos(a)*std::sin(b)},.5);
            }
        break;
    case 7: plane({-.5,1,0},-.25); break;
    case 8: plane({1,1,1},.5); break;
    default:
        constexpr int eighths[]={1,2,3,5,6,7};
        plane({0,1,0},eighths[shape-9]/8.-.5);
    }
}
} // namespace spatial
