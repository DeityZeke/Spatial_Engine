#include "../benchmarks/pick_comparison.hpp"
#include <iostream>
#include <random>

namespace {
using namespace clearing;
using records::valid;
void compare(const Terrain &t,Walker w) {
    auto a=t.target(w,Terrain::Picking::provider),b=t.target(w);
    valid(survey_check::samePick(a,b));
}
void sweep(const Terrain &t,Walker w) {
    auto saved=t.world().checkpoint();
    std::mt19937 gen(3701);
    for(int i=0;i<384;++i) {
        Walker r=w;
        r.yaw=i<8?i*.7853981633974483:gen()%6284*.001;
        r.pitch=i<8?0.:double(gen()%3141)*.001-1.57;
        compare(t,r);
    }
    valid(saved==t.world().checkpoint());
}
}
int main() {
    Terrain t;
    Walker w;
    t.visit(w,4);
    sweep(t,w);
    t.prepare(w.eye);
    sweep(t,w);
    auto hit=t.target(w);
    valid(hit && hit->kind==Rock::copper && t.resident(hit->cell)==Rock::copper);
    auto pristine=t.checkpoint(w);
    bool rejected=false;
    try { t.populate(true,true,3701,false,Uplands::Recipe::incised); }
    catch(const std::invalid_argument &) { rejected=true; }
    valid(rejected && !t.uplands && t.checkpoint(w)==pristine);
    valid(t.resident(hit->cell)==hit->kind);
    Walker original;
    auto copy=Terrain::restore(t.checkpoint(w),original);
    valid(copy.checkpoint(original)==pristine);
    // Two identical hits a raster row apart cancel in the former rotating XOR.
    std::array<survey_check::Result,65> empty{},pair{};
    pair[0]=pair[64]=hit;
    valid(!survey_check::sameBatch(empty,pair));
    auto changed=pair;
    ++changed[0]->cell[0];
    valid(!survey_check::sameBatch(pair,changed));
    pair[0]->shaped.emplace();
    changed=pair;
    ++changed[0]->shaped->face.plane;
    valid(!survey_check::sameBatch(pair,changed));
    t.excavate(w);
    valid(t.world().count()==1 && t.resident(hit->cell)==Rock::unknown);
    sweep(t,w);
    t.prepare(w.eye);
    valid(t.resident(hit->cell)==Rock::air);
    auto save=t.checkpoint(w);
    Walker restored;
    auto r=Terrain::restore(save,restored);
    sweep(r,restored);r.prepare(restored.eye);sweep(r,restored);
    valid(save==r.checkpoint(restored));
    t.replace(w);
    valid(!t.world().count() && t.resident(hit->cell)==Rock::unknown);
    sweep(t,w);
    for(Vec shift: {Vec{0,-192,0},Vec{128,0,0},Vec{0,0,-128},Vec{0,0,0}}) {
        t.prepare(w.eye+shift);sweep(t,w);
    }
    for(auto v:{2u,5u,9u,20u}) {
        t.visit(w,v);t.prepare(w.eye);sweep(t,w);
    }
    t.prepare({-1200,92,-1200});
    t.populate(true,true,3701,true,Uplands::Recipe::incised);
    valid(t.resident({-1200,92,-1200})==Rock::unknown);
    for(unsigned i=0;i<Geology::westViews;++i) {
        t.visitWest(w,i);t.prepare(w.eye);sweep(t,w);
    }
    for(auto eye:{Vec{-1999.5,200,0},Vec{1999.,530,0},Vec{-4.,-383.5,-4.}}) {
        w.eye=eye;t.prepare(eye);sweep(t,w);
    }
    std::cout<<"Survey pick comparison passed\n";
}
