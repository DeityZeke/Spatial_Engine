#pragma once
#include "rigid_body.hpp"
#include "changes.hpp"

namespace spatial::mechanics {
// Fixed-step support receipts. Active counts requalified bodies, including
// those which transmit a load but do not move. Impulses include retained rest.
struct LocalStep {
    size_t active{},moved{},dormant{},candidates{},contacts{},iterations{},passes{},seeds{},
           islands{},visits{},edges{},refitted{},reused{},largest{};
    double lossJ{},integrationJ{};
    Vec wallImpulse{};
};

// Single writer. One time for the entire population, one pose per ball in
// the engine placement snapshot. The private sphere bounds serve only as
// broad-phase evidence. Never expose them as solid geometry to other systems.
class LocalSupport {
    struct Site {
        size_t order;
        unsigned material;
        double radius,density;
        Vec velocity,spin;
        std::vector<DomainId> loads;
        size_t contacts{};
        Vec reaction{};
    };
    std::map<DomainId,Site> sites;
    std::shared_ptr<const Domains> placements,supports;
    std::vector<DomainId> moving;
    double time{},interval{};
    Revision cursor{};
    Vec acceleration{},reaction{};
    size_t links{},loaded{};
    Body3 sample(DomainId) const;
public:
    explicit LocalSupport(std::vector<Body3>);
    // Supply successive snapshots and the paired journal from ONE owner.
    // Fixed geometry edits occur at accepted boundaries. Moving bodies
    // use continuous drift within the bounded settleBalls step.
    LocalStep step(double dt,Vec gravity,std::shared_ptr<const Domains> fixed,
                   const Journal &,std::span<const DomainId> remove={});
    std::vector<Body3> bodies() const;
    Vec reactionImpulse(DomainId id) const {return sites.at(id).reaction;}
    size_t bytes() const;
};
} // namespace spatial::mechanics
