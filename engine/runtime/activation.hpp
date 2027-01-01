#pragma once
#include "calendar.hpp"
#include "moving_material.hpp"

namespace spatial::mechanics {
// Synchronous packet of independent upright assemblies. The only spatial
// index is a derived set of sleeping support footprints in engine Domains.
// External owners provide one immutable fixed snapshot and its journal.
class MaterialActivity {
public:
    using Units=WorldCalendar::Units;
    static constexpr Units maxStep=WorldCalendar::unitsPerSecond/60;
    // Compare full mechanical advancement, full support qualification,
    // checking retained evidence per owner and indexed discovery.
    enum class Policy { eager, poll, retained, selective };
    struct Timing {
        double discoveryUs{},solveUs{},publicationUs{};
    };
    struct Step {
        size_t evaluated{},qualified{},solved{},sleeping{},queries{},visits{},candidates{},impacts{};
        double normalImpulse{},lossJ{};
        bool missingHistory{};
    };
    struct Time {
        Units physical,evaluated;
        // A sleeping reaction covers [evaluated,physical]. Its next solve
        // is due on a dependency change, not at a periodic appointment.
        bool sleeping;
    };
    explicit MaterialActivity(std::vector<MovingMaterial>,Policy=Policy::selective);
    const MovingMaterial &body(DomainId id) const {return sites.at(id).body;}
    const WorldCalendar &clock() const {return age;}
    void pause(bool yes) {age.pause(yes);}
    void select(WorldCalendar::Profile p) {age.select(p);}
    Time time(DomainId id) const;
    size_t size() const {return sites.size();}
    size_t storageBytes() const;
    // Inputs are effective at the start of this interval. Split at any
    // intervening command. Loads must be sorted by ID, and are not latched.
    // Arrivals are conservative swept bounds from an external mover. Its
    // contact solver supplies any actual load. No reaction from bounds alone.
    Step advance(Units duration,std::shared_ptr<const Domains> fixed,const Journal &,
                 std::span<const AppliedLoad> loads={},std::span<const Box> arrivals={},
                 Timing *timing=nullptr);
    // External terrain and future commands remain the caller's obligation.
    // On restore every relationship is revalidated before reuse.
    save::Bytes checkpoint() const;
    static MaterialActivity restore(records::View,Policy=Policy::selective);
private:
    struct Site {
        MovingMaterial body;
        Units evaluated{};
        std::optional<Box> footprint;
    };
    std::map<DomainId,Site> sites;
    Policy policy;
    WorldCalendar age;
    std::shared_ptr<const Domains> fixedAtStep,footprints;
    std::vector<DomainId> active;
    double restingKg{};
};
} // namespace spatial::mechanics
