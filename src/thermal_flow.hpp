#pragma once
#include "implicit_flow.hpp"

namespace spatial {
// One bounded experimental feedback volume. The caller owns its inventory.
// All modes take temperature from the beginning of the step. Face probes
// describe the movement actually used, before the new deposits arrived.
class ThermalFlow {
  public:
    static constexpr size_t defaultRegionTiles=8192,maxRegionTiles=262144;
    enum class Mode { fresh, retained, warm, split, basis };
    enum class Resolution { fine, metre, twoMetres, mixed, core };
    enum class Boundary { fixed, open };
    struct Work {
        FlowParcelGrid::Receipt transport;
        size_t builds{},solves{},iterations{},rows{},patterns{},windSolves{};
        double maxImbalance{},relativeResidual{};
        bool reusedPattern{},addedPattern{},resetBasis{};
    };
    ThermalFlow(int width,int height,Box support,Mode,Boundary,double tolerance=0,
                size_t regionTiles=defaultRegionTiles);
    Work advance(FlowParcelGrid &,double seconds,double wind,
                 std::shared_ptr<const AirPanels> panels={},
                 std::span<const FlowParcelGrid::Deposit> sources={});
    // Half-metre tile centre on a face. Signed m³/s in positive axis direction.
    double flux(Vec centre,int axis) const;
    const void *operatorId() const;
  private:
    friend class SharedAir;
    struct Partition;
    struct Geometry;
    Resolution resolution=Resolution::fine;
    size_t unknowns() const;
    struct State;
    Vec extent;
    std::shared_ptr<State> prepare(std::shared_ptr<const AirPanels>,Work &,const std::vector<double> *degrees=nullptr) const;
    void project(const std::vector<double> &,double,std::shared_ptr<const AirPanels>,Work &);
    std::span<const FlowParcelGrid::Faces> movement() const;
    Box bounds,exterior;
    Mode mode;
    Boundary boundary;
    double tolerance;
    std::shared_ptr<const State> current;
};
} // namespace spatial
