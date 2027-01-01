#pragma once
#include "rigid_body.hpp"
#include "changes.hpp"

namespace spatial::mechanics {
// Fixed-step support receipts. Active counts requalified bodies, including
// those which transmit a load but do not move. Impulses include retained rest.
struct LocalStep {
    size_t active{},moved{},dormant{},candidates{},contacts{},iterations{},passes{},seeds{},
           islands{},visits{},edges{},refitted{},reused{},largest{};
    // Positive fixed impulses by witness. 'edges' above counts loaded
    // sphere pairs. All four counts include retained support.
    size_t faces{},edgesHit{},corners{};
    double lossJ{},integrationJ{};
    Vec wallImpulse{};
    // Loaded contacts with friction enabled. Slip is the largest final
    // relative tangent speed (m/s). Endpoint friction work is part of
    // lossJ. Include integrationJ once for the complete energy balance.
    size_t sliding{},sticking{};
    double maxSlip{},frictionJ{};
};

// Single writer. One time for the entire population, one pose per ball in
// the engine placement snapshot. The private sphere bounds serve only as
// broad-phase evidence. Never expose them as solid geometry to other systems.
class LocalSupport {
    struct Site {
        size_t order;
        unsigned material;
        std::uint16_t edgesHit{},corners{};
        double radius,density;
        Vec velocity,spin;
        std::vector<DomainId> loads;
        size_t contacts{};
        Vec reaction{};
        DomainId support{};
        unsigned feature{};
    };
    std::map<DomainId,Site> sites;
    std::shared_ptr<const Domains> placements,supports;
    std::vector<DomainId> moving;
    double time{},interval{};
    Revision cursor{};
    Vec acceleration{},reaction{};
    ContactLaw law;
    size_t links{},loaded{},edgesHit{},corners{};
    Body3 sample(DomainId) const;
public:
    // One coefficient pair for all contacts in this population. Only
    // non-bouncing solid spheres. Zero grip keeps the normal-only solve.
    explicit LocalSupport(std::vector<Body3>,ContactLaw={});
    // Supply successive snapshots and the paired journal from ONE owner.
    // Fixed geometry edits occur at accepted boundaries. Box and GridBox
    // solids may be arbitrarily oriented. Each trial drift is bounded by
    // half a radius. Retry with shorter steps if a trial exceeds this.
    LocalStep step(double dt,Vec gravity,std::shared_ptr<const Domains> fixed,
                   const Journal &,std::span<const DomainId> remove={});
    std::vector<Body3> bodies() const;
    Vec reactionImpulse(DomainId id) const {return sites.at(id).reaction;}
    // Strongest positive fixed impulse for this body (lowest domain ID
    // on an exact tie). Zero means no load directly from a fixed solid.
    DomainId supportId(DomainId id) const {return sites.at(id).support;}
    bool onEdge(DomainId id) const {return sites.at(id).feature==2;}
    bool onCorner(DomainId id) const {return sites.at(id).feature==3;}
    size_t bytes() const;
};
} // namespace spatial::mechanics
