#pragma once
#include "air_field.hpp"
#include <functional>

namespace spatial {
// Two independent finite-volume experiments sharing only partition machinery.
// An empty field has no partition. Geometry includes numerical receivers,
// while authoritative records exist only for nonzero departures.
struct TransferMesh;
struct AirMotion;
struct AirPressureCache;
struct RegionalPressure;
struct AirCoefficients;
struct AirPanels;
template<class T> struct PatchValues;
template<bool coupled> class AdaptiveTransport {
    friend class IndependentAir;
    using Value=std::conditional_t<coupled,Gas,double>;
    std::shared_ptr<const TransferMesh> mesh;
    std::shared_ptr<const PatchValues<Value>> values;
    int width,height;
    bool sealed;
    uint64_t ticks{};
    Gas generated{},exported{},stored{};
    double materialJ{}; // cumulative net imported from material surfaces
    struct Meter;
    void advance(bool reuse,Meter &,AirMotion *motion=nullptr);
    void publish(std::span<const Value>);
    void validate(Vec) const;
  public:
    explicit AdaptiveTransport(int width,int height,bool insulated=false);
    std::vector<Burner> fires;
    void fill(double degrees,int initialMetres);
    // Disable reuse to reconstruct the graph on each partition change.
    // Optional phase timings in milliseconds, excluded from snapshots.
    struct Profile {double scratch{},adapt{},graph{},remap{},solve{},publish{};};
    void step(bool reuse=true,Profile *profile=nullptr,BoundaryHeat *heatOut=nullptr);
    struct Build {size_t patches{},retained{},faces{},retainedFaces{};};
    Build maintenance() const {return lastBuild;}
    // Opaque allocation identities, comparable only while snapshots are held.
    const void *topologyAt(Vec) const;
    const void *interfaceBetween(Vec,Vec) const;
    // Snapshot-only explanation of the next partition decision.
    enum Channel:unsigned {temperature=1,oxygen=2,smoke=4,density=8};
    struct Retention {
        Vec lo,span;
        unsigned path;
        int level;
        bool blocked,source,hysteresis,front,oneLevel,structural;
        unsigned sufficient,necessary;
    };
    std::vector<Retention> retention() const;
    FieldReading at(Vec) const;
    Gas inventory() const {return stored;}
    Gas exports() const {return exported;}
    Gas production() const {return generated;}
    Gas residual() const {return stored+exported+generated*(-1)+Gas{0,-materialJ,0,0};}
    struct Stats {
        size_t records{},cells{},faces{},bytes{};
        size_t dense{},sparse{},retained{},payloadBytes{};
        std::array<size_t,11> levels{}; // nominal 0.5, 1, 2, ... 512 m
    };
    Stats stats() const;
    save::Bytes save() const;
    static AdaptiveTransport load(records::View);
  private:
    Build lastBuild{};
};
using CondensedAir=AdaptiveTransport<true>;
using CondensedHeat=AdaptiveTransport<false>;

// Snapshot of independent material owners and their air-facing thermal
// interfaces. Rebind on placement, topology or solid partition changes.
// Parked owners are isolated and keep their complete local heat fields.
class AirMaterials {
    friend class CombustionAir;
    friend class IndependentAir;
    template<bool> friend class AdaptiveTransport;
  public:
    struct Slot {
        SolidOwner owner;
        bool installed;
        // Optional exposed rectangle for a slab sliding into an insulated pocket.
        std::optional<Box> exposed{};
    };
    struct FilmWork {
        double prepareUs{},copyUs{},exchangeUs{},depositUs{};
        size_t copies{};
    };
    struct Receipt {
        double toAir{},fromAir{}; // gross positive joules this step
        double net() const {return toAir-fromAir;}
    };
    AirMaterials()=default;
    AirMaterials(std::shared_ptr<const AirPanels>,std::vector<Slot>,double filmWPerM2K=8);
    std::span<const Slot> slots() const {return stock;}
    Receipt last() const {return receipt;}
    double stored() const;
    size_t bytes() const;
  private:
    struct Layout;
    std::shared_ptr<const AirPanels> geometry;
    std::shared_ptr<const Layout> layout;
    std::vector<Slot> stock;
    Receipt receipt{};
    bool active() const;
    template<class Sample,class Apply> void exchangeFilms(Sample,Apply,double seconds,FilmWork * = nullptr);
    void exchangeFixed(const std::function<double(Vec)> &readJ,
                       const std::function<void(Vec,double)> &addJ,double seconds,FilmWork *);
    void exchange(const TransferMesh &,std::span<Gas>);
};

// Optional passive tracer trial. The two owners publish one completed tick.
class IndependentAir {
    struct Tracer;
    CondensedAir gas;
    std::shared_ptr<const Tracer> tracer;
    std::shared_ptr<const AirPressureCache> solution;
    std::shared_ptr<const RegionalPressure> regional;
    std::shared_ptr<const AirCoefficients> coefficients;
    double released{},escaped{};
  public:
    IndependentAir(int width,int height,bool insulated=false):gas(width,height,insulated) {}
    uint64_t ticks() const {return gas.ticks;}
    bool matches(int w,int h,bool insulated) const {
        return gas.width==w && gas.height==h && gas.sealed==insulated;
    }
    std::vector<Burner> &burners() {return gas.fires;}
    const std::vector<Burner> &burners() const {return gas.fires;}
    enum class PressureStep { off, cold, topology, forcing, expired, drift, reused, regional };
    struct Profile {
        PressureStep pressureStep{};
        double air{},adapt{},mapping{},transfer{},publication{};
        size_t limited{},builtRanges{},reusedRanges{};
        size_t pressureRows{},pressureBudget{},pressureFaces{},faceBudget{},wakeups{};
        size_t patches{},inspected{},seeded{},relinked{},propagationFaces{},retained{};
        double prepareMs{},forcingMs{},pressureMs{},transportMs{},materialMs{},packMs{};
    };
    struct Stats {
        CondensedAir::Stats air,smoke;
        size_t mapBytes{},airFiner{},smokeFiner{},internal{},divided{};
        size_t sharedPatches{},sharedBytes{},pressureBytes{},coefficientBytes{};
    };
    enum class Smoke { independent,aligned };
    enum class Mapping { cached,direct,local };
    enum class Mixing { original,boundary,series,advectionOnly };
    enum class Forcing { original,vertical,prepared };
    struct Policy {
        double oxygenGuard{}; // oxygen departure per volume, 0 disables
        Smoke smoke=Smoke::independent;
        // Diagnostic only. Use the next tick's coupled partition, never its values.
        const CondensedAir *layout=nullptr;
        Mapping mapping=Mapping::cached;
        bool shareTopology=false;
        // Additional jump weight on excess heat per ambient heat capacity.
        double energyWeight{};
        double thermalGuard{}; // K equivalent above ambient at reference density
        double boundaryGuard{}; // same scale, only at open faces
        Mixing mixing=Mixing::original;
        // Zero preserves all eight Jacobi sweeps. Otherwise a patch may
        // settle within a step after small pressure changes (relative density).
        double pressureTolerance{};
        // Between scheduled adaptation passes, only add new source detail.
        bool refineSourcesOnly{};
        // External construction and weather inputs. Resupply after loading.
        std::shared_ptr<const AirPanels> panels{};
        double wind{}; // m/s along +X, magnitude at most one
        // Experimental. Maximum change in relative density and normalized
        // forcing since the solve. Zero disables cross-tick pressure reuse.
        double reusePressure{};
        unsigned maxPressureAge=8; // subsequent 50 ms ticks for whole-field reuse
        // Independent regional anchors. Engaged zero requires exact inputs.
        std::optional<double> regionalPressure{};
        Forcing forcing=Forcing::original;
        unsigned sweeps=8; // shorter solves are separate numerical experiments
        // Disable only the energy gradient term, keeping tracer and oxygen mixing.
        bool mixInteriorHeat=true,mixExteriorHeat=true;
    };
    // Complete physical panel snapshot. Supports boxes, gridBox and meshBox
    // slabs 1/16 m thick centred on internal half-metre planes.
    static std::shared_ptr<const AirPanels> panels(int width,int height,const Scene &);
    static Policy plume() {
        Policy p;
        p.oxygenGuard=11.3e-6;
        p.mapping=Mapping::local;
        p.shareTopology=true;
        return p;
    }
    // Low-cost trial. Coarse faces include the resistance of the
    // intervening fine transfers, without an additional front guard.
    static Policy series() {
        Policy p;
        p.mapping=Mapping::local;
        p.shareTopology=true;
        p.mixing=Mixing::series;
        return p;
    }
    static Policy localPressure() {
        auto p=series();
        p.pressureTolerance=1e-6;
        p.refineSourcesOnly=true;
        return p;
    }
    static Policy thermal() {
        Policy p=plume();
        p.oxygenGuard=0;
        p.thermalGuard=.1;
        p.energyWeight=8;
        return p;
    }
    void step(Profile *profile=nullptr) {step(Policy{},profile);}
    // Optional diagnostic sample in canonical cell and face order.
    struct Flow {
        std::vector<double> mass,flux;
        std::shared_ptr<const TransferMesh> mesh;
        bool operator==(const Flow &b) const {return mass==b.mass && flux==b.flux;}
        // Signed m³/s. Sum resolved internal faces centred in the aperture.
        double through(int axis,Box aperture) const;
        // Internal resolved interfaces. Span gives the tile footprint,
        // area the open fraction in m², rate the signed transfer in m³/s.
        struct Face {Vec centre,span;int axis;double area,rate;};
        std::vector<Face> faces() const;
    };
    // Supply a matching contact snapshot to stage material and air together.
    void step(Policy,Profile *profile=nullptr,Flow *sample=nullptr,BoundaryHeat *heatOut=nullptr,
              AirMaterials *materials=nullptr);
    // Cached numerical state is disposable. Restart and eviction force a
    // fresh solve and can change the approximate trajectory thereafter.
    void discardPressure() {solution.reset();regional.reset();coefficients.reset();}
    // Opaque identity for retained snapshots only. Null if no regional trace.
    const void *pressureAt(Vec) const;
    double materialImport() const {return gas.materialJ;}
    FieldReading at(Vec) const;
    Gas inventory() const;
    Gas exports() const;
    Gas production() const;
    Gas residual() const {return inventory()+exports()+production()*(-1)+Gas{0,-materialImport(),0,0};}
    Stats stats() const;
    // Nominal cell edges in metres. Zero denotes the implicit background.
    struct Support {double air,smoke;};
    Support support(Vec) const;
    save::Bytes save() const;
    static IndependentAir load(records::View);
    // Start both owners at the same revision as an existing coupled control.
    static IndependentAir separate(const CondensedAir &);
};
} // namespace spatial
