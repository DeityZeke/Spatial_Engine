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

void flumeViews(const NaturalLab &lab) {
    const auto &water=lab.reach()->water;
    auto before=lab.checkpoint();
    auto surface=lab.surface(false);
    for(auto style:{Style::grid,Style::mesh}) {
        auto bed=lab.terrain(style),bank=lab.woodland(style);
        check(!bed.items.empty() && !bank.items.empty() && !surface.items.empty());
        check(bed.items.size()+bank.items.size()+11520<=32768);
        // The near ridge previously obscured the central wave at the
        // low profile camera. Check sight lines along the exposed wall.
        auto v=lab.view(1);
        auto eye=NaturalLab::project(v.focus-Vec{0,std::sin(v.pitch),std::cos(v.pitch)}*v.distance);
        for(double x:{3.5,10.5,17.5,22.5,30.5,33.5}) {
            Vec ray=NaturalLab::project({x,1.12,11})-eye;
            check(!bed.first(eye,ray,length(ray)).closestKnown);
            check(!bank.first(eye,ray,length(ray)).closestKnown);
        }
        // Check the water on both sides of the closed gate and the
        // observations either side of the brass-capped middle staff.
        for(auto i:{0u,18u,19u,26u,27u,35u}) {
            Vec high=NaturalLab::project({i+.5,8.,12.});
            auto height=[&](const Scene &s) {
                auto hit=s.first(high,{0,-1,0},3.);
                check(hit.complete && hit.closestKnown);
                return 8.-6.*hit.closestKnown->metres;
            };
            check(std::abs(height(bed)-water.floor(i))<1e-7);
            if(water.depth(i)>.0001)
                check(std::abs(height(surface)-water.level(i))<1e-7);
        }
    }
    check(lab.checkpoint()==before);
}

void dynamicChannel() {
    NaturalLab lab;
    auto valley=lab.checkpoint();
    check(lab.key('6') && lab.reach());
    auto start=lab.checkpoint();
    check(lab.terrainKey()==16 && !lab.reach()->closed());
    flumeViews(lab);
    check(lab.key('D') && lab.reach()->closed() && lab.terrainKey()==17);
    const auto &water=lab.reach()->water;
    for(int i=0;i<240;++i) lab.advance();
    check(water.discharge(18)>0 && water.level(19)>water.level(18));
    check(water.gateForce()>0 && water.discharge(26)==0.);
    auto before=lab.checkpoint();
    check(lab.key('F') && lab.arrows() && lab.surface(true).items.size()>lab.surface(false).items.size());
    check(before==lab.checkpoint());
    flumeViews(lab);
    auto copy=NaturalLab::restore(before);
    check(copy.reach() && !copy.arrows() && copy.reach()->closed());
    for(int i=0;i<180;++i) {lab.advance();copy.advance();}
    check(water.discharge(18)<0 && lab.checkpoint()==copy.checkpoint());
    check(lab.key('B') && std::abs(water.m3()-74.)<1e-8);
    check(lab.key('R') && std::abs(water.m3()-66.)<1e-8);
    check(lab.key('A') && std::abs(water.m3()-74.)<1e-8);
    check(lab.key('D') && !lab.reach()->closed());
    lab.reset();
    check(lab.checkpoint()==start && !lab.arrows());
    check(lab.key('6') && !lab.reach() && lab.checkpoint()==valley);
    before.back()^=1;
    try {NaturalLab::restore(before);check(false);} catch(const std::invalid_argument &) {}
}

void floatViews(const NaturalLab &lab) {
    auto before=lab.checkpoint();
    const auto &rig=lab.tank()->rig;
    auto sheet=lab.surface(false);
    check(!sheet.items.empty() && lab.surface(true).items.size()<11520);
    // The top of each material and the liquid interface can cross one
    // another. The transparent pool must still leave the material visible.
    Scene water,solid;
    for(auto &item:sheet.items) {
        auto b=item.bounds();
        check(std::isfinite(length(b.lo)+length(b.hi)) && length(b.hi-b.lo)>0);
        (item.color>>24==21?water:solid).items.push_back(item);
    }
    auto height=[](const Scene &scene,double x) {
        auto hit=scene.first(NaturalLab::project({x,5.,0}),{0,-1,0},1.);
        check(hit.complete && hit.closestKnown);
        return 5.-6.*hit.closestKnown->metres;
    };
    if(rig.m3()) check(std::abs(height(water,1.72)-rig.level())<1e-8);
    else check(water.items.empty());
    check(std::abs(height(solid,.7)-(rig.bottom()+.75))<1e-8);
    check(std::abs(height(solid,0)-(rig.bottom()+.75+.125*lab.tank()->ballast()))<1e-8);
    for(auto style:{Style::grid,Style::mesh}) {
        auto bed=lab.terrain(style),bank=lab.woodland(style);
        check(!bed.items.empty() && !bank.items.empty());
        check(bed.items.size()+bank.items.size()+11520<=32768);
        check(std::abs(height(bed,.75))<1e-8);
        auto v=lab.view(1);
        auto eye=NaturalLab::project(v.focus-Vec{0,std::sin(v.pitch),std::cos(v.pitch)}*v.distance);
        auto ray=NaturalLab::project({0,rig.bottom()+.375,0})-eye;
        check(!bed.first(eye,ray,length(ray)).closestKnown);
        check(!bank.first(eye,ray,length(ray)).closestKnown);
        check(solid.first(eye,ray,length(ray)).closestKnown.has_value());
    }
    check(lab.checkpoint()==before);
}

void buoyantTimber() {
    NaturalLab lab;
    auto valley=lab.checkpoint();
    check(lab.key('7') && lab.tank() && lab.resting());
    auto start=lab.checkpoint();
    check(lab.terrainKey()==18 && !lab.reach());
    floatViews(lab);
    check(lab.key('D') && !lab.resting());
    for(int i=0;i<12;++i) lab.advance();
    check(lab.tank()->rig.speed()>0);
    auto mid=lab.checkpoint();
    check(lab.key('F') && lab.arrows());
    check(lab.surface(true).items.size()>lab.surface(false).items.size());
    check(mid==lab.checkpoint());
    auto replay=NaturalLab::restore(mid);
    check(replay.tank() && !replay.arrows());
    for(int i=0;i<60;++i) {lab.advance();replay.advance();}
    check(replay.checkpoint()==lab.checkpoint());
    for(int i=0;i<3;++i) check(lab.key('B'));
    for(int i=0;i<360;++i) lab.advance();
    check(lab.tank()->ballast()==3 && lab.tank()->rig.grounded());
    floatViews(lab);
    check(lab.key('X') && !lab.resting());
    for(int i=0;i<120;++i) lab.advance();
    check(!lab.tank()->rig.grounded() && lab.terrainKey()==18);
    for(int i=0;i<9;++i) check(lab.key('R'));
    floatViews(lab);
    for(int i=0;i<19;++i) check(lab.key('A'));
    check(lab.tank()->rig.spillM3()>0);
    floatViews(lab);
    lab.reset();
    check(start==lab.checkpoint() && !lab.arrows());
    check(lab.key('6') && lab.reach() && !lab.tank());
    check(lab.key('7') && start==lab.checkpoint());
    check(lab.key('7') && valley==lab.checkpoint());
    mid.back()^=1;
    try {NaturalLab::restore(mid);check(false);} catch(const std::invalid_argument &) {}
}
}
static void finiteTail() {
    NaturalLab lab;
    lab.key('8');
    auto &water=lab.tail()->water;
    check(std::abs(water.m3()-108)<1e-10);
    for(int i=0;i<60;++i) lab.advance();
    check(water.discharge()<-4 && water.pool().level()>3);
    auto start=lab.checkpoint();
    lab.key('F');
    auto wet=lab.surface(false);
    check(lab.surface(true).items.size()>wet.items.size());
    auto probe=NaturalLab::project({40,8,12});
    auto h=wet.first(probe,{0,-1,0},2);
    check(h.closestKnown && std::abs(8-h.closestKnown->metres*6-water.pool().level())<1e-8);
    for(auto style:{Style::grid,Style::mesh}) {
        auto floor=lab.terrain(style);
        check(floor.items.size()+lab.woodland(style).items.size()+11520<=32768);
        auto bed=floor.first(probe,{0,-1,0},2);
        check(bed.closestKnown && std::abs(8-bed.closestKnown->metres*6-1)<.01);
    }
    check(lab.checkpoint()==start);
    auto replay=NaturalLab::restore(start);
    for(int i=0;i<19*60;++i) {lab.advance();replay.advance();}
    check(water.discharge()>1 && replay.checkpoint()==lab.checkpoint());
    auto key=lab.terrainKey();
    lab.key('D');
    check(lab.tail()->closed() && key!=lab.terrainKey());
    auto retained=water.channel().m3();
    for(int i=0;i<6;++i) lab.key('B');
    lab.advance();
    check(water.overflow().kg>0 && !water.discharge() && std::abs(retained-water.channel().m3())<1e-8);
    for(int i=0;i<6;++i) lab.key('R');
    check(water.pool().inventory().kg==0);
    lab.key('D');lab.advance();
    check(water.discharge()>0);
    lab.reset();
    check(lab.tail() && !lab.arrows() && lab.tail()->water.channel().seconds()==0);
    lab.key('7');check(lab.tank());
    lab.key('8');check(lab.tail());
    lab.key('6');check(lab.reach());
    lab.key('8');lab.key('8');check(!lab.tail() && !lab.reach() && !lab.tank());
}
void driftingTimber() {
    NaturalLab lab;
    check(lab.key('9') && lab.beam() && lab.terrainKey()==21);
    for(int i=0;i<300;++i) lab.advance();
    auto state=lab.checkpoint();
    check(lab.key('F') && lab.beam()->blocked()>0);
    auto surface=lab.surface(true);
    check(surface.items.size()>lab.surface(false).items.size() && surface.items.size()<11520);
    auto focus=lab.view(0).focus;
    check(length(focus-lab.beam()->motion().centre(DriftLog::id))<1e-9);
    for(auto style:{Style::grid,Style::mesh}) {
        check(lab.terrain(style).items.size()+lab.woodland(style).items.size()+11520<=32768);
    }
    check(lab.checkpoint()==state);
    auto replay=NaturalLab::restore(state);
    check(replay.beam() && !replay.arrows() && replay.checkpoint()==state);
    check(lab.key('X') && lab.surface(true).items.size()<surface.items.size());
    check(!lab.beam()->boom() && replay.beam()->boom());
    for(int i=0;i<610;++i) lab.advance();
    check(lab.resting() && lab.view(0).focus.x<focus.x-1);
    check(lab.key('K') && !lab.resting() && lab.beam()->preset()==1);
    lab.reset();
    check(lab.beam() && lab.beam()->preset()==0 && lab.beam()->boom());
    lab.key('9');
    check(!lab.beam() && lab.terrainKey()==0);
}
int main() {
    driftingTimber();
    finiteTail();
    buoyantTimber();
    dynamicChannel();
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
