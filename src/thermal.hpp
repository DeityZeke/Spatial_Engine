#pragma once
#include "property.hpp"
#include "surfaces.hpp"

namespace spatial {
struct ConductionLimit : std::invalid_argument {
    ConductionLimit():std::invalid_argument("Thermal transfer exceeds available capacity") {}
};
// Exact coincident planes, positive area overlap. Inputs must be disjoint.
double faceConductance(Box, Box, double conductivityA, double conductivityB,
                       double resistanceM2KPerW = 0);
// Share the enthalpy interval calculation across solid/liquid and liquid/gas changes.
double phaseFraction(double surplusJ, double latentJ);
// The caller explicitly supplies filled, disjoint material boxes in metres.
// Never infer a filled volume from an obstacle index or mesh bounds.
struct PhaseChange {
    double meltC{}, latentJPerKg{}; // zero latent heat selects constant capacity
    bool operator==(const PhaseChange &) const = default;
};
struct ThermalState {
    double degrees{}, liquid{};
};
struct ThermalMaterial {
    Box support;
    double density, specificHeat, conductivity; // kg/m³, J/(kg K), W/(m K)
    double initial;                             // °C
    PhaseChange phase{};
};
struct Heat {
    size_t material;
    double capacity, joules; // J/K and J above the body's reference temperature
};
using HeatRegion = RegionValue<Heat>;
struct Heating {
    double seconds;
    double watts{};
    Box source{};      // total power distributed over occupied overlap
    double spacing{};  // zero retains the existing partition
    double exchange{}; // distributed coupling to a prescribed bath, 1/s
    double bath{};
};
struct ThermalWork {
    double refineMs{}, sourceMs{}, transportMs{}, publishMs{}, compactMs{};
    size_t scratchBytes{};
};
struct HeatBudget {
    double initial{}, supplied{}, exported{}, stored{}, transferred{}; // signed net import with material
    double residual() const { return stored - initial - supplied + exported - transferred; }
    bool balanced() const {
        double scale = std::abs(initial) + std::abs(supplied) + std::abs(exported) + std::abs(transferred);
        return std::isfinite(scale) && std::abs(residual()) <= 1e-9 * (1 + scale);
    }
};
class ThermalBody;
// Contacts and exposed faces in material coordinates. Share only between
// matching region layouts. Poses, temperatures and boundary media may change.
class ThermalStencil {
    friend class ThermalBody;
    struct Cell { Box box; double conductivity; };
    struct Link { size_t i,j; double conductance; };
    std::vector<Cell> layout;
    std::vector<Link> links;
  public:
    struct Face { size_t region; SurfacePatch patch; };
  private:
    std::vector<Face> exposed;
  public:
    explicit ThermalStencil(const ThermalBody &);
    bool matches(const ThermalBody &) const;
    std::span<const Face> faces() const { return exposed; }
};
struct Film {
    size_t region;
    double conductance, degrees; // W/K and receiving medium temperature
};
class ThermalBody {
    friend class ThermalStencil;
    std::vector<double> step(Heating, ThermalWork *, const ThermalStencil *, std::span<const Film>);
    friend struct MaterialCheckpoint;
    friend struct SolidPart;
    friend class MaterialAssembly;
    DomainId id;
    double reference;
    std::shared_ptr<const Domains> frames;
    std::shared_ptr<const std::vector<ThermalMaterial>> materials;
    std::shared_ptr<const std::vector<HeatRegion>> cells;
    Revision fieldRevision = 1;
    Journal log;
    HeatBudget ledger;
    Box extent{};
    static Heat initialHeat(const ThermalMaterial &, size_t, double reference);
    void publish(std::vector<HeatRegion> &&, HeatBudget, bool physical, bool representation, Box changed);

  public:
    static constexpr size_t limit = 1024;
    ThermalBody(DomainId, std::shared_ptr<const Domains>, std::vector<ThermalMaterial>, double referenceC);
    PropertyView<Heat> field() const { return {id, fieldRevision, *cells}; }
    ThermalState state(const Heat &) const;
    double degrees(const Heat &heat) const { return state(heat).degrees; }
    const HeatRegion *worldSample(Vec world) const { return field().sample(pose().localPoint(world)); }
    const Rigid &pose() const { return frames->world(id); }
    const auto &snapshot() const { return frames; }
    const Journal &journal() const { return log; }
    const HeatBudget &budget() const { return ledger; }
    double referenceC() const { return reference; }
    size_t storageBytes() const;
    void place(std::shared_ptr<const Domains>);
    void refine(Box local, double spacing, ThermalWork *work = nullptr);
    void advance(Heating, ThermalWork *work = nullptr);
    void layers(int axis, double depth);
    // Signed joules exported to each film, in input order.
    std::vector<double> exchange(const ThermalStencil &s, std::span<const Film> films, double seconds) {
        return step({seconds},nullptr,&s,films);
    }
    // Recover one record per sufficiently uniform material. Return the
    // greatest original temperature spread discarded by this call.
    double compact(double maxSpread = 0, ThermalWork *work = nullptr);
};
} // namespace spatial
