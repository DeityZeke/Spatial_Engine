#include "draft_site.hpp"
#include <iostream>
#include <iomanip>
using namespace clearing;

namespace {
using records::valid;
constexpr double seed=1e6;
constexpr const char *models[]{"series","control","experimental"};

// Independent benchmark initial condition. Give each installed panel its
// share of the same 1 MJ. No preheated gas, pressure history or ignition.
void warm(DraftSite &s) {
    valid(s.toggleFire());
    auto count=std::count_if(s.air.sheets.begin(),s.air.sheets.end(),[](auto &p){return bool(p.shape);});
    for(auto &p:s.air.sheets) if(p.shape) {
        auto def=p.owner.definitions().front();
        def.initial+=seed/count/(def.density*def.specificHeat/16);
        MaterialAssembly m(SolidGeometry::boxes,p.owner.highWater(),p.owner.solid().body.pose(),
                           {def},AirField::ambient);
        m.layers(2,1./128);
        p.owner=std::move(m);
    }
    s.trial->solids=bindPanels(s.air,{},s.trial->policy.panels);
    s.extra->solids=bindPanels(s.air,{},s.trial->policy.panels);
    for(int j=0;j<3;++j) {
        s.view=AirView(j);
        valid(std::abs(s.panelEnergy()-seed)<.001 && s.at(s.fire().position).degrees==AirField::ambient);
    }
}
void run(DraftSite &s,const char *phase,int seconds,int branch=0,bool seeded=false) {
    for(int i=1;i<=20*seconds;++i) {
        s.step();
        int cadence=seconds<=60?20:100;
        if(i!=1 && i%cadence && i!=20*seconds && i!=20) continue;
        for(int j=0;j<3;++j) {
            s.view=AirView(j);
            auto use=s.rack().spent(s.fire());
            auto local=s.at(s.fire().position);
            auto plan=planBurn(s.fire().model,local.oxygen,s.fire().on,s.fire().fuel,s.air.dt);
            double wall=s.panelEnergy();
            auto inventory=s.extra->gas.air().inventory();
            Gas air=j==0?s.trial->field.inventory():j==1?s.air.inventory():Gas{0,inventory.joules,0,inventory.smoke};
            if(j==1) air.joules-=wall;
            Gas out=j==0?s.trial->field.exports():j==1?s.air.exported:s.extra->exports;
            double residual=wall+air.joules+out.joules-use.airJ-(seeded?seed:0);
            valid(std::abs(residual)<.001 && std::abs(air.smoke+out.smoke-use.sootKg*1000)<1e-8);
            auto face=s.selected(s.faces());
            double area=0,positive=0,negative=0;
            for(auto &t:face.tiles) {
                area+=t.area;
                (t.rate>0?positive:negative)+=t.rate;
            }
            valid(std::abs(positive+negative-face.low-face.high-face.whole)<1e-10);
            valid(std::abs(area-s.opening())<1e-10);
            std::cout<<phase<<','<<branch<<','<<s.names[s.material(0)]<<','<<models[j]<<','<<i*s.air.dt<<','
                <<s.travel()<<','<<area<<','<<face.low<<','<<face.high<<','<<face.whole<<','<<positive<<','<<negative<<','<<s.lift()<<','
                <<local.oxygen<<','<<local.degrees<<','<<plan.rate.watts<<','<<use.fuelKg*1000<<','
                <<air.smoke<<','<<wall<<','<<air.joules<<','<<out.joules<<','<<residual<<'\n';
        }
    }
    if(!seeded) valid(s.checkpoint().size()<=save::maxBytes);
    std::cout.flush();
}
}
int main() {
    std::cout<<"phase,branch,stock,model,seconds,travel,open_m2,lower_m3_s,upper_m3_s,whole_m3_s,positive_m3_s,negative_m3_s,shaft_m3_s,"
                "source_O2,source_C,air_W,burned_g,soot_g,panels_J,gas_J,export_J,residual_J\n"<<std::setprecision(12);
    DraftSite s(true,Style::grid,LabModels::all);
    s.arrange(9);
    run(s,"sealed",240);
    auto saved=s.checkpoint();
    for(int offset:{0,1,-1,8,-8,32,-32,64}) {
        s.restore(saved);
        valid(s.slide(offset));
        run(s,"restricted",60,offset);
        valid(s.slide(64));
        run(s,"reopen",60,offset);
        valid(s.toggleFire());
        run(s,"purge",60,offset);
    }
    for(int offset:{0,1,-1,8,-8,32,-32,64}) {
        DraftSite shaft(true,Style::grid,LabModels::all);
        shaft.arrange(8);
        valid(shaft.slide(offset));
        run(shaft,"shaft",200,offset);
    }
    for(size_t kind=0;kind<s.materials.size();++kind) {
        DraftSite equal(true,Style::grid,LabModels::all);
        equal.arrange(6);
        valid(equal.setMaterial(-1,kind));
        warm(equal);
        equal.cursor[1]=0;
        run(equal,"equal",300,0,true);
    }
}
