#include "draft_site.hpp"
#include <iostream>
using namespace clearing;
static void check(bool ok){if(!ok) throw std::runtime_error("Draft site test failed");}
int main() {
    DraftSite a,b;
    for(int stage:{0,1,2,3,4,5,6,7,6,0}) {
        auto before=a.air.inventory();
        a.arrange(stage); b.arrange(stage);
        check(a.air.inventory().joules==before.joules && a.air.inventory().smoke==before.smoke);
        check(!a.scene(Style::grid).items.empty() && !b.scene(Style::mesh).items.empty());
        for(int i=0;i<80;++i) {
            a.air.step();
            b.air.at({.25,1.25,3.75});
            b.air.step();
        }
        check(a.air.save()==b.air.save());
    }
    a.arrange(3);
    auto id=a.occupant(a.target());
    auto heat=a.air.sheets[id].owner.budget().stored;
    check(heat>0 && a.toggle());
    b.restore(a.checkpoint());
    check(b.held==id && b.target()==a.target());
    a.cursor[0]=1;
    check(a.toggle() && a.occupant(a.target())==id && a.air.sheets[id].owner.budget().stored==heat);
    b.restore(a.checkpoint());
    a.air.step(); b.air.step();
    check(a.air.save()==b.air.save());
    auto data=b.checkpoint();
    data.back()^=1;
    try {b.restore(data); check(false);} catch(const std::invalid_argument &) {}
    check(a.air.save()==b.air.save());
}
