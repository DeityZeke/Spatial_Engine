#pragma once
#include "reachable.hpp"
#include "water.hpp"

namespace spatial {
// A retained set of disjoint vertical apertures between two vented pools.
// The caller supplies the current shared polygons exactly once and owns
// the geometry revision. No references to the source graph are retained.
class SpaceFlow {
    struct Band {
        double bottom,top,width0,width1;
        double width(double y) const;
        double area(double y) const;
        double equivalent(double high,double low,double head) const;
    };
    std::vector<Band> bands;
public:
    static constexpr double coefficient=.43,gravity=9.81,headTolerance=1.e-12;
    static std::optional<SpaceFlow> make(std::span<const SpaceFace> apertures);
    double area(double y=std::numeric_limits<double>::infinity()) const;
    double sill() const {return bands.empty()?std::numeric_limits<double>::infinity():bands.front().bottom;}
    // Signed instantaneous m³/s at absolute stages a and b, positive left
    // to right. Receiver capacity limits the accepted transfer separately.
    double rate(double a,double b) const;
    size_t storageBytes() const {return sizeof(*this)+bands.capacity()*sizeof(Band);}
    // Signed m³ accepted over dt seconds. Pressure work is dissipative.
    // Only mass and sensible energy are carried, with no retained momentum.
    double advance(const CapacityCurve &a,const CapacityCurve &b,Liquid &left,Liquid &right,double dt) const;
};
} // namespace spatial
