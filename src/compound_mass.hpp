#pragma once
#include "transfer.hpp"

namespace spatial::mechanics {
// Derived from one accepted part. Centre and symmetric inertia (kg m²,
// about the centre) are in the material frame. No new inventory.
struct CompoundMass {
    DomainId id;
    Revision revision;
    double kg{};
    Vec centre{},diagonal{};
    double xy{},xz{},yz{};
    Vec momentum(Vec omega) const {
        return {diagonal.x*omega.x+xy*omega.y+xz*omega.z,
                xy*omega.x+diagonal.y*omega.y+yz*omega.z,
                xz*omega.x+yz*omega.y+diagonal.z*omega.z};
    }
};

inline CompoundMass compoundMass(const MaterialAssembly &stock,DomainId id) {
    const auto &part=stock.part(id);
    CompoundMass value{id,part.body.snapshot()->revision()};
    auto density=stock.definitions();
    for(const auto &[box,source]:part.fragments) {
        auto size=box.hi-box.lo;
        const double m=size.x*size.y*size.z*density[source].density;
        const auto d=box.lo+size*.5-value.centre;
        const double total=value.kg+m;
        // Parallel axes for combining the previous aggregate and this
        // cuboid, about their new centre. Avoid raw world second moments.
        const double mu=m*(value.kg/total);
        value.centre=value.centre+d*(m/total);
        value.kg=total;
        auto second=[&](int k) {return m*size[k]*size[k]/12+mu*d[k]*d[k];};
        const double x=second(0),y=second(1),z=second(2);
        value.diagonal=value.diagonal+Vec{y+z,x+z,x+y};
        value.xy-=mu*d.x*d.y;
        value.xz-=mu*d.x*d.z;
        value.yz-=mu*d.y*d.z;
    }
    if(!(value.kg>0 && std::isfinite(value.kg+length(value.centre)+length(value.diagonal)+
                                     std::abs(value.xy)+std::abs(value.xz)+std::abs(value.yz))))
        throw std::invalid_argument("invalid compound inertia");
    return value;
}
} // namespace spatial::mechanics
