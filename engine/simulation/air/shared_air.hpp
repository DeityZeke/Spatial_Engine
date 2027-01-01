#pragma once
#include "thermal_flow.hpp"
#include <bit>
#include <functional>
#include <optional>

namespace spatial {
struct AdvectionLimit : std::invalid_argument {
    AdvectionLimit():std::invalid_argument("Outgoing atmospheric fraction exceeds one") {}
};
// Per-step interior diffusion. Diffusivities in m²/s, gradient deadbands
// in K and g/m³. Values within the deadband stay with their owners.
struct AirMixing {
    double heat{},soot{},minK{},minGramsPerM3{};
    bool indexed=true; // reuse fixed half-metre inventory links
    // Research modes for fixed, persistent half-metre gas. In subcycle
    // mode heat below fastEndX (metres) uses two local half intervals.
    enum class Schedule { indexed, sweep, events, subcycle, hybrid };
    Schedule schedule=Schedule::indexed;
    unsigned ownerMetres=1,fastEndX=0;
    bool operator==(const AirMixing &) const=default;
    bool enabled() const {return heat!=0 || soot!=0;}
    bool valid(double dt) const;
};

// Sparse local excess inventories with independently activated movement.
// Coordinates and support sizes are in metres. The solver owns the whole
// interior ledger. Only outward world crossings are exports.
class SharedAir {
  public:
    using Contents=FlowParcelGrid::Contents;
    using Deposit=FlowParcelGrid::Deposit;
    using Resolution=ThermalFlow::Resolution;
    struct Policy {
        double pitch=1; // exterior inventory edge, 0.5, 1 or 2 m
        double halo=1;  // pressure padding in metres, aligned to pitch
        double threshold=.05; // absolute K departure for activating a region
        double tolerance=.005; // relative residual for R10d
        bool extended=false; // control with one projection over the entire world box
        bool fresh=false;
        bool limited=false; // slope-limited reconstruction on uniform implicit runs
        bool adaptive=false; // refine metre parents before transport
        unsigned hold=0; // maximum consecutive steps deferring pressure contraction
        bool persistent=false; // direct addressing for adaptive or fixed half-metre inventory
        bool timings=false; // optional diagnostic clocks
        bool compact=false; // persistent local slots instead of packed offsets
        Resolution movement=Resolution::fine; // pressure partition only
        ThermalFlow::Solver solver=ThermalFlow::Solver::conjugate;
        size_t regionTiles=ThermalFlow::defaultRegionTiles; // maximum fine movement tiles per connected solve
        bool refineNeighbours=false; // adaptive trial, check all six faces even without movement
    };
    struct Work {
        enum Phase { support, summary, decision, remap, projection, transfer, publication, phases };
        std::array<double,phases> us{};
        size_t summaries{},decisions{},reused{},direct{},ordered{},created{},retired{},rebinds{},layouts{};
        size_t localChanges{},single{},partial{},dense{},slotCapacity{};
        size_t regions{},cells{},unknowns{},operators{},solves{},hits{},rows{},transfers{};
        size_t gathered{},routeBuilds{},gasDonors{},gasStaged{},gasPublished{};
        size_t splits{},merges{},held{};
        size_t panelRegions{},panelChanges{};
        size_t insertedInputs{},retainedInputs{},fractionRows{},fractionReplays{};
        size_t preparedDonors{},preparedBytes{},weights{},routeTiles{},retainedBoxes{},mergedGas{};
        size_t renewals{},holds{},planned{},planTiles{},planBytes{},refusals{},oldest{};
        size_t expired{},invalidated{},renewTiles{},largestRenewal{},basisAdds{},basisResets{};
        size_t sparseWindows{},sparseRows{},sparseTiles{},newGas{},newOxygen{};
        size_t deferredTiles{},settledTiles{},guardSkips{},triggerVisits{};
        size_t projections{},sharedProjections{},sharedBuilds{},skippedSolves{},skippedRows{},uncached{};
        size_t directSolves{},fallbacks{},iterations{};
        double maxResidual{};
        ThermalFlow::Profile pressure;
        double planUs{},settleUs{},gatherUs{},receiverUs{};
        // Independent velocity reuse, separate from certified inventory plans.
        size_t movementHolds{},movementRefreshes{},movementExpired{},movementTopology{};
        size_t movementWind{},movementSources{},movementDrift{},movementChecks{},movementOldestMs{};
        double validityUs{},movementMaxK{};
        double bindingUs{},gasUs{},mixUs{};
        // Newly staged, distinct gas keys grouped by their first writer.
        // Available for persistent storage. A retired key may recur later.
        size_t advectedKeys{},mixedKeys{},filmKeys{},sourceKeys{};
        bool indexedMix{};
        size_t mixOwners{},heatOwners{},sootOwners{},nextOwners{},ownerSignals{};
        size_t ownerChecks{},heatChecks{},sootChecks{},ownerCrossings{},secondChecks{};
        double scheduleUs{};
        double imbalance{};
        Contents exported{},toFine{},toCoarse{};
        size_t mixCells{},mixActive{},mixTiles{},mixArrivals{},mixBytes{}; // arrivals count tiles into implicit state
        Contents mixed{}; // gross absolute internal transfers, each subface once
        double topJ{}; // subset of exported.joules crossing the world ceiling
    };
    SharedAir(int width,int height,Box world,std::vector<Box> detailed,Policy);
    // Deposits arrive after transport. Re-supply the complete panel snapshot.
    Work advance(double seconds,double wind,std::shared_ptr<const AirPanels> panels={},
                 std::span<const Deposit> deposits={},AirMixing mixing={});
    struct Profile {
        double peakSmoke{},centreX{},sigmaX{},positiveJ{},negativeJ{};
        size_t fineRecords{};
    };
    Profile profile() const;
    Contents inventory() const;
    Contents inventory(Box aligned) const;
    Contents at(Vec point) const; // total in the containing inventory cell
    double pitch(Vec point) const;
    size_t records() const {return columns?columns->keys.size():values.size();}
    // Independent regions may share the same numerical operator.
    const void *operatorAt(Vec point) const;
    std::optional<Box> pressureSupport(Vec point) const; // last published projection
    bool sameRegion(Vec a,Vec b) const;
    // Diagnostic only. -1 if unbound. Never a durable spatial identity.
    int localSlot(Vec point) const;
    // Last positive-axis movement through a half-metre tile, m³/s.
    double flux(Vec centre,int axis) const;
  private:
    friend class DriftAir;
    friend class CombustionAir;
    // Only XYZ participates in comparisons. The tag belongs to the private
    // execution directory and is rebuilt when a snapshot starts a new branch.
    struct Key:std::array<int,3> {
        unsigned owner{};
        Key(int x=0,int y=0,int z=0):array{x,y,z} {}
    };
    // Published with movement. A held step still publishes physical
    // quantities and world crossings for this tick alone.
    struct Window {
        struct Delta {Contents gas{};double oxygen{};};
        std::vector<double> degrees;
        std::vector<Delta> increments;
        // Tile IDs survive slot changes and sort in movement order.
        struct Row {
            int tile;
            bool seedGas,seedOxygen;
            double degrees;
            Delta change;
        };
        std::vector<Row> rows;
        const Delta *find(int tile) const;
        bool matches(std::span<const double>) const;
        size_t size() const {return increments.size()+rows.size();}
        Delta exported{};
        double topJ{};
        // Set bits identify the committed ages when a tile activates its parent.
        struct Trigger {Vec point;unsigned ages;};
        std::vector<Trigger> triggers;
        bool certified{};
    };
    struct Movement {
        struct Source {Vec point;double watts,intensity;};
        uint64_t start{};
        std::vector<Source> sources;
        std::vector<double> degrees;
        size_t nonzero{};
    };
    struct Region {
        Box box;ThermalFlow flow;bool thermal;unsigned age;
        std::shared_ptr<const Window> window{};
        unsigned elapsed{},duration{},pending{};
        std::shared_ptr<const AirPanels> panels{};
        std::shared_ptr<const Movement> movement{};
        bool planned() const {return window && window->size();}
        Vec centre(int tile) const {
            auto extent=(box.hi-box.lo)*2;
            int nx=int(extent.x),ny=int(extent.y);
            return box.lo+Vec{.25+.5*(tile%nx),.25+.5*(tile/nx%ny),.25+.5*(tile/nx/ny)};
        }
        auto faces() const {return flow.movement();}
    };
    // Replay at most 32 additions in the same order as eager publication.
    // The arithmetic costs nothing on an unobserved held tick.
    static double evaluate(double base,double delta,unsigned steps) {
        while(steps--) base+=delta;
        return base;
    }
    static Contents evaluate(Contents base,Contents delta,unsigned steps) {
        return {evaluate(base.smoke,delta.smoke,steps),evaluate(base.joules,delta.joules,steps)};
    }
    bool deferred{};
    struct Pending {const Window::Delta *delta;unsigned steps;};
    Pending pendingAt(Vec point) const;
    Contents observed(const Key &,Contents) const;
    // Fixed half-metre channels bind independently. Only ordinals survive
    // between steps. Face values always come from the staged projection.
    struct Routing {
        struct Location {int region=-1,tile{};};
        struct Input {unsigned slot;int tile;};
        std::vector<Box> supports;
        std::vector<Location> donors;
        std::vector<unsigned> active; // XYZ order for fixed inventory
        std::vector<std::vector<Input>> inputs;
        size_t probes{},retained{};
        bool valid{},remapped{};
        std::vector<unsigned char> skipped;
        bool filter(std::span<const Region>);
        bool matches(std::span<const Region> regions,size_t count) const {
            return valid && !remapped && donors.size()==count &&
                std::equal(supports.begin(),supports.end(),regions.begin(),regions.end(),
                           [](Box b,const Region &r){return b==r.box;});
        }
        bool suspended(int region) const {return region>=0 && !skipped.empty() && skipped[region];}
        bool bind(std::span<const Box>,size_t,bool gather,const std::function<int(Key)> &find,
                  bool incremental=false,const std::function<Vec(unsigned)> &added={});
    };
    // Indexed by movement tile, never by the other channel's storage order.
    // Only this step's outgoing gas fractions may be replayed by oxygen.
    struct Transfers {
        static constexpr unsigned absent=64;
        struct Row {unsigned start{},mask=absent;};
        std::vector<unsigned> base;
        std::vector<Row> rows;
        std::vector<double> fractions;
        static constexpr unsigned unused=~0u;
        void reset(std::span<const Region>,size_t);
        bool common(std::span<const Region>);
        size_t bytes() const;
        template<class F> bool replay(int region,int tile,F send) const {
            if(base[region]==unused) return false;
            auto [start,mask]=rows[base[region]+tile];
            if(mask==absent) return false;
            for(;mask;mask&=mask-1) send(std::countr_zero(mask),fractions[start++]);
            return true;
        }
    };
    // Internal fixed-pitch sources may read this step's unpublished
    // movement and stage deposits. Publication remains with the owner.
    struct Exchange {
        bool localized{},selective{},indexed{},share{};
        size_t filmDeposits{};
        unsigned period=1;
        uint64_t start{},end{},maxAge{}; // 60,000 units per second
        double driftK{};
        std::vector<Movement::Source> sources;
        bool integrated{},distributed{},incremental{},defer{},predict{},equivalent{};
        bool sparsePlans{},sparseEager{},retainInputs{},commonFractions{},localShelter{};
        virtual std::span<const Routing::Input> oxygenInputs(std::span<const Box>,size_t)=0;
        virtual void settleOxygen(Vec,double,unsigned)=0;
        virtual bool driven(Box) const=0;
        virtual double deficitAt(Vec) const=0;
        const Transfers *stream{}; // borrowed through stage() only
        // All readers share the same post-advection, pre-source inventory.
        virtual std::span<const Deposit> stage(std::span<const Region>,std::span<const Box>,
                                               const std::function<double(Vec)> &readJ)=0;
    };
    bool holdMovement(const Region &,const Exchange &,std::span<const Routing::Input>,Work &) const;
    static void distribute(std::span<Region>,unsigned);
    bool sparsePlan(Window &,const Region &,std::span<const Routing::Input>,
                    std::span<const Routing::Input>,const Exchange &,double) const;
    bool plan(Window &,const Region &,std::span<const Routing::Input>,const Exchange &,double) const;
    static const FlowParcelGrid::Faces &tile(const Region &,Vec);
    Work advanceWith(double,double,std::shared_ptr<const AirPanels>,std::span<const Deposit>,Exchange *,AirMixing);
    std::shared_ptr<const AirPanels> geometry;
    int width,height;
    Box world;
    std::vector<Box> detail;
    Policy policy;
    double wind{};
    using Entry=std::pair<Key,Contents>;
    // Dedicated layout trial for fixed inventory. Only one representation
    // owns committed quantities. Staging and receiver arithmetic stay identical.
    struct Columns {
        std::vector<Key> keys;
        std::vector<double> smoke,joules;
        void replace(std::span<const Entry>);
    };
    std::optional<Columns> columns;
    Entry entry(size_t i) const {
        if(columns) return {columns->keys[i],{columns->smoke[i],columns->joules[i]}};
        return values[i];
    }
    Entry observedEntry(size_t i) const {
        auto [k,v]=entry(i);
        return {k,deferred?observed(k,v):v};
    }
    std::vector<Entry> values,scratch;
    std::vector<int> lookup; // temporary index into unpublished scratch
    // Dense ordinals for packed spatial keys. No per-parent allocation.
    struct ParentIndex {
        struct Slot {unsigned tag{},ordinal{};};
        std::vector<Slot> slots;
        unsigned count{};
        void reset() {
            count=0;
            std::fill(slots.begin(),slots.end(),Slot{});
        }
        size_t slot(unsigned tag) const;
        unsigned find(unsigned key) const;
        unsigned insert(unsigned key);
        void reserve(size_t capacity);
        void appendReserved(unsigned key) noexcept;
    };
    ParentIndex refined;
    static void remap(std::vector<Entry> &,Key,Contents,bool,Work &);
    const Routing *publishedRoutes() const;
    struct Maintenance;
    struct Compact;
    std::shared_ptr<Compact> local;
    std::shared_ptr<Maintenance> cache; // private, disposable execution data
    void adapt(const SharedAir &,double,const AirPanels *,std::span<const Deposit>,
               const std::vector<Box> &,Work &);
    template<class Directory> bool decide(Directory &,double,const AirPanels *,
                   std::span<const Deposit>,const std::vector<Box> &,Work &);
    template<class Directory> bool repartition(Directory &,Work &);
    template<bool persistent,class Directory=Maintenance> Work transport(double,double,std::shared_ptr<const AirPanels>,std::span<const Deposit>,
                   const std::vector<Box> &,std::span<const unsigned>,Work,AirMixing,Directory *directory=nullptr,Exchange *exchange=nullptr);
    template<class Directory,class Put> void mix(double,AirMixing,const AirPanels *,Directory *,Put,Work &);
    template<class Put,class Direct> void mixIndexed(double,AirMixing,const AirPanels *,Maintenance &,
        const Routing *,Put,Direct,Work &);
    template<class Direct>
    void mixOwned(double,AirMixing,const AirPanels *,Maintenance &,const Routing *,Direct,Work &);
    size_t scratchSlot(Key) const;
    Contents &receive(Key);
    std::vector<Region> regions;
    Key address(Vec point) const;
    std::vector<Box> supports(const AirPanels *) const;
};
} // namespace spatial
