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

// One authoritative filled solid and at most one independently placed piece.
// Copy before editing to retain a coherent snapshot. Single writer.
class MaterialAssembly {
    friend struct MaterialCheckpoint;
    SolidGeometry kind;
    std::vector<ThermalMaterial> original;
    SolidPart root;
    std::optional<SolidPart> detached;
    DomainId lastId;
    SolidPart build(DomainId, Revision, Rigid, double, std::vector<Fragment>) const;
    void replace(Box, DomainId, TransferWork *);
    ThermalBody &select(DomainId);

  public:
    MaterialAssembly(SolidGeometry, DomainId, Rigid, std::vector<ThermalMaterial>, double referenceC);
    const SolidPart &solid() const { return root; }
    DomainId highWater() const { return lastId; }
    SolidGeometry geometry() const { return kind; }
    std::span<const ThermalMaterial> definitions() const { return original; }
    const SolidPart *piece() const { return detached ? &*detached : nullptr; }
    HeatBudget budget() const;
    void cut(Box local, DomainId newId, TransferWork *work = nullptr);
    void reattach(TransferWork *work = nullptr);
    // With a piece present, only its placement may change.
    void place(DomainId, Rigid);
    void advance(DomainId id, Heating h) { select(id).advance(h); }
    double compact(DomainId id, double tolerance = 0) { return select(id).compact(tolerance); }
};
} // namespace spatial
