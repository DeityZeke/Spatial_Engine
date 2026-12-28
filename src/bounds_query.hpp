#pragma once
#include "spatial.hpp"
#include <functional>

namespace spatial {
// One frame, one interval. The caller supplies conservative bounds and
// keeps identity. A result is a possible intersection including touch.
// Indices are transient input slots, never spatial or object identities.
enum class PairSearch {fixedX,adaptive,hierarchy,exhaustive};
struct PairWork {
    std::uint64_t visits{},branches{},pairs{};
};
using PairVisitor=std::function<void(size_t,size_t)>;
PairWork candidatePairs(std::span<const Box>,PairSearch,const PairVisitor &);

// Closed contact differs from positive-volume material overlap.
inline bool overlaps(Box a,Box b) {
    return a.lo.x<=b.hi.x && b.lo.x<=a.hi.x && a.lo.y<=b.hi.y && b.lo.y<=a.hi.y &&
           a.lo.z<=b.hi.z && b.lo.z<=a.hi.z;
}

namespace bounds_detail {
// Project on the axis with the lowest mean width relative to span.
// A flat extent has no useful separating power on that axis.
struct SweepExtent {
    Box extent;
    Vec widths{};
    void add(Box b) {
        widths=widths+(b.hi-b.lo);
        extent.lo={std::min(extent.lo.x,b.lo.x),std::min(extent.lo.y,b.lo.y),std::min(extent.lo.z,b.lo.z)};
        extent.hi={std::max(extent.hi.x,b.hi.x),std::max(extent.hi.y,b.hi.y),std::max(extent.hi.z,b.hi.z)};
    }
    int axis() const {
        Vec span=extent.hi-extent.lo;
        int chosen=0;
        double best=0;
        for(int d=0;d<3;++d) if(span[d]>0) {
            if(!widths[d]) return d;
            if(span[d]>best*widths[d]) {chosen=d;best=span[d]/widths[d];}
        }
        return chosen;
    }
};
}
} // namespace spatial
