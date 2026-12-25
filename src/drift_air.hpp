#pragma once
#include "shared_air.hpp"

namespace spatial {
// Opt-in passive tracer experiment. Outside projected motion, translate
// uniform boxes with the background X wind. Resolved mass stays numerical.
class DriftAir {
  public:
    using Contents=SharedAir::Contents;
    using Deposit=SharedAir::Deposit;
    struct Work {
        SharedAir::Work numerical;
        double beforeG{},crossedG{},driftExportG{};
        size_t slices{};
        Contents exported() const {
            auto v=numerical.exported;
            v.smoke+=driftExportG;
            return v;
        }
    };
    struct Moments {double smoke{},centreX{},sigmaX{};};
    DriftAir(int width,int height,Box world,SharedAir::Resolution movement=SharedAir::Resolution::fine,
             bool timings=false);
    void release(Box support,double grams); // present at the start of the next step
    // External grid deposits arrive after transport, as in SharedAir.
    Work advance(double seconds,double wind,std::shared_ptr<const AirPanels> panels={},
                 std::span<const Deposit> deposits={});
    Contents inventory() const;
    Contents inventory(Box query) const;
    double density(Vec point) const; // g/m³, sum of overlapping contributions
    Moments moments() const;
    size_t moving() const {return parcels.size();}
    const SharedAir &numerical() const {return grid;}
  private:
    struct Parcel {
        Box origin;
        double grams{},offset{},correction{};
        Box bounds() const;
        void translate(double dx);
        Parcel clipped(Box b,double mass) const;
    };
    SharedAir grid;
    std::vector<Parcel> parcels,staged;
    std::vector<Deposit> before,after;
    double resolve(std::span<const Box> projections,std::vector<Deposit> &out);
    void insert(SharedAir &proposal) const;
};
} // namespace spatial
