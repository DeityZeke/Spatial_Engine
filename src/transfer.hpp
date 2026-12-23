#pragma once
#include "thermal.hpp"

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
    size_t stagingBytes{}; // fragment and field arrays in the prepared destinations
    size_t splitRegions{};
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
    SolidPart build(DomainId, Revision, Rigid, double, std::vector<Fragment>) const;
    void replace(DomainId, Box, DomainId, bool, TransferWork *, EditBudget);
    void refresh(Revision);
    void checkLimits(EditBudget) const;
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
    void advance(DomainId id, Heating h);
    void refine(DomainId id, Box local, double spacing);
    double compact(DomainId id, double tolerance = 0) { return select(id).compact(tolerance); }
};
} // namespace spatial
