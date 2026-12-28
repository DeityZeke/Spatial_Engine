#pragma once
#include "compound_mass.hpp"
#include "rigid_body.hpp"

namespace spatial::mechanics {
// Single writer. The accepted material frames supply all poses. Moment and
// yaw momentum are about each part's own centre in world coordinates.
struct AppliedLoad {
    DomainId id;
    Wrench load;
    Vec impulse{};
    double yawImpulse{};
};
struct MaterialStep {
    size_t solved{},reused{},candidates{},contacts{},impacts{};
    double normalImpulse{},lossJ{};
};
class MovingMaterial {
    struct State {
        CompoundMass inertia;
        Vec velocity;
        double rate{},radius{},halfHeight{};
        Box coverage{};
        bool asleep{};
    };
    MaterialAssembly material;
    std::map<DomainId,State> motion;
    std::uint64_t counter{};
    std::shared_ptr<const Domains> prior;
    Vec priorGravity{};
    double priorDt{};
    State derive(DomainId) const;
    explicit MovingMaterial(MaterialAssembly,std::uint64_t ticks);
public:
    MovingMaterial(MaterialAssembly,Vec velocity,double yawRate);
    const MaterialAssembly &stock() const {return material;}
    Revision revision() const {return material.solid().body.snapshot()->revision();}
    std::uint64_t ticks() const {return counter;}
    const CompoundMass &mass(DomainId id) const {return motion.at(id).inertia;}
    Vec centre(DomainId id) const {return material.part(id).body.pose().point(mass(id).centre);}
    Vec velocity(DomainId id) const {return motion.at(id).velocity;}
    Vec momentum(DomainId id) const {return velocity(id)*mass(id).kg;}
    double yawRate(DomainId id) const {return motion.at(id).rate;}
    double angular(DomainId id) const {return yawRate(id)*mass(id).diagonal.y;}
    double kinetic() const;
    size_t storageBytes() const;
    // Single intact prism at exact rest under vertical downward gravity.
    // The returned box bounds the support queries for any shorter step.
    std::optional<Box> supportedFootprint(const Domains &,double maximumDt,double g,
                                         MaterialStep &) const;
    // An external activity owner may retain the evidence instead.
    void forgetSupport() noexcept {prior.reset();}
    // Upright prisms with Y a principal axis. No pitch, roll or mutual
    // collision response. Separate at an accepted edit with no impulse.
    void cut(Revision expected,DomainId part,Box local,DomainId newId,EditBudget={});
    // Full-width horizontal supports only. Use the same fixed owner and
    // paired history. External loads apply at the beginning of a step.
    MaterialStep step(Revision expected,double dt,Vec gravity,std::shared_ptr<const Domains> fixed,
                      const Journal &,std::span<const AppliedLoad> loads={});
    save::Bytes checkpoint() const;
    static MovingMaterial restore(records::View);
};
} // namespace spatial::mechanics
