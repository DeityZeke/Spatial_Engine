#pragma once
#include "spatial.hpp"

namespace spatial {
struct AirPanels;

// Steady mean flow in open air above a slip floor. A snapshot contains
// background wind and immutable local solutions. No transported inventory.
class ImplicitFlow {
  public:
    // Prescribed air temperature departure at a half-metre cell centre.
    struct Thermal { Vec centre; double degrees; bool operator==(const Thermal &) const = default; };
    struct Work {
        size_t reused{},built{},retired{},unknowns{},iterations{},rows{},interfaces{};
        double maxImbalance{}; // m³/s over newly solved cells
    };
    explicit ImplicitFlow(int width,int height,int haloCells=4);
    Work update(double wind,std::shared_ptr<const AirPanels> panels={},
                std::span<const Thermal> forcing={});
    Vec extent() const {return dimensions;}
    size_t regions() const {return parts.size();}
    size_t cells() const;
    // Compare identities only with both snapshots held.
    const void *regionAt(Vec point) const;
    Vec velocity(Vec point) const; // m/s, positive-side trace on internal planes
  private:
    friend class FlowParcelGrid;
    struct Region;
    const Region *find(Vec point) const;
    Vec dimensions;
    int halo;
    double wind{};
    std::shared_ptr<const AirPanels> geometry;
    std::vector<Thermal> heat;
    std::vector<std::shared_ptr<const Region>> parts;
};

// Local passive inventories. The open boundary admits background air and
// books outgoing tracer and excess energy. Each advance uses one snapshot.
class FlowParcelGrid {
  public:
    struct Contents {
        double smoke{},joules{}; // nonnegative smoke mass, signed energy departure
        bool operator==(const Contents &) const = default;
    };
    struct Deposit { Vec point; Contents amount; };
    struct Receipt {
        Contents exported;
        double moved{}; // gross m³ through active faces, including exits
        size_t transfers{};
    };
    FlowParcelGrid(Box support,double spacing);
    void set(Vec point,Contents amount);
    Contents at(Vec point) const;
    Contents inventory() const;
    Receipt advance(const ImplicitFlow &,double seconds);
  private:
    friend class ThermalFlow;
    friend class SharedAir;
    // Whole-tile normal velocities on the low and high faces.
    struct Faces {std::array<double,3> low{},high{};};
    Receipt transport(const ImplicitFlow *,std::span<const Faces>,double,std::span<const Deposit>);
    Box bounds;
    double pitch;
    std::array<int,3> size,stride;
    std::vector<Contents> data,next;
    int index(Vec point) const;
};
} // namespace spatial
