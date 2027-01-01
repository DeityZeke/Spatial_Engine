#pragma once
#include "thermal.hpp"
#include "surfaces.hpp"

namespace spatial {

enum class SolidGeometry { grid, mesh, boxes };
struct Inventory {
    double volume{}, mass{}, capacity{}, energy{};
};
struct SolidPart {
    Scene scene;
    std::vector<Fragment> fragments;
    ThermalBody body;
    Inventory inventory(std::optional<size_t> source = {}) const;
};
struct TransferWork {
    PageWork retainedIndex{}, detachedIndex{};
    size_t stagingBytes{}; // fragment and field arrays in the prepared destinations
    size_t splitRegions{};
    // Optional diagnostics for completed edits. Includes checks in the
    // corresponding stage. Caller timing also captures temporary retirement.
    double discoveryUs{}, partitionUs{}, recoveryUs{}, buildUs{}, clipUs{}, journalUs{}, stageUs{},
        inventoryUs{}, placementUs{}, commitUs{};
};

struct EditBudget {
    size_t domains = 32, fragments = 1024, regions = 4096, stagingBytes = 1024 * 1024;
};
// One assembly with disjoint ownership in a shared material coordinate system.
// Copy before editing to retain a coherent snapshot. Single writer.
class MaterialAssembly {
    friend struct MaterialCheckpoint;
    SolidGeometry kind;
    std::vector<ThermalMaterial> original;
    SolidPart root;
    std::map<DomainId, SolidPart> detached;
    DomainId lastId;
    MaterialAssembly(SolidGeometry, std::vector<ThermalMaterial>, SolidPart, DomainId);
    static SolidPart build(SolidGeometry, const std::vector<ThermalMaterial> &, DomainId, Revision, Rigid,
                           double, std::vector<Fragment>, const SolidPart *prior = nullptr,
                           PageWork *work = nullptr);
    void replace(DomainId, Box, DomainId, bool, TransferWork *, EditBudget);
    // Borrow unchanged participants until all validation and allocation succeeds.
    struct Changes {
        const SolidPart *replacement{}, *added{};
        DomainId retired{};
        const ThermalBody *moving{};
        std::span<const Domain> placements{};
    };
    std::shared_ptr<const Domains> prepareFrames(Revision, EditBudget, Changes) const;
    void publishFrames(const std::shared_ptr<const Domains> &) noexcept;
    SolidPart &owner(DomainId);
    ThermalBody &select(DomainId);

  public:
    MaterialAssembly(SolidGeometry, DomainId, Rigid, std::vector<ThermalMaterial>, double referenceC);
    const SolidPart &solid() const { return root; }
    DomainId highWater() const { return lastId; }
    SolidGeometry geometry() const { return kind; }
    std::span<const ThermalMaterial> definitions() const { return original; }
    const auto &pieces() const { return detached; }
    const SolidPart *piece() const { return detached.empty() ? nullptr : &detached.begin()->second; }
    const SolidPart &part(DomainId id) const { return id == root.body.id ? root : detached.at(id); }
    HeatBudget budget() const;
    void cut(Box local, DomainId newId, TransferWork *work = nullptr);
    void reattach(TransferWork *work = nullptr);
    void cutFrom(DomainId owner, Box local, DomainId newId, TransferWork *work = nullptr, EditBudget = {});
    void join(DomainId returning, TransferWork *work = nullptr, EditBudget = {});
    // With pieces present, the root stays fixed.
    void place(DomainId, Rigid);
    // One revision for simultaneous motion, including the root. Validate
    // occupied supports at the proposed poses before publishing any pose.
    void placeBatch(Revision expected, std::span<const std::pair<DomainId,Rigid>>);
    void advance(DomainId id, Heating h);
    void layers(int axis, double depth) {
        if(!detached.empty()) throw std::invalid_argument("Layering requires intact stock");
        root.body.layers(axis,depth);
    }
    std::vector<double> exchange(DomainId id,const ThermalStencil &s,std::span<const Film> films,double seconds) {
        return select(id).exchange(s,films,seconds);
    }
    void refine(DomainId id, Box local, double spacing);
    double compact(DomainId id, double tolerance = 0) { return select(id).compact(tolerance); }
};
using SolidOwner = std::shared_ptr<const MaterialAssembly>;
// Immutable geometry and infrared response for a small group of uniform boxes.
// Rebuild on placement, mask or emissivity change. Temperature is read at use.
class RadiantExchange {
    struct Participant {
        DomainId id;
        Box bounds;
        BoxSurface skin;
    };
    std::vector<Participant> group;

  public:
    struct Link {
        size_t a, b;
        double area; // effective m², includes both emissivities
        double conductance(double aC, double bC) const;
    };

  private:
    std::vector<Link> paths;

  public:
    RadiantExchange(std::span<const SolidOwner>, std::span<const double> emissivity,
                    std::span<const Box> masks = {}, unsigned samples = 4);
    const BoxSurface &surface(size_t i) const { return group.at(i).skin; }
    std::span<const Link> links() const { return paths; }
    void validate(std::span<const SolidOwner>) const;
};
struct ContactStep {
    size_t links{};
    double conducted{}, supplied{}, exported{}; // J, absolute edge throughput and external totals
    double radiated{};                          // absolute pair throughput in J, internal to the group
};
// One uniform translated box per owner. Reject invalid or unstable groups atomically.
ContactStep advanceContacts(std::span<SolidOwner>, std::span<const double> watts, double seconds,
                            double bathWattsPerK = 0, double bathDegrees = 0,
                            std::span<const double> localDegrees = {},
                            std::span<const double> localWattsPerK = {},
                            const RadiantExchange *radiation = nullptr,
                            double resistanceM2KPerW = 0);
} // namespace spatial
