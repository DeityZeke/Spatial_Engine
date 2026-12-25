#pragma once
#include "fuel.hpp"
#include "condensed_air.hpp"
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
    void validate(const Burner &,Gas produced) const;
    void swap(Burner &);
};
// Matched run, never an alternative interpretation of the control inventory.
struct Comparison {
    Style style;
    IndependentAir field{6,6};
    IndependentAir::Policy policy=IndependentAir::series();
    IndependentAir::Flow flow;
    AirMaterials solids;
    double controlToAir{};
    void bind(const AirField &,std::span<const SolidOwner> restored={});
    void audit() const;
    WoodRack wood;
    bool fresh{};
    explicit Comparison(Style s):style(s) {}
};
struct DraftSite {
    std::optional<Comparison> trial;
    bool series=true;
    bool adaptive() const {return trial && series;}
    const Burner &fire() const {return adaptive()?trial->field.burners().front():air.fires.front();}
    const WoodRack &rack() const {return adaptive()?trial->wood:*wood;}
    FieldReading at(Vec p) const {return adaptive()?trial->field.at(p):air.at(p);}
    using Face=IndependentAir::Flow::Face;
    std::vector<Face> faces() const;
    struct ApertureFlow {
        std::vector<Face> tiles;
        double low{},high{},whole{};
    };
    ApertureFlow selected(std::span<const Face>) const;
    void moveFire();
    bool toggleFire();
    void setWind(double);
    AirField air;
    std::optional<BoundaryHeat> lastHeat;
    void step();
    static constexpr int stock=36;
    int axis=0, cursor[3]{2,0,3}, held=-1;
    bool editing=false;
    std::optional<WoodRack> wood;
    explicit DraftSite(bool useWood=false,std::optional<Style> compare={});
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
  private:
    void layout(const std::vector<std::optional<Box>> &);
    void invalidateFlow();
};
}
