#pragma once
#include "fuel.hpp"
#include "clearing.hpp"
namespace clearing {
// Three exchangeable bundles. The active burner alone holds its stock.
// Parked stocks use that bundle's air-energy equivalent, in joules.
struct WoodRack {
    static constexpr std::array<double,3> moisture{0,.2,.4},rates{1,3,4.5};
    unsigned selected=0,feed=2;
    std::array<double,3> parked{};
    WoodRack();
    static const FuelCharge &charge(unsigned);
    Burner full(unsigned) const;
    FuelUse remaining(const Burner &,unsigned) const;
    FuelUse spent(const Burner &) const;
    void validate(const AirField &) const;
};
struct DraftSite {
    AirField air;
    std::optional<BoundaryHeat> lastHeat;
    void step();
    static constexpr int stock=36;
    int axis=0, cursor[3]{2,0,3}, held=-1;
    bool editing=false;
    std::optional<WoodRack> wood;
    explicit DraftSite(bool useWood=false);
    void swapBundle();
    void cycleRate();
    static Box plane(int,int,int,int);
    Box target() const {return plane(cursor[0],cursor[1],cursor[2],axis);}
    int occupant(Box) const;
    void arrange(int);
    bool toggle();
    save::Bytes checkpoint() const;
    void restore(records::View);
    double lift() const;
    Scene panelGeometry(Style) const;
    Scene scene(Style) const;
};
}
