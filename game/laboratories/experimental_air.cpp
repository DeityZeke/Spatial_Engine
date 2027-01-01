#include "draft_site.hpp"
#include "air_panels.hpp"

namespace clearing {
namespace {
using records::valid;
double feed(const WoodRack &rack) {
    return rack.rates.at(rack.feed)*(1-rack.moisture.at(rack.selected))/3600;
}
}
LabAir::LabAir(Setup choice):setup(choice) {
    if(setup!=Setup::original) gas.groupOxygen(0);
    if(setup==Setup::guarded) gas.configureMovement(400,1);
    gas.light({3.25,.25,3.25},.5,feed(wood),wood.charge(0));
}
FieldReading LabAir::at(Vec p) const {
    auto v=gas.air().at(p);
    return {AirField::ambient+v.joules/(.125*AirField::capacity),gas.oxygen(p),v.smoke/.125,1};
}
double LabAir::lift() const {
    double sum=0;
    for(double x:{3.25,3.75}) for(double z:{3.25,3.75}) sum+=gas.air().flux({x,3,z},1);
    return sum;
}
void LabAir::changeWood(bool swap) {
    auto next=wood;
    auto burner=fire();
    if(swap) next.swap(burner);
    else next.feed=(next.feed+1)%next.rates.size();
    gas.setCharge(0,next.charge(next.selected),burner.fuel,feed(next));
    wood=next;
}
void LabAir::advance(const AirField &layout,const Comparison &pair) {
    std::vector<Box> staged;
    if(!pair.fresh) for(auto &sheet:layout.sheets) if(auto b=sheet.exposed()) staged.push_back(*b);
    size_t open=3*11*12*12;
    if(!pair.fresh && pair.policy.panels)
        for(auto &t:panelTiles(*pair.policy.panels,{6,6,6})) open-=t.open==0;
    AirMixing law=setup==Setup::original?AirMixing{}:AirMixing{.03375,.0225,.001,1e-6};
    auto w=gas.advance(layout.wind,pair.policy.panels,&solids,law);
    holds=w.air.movementHolds;
    refreshes=w.air.movementRefreshes;
    oldestMs=w.air.movementOldestMs;
    if(!pair.fresh) previous.swap(staged);
    exports=exports+Gas{0,w.air.exported.joules,-w.exportedDeficit,w.air.exported.smoke};
    prepared=w.air.cells;
    if(!pair.fresh) links=open;
    if(!fire().fuel) gas.enable(0,false);
}
Gas LabAir::residual() const {
    auto v=gas.air().inventory();
    auto u=wood.spent(fire());
    return Gas{0,v.joules+solids.stored()-u.airJ,u.oxygenKg/FuelCharge::oxygenKgPerM3-gas.deficit(),
               v.smoke-1000*u.sootKg}+exports;
}
void LabAir::audit(const AirField &layout,const WoodRack &rack) const {
    bool guarded=setup==Setup::guarded;
    valid(gas.matches(6,6,bounds,CombustionAir::Profile::experimental,setup!=Setup::original,
                      guarded?400:0,guarded?1:0) && gas.ticks()==layout.ticks &&
          gas.sources().size()==1 && fire().position==layout.fires.front().position &&
          (!fire().on || fire().fuel) && wood.feed==rack.feed && wood.selected==rack.selected);
    auto &source=gas.sources().front();
    auto &p=source.charge.properties();
    auto &q=wood.charge(wood.selected).properties();
    valid(p.joules==q.joules && p.oxygenKg==q.oxygenKg && p.sootKg==q.sootKg &&
          p.addedWaterKg==q.addedWaterKg && p.waterC==q.waterC && p.radiantShare==q.radiantShare &&
          p.materialShare==q.materialShare && p.cutoff==q.cutoff && p.full==q.full && source.kgPerSecond==feed(wood));
    valid(solids.slots().size()==DraftSite::stock && exports.oxygen<=0 && exports.smoke>=0);
    for(auto &s:solids.slots()) {
        auto b=s.owner->budget();
        valid(b.balanced() && !b.initial && !b.supplied && !b.transferred);
    }
    auto v=gas.air().inventory();
    wood.validate(fire(),exports+Gas{0,v.joules+solids.stored(),-gas.deficit(),v.smoke});
}
void LabAir::write(records::Writer &w) const {
    auto append=[&](const save::Bytes &bytes) {
        w.put(unsigned(bytes.size()));
        w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    };
    for(double parked:wood.parked) w.real(parked);
    w.real(exports.joules);
    w.real(exports.oxygen);
    w.real(exports.smoke);
    // A paused edit already moved the material, but the last pressure fit
    // belongs to the earlier layout. Keep both until the next commit.
    w.put(unsigned(previous.size()));
    for(auto b:previous) w.box(b);
    append(gas.checkpoint(CombustionAir::History::pressure));
    for(auto &s:solids.slots()) append(MaterialCheckpoint{*s.owner,gas.ticks(),{}}.encode());
}
void LabAir::load(records::Reader &r,const AirField &layout,const Comparison &pair) {
    wood=pair.wood;
    for(auto &v:wood.parked) v=r.real();
    exports={0,r.real(),r.real(),r.real()};
    auto n=r.get();
    valid(n<=DraftSite::stock && (layout.ticks || !n));
    Scene scene;
    for(unsigned i=0;i<n;++i) {
        auto b=r.box();
        for(int d=0;d<3;++d) valid(b.lo[d]>=0 && b.hi[d]<=6 && b.lo[d]<b.hi[d]);
        (pair.style==Style::grid?gridBox:meshBox)(scene,b,i+1,0);
        previous.push_back(b);
    }
    auto panels=layout.ticks?IndependentAir::panels(6,6,scene):nullptr;
    auto data=r.take(r.get());
    gas=CombustionAir::restore(data,panels);
    valid(gas.ticks()==layout.ticks);
    std::vector<SolidOwner> stock;
    for(int i=0;i<DraftSite::stock;++i) {
        auto part=MaterialCheckpoint::decode(r.take(r.get()));
        valid(part.ticks==layout.ticks && part.application.empty());
        stock.push_back(std::make_shared<MaterialAssembly>(std::move(part.material)));
    }
    solids=bindPanels(layout,{},pair.policy.panels,stock);
    audit(layout,pair.wood);
}
} // namespace clearing
