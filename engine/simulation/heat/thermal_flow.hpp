#pragma once
#include "implicit_flow.hpp"
#include "records.hpp"

namespace spatial {
// One bounded experimental feedback volume. The caller owns its inventory.
// All modes take temperature from the beginning of the step. Face probes
// describe the movement actually used, before the new deposits arrived.
class ThermalFlow {
  public:
    static constexpr size_t defaultRegionTiles=8192,maxRegionTiles=262144;
    enum class Mode { fresh, retained, warm, split, basis };
    enum class Resolution { fine, metre, twoMetres, mixed, core };
    enum class Solver { conjugate, separable };
    enum class Boundary { fixed, open };
    struct Profile {
        double lookupUs{},prepareUs{},fitUs{},solveUs{},facesUs{};
    };
    struct Work {
        Profile *profile{};
        size_t direct{},fallbacks{};
        double maxResidual{};
        size_t skippedSolves{},skippedRows{};
        bool shared{},sharedBuild{},uncached{};
        FlowParcelGrid::Receipt transport;
        size_t builds{},solves{},iterations{},rows{},patterns{},windSolves{};
        double maxImbalance{},relativeResidual{};
        bool reusedPattern{},addedPattern{},resetBasis{};
    };
    ThermalFlow(int width,int height,Box support,Mode,Boundary,double tolerance=0,
                size_t regionTiles=defaultRegionTiles,Solver=Solver::conjugate);
    Work advance(FlowParcelGrid &,double seconds,double wind,
                 std::shared_ptr<const AirPanels> panels={},
                 std::span<const FlowParcelGrid::Deposit> sources={});
    // Half-metre tile centre on a face. Signed m³/s in positive axis direction.
    double flux(Vec centre,int axis) const;
    const void *operatorId() const;
  private:
    friend class SharedAir;
    friend class CombustionAir;
    void writeBasis(records::Writer &,bool beforeProjection=false) const;
    void rebuildBasis(records::Reader &,std::shared_ptr<const AirPanels>);
    struct Partition;
    struct Geometry;
    Resolution resolution=Resolution::fine;
    size_t unknowns() const;
    struct State;
    // One proposal only. All participants use the same wind, basis policy,
    // tolerance and fine resolution. Previous states live in the committed field.
    struct Batch {
        struct Entry {
            Vec span;
            unsigned boundaries;
            const State *previous;
            std::vector<double> degrees;
            std::shared_ptr<const State> result;
            size_t solves,rows;
        };
        std::vector<Entry> entries;
    };
    bool open(int axis,bool high) const;
    Vec extent;
    std::shared_ptr<State> prepare(std::shared_ptr<const AirPanels>,Work &,const std::vector<double> *degrees=nullptr,
                                   std::shared_ptr<const Geometry> equivalent={}) const;
    void project(std::vector<double> &,double,std::shared_ptr<const AirPanels>,Work &,Batch *,bool retain);
    std::span<const FlowParcelGrid::Faces> movement() const;
    Box bounds,exterior;
    Mode mode;
    Solver solver;
    Boundary boundary;
    double tolerance;
    std::shared_ptr<const State> current;
};
} // namespace spatial
