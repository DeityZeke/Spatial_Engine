#include "natural_lab.hpp"
#include <source_location>
#include <string>
using namespace clearing;

namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("water view test at "+std::to_string(at.line()));
}

void inspect(const NaturalLab &lab) {
    auto state=lab.checkpoint();
    auto sheet=lab.surface(false);
    check(!sheet.items.empty());
    for(auto style:{Style::grid,Style::mesh}) {
        auto bed=lab.terrain(style),forest=lab.woodland(style);
        auto total=bed.items.size()+forest.items.size();
        check(!bed.items.empty() && !forest.items.empty());
        check(total+11520<=32768);
        for(auto *scene:{&bed,&forest,&sheet}) for(auto &item:scene->items) {
            auto b=item.bounds();
            check(std::isfinite(length(b.lo)+length(b.hi)) && length(b.hi-b.lo)>0);
        }
        // A vertical probe at each lake centre sees the accepted water
        // level, and the terrain under it remains a separate surface.
        for(unsigned tile:{Valley::lake,Valley::source}) {
            auto high=NaturalLab::project({tile%Valley::width+.5,14,tile/Valley::width+.5});
            auto observed=[&](const Scene &s) {
                auto h=s.first(high,{0,-1,0},6);
                check(h.complete && h.closestKnown);
                return 14-6*h.closestKnown->metres;
            };
            check(std::abs(observed(bed)-lab.body().water.floor(tile))<1e-7);
            check(std::abs(observed(sheet)-lab.body().water.level(tile))<.01);
        }
    }
    check(state==lab.checkpoint());
}
}
int main() {
    NaturalLab lab;
    check(!lab.body().water.flights().empty());
    inspect(lab);
    auto before=lab.checkpoint();
    check(lab.key('F') && lab.arrows());
    check(lab.surface(true).items.size()!=lab.surface(false).items.size());
    check(before==lab.checkpoint());
    auto copy=NaturalLab::restore(before);
    check(!copy.arrows() && copy.checkpoint()==before);
    for(int key:{'A','R','D','E','B','L','L','D','B','E'}) {
        auto volume=lab.body().water.m3();
        auto prior=lab.terrainKey();
        check(lab.key(key) && copy.key(key));
        double delta=key=='A'?20.:key=='R'?-20.:0.;
        check(std::abs(lab.body().water.m3()-volume-delta)<1e-8);
        check((lab.terrainKey()==prior)==(delta!=0));
        for(int i=0;i<24;++i) {lab.advance();copy.advance();}
        check(copy.checkpoint()==lab.checkpoint());
        inspect(lab);
    }
    check(!lab.terrainKey());
    before.back()^=1;
    try {NaturalLab::restore(before);check(false);} catch(const std::invalid_argument &) {}
}
