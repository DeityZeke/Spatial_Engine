#pragma once
#include "combustion_fixture.hpp"
#include "combustion_air.hpp"

namespace hearth_fixture {
struct Lining {const char *name;double density,cp,k;};
constexpr Lining timber{"timber",600,1600,.15},stone{"stone",2600,800,2.5},copper{"copper",8960,385,400};
inline auto layered(Box b,DomainId id,Lining material) {
    int d=0;
    while(d<3 && b.hi[d]-b.lo[d]!=1./16) ++d;
    auto m=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,id,Rigid{},
        std::vector<ThermalMaterial>{{b,material.density,material.cp,material.k,12}},12);
    m->layers(d,1./128);
    return m;
}

// The same 13 owners per chamber throughout. The two closures keep
// their layers while parked. Pressure sees only installed geometry.
struct Chamber {
    bool pair;
    size_t chamberSize;
    AirMaterials lining;
    std::shared_ptr<const AirPanels> panels;
    explicit Chamber(Lining material,bool distant=false):pair(distant) {
        auto scene=structure(1,false);
        constexpr double t=1./32;
        gridBox(scene,{{2-t,0,3},{2+t,.5,3.5}},12,0);
        gridBox(scene,{{3,2.5-t,3},{3.5,2.5+t,3.5}},13,0);
        chamberSize=scene.items.size();
        std::vector<AirMaterials::Slot> stock;
        for(int i=0;i<(pair?2:1);++i) for(auto &item:scene.items) {
            Vec delta{pair?61.+384*i:0,0,0};
            auto b=item.bounds();
            stock.push_back({layered({b.lo+delta,b.hi+delta},stock.size()+1,material),false});
        }
        lining=AirMaterials({},std::move(stock));
        bind(!pair);
    }
    void bind(bool sealed) {
        auto old=lining.slots();
        std::vector<AirMaterials::Slot> stock(old.begin(),old.end());
        Scene scene;
        for(size_t i=0;i<stock.size();++i) {
            auto &s=stock[i];
            s.installed=sealed || i%chamberSize<chamberSize-2;
            if(s.installed) gridBox(scene,s.owner->definitions().front().support,unsigned(i+1),0);
        }
        auto geometry=IndependentAir::panels(pair?512:6,4,scene);
        lining=AirMaterials(geometry,std::move(stock));
        panels=std::move(geometry);
    }
};
}
