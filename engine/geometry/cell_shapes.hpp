#pragma once
#include "spatial.hpp"
#include <numbers>

namespace spatial {
inline constexpr unsigned cellShapeCount=25;
// Native cell template cuts. The caller supplies the six cube faces,
// orientation and scale. Inside is dot(local,normal) <= offset.
// Template IDs and enumeration order are part of the asset contract.
template<class Emit> void cellPlanes(unsigned shape,Emit plane) {
    constexpr double pi=std::numbers::pi;
    if(shape>=cellShapeCount)throw std::invalid_argument("unsupported shape");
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
    // Pair with #7 to continue the same 1:2 run in the next cell.
    case 15: plane({-.5,1,0},.25); break;
    // One quarter of an inscribed 16-gon (#16), or the side (#17)
    // and corner (#18) of its three-cell counterpart. Use the same
    // support planes translated from the common disk centre.
    case 16: case 17: case 18: {
        double r=shape==16?1.:1.5;
        double cx=r-.5,cy=shape==17?0.:cx;
        for(int i=shape==17?-1:0;i<(shape==17?1:4);++i) {
            double a=(i+.5)*pi/8;
            Vec n{std::cos(a),std::sin(a),0};
            plane(n,r*std::cos(pi/16)-cx*n.x-cy*n.y);
        }
        break;
    }
    case 19: plane({1,1,1},-.5); break; // complement of rotated #8
    case 20: // one 1:1 chamfer for each axis pair, meeting at a vertex
        plane({1,1,0},0);plane({1,0,1},0);plane({0,1,1},0);break;
    // Lattice phases of one 2:2:1 inclined plane, translated one
    // integer unit between neighbouring cells of a swept section.
    case 21: case 22: case 23: case 24:
        plane({2,2,1},double(shape)-22.5);break;
    default:
        constexpr int eighths[]={1,2,3,5,6,7};
        plane({0,1,0},eighths[shape-9]/8.-.5);
    }
}
} // namespace spatial
