#pragma once
#include "shared_air.hpp"
#include "fuel.hpp"

namespace spatial {
class AirMaterials;
// A fixed-volume atmosphere. Ambient oxygen is implicit. Only the missing
// oxygen equivalent travels with the independently projected movement.
class CombustionAir {
  public:
    struct Fire {
        FuelCharge charge;
        Burner burner;
        FuelUse last{};
        double intensity{};
    };
    struct Work {
        SharedAir::Work air;
        FuelUse used{};
        double exportedDeficit{}; // equivalent m³
        size_t sharedLimits{};
    };
    CombustionAir(int width,int height,Box world,SharedAir::Resolution=SharedAir::Resolution::fine,
                  bool timings=false);
    size_t light(Vec position,double fuelKg,double kgPerSecond,FuelCharge charge=FuelCharge{});
    void enable(size_t index,bool on) {fires.at(index).burner.on=on;}
    std::span<const Fire> sources() const {return fires;}
    const SharedAir &air() const {return field;}
    double oxygen(Vec) const; // volume fraction
    double deficit() const; // equivalent m³
    size_t oxygenRecords() const {return current.cells.size();}
    // Optional contact snapshot must match panels. Publish its heat and
    // receipt together with the air and fuel after one AirField::dt.
    Work advance(double wind,std::shared_ptr<const AirPanels> panels={},AirMaterials *materials=nullptr);
  private:
    struct Deficits {
        struct Cell {unsigned key;double missing;};
        SharedAir::ParentIndex index;
        std::vector<Cell> cells;
        void reset();
        double get(unsigned) const;
        void add(unsigned,double);
    };
    struct Step;
    SharedAir field;
    Deficits current,next;
    std::vector<Fire> fires,pending;
    std::vector<SharedAir::Deposit> deposits;
    struct Request {Burn burn;unsigned group;};
    std::vector<Request> requests;
    SharedAir::ParentIndex groups;
    std::vector<double> demand;
};
} // namespace spatial
