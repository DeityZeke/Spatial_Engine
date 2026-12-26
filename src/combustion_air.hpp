#pragma once
#include "shared_air.hpp"
#include "fuel.hpp"
#include "condensed_air.hpp"

namespace spatial {
// Orthogonal experiments on the fine predicted / equivalent profiles.
struct TransportOptions {
    bool retainInputs=false;
    bool commonFractions=false;
    bool synchronousRenewal=false;
    bool localShelter=false;
    // Diagnostic projection domain for the explicit experiment overload.
    double halo=1;
    bool extended=false;
};

// A fixed-volume atmosphere. Ambient oxygen is implicit. Only the missing
// oxygen equivalent travels with the independently projected movement.
class CombustionAir {
  public:
    // indexed caches projected gas destinations. shared additionally
    // replays this tick's outgoing fractions in oxygen's own order.
    // movement holds weak pressure snapshots. interval can also hold
    // their starting transport rates. The period includes the refresh.
    enum class Execution { scan, local, selective, soa, indexed, shared, movement, interval,
                           distributedMovement, distributedInterval, incremental, distributedIncremental,
                           deferred, predicted, equivalent };
    // Independent of pressure sharing. sparseEager applies the same
    // partial interval increments every tick for comparison.
    enum class Coverage { dense, sparseEager, sparse };
    struct Fire {
        FuelCharge charge;
        Burner burner;
        FuelUse last{};
        double intensity{},kgPerSecond{};
    };
    struct Work {
        SharedAir::Work air;
        FuelUse used{};
        double exportedDeficit{}; // equivalent m³
        size_t sharedLimits{};
        size_t oxygenBindings{},oxygenDonors{},oxygenLayouts{},oxygenStaged{},oxygenPublished{},oxygenRetries{};
        size_t sharedDonors{},sharedFaces{};
        bool idle{};
        double oxygenUs{},bindingUs{},adjacentUs{},runsUs{},discardUs{},layoutUs{};
        size_t routeTiles{},retainedBoxes{},adjacentRows{},discarded{},appended{},orderCopies{},layoutCopies{};
        AirMaterials::FilmWork films{};
    };
    // New headless callers get the cumulative profile. An explicit
    // resolution selects the historical per-experiment overload below.
    enum class Profile { reference, experimental };
    CombustionAir(int width,int height,Box world,Profile=Profile::experimental,
                  bool timings=false,size_t regionTiles=ThermalFlow::defaultRegionTiles);
    CombustionAir(int width,int height,Box world,SharedAir::Resolution,
                  bool timings=false,Execution=Execution::indexed,unsigned period=8,
                  size_t regionTiles=ThermalFlow::defaultRegionTiles,
                  ThermalFlow::Solver=ThermalFlow::Solver::conjugate,Coverage=Coverage::dense,
                  TransportOptions={});
    // Named profiles only. Materialize through the committed tick.
    // Resupply matching geometry, material owners and wind on the next step.
    uint64_t ticks() const {return elapsed;}
    enum class History { physical, pressure };
    save::Bytes checkpoint(History=History::physical) const;
    static CombustionAir restore(records::View,std::shared_ptr<const AirPanels> panels={});
    size_t light(Vec position,double fuelKg,double kgPerSecond,FuelCharge charge=FuelCharge{});
    // Place the existing burner between ticks. The last receipt still
    // describes its previous burn. Gas histories stay in world coordinates.
    void relocate(size_t index,Vec position);
    // The caller owns the displaced stock. Keep the exact remaining air
    // energy equivalent when changing feed or exchanging charges.
    void setCharge(size_t index,FuelCharge,double remainingAirJ,double kgPerSecond);
    bool matches(int width,int height,Box bounds,Profile profile) const {
        return field.width==width && field.height==height && field.world==bounds && preset==profile &&
               field.policy.regionTiles==ThermalFlow::defaultRegionTiles;
    }
    struct Census {
        size_t heat{},soot{},hot{},outsideGas{},outsideOxygen{},outsideRegions{};
        size_t unprojectedGas{},unprojectedOxygen{},recordBytes{};
        double outsideJ{},outsideG{},outsideDeficit{},peakK{},unprojectedJ{};
    };
    // Optional observation of represented half-metre cells. A gas and
    // deficit record at the same position are reported independently.
    enum class Channel { heat,soot,oxygenDeficit };
    using Observer=std::function<void(Vec,Channel,double)>;
    Census census(Box focus,const Observer &observe={}) const;
    void enable(size_t index,bool on) {fires.at(index).burner.on=on;}
    std::span<const Fire> sources() const {return fires;}
    const SharedAir &air() const {return field;}
    double oxygen(Vec) const; // volume fraction
    double deficit() const; // equivalent m³
    size_t oxygenRecords() const {return current.cells.size();}
    // Optional contact snapshot must match panels. Publish its heat and
    // receipt together with the air and fuel after one AirField::dt.
    Work advance(double wind,std::shared_ptr<const AirPanels> panels={},AirMaterials *materials=nullptr,AirMixing mixing={});
  private:
    struct Deficits {
        struct Cell {unsigned key;double missing;};
        SharedAir::ParentIndex index;
        std::vector<Cell> cells;
        void reset();
        double get(unsigned) const;
        void add(unsigned,double);
    };
    double observed(Deficits::Cell) const;
    struct Step;
    SharedAir field;
    Execution execution;
    Coverage coverage;
    TransportOptions options;
    unsigned cadence;
    bool quiet{};
    AirMixing quietLaw{};
    std::optional<Profile> preset;
    uint64_t elapsed{};
    Deficits current,next;
    // Stable deficit slots and the order in which receivers first got
    // a contribution are independent. Empty order means insertion order.
    std::vector<unsigned> order;
    struct Routes {
        SharedAir::Routing movement;
        std::vector<std::array<int,6>> adjacent;
        std::vector<double> amounts;
        std::vector<unsigned> arrivals;
        std::vector<unsigned> merged,cuts; // merge changed runs with untouched quiet ranks
        struct Run {unsigned first,end;};
        std::vector<Run> runs; // positions in first-arrival order
        bool runsValid{};
        bool complete(size_t n) const {
            return runsValid && runs.size()==1 && runs.front().end-runs.front().first==n;
        }
    } routes;
    std::vector<Fire> fires,pending;
    std::vector<SharedAir::Deposit> deposits;
    struct Request {Burn burn;unsigned group;};
    std::vector<Request> requests;
    SharedAir::ParentIndex groups;
    std::vector<double> demand;
};
} // namespace spatial
