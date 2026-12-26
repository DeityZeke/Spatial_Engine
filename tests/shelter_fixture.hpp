#pragma once
#include "lining_fixture.hpp"

namespace shelter_fixture {
using namespace hearth_fixture;
using Profile=CombustionAir::Profile;
constexpr Box bounds{{},{128,4,32}};
constexpr Vec site(int i) {return {32.25+16*i,.25,12.25};}
enum class Layout { mixed, cabin, remote };
enum class Variant { reference, global, candidate };
enum class Structure { bare, sealed, shaft, vent, capped, breach };
struct Phase {const char *name;int ticks;Structure shape;bool lit;double wind=0;};
constexpr Phase script[]{
    {"warm",32,Structure::bare,false},
    {"build",80,Structure::sealed,true},
    {"uncap",80,Structure::shaft,true},
    {"inlet",96,Structure::vent,true},
    {"out",56,Structure::vent,false},
    {"cap",24,Structure::capped,false},
    {"wind",24,Structure::capped,false,.5},
    {"reverse",24,Structure::capped,false,-.5},
    {"breach",48,Structure::breach,false},
    {"repair",48,Structure::vent,false},
    {"relight",64,Structure::vent,true},
    {"remove",64,Structure::bare,false}
};

inline CombustionAir make(Variant variant) {
    if(variant==Variant::reference) return {128,4,bounds,Profile::reference};
    if(variant==Variant::global)
        return {128,4,bounds,SharedAir::Resolution::fine,false,CombustionAir::Execution::equivalent,
                8,ThermalFlow::defaultRegionTiles,ThermalFlow::Solver::separable,
                CombustionAir::Coverage::dense,TransportOptions{.retainInputs=true}};
    return {128,4,bounds};
}
struct Trial {
    CombustionAir air;
    Layout layout;
    bool mesh;
    AirMaterials lining;
    std::shared_ptr<const AirPanels> panels;
    Structure current=Structure::bare;
    size_t hearth{};
    double initialFuel{},heat{},smoke{},oxygen{},burnt{},wall{};
    double errorJ{},errorG{},errorO{},errorKg{};

    Trial(Variant variant,Layout scene,bool triangles=false):air(make(variant)),layout(scene),mesh(triangles) {
        if(layout!=Layout::cabin) for(int i=0;i<6;++i) {
            double kg=i<2?1.:5e-6;
            air.light(site(i),kg,rate);
            initialFuel+=kg;
        }
        if(layout!=Layout::remote) {
            hearth=air.light(source,1,rate);
            ++initialFuel;
            lining=Chamber(timber).lining;
            bind(Structure::bare);
        }
    }
    void bind(Structure shape) {
        auto old=lining.slots();
        std::vector<AirMaterials::Slot> stock(old.begin(),old.end());
        Scene scene;
        for(size_t i=0;i<stock.size();++i) {
            auto &s=stock[i];
            s.installed=shape!=Structure::bare && !(i==0 && shape==Structure::breach);
            if(i==11) s.installed=shape==Structure::sealed || shape==Structure::shaft;
            if(i==12) s.installed=shape==Structure::sealed || shape==Structure::capped;
            if(s.installed) {
                auto b=s.owner->definitions().front().support;
                if(mesh) meshBox(scene,b,unsigned(i+1),0);
                else gridBox(scene,b,unsigned(i+1),0);
            }
        }
        panels=scene.items.empty()?nullptr:IndependentAir::panels(128,4,scene);
        lining=AirMaterials(panels,std::move(stock));
        current=shape;
    }
    CombustionAir::Work tick(Phase phase) {
        if(layout!=Layout::remote) {
            if(current!=phase.shape) bind(phase.shape);
            air.enable(hearth,phase.lit);
        }
        return air.advance(phase.wind,panels,panels?&lining:nullptr);
    }
    void audit(const CombustionAir::Work &w) {
        heat+=w.used.releasedJ-w.used.materialJ-w.used.radiantJ-w.used.dryingJ-w.air.exported.joules;
        smoke+=1000*w.used.sootKg-w.air.exported.smoke;
        oxygen+=w.used.oxygenKg/FuelCharge::oxygenKgPerM3-w.exportedDeficit;
        burnt+=w.used.fuelKg;
        if(panels) wall-=lining.last().net();
        auto gas=air.air().inventory();
        double remaining=0;
        for(auto &f:air.sources()) remaining+=f.charge.use(f.burner.fuel).fuelKg;
        errorJ=std::max({errorJ,std::abs(heat-gas.joules-wall),std::abs(wall-lining.stored())});
        errorG=std::max(errorG,std::abs(smoke-gas.smoke));
        errorO=std::max(errorO,std::abs(oxygen-air.deficit()));
        errorKg=std::max(errorKg,std::abs(initialFuel-burnt-remaining));
        if(!(errorJ<1e-5 && errorG<1e-9 && errorO<1e-9 && errorKg<1e-10))
            throw std::runtime_error("Shelter inventory discrepancy");
    }
};
}
