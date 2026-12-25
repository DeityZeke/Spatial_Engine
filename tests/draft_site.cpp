#include "draft_site.hpp"
#include <iostream>
using namespace clearing;
static void check(bool ok){if(!ok) throw std::runtime_error("Draft site test failed");}
int main() {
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
