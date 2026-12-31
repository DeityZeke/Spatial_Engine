#pragma once
#include "evidence.hpp"
#include "geology.hpp"

namespace sx {
using namespace spatial;
// Geology unit-cell experiment only. A mask of touched shaped cells
// would not justify the "full" evidence this provider can return.
struct Patch {
    int x,y,z;
    Box bounds() const {
        return {{double(x),double(y),double(z)},{x+4.,y+4.,z+4.}};
    }
};
struct Proof {
    uint64_t known{},solid{},copper{};
    bool operator==(const Proof &) const=default;
};
inline Proof prepare(const Geology &g,Patch p) {
    std::array<Rock,64> cells;
    g.fill(p.x,p.y,p.z,4,4,4,cells);
    Proof out;
    for(int i=0;i<64;++i) {
        auto bit=UINT64_C(1)<<i;
        if(cells[i]!=Rock::unknown)out.known|=bit;
        if(Geology::solid(cells[i]))out.solid|=bit;
        if(cells[i]==Rock::copper)out.copper|=bit;
    }
    return out;
}
using Slot=EvidenceSlot<Proof,Channel::geometry,Channel::availability>;
} // namespace sx
