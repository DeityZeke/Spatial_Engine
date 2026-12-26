#include "draft_site.hpp"
#include <iomanip>
#include <iostream>

using namespace clearing;
namespace {
using records::valid;
constexpr double seedJ=1e6;
constexpr const char *models[]{"series","control","experimental"};
// Same 2 m shaft and intake throughout. The selected panel is the upper
// west wall. Its local +Z surface faces the room (+X in the world).
void report(DraftSite &s,const char *phase,int ticks,double atShutdown,bool equal=false) {
    auto &body=s.panel(s.occupant(s.target())).solid().body;
    auto layers=body.field().regions;
    auto t=[&](int i){return body.degrees(layers[i].value);};
    auto &f=s.fire();
    auto gas=s.at(f.position);
    double soot=s.experimental()?s.extra->gas.air().inventory().smoke:
                s.adaptive()?s.trial->field.inventory().smoke:s.air.inventory().smoke;
    double power=planBurn(f.model,gas.oxygen,f.on,f.fuel,s.air.dt).rate.watts;
    double stored=s.panelEnergy();
    std::cout<<s.names[s.material(0)]<<','<<models[int(s.view)]<<','<<phase<<','<<ticks*s.air.dt<<','
        <<s.rack().spent(f).fuelKg*1000<<','<<stored<<','<<(equal || !f.on?atShutdown-stored:0)<<','
        <<t(2)<<','<<t(1)<<','<<t(0)<<','<<s.lift()<<','<<soot<<','<<gas.degrees<<','<<gas.oxygen<<','<<power<<'\n';
}
void burn(DraftSite &s) {
    double initial[3]{};
    auto phase=[&](const char *name,int steps) {
        for(int i=1;i<=steps;++i) {
            s.step();
            if(i!=1 && i%20) continue;
            for(auto r:{s.air.residual(),s.trial->field.residual(),s.extra->residual()})
                valid(std::abs(r.joules)<.001 && std::abs(r.smoke)<1e-8 && std::abs(r.oxygen)<1e-8);
            for(int j=0;j<3;++j) {
                s.view=AirView(j);
                report(s,name,i,initial[j]);
            }
        }
        valid(s.checkpoint().size()<=save::maxBytes);
    };
    phase("burn",4000);
    for(int j=0;j<3;++j) {
        s.view=AirView(j);
        initial[j]=s.panelEnergy();
    }
    valid(s.toggleFire());
    phase("cool",6000);
    valid(s.toggleFire());
    phase("relight",400);
}
// A separate experimental control. Prescribe uniform initial temperatures
// on installed panels only. No player edit injects this heat.
void equalEnergy(DraftSite &s) {
    s.view=AirView::experimental;
    valid(s.toggleFire());
    auto slots=s.extra->solids.slots();
    auto count=std::count_if(slots.begin(),slots.end(),[](auto &p){return p.installed;});
    std::vector<AirMaterials::Slot> warm(slots.begin(),slots.end());
    for(auto &slot:warm) if(slot.installed) {
        auto &src=*slot.owner;
        auto def=src.definitions().front();
        def.initial+=seedJ/count/(def.density*def.specificHeat/16);
        auto m=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,src.highWater(),src.solid().body.pose(),
                                                  std::vector<ThermalMaterial>{def},AirField::ambient);
        m->layers(2,1./128);
        slot.owner=std::move(m);
    }
    auto &e=*s.extra;
    e.solids=AirMaterials(s.trial->policy.panels,std::move(warm));
    valid(std::abs(e.solids.stored()-seedJ)<.001);
    for(int i=0;i<=6000;++i) {
        if(i) {
            e.advance(s.air,*s.trial);
            s.trial->fresh=true;
        }
        valid(std::abs(e.residual().joules-seedJ)<.001);
        if(i==1 || i%20==0) report(s,"equal",i,seedJ,true);
    }
}
}
int main() {
    std::cout<<"material,model,phase,seconds,burned_g,stored_J,net_return_J,inside_C,core_C,outside_C,"
                "up_m3_s,soot_g,source_C,source_O2,air_W\n"<<std::setprecision(12);
    for(size_t m=0;m<DraftSite::materials.size();++m) {
        DraftSite lab(true,Style::grid,LabModels::all);
        lab.arrange(6);
        valid(lab.setMaterial(-1,m));
        burn(lab);
        lab.restart();
        equalEnergy(lab);
    }
}
