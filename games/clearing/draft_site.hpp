#pragma once
#include "combustion_air.hpp"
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
    void bind(const AirField &,std::span<const SolidOwner> restored={},AirMaterials *other=nullptr);
    void audit() const;
    WoodRack wood;
    bool fresh{};
    explicit Comparison(Style s):style(s) {}
};
AirMaterials bindPanels(const AirField &,const AirMaterials &,std::shared_ptr<const AirPanels>,
                        std::span<const SolidOwner> restored={});
struct LabAir {
    static constexpr Box bounds{{},{6,6,6}};
    CombustionAir gas{6,6,bounds};
    AirMaterials solids;
    WoodRack wood;
    Gas exports{};
    std::vector<Box> previous; // last solved layout can differ from a paused edit
    size_t prepared{},links{};
    enum class Setup { original, mixed, guarded };
    Setup setup=Setup::original;
    size_t holds{},refreshes{},oldestMs{};
    explicit LabAir(Setup=Setup::original);
    const char *name() const {
        return setup==Setup::guarded?"Guarded":setup==Setup::mixed?"Mixed":"Original";
    }
    const Burner &fire() const {return gas.sources().front().burner;}
    FieldReading at(Vec) const;
    double lift() const;
    void changeWood(bool swap);
    void advance(const AirField &,const Comparison &);
    Gas residual() const;
    void audit(const AirField &,const WoodRack &) const;
    void write(records::Writer &) const;
    void load(records::Reader &,const AirField &,const Comparison &);
};
enum class AirView { series, control, experimental };
enum class LabModels { pair, all };
struct DraftSite {
    std::optional<Comparison> trial;
    std::optional<LabAir> extra;
    AirView view=AirView::series;
    void cycleView();
    bool adaptive() const {return trial && view==AirView::series;}
    bool experimental() const {return extra && view==AirView::experimental;}
    const Burner &fire() const {return experimental()?extra->fire():adaptive()?trial->field.burners().front():air.fires.front();}
    const WoodRack &rack() const {return experimental()?extra->wood:adaptive()?trial->wood:*wood;}
    FieldReading at(Vec p) const {return experimental()?extra->at(p):adaptive()?trial->field.at(p):air.at(p);}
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
    void step(std::array<double,3> *modelMs=nullptr);
    static constexpr int stock=36;
    int axis=0, cursor[3]{2,0,3}, held=-1;
    bool editing=false;
    std::optional<WoodRack> wood;
    explicit DraftSite(bool useWood=false,std::optional<Style> compare={},LabModels=LabModels::pair);
    // Cold trials share the design, never a live material or fuel account.
    static constexpr std::array<AirField::SheetMaterial,5> materials{{
        AirField::timber,{2600,800,2.5},{8960,385,400},{7870,449,80},{50,1400,.04}
    }};
    static constexpr std::array<const char *,5> names{"Timber","Stone","Copper","Iron","Insulation"};
    size_t material(int slot) const;
    const MaterialAssembly &panel(int slot) const;
    double panelEnergy() const;
    void restart();
    bool cycleSetup();
    bool setMaterial(int slot,size_t type); // -1 selects the full stock before tick one
    void swapBundle();
    void cycleRate();
    static Box plane(int,int,int,int);
    Box target() const {return plane(cursor[0],cursor[1],cursor[2],axis);}
    int occupant(Box) const;
    void arrange(int);
    bool toggle();
    bool slide(int travel);
    int travel() const;
    double opening() const;
    save::Bytes checkpoint() const;
    void restore(records::View);
    double lift() const;
    Scene panelGeometry(Style) const;
    Scene scene(Style) const;
  private:
    DraftSite(bool,std::optional<Style>,LabModels,const DraftSite *design,int slot,size_t type,
              std::optional<LabAir::Setup> setup={});
    void layout(const std::vector<std::optional<Box>> &,std::span<const int> travel={});
    void invalidateFlow();
};
}
