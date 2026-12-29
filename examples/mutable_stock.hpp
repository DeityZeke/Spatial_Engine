#pragma once
// Experimental hot branch for the dry terrain receipts. Reuse the engine's
// material, heat field and placement records. No animation or world placement.
#include "checkpoint.hpp"
#include "records.hpp"

namespace terrain_trial::hot {
using namespace spatial;
using records::valid;
constexpr unsigned tag=0x3154534d; // MST1
constexpr unsigned maxInput=50'000'000; // J per object across all pulses
constexpr Box corner{{0,0,0},{.5,.5,.5}};

// One accepted positive pulse is one field revision and one second of
// heating. Refinement and conduction happen in the same thermal operation.
inline Revision pulses(const MaterialAssembly &m) {
    return m.solid().body.field().revision-1;
}
inline SolidOwner heated(const MaterialAssembly &m,unsigned joules) {
    if(!joules || m.budget().supplied+joules>maxInput) return {};
    auto next=std::make_shared<MaterialAssembly>(m);
    next->advance(m.highWater(),{1,double(joules),corner,.5});
    valid(pulses(*next)==pulses(m)+1 && next->budget().balanced() &&
          next->budget().supplied==m.budget().supplied+joules);
    return next;
}

inline save::Bytes origin(std::array<int,3> p,unsigned seed) {
    records::Writer w;
    w.put(seed);
    for(int i:p) w.put(unsigned(i));
    return std::move(w.data);
}

// A valid standalone assembly may still be invalid for this receipt.
// Bind the nested snapshot to one generation, source and original material.
inline SolidOwner restore(records::View data,Revision revision,DomainId id,
                          const ThermalMaterial &expected,std::array<int,3> p,unsigned seed) {
    auto record=MaterialCheckpoint::decode(data);
    const auto &m=record.material;
    valid(record.ticks==revision && record.application==origin(p,seed));
    valid(m.geometry()==SolidGeometry::grid && m.highWater()==id && m.pieces().empty() &&
          m.definitions().size()==1 && m.solid().fragments.size()==1);
    const auto &a=m.definitions().front();
    valid(a.support==expected.support && a.initial==expected.initial && a.density==expected.density &&
          a.specificHeat==expected.specificHeat && a.conductivity==expected.conductivity &&
          a.phase==expected.phase);
    const auto &b=m.solid().body;
    const auto &q=b.pose();
    valid(q.origin==Vec{} && q.x==Rigid{}.x && q.y==Rigid{}.y && q.z==Rigid{}.z &&
          b.referenceC()==0 && b.snapshot()->revision()==1 && b.field().domain==id);
    auto h=m.budget();
    valid(h.transferred==0 && h.exported==0 && h.supplied<=maxInput &&
          h.supplied==std::floor(h.supplied) && pulses(m)>0 && pulses(m)<=h.supplied &&
          b.field().revision==b.journal().revision() && b.field().regions.size()==8);
    for(const auto &cell:b.field().regions) {
        Vec width{.5,.5,.5};
        valid(cell.support.hi-cell.support.lo==width &&
              cell.value.capacity==expected.specificHeat*expected.density/8);
    }
    return std::make_shared<const MaterialAssembly>(std::move(record.material));
}
} // namespace terrain_trial::hot
