#include "draft_site.hpp"
#include "condensed_air.hpp"
#include <iostream>
#include <source_location>
using namespace clearing;
static void check(bool ok,std::source_location here=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Draft site test failed at line "+std::to_string(here.line()));
}
static void rejected(DraftSite &s,const save::Bytes &bad) {
    auto before=s.checkpoint();
    try {s.restore(bad); check(false);} catch(const std::invalid_argument &) {}
    check(s.checkpoint()==before);
}
static void woodFire() {
    DraftSite s(true),copy(true),legacy;
    auto &w=*s.wood;
    auto fire=[&]() -> const Burner & {return s.air.fires.front();};
    auto near=[](double a,double b,std::source_location here=std::source_location::current()){check(std::abs(a-b)<1e-7,here);};
    double power=fire().model.watts;
    near(power,12600);
    for(unsigned i=0;i<3;++i) {
        auto left=w.remaining(fire(),i);
        near(left.waterKg,.5*w.moisture[i]);
        near(left.fuelKg+left.waterKg,.5);
        if(i) check(fire().model.watts<power);
        power=fire().model.watts;
        for(int tick=0;tick<100;++tick) s.step();
        s.swapBundle();
    }
    auto u=w.spent(fire());
    near(u.fuelKg+u.waterKg,15*4.5/3600);
    near(u.waterKg,5*4.5/3600*.6);
    near(u.releasedJ,u.airJ+u.radiantJ+u.materialJ+u.dryingJ);
    near(u.airJ,s.air.generated.joules);
    double stock=fire().fuel;
    s.cycleRate();
    near(fire().model.watts,2800);
    s.swapBundle();s.swapBundle();s.swapBundle();
    near(fire().fuel,stock);
    auto saved=s.checkpoint();
    rejected(legacy,saved);
    rejected(copy,legacy.checkpoint());
    // Header followed by held, axis and three cursor coordinates.
    // Change selected index, feed, active slot or parked stock, then
    // repair the checksum to exercise the cross-owner checks.
    for(int byte:{28,32,36,50}) {
        auto bad=saved;
        bad[byte]^=128;
        records::Writer hash;
        hash.put(records::checksum(records::View(bad).subspan(8)));
        std::copy(hash.data.begin(),hash.data.end(),bad.begin()+4);
        rejected(copy,bad);
    }
    copy.restore(saved);
    for(int i=0;i<40;++i) {s.step();copy.step();}
    check(copy.checkpoint()==s.checkpoint());
    DraftSite open(true),sealed(true);
    auto oxygen=[](const DraftSite &site) {
        return site.air.at(site.air.fires.front().position).oxygen;
    };
    sealed.arrange(3);
    for(int i=0;i<7200;++i) {open.step();sealed.step();}
    check(sealed.air.fires[0].fuel>open.air.fires[0].fuel);
    check(oxygen(sealed)<.18 && oxygen(open)>.18);
    for(int i=0;i<800;++i) {open.step();sealed.step();}
    near(open.wood->spent(open.air.fires.front()).fuelKg,.5);
    auto produced=open.air.generated;
    for(int i=0;i<2;++i) open.step();
    near(open.air.generated.joules,produced.joules);
    auto empty=[&]() -> const Burner & {return open.air.fires.front();};
    check(!empty().on && !empty().fuel);
    near(open.wood->spent(empty()).fuelKg,.5);
    copy.restore(open.checkpoint());
    open.swapBundle();
    check(!empty().on && empty().fuel>0);
    open.swapBundle();open.swapBundle();
    check(!empty().on && !empty().fuel);
    sealed.arrange(6);
    for(int i=0;i<400;++i) sealed.step();
    check(oxygen(sealed)>.18);
    sealed.wood->validate(sealed.air);
}
static void panelParity() {
    DraftSite site(true);
    IndependentAir grid(6,6),mesh(6,6);
    grid.burners()=mesh.burners()=site.air.fires;
    site.arrange(3);
    site.axis=2;
    site.cursor[1]=1;
    site.cursor[2]=2;
    auto gridPolicy=IndependentAir::series(),meshPolicy=gridPolicy;
    for(int step:{203,41,32,28}) {
        if(step==41 || step==32) check(site.toggle());
        if(step==28) site.arrange(6);
        auto before=site.checkpoint();
        gridPolicy.panels=IndependentAir::panels(6,6,site.panelGeometry(Style::grid));
        meshPolicy.panels=IndependentAir::panels(6,6,site.panelGeometry(Style::mesh));
        gridPolicy.wind=meshPolicy.wind=.5;
        for(int i=0;i<step;++i) {
            grid.step(gridPolicy);mesh.step(meshPolicy);
        }
        check(grid.save()==mesh.save() && site.checkpoint()==before);
        auto soot=grid.at({2.75,1.75,1.75}).smoke;
        if(step==203) check(soot==0 && grid.exports().smoke==0);
        if(step==41) check(soot>0);
    }
}
int main() {
    panelParity();
    woodFire();
    DraftSite a,b;
    for(int stage:{0,1,2,3,4,5,6,7,6,0}) {
        auto before=a.air.inventory();
        auto builds=a.air.graphBuilds;
        a.arrange(stage); b.arrange(stage);
        check(a.air.graphBuilds==builds);
        // Loading reconstructs every face from geometry in canonical order.
        b.restore(b.checkpoint());
        check(!b.lastHeat);
        check(a.air.links.size()==b.air.links.size());
        for(size_t j=0;j<a.air.links.size();++j) {
            auto x=a.air.links[j],y=b.air.links[j];
            check(x.a==y.a && x.b==y.b && x.axis==y.axis && x.area==y.area &&
                  x.distance==y.distance && x.rate==y.rate);
        }
        check(a.air.inventory().joules==before.joules && a.air.inventory().smoke==before.smoke);
        check(!a.scene(Style::grid).items.empty() && !b.scene(Style::mesh).items.empty());
        for(int i=0;i<80;++i) {
            auto exported=a.air.exported.joules;
            a.step();
            check(a.lastHeat && std::abs(a.air.exported.joules-exported-a.lastHeat->total())<1e-8);
            b.air.at({.25,1.25,3.75});
            b.air.step(true);
        }
        check(a.air.save()==b.air.save());
    }
    a.arrange(3);
    auto id=a.occupant(a.target());
    auto heat=a.air.sheets[id].owner.budget().stored;
    check(heat>0 && a.toggle() && a.air.editedFaces==4);
    b.step();
    b.restore(a.checkpoint());
    check(!b.lastHeat);
    check(b.held==id && b.target()==a.target());
    a.cursor[0]=1;
    check(a.toggle() && a.occupant(a.target())==id && a.air.sheets[id].owner.budget().stored==heat);
    check(a.air.editedFaces>0 && a.air.editedFaces<=4);
    b.restore(a.checkpoint());
    a.air.step(); b.air.step();
    check(a.air.save()==b.air.save());
    auto data=b.checkpoint();
    data.back()^=1;
    try {b.restore(data); check(false);} catch(const std::invalid_argument &) {}
    check(a.air.save()==b.air.save());
}
